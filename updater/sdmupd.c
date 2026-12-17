/* SDMUPD - write the flash of the SD Mapper, v1 (msxsdmapper) or v2
   (msxsdmapperv2), with an image of 128 KB: SDMAPPERv1.ROM or
   SDMAPPERv2.ROM of this project, or the original firmware of the interface to go
   back to it.

   SDMUPD [/B:backup] [/F] [/C] image
   SDMUPD /B:backup
   SDMUPD /E [/C]
   SDMUPD /L
   SDMUPD /I

   Ported from SDMUPD.ASM of the SD Mapper (Copyright (c) 2014 Fabio
   Belavenuto, based on FL2 2.2 (c) Ramones 2002), with the v2 and:

   - the version of the interface is told by the hardware, and an image
     for the other version (or one that is not known) is refused: /F
     writes it anyway;
   - /B:file saves what the flash has (128 KB) before anything is erased;
   - only what is not erased already is erased, sector by sector, so on
     the v2 the other half of the flash (the one SW1 does not choose)
     stays; if the chip cannot erase a sector, /C erases the whole chip
     (on the v2, both halves);
   - every block is read back after it is written, and the whole flash is
     compared with the image at the end;
   - /I tells what the cartridge has, for the clones: the status register
     and, in each subslot, RAM, a MegaRAM or a mapper and its size.

   The flash is reached through updater/flash.c, in page 0.  MSX-DOS 2
   (or the original firmware) only: the file goes through the handles. */

#include <stdio.h>
#include <string.h>
#include "asmcall.h"
#include "types.h"
#include "dos_functions.h"

#define BLOCKS	32	/* 4 KB each: 128 KB */
#define BLKSIZE	4096
#define EXPTBL	((byte*)0xFCC1)
#define RAMAD	((byte*)0xF341)
#define EXTBYTE(p) (EXPTBL[p])

extern byte FL_SLOT, FL_VER, FL_BLK, FL_MAN, FL_DEV, FL_SW;
extern byte FL_BUF[];
extern byte FL_TSLOT, FL_FLAGS;
extern uint FL_HDR, FL_SEGS;
int HwStatus(void);
void SubTest(void);
void MapSize(void);
int FlProbe(void);
void FlRead(void);
int FlProgram(void);
int FlErase(void);
int FlChip(void);

/* The chips with the byte program of AMD (A0h), as SDMUPD.ASM knew them;
   the ones that write by pages (AT29C010A, SST29EE010) are not here */
typedef struct {
	byte man, dev;
	char *name;
} Chip;

const Chip chips[] = {
	{ 0x01, 0x20, "AMD AM29F010" },
	{ 0x1F, 0x07, "Atmel AT49F002" },
	{ 0x1F, 0x08, "Atmel AT49F002T" },
	{ 0x1F, 0x17, "Atmel AT49F010" },
	{ 0xBF, 0xB6, "SST SST39SF020" },
	{ 0xDA, 0x0B, "Winbond W49F002U/N" },
	{ 0xDA, 0x25, "Winbond W49F002B" },
	{ 0xDA, 0xA1, "Winbond W39F010" },
	{ 0x20, 0x20, "ST M29F010B" },
	{ 0, 0, NULL }
};

/* What an image is: for the v1 or the v2 (0: not known) and its name */
typedef struct {
	byte ver;
	char *name;
} Image;

Z80_registers regs;
byte handle;
byte cmp[BLKSIZE];
char *imageName, *backupName;
byte force, chipErase, eraseOnly, info;

int DoDos(byte function)
{
	regs.Bytes.C = function;
	DosCall(function, &regs, REGS_ALL, REGS_ALL);
	return regs.Bytes.A;
}

int Open(char *name)
{
	regs.Words.DE = (int)name;
	regs.Bytes.A = 1;	/* read only */
	if(DoDos(_OPEN) != 0)
		return 1;
	handle = regs.Bytes.B;
	return 0;
}

int Create(char *name)
{
	regs.Words.DE = (int)name;
	regs.Bytes.A = 0;
	regs.Bytes.B = 0;
	if(DoDos(_CREATE) != 0)
		return 1;
	handle = regs.Bytes.B;
	return 0;
}

void Close(void)
{
	regs.Bytes.B = handle;
	DoDos(_CLOSE);
}

/* The file pointer to 0 (method 0) or to the end (2): the size */
ulong Seek(byte method)
{
	regs.Bytes.B = handle;
	regs.Bytes.A = method;
	regs.Words.DE = 0;
	regs.Words.HL = 0;
	DoDos(_SEEK);
	return regs.UWords.HL | ((ulong)regs.UWords.DE << 16);
}

/* A block of the file to buf; 0 if it is all there */
int ReadBlock(byte *buf)
{
	regs.Bytes.B = handle;
	regs.Words.DE = (int)buf;
	regs.Words.HL = BLKSIZE;
	return DoDos(_READ) != 0 || regs.UWords.HL != BLKSIZE;
}

int WriteBlock(byte *buf)
{
	regs.Bytes.B = handle;
	regs.Words.DE = (int)buf;
	regs.Words.HL = BLKSIZE;
	return DoDos(_WRITE) != 0 || regs.UWords.HL != BLKSIZE;
}

/* Is s, of n bytes, in buf? */
int Has(byte *buf, const char *s)
{
	uint i, n = strlen(s);

	for(i = 0; i + n <= BLKSIZE; i++)
		if(buf[i] == (byte)s[0] && !memcmp(buf + i, s, n))
			return 1;
	return 0;
}

int Blank(void)
{
	uint i;

	for(i = 0; i < BLKSIZE; i++)
		if(FL_BUF[i] != 0xFF)
			return 0;
	return 1;
}

/* Find the interface: the first slot, not one of the RAM, where the flash
   answers.  0 if none */
int FindFlash(void)
{
	byte p, s, slot;

	for(p = 0; p < 4; p++)
		for(s = 0; s < 4; s++) {
			if(!(EXPTBL[p] & 0x80) && s)
				break;
			slot = p | (EXPTBL[p] & 0x80) | (s << 2);
			if(slot == RAMAD[0] || slot == RAMAD[1] || slot == RAMAD[2] || slot == RAMAD[3])
				continue;
			FL_SLOT = slot;
			if(FlProbe())
				return 1;
		}
	return 0;
}

const Chip *KnownChip(void)
{
	const Chip *c;

	for(c = chips; c->name; c++)
		if(c->man == FL_MAN && c->dev == FL_DEV)
			return c;
	return NULL;
}

/* The whole image: it is read (128 KB) and told what it is for */
int CheckImage(Image *img)
{
	byte b;
	uint id = 0;

	img->ver = 0;
	img->name = "not known";
	if(Open(imageName)) {
		printf("Cannot open %s\r\n", imageName);
		return 1;
	}
	if(Seek(2) != (ulong)BLOCKS * BLKSIZE) {
		printf("%s does not have 128 KB\r\n", imageName);
		Close();
		return 1;
	}
	Seek(0);
	for(b = 0; b < BLOCKS; b++) {
		if(ReadBlock(FL_BUF)) {
			printf("Cannot read %s\r\n", imageName);
			Close();
			return 1;
		}
		/* this project: "MSXDOSFW" at 4010h and at 4018h where the
		   name of the interface is, in the first 16 KB */
		if(b == 0 && !memcmp(FL_BUF + 0x10, "MSXDOSFW", 8)) {
			id = (FL_BUF[0x18] | (FL_BUF[0x19] << 8)) - 0x4000;
			img->name = "MSXDOS, another interface";
		}
		if(id && b == id / BLKSIZE && id % BLKSIZE <= BLKSIZE - 12) {
			if(!strcmp((char*)FL_BUF + id % BLKSIZE, "SDMAPPERv1")) {
				img->ver = 1;
				img->name = "MSXDOS firmware, SD Mapper v1";
			}else if(!strcmp((char*)FL_BUF + id % BLKSIZE, "SDMAPPERv2")) {
				img->ver = 2;
				img->name = "MSXDOS firmware, SD Mapper v2";
			}
		}
		/* the original firmware: the name of the driver of each version */
		if(!id && !img->ver) {
			if(Has(FL_BUF, "SDMapper Driver")) {
				img->ver = 1;
				img->name = "Original firmware, SD Mapper v1";
			}else if(Has(FL_BUF, "FBLabs SDXC")) {
				img->ver = 2;
				img->name = "Original firmware, SD Mapper v2";
			}
		}
	}
	Close();
	return 0;
}

void Dot(void)
{
	putchar('.');
}

int Backup(void)
{
	printf("Saving the flash to %s ", backupName);
	if(Create(backupName)) {
		printf("\r\nCannot create %s\r\n", backupName);
		return 1;
	}
	for(FL_BLK = 0; FL_BLK < BLOCKS; FL_BLK++) {
		FlRead();
		if(WriteBlock(FL_BUF)) {
			printf("\r\nCannot write %s\r\n", backupName);
			Close();
			return 1;
		}
		Dot();
	}
	Close();
	printf(" OK\r\n");
	return 0;
}

/* Erase what is not erased: the sector of each block that is not; if a
   sector cannot be erased, the chip, on the v1 or with /C */
int Erase(void)
{
	byte b;

	printf("Erasing ");
	for(FL_BLK = 0; FL_BLK < BLOCKS; FL_BLK++) {
		FlRead();
		if(!Blank()) {
			FlErase();
			FlRead();
		}
		if(!Blank())
			break;
		Dot();
	}
	if(FL_BLK == BLOCKS) {
		printf(" OK\r\n");
		return 0;
	}
	if(FL_VER == 2 && !chipErase) {
		printf("\r\nThe chip cannot erase a sector.\r\n"
		       "/C erases the whole chip: both\r\n"
		       "halves of the flash.\r\n");
		return 1;
	}
	printf("\r\nErasing the chip ");
	b = FlChip();
	for(FL_BLK = 0; !b && FL_BLK < BLOCKS; FL_BLK++) {
		FlRead();
		b = !Blank();
	}
	printf(b ? "\r\nCannot erase the flash\r\n" : "OK\r\n");
	return b;
}

int Write(void)
{
	printf("Writing ");
	if(Open(imageName)) {
		printf("\r\nCannot open %s\r\n", imageName);
		return 1;
	}
	for(FL_BLK = 0; FL_BLK < BLOCKS; FL_BLK++) {
		if(ReadBlock(FL_BUF)) {
			printf("\r\nCannot read %s\r\n", imageName);
			Close();
			return 1;
		}
		if(FlProgram()) {
			printf("\r\nError writing block %u\r\n", FL_BLK);
			Close();
			return 1;
		}
		Dot();
	}
	Close();
	printf(" OK\r\n");
	return 0;
}

int Verify(void)
{
	printf("Verifying ");
	if(Open(imageName)) {
		printf("\r\nCannot open %s\r\n", imageName);
		return 1;
	}
	for(FL_BLK = 0; FL_BLK < BLOCKS; FL_BLK++) {
		if(ReadBlock(cmp)) {
			printf("\r\nCannot read %s\r\n", imageName);
			Close();
			return 1;
		}
		FlRead();
		if(memcmp(cmp, FL_BUF, BLKSIZE)) {
			printf("\r\nBlock %u differs\r\n", FL_BLK);
			Close();
			return 1;
		}
		Dot();
	}
	Close();
	printf(" OK\r\n");
	return 0;
}

void PrintSlot(byte slot)
{
	printf("%u", slot & 3);
	if(slot & 0x80)
		printf("-%u", (slot >> 2) & 3);
}

/* The mapper of the DOS in slot (EXTBIO 4/1: its records of 8 bytes,
   the slot and the segments); its segments, or 0 */
uint DosMapper(byte slot)
{
	byte *t;

	regs.Words.DE = 0x0401;
	regs.Words.HL = 0;
	regs.Bytes.A = 0;
	AsmCall(0xFFCA, &regs, REGS_MAIN, REGS_MAIN);
	for(t = (byte*)regs.Words.HL; t && t[0]; t += 8)
		if(t[0] == slot)
			return t[1] ? t[1] : 256;
	return 0;
}

/* /I: the status register and what each subslot of the cartridge has */
void Info(void)
{
	byte st, s, p, slot;
	uint segs;

	st = HwStatus();
	if(FL_VER == 1)
		printf("4800h: %xh: card 1 %s, card 2 %s,\r\n"
		       "  RAM switch %s, %s mode, b6 %u b7 %u\r\n", st,
		       st & 1 ? "out" : "in", st & 2 ? "out" : "in",
		       st & 0x10 ? "on" : "off", st & 0x20 ? "Mapper" : "MegaRAM",
		       (st >> 6) & 1, st >> 7);
	else
		printf("7FF0h: %xh: RAM switch %s, SW1 %u\r\n", st,
		       st & 1 ? "on" : "off", (st >> 1) & 1);
	p = FL_SLOT & 3;
	if(!(EXTBYTE(p) & 0x80)) {
		printf("Slot %u is not expanded\r\n", p);
		return;
	}
	printf("Slot %u is expanded:\r\n", p);
	for(s = 0; s < 4; s++) {
		slot = p | 0x80 | (s << 2);
		printf(" ");
		PrintSlot(slot);
		printf(": ");
		if(slot == FL_SLOT) {
			printf("the flash and the SD cards\r\n");
			continue;
		}
		FL_TSLOT = slot;
		SubTest();
		if(FL_FLAGS & 2) {
			segs = DosMapper(slot);
			if(segs)
				printf("mapper, %uK (in use by the DOS)", segs * 16);
			else {
				MapSize();
				if(FL_SEGS > 1)
					printf("mapper, %uK", FL_SEGS * 16);
				else
					printf("RAM, no mapper");
			}
		}else if(FL_FLAGS & 4)
			printf("MegaRAM");
		else if(FL_FLAGS & 1)
			printf("RAM in page 1 only");
		else if(FL_HDR == 0x4241)
			printf("a ROM (AB)");
		else
			printf("nothing found");
		printf("\r\n");
	}
}

void Usage(void)
{
	printf("Usage: SDMUPD [/B:backup] [/F] [/C] image\r\n"
	       "       SDMUPD /B:backup\r\n"
	       "       SDMUPD /E [/C]\r\n"
	       "       SDMUPD /L\r\n"
	       "image: 128 KB, SDMAPPERv1.ROM or\r\n"
	       "       SDMAPPERv2.ROM (or the original)\r\n"
	       "/B: save the flash to backup first\r\n"
	       "/F: write an image for another version\r\n"
	       "/C: erase the whole chip if needed (v2:\r\n"
	       "    both halves)\r\n"
	       "/E: only erase    /L: the chips known\r\n"
	       "/I: what the cartridge has (RAM, ...)\r\n");
}

int main(char **argv, int argc)
{
	int i;
	char o;
	const Chip *c;
	Image img;

	printf("SD Mapper flash updater\r\n");
	for(i = 0; i < argc; i++) {
		if(argv[i][0] != '/') {
			imageName = argv[i];
			continue;
		}
		o = argv[i][1] | 0x20;
		if(o == 'b' && argv[i][2] == ':' && argv[i][3])
			backupName = argv[i] + 3;
		else if(o == 'f')
			force = 1;
		else if(o == 'c')
			chipErase = 1;
		else if(o == 'e')
			eraseOnly = 1;
		else if(o == 'i')
			info = 1;
		else if(o == 'l') {
			for(c = chips; c->name; c++)
				printf("%s\r\n", c->name);
			return 0;
		}else {
			Usage();
			return 0;
		}
	}
	if(!imageName && !backupName && !eraseOnly && !info) {
		Usage();
		return 0;
	}
	if(*(byte*)0xF313 < 2) {
		printf("MSX-DOS 2 is needed\r\n");
		return 1;
	}
	if(!FindFlash()) {
		printf("No SD Mapper found\r\n");
		return 1;
	}
	c = KnownChip();
	printf("SD Mapper v%u in slot %u", FL_VER, FL_SLOT & 3);
	if(FL_SLOT & 0x80)
		printf("-%u", (FL_SLOT >> 2) & 3);
	printf(", %s", c ? c->name : "flash");
	if(FL_VER == 2)
		printf(", half %u (SW1)", FL_SW);
	printf("\r\n");
	if(!c) {
		printf("Flash ID %xh %xh not known\r\n", FL_MAN, FL_DEV);
		return 1;
	}
	if(info) {
		Info();
		return 0;
	}
	if(imageName && !eraseOnly) {
		if(CheckImage(&img))
			return 1;
		printf("Image: %s\r\n", img.name);
		if(img.ver != FL_VER && !force) {
			printf(img.ver ? "It is for the SD Mapper v%u.\r\n" :
			       "It is not an image known for it.\r\n", img.ver);
			printf("/F writes it anyway.\r\n");
			return 1;
		}
	}
	if(backupName && Backup())
		return 1;
	if(!imageName && !eraseOnly)
		return 0;
	if(Erase())
		return 1;
	if(eraseOnly)
		return 0;
	if(Write() || Verify())
		return 1;
	printf("Done: turn the MSX off and on.\r\n");
	return 0;
}
