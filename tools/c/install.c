/* INSTALL - install msxdos on a unit: a disk of an interface with a .DRV
   driver (SD Mapper, Sunrise IDE...), so that the boot firmware of the
   interface starts it, or a floppy disk.

   INSTALL [d:] [/Y]

   With no drive it is a menu in three steps, in 40 columns:

   1. the unit: every one found, the drives of the disk ROMs and every
      device of the drivers, with a drive or not, with what it holds;
   2. what goes where: on a device with no partitions, one partition of
      the whole device, FAT12, FAT16 or FAT32, or the partitions of FDISK; on a
      device with partitions, the primary FAT one (the MBR starts
      the primary ones only), which is formatted and becomes the active
      one; a floppy disk only gets the files, so it must be formatted;
   3. what is going to be done, to confirm.

   FDISK is CALL FDISK of the kernel, which runs from BASIC: INSTALL
   starts Disk BASIC with that statement, which opens FDISK on the device
   and, when it is left, runs INSTALL /D:<slot>,<segment>,<device> as
   CALL SYSTEM does, back at step 2 of the device.

   d:  the unit of that drive, from step 2.
   /Y  with d:, nothing is asked: the device gets one active partition,
       FAT16, or FAT32 from 4 GB up, and the system.

   The device gets the boot code of msxdos: the code of the MBR, which
   the boot firmware runs as the BIOS of a PC runs it (and which starts
   the active partition), and the boot sector of the partition, which
   loads IO.SYS (boot/mbr.c, boot/bootsect.c, boot/boot32.c).

   The drive of the device is mapped again to the partition, or a free
   one is.  The files come from the root of the boot drive: MSXDOS.SYS
   first (IO.SYS reads it as one run of sectors), IO.SYS (and the boot
   sector reads that one so),
   COMMAND.COM, the .DRV files and the TOOLS and HELP directories; then
   a CONFIG.SYS and an AUTOEXEC.BAT. */

#include <stdio.h>
#include <string.h>
#include "asmcall.h"
#include "types.h"
#include "dos_functions.h"
#include "dos_errors.h"
#include "drivers.h"
#include "driver_routines.h"
#include "driver_driver_queries.h"
#include "driver_device_queries.h"
#include "bootcode.h"	/* mbr_code, boot_code, boot32_code: made by the build */

#define _MAPDRV		0x7C
#define _MKDIR_ATTR	0x10	/* _CREATE with this attribute: a directory */
#define BOOT_DRV	(*(byte*)0xF2FD)	/* the boot drive, 1 = A: */
#define LINLEN		(*(byte*)0xF3B0)	/* the width of the screen */
#define SCRMOD		(*(byte*)0xFCAF)

#define SECBUF	((byte*)0x8000)	/* a sector, in the TPA (page 2) */
#define ZEROBUF	((byte*)0x8200)	/* ZEROSECS sectors of zeros */
#define ZEROSECS 8
#define COPYBUF	((byte*)0x9200)	/* file copies */
#define COPYLEN	0x2000
/* What the driver reads or writes, which must not be in page 1, where
   _CDRVR puts the driver: the program is longer than 16 KB */
#define params	((byte*)0xB200)	/* DEVICE_QUERY GET_PARAMS */
#define drvregs	((byte*)0xB210)	/* AF, BC, DE, HL for _CDRVR */
#define sector	(*(ulong*)0xB218)	/* the first sector of DeviceRW */

#define MAXSECTORS 8387617UL	/* 65524 clusters of 64 KB */

/* The screen: 40 columns; the title on rows 0-2, what there is from row
   TOP, a message on row NOTE, the keys on row HELP */
#define TOP	4
#define NOTE	21
#define HELP	23
#define ESC	27
#define KEY_RIGHT 0x1C
#define KEY_LEFT 0x1D
#define KEY_UP	0x1E
#define KEY_DOWN 0x1F
#define NOCHOICE 0xFF

/* A unit: a drive of a disk ROM or a device of a driver */
#define MAXUNITS 9
#define NODRIVE	0xFF
#define UNIT_FLOPPY 0	/* the files are copied to its drive */
#define UNIT_DEVICE 1	/* partitions */

typedef struct {
	byte kind;
	byte drive;	/* 0 = A:, or NODRIVE */
	byte slot, segment, device;
	byte boot;	/* the boot drive is on it */
	ulong sectors;
	char driver[13];
	char name[24];	/* the driver and the device */
	char info[32];	/* what it holds */
} Unit;

/* The file systems a partition can get: the type of its entry in the
   partition table and its size in sectors.  Another one goes here, and
   in Geometry and Format. */
typedef struct {
	char *name;
	char *upTo;
	byte type;
	ulong minSectors;
	ulong maxSectors;
} FileSystem;

#define FILE_SYSTEMS 3
#define FS_FAT12 0
#define FS_FAT16 1
#define FS_FAT32 2

const FileSystem fileSystems[FILE_SYSTEMS] = {
	{ "FAT12", "32M", 0x01, 200, 65536UL },
	{ "FAT16", "4G", 0x0E, 4200, MAXSECTORS },
	{ "FAT32", "2T", 0x0C, 66600, 0xFFFFFFFFUL }
};

/* What sector 0 of a device holds */
#define P_NONE	0	/* nothing the boot firmware can use */
#define P_FS	1	/* a filesystem, with no partitions */
#define P_TABLE	2	/* a partition table */
#define P_ERROR	3	/* it cannot be read */

/* A primary FAT partition */
typedef struct {
	byte entry;	/* 0-3 in the partition table */
	byte type;
	byte active;
	ulong first;
	ulong count;
} Partition;

Z80_registers regs;
byte drvinfo[64];

Unit units[MAXUNITS];
byte unitCount;
Partition parts[4];
byte partCount;
byte logical;		/* there is an extended partition */
byte bootSlot, bootSegment, bootDevice;	/* the device of the boot drive */

byte target;		/* drive, 0 = A: */
byte slot, segment, device;
ulong devsectors;
ulong partfirst, partsectors;
ulong fssectors;	/* of the filesystem: partsectors, or fewer */
byte fatType;		/* 12, 16 or 32 */
byte spc, rootsecs, reserved;
ulong spf;

char path[80], path2[80];
byte fib[64];

void Width40(void);
byte BiosKey(void);
void GoBasic(char *statement);

int DoDos(byte function)
{
	regs.Bytes.C = function;
	DosCall(function, &regs, REGS_ALL, REGS_ALL);
	return regs.Bytes.A;
}

/* A routine of the driver, through _CDRVR: AF, BC, DE, HL from regs; the
   AF of the driver back in regs.Words.AF.  Returns the error of _CDRVR. */
int DriverCall(uint routine)
{
	memcpy(drvregs, &regs, 8);
	regs.Bytes.A = slot | CDRVR_V3_FLAG;
	regs.Bytes.B = segment;
	regs.UWords.DE = routine;
	regs.Words.HL = (int)drvregs;
	DosCall(_CDRVR, &regs, REGS_ALL, REGS_ALL);
	if(regs.Bytes.A == 0)
		regs.Words.AF = regs.Words.IX;
	return regs.Bytes.A;
}

/* Read (write = 0) or write count sectors from the device sector s */
int DeviceRW(ulong s, byte count, byte *buffer, byte write)
{
	sector = s;
	regs.Bytes.A = device;
	regs.Bytes.F = write ? 1 : 0;	/* Cy = write */
	regs.Bytes.B = count;
	regs.Words.HL = (int)buffer;
	regs.Words.DE = (int)&sector;
	if(DriverCall(DRIVER_READ_WRITE_ENTRY) != 0)
		return 1;
	return regs.Bytes.A;
}

/* The block device of slot, segment and device, of 512-byte sectors: its
   size and flags (in params).  0 if so. */
int DeviceParams(void)
{
	regs.Bytes.A = DEVICE_QUERY_GET_PARAMS;
	regs.Bytes.C = device;
	regs.Words.HL = (int)params;
	if(DriverCall(DRIVER_DEVICE_QUERY_ENTRY) != 0 || regs.Bytes.A != 0)
		return 1;
	if(params[0] != DEV_TYPE_BLOCK || params[1] != 0 || params[2] != 2)
		return 1;
	devsectors = *(ulong*)(params + 3);
	return 0;
}

/* The information of drive d (0 = A:) in drvinfo; 0 if it is assigned to
   a driver */
int DriveInfo(byte d)
{
	regs.Bytes.A = d;
	regs.Words.HL = (int)drvinfo;
	return DoDos(_GDLI) != 0 || drvinfo[0] != DRIVE_STATUS_ASSIGNED_TO_DEVICE;
}

void SelectUnit(Unit *u)
{
	slot = u->slot;
	segment = u->segment;
	device = u->device;
	devsectors = u->sectors;
	target = u->drive;
}

/* The name of the driver of slot and segment, at most 12 characters */
void DriverName(char *name)
{
	byte i, n;
	char *s;

	strcpy(name, "Driver");
	for(i = 1; i <= 8; i++) {
		regs.Bytes.A = i;
		regs.Words.HL = (int)drvinfo;
		if(DoDos(_GDRVR) != 0)
			return;
		if(drvinfo[0] != slot || drvinfo[1] != segment)
			continue;
		s = (char*)drvinfo + 8;
		for(n = 0; n < 12 && s[n] >= ' '; n++)
			name[n] = s[n];
		while(n && name[n - 1] == ' ')
			n--;
		name[n] = 0;
		return;
	}
}

Unit *NewUnit(void)
{
	Unit *u;

	if(unitCount == MAXUNITS)
		return NULL;
	u = &units[unitCount++];
	memset(u, 0, sizeof(Unit));
	return u;
}

/* The device of slot, segment and device, with drive d or NODRIVE */
void AddDevice(byte d)
{
	byte i;
	Unit *u;

	for(i = 0; i < unitCount; i++) {
		u = &units[i];
		if(u->kind == UNIT_DEVICE && u->slot == slot &&
		   u->segment == segment && u->device == device) {
			if(u->drive == NODRIVE)
				u->drive = d;
			return;
		}
	}
	if(DeviceParams() != 0 || devsectors == 0)
		return;		/* no medium */
	if((params[7] & DEV_FLAG_FLOPPY) && d == NODRIVE)
		return;		/* a floppy with no drive: nothing to do */
	u = NewUnit();
	if(u == NULL)
		return;
	u->kind = (params[7] & DEV_FLAG_FLOPPY) ? UNIT_FLOPPY : UNIT_DEVICE;
	u->drive = d;
	u->slot = slot;
	u->segment = segment;
	u->device = device;
	u->sectors = devsectors;
	DriverName(u->driver);
	sprintf(u->name, "%s dev %u", u->driver, device);
}

ulong Get32(byte *p)
{
	return p[0] | ((uint)p[1] << 8) | ((ulong)p[2] << 16) | ((ulong)p[3] << 24);
}

void Put16(byte *p, uint v)
{
	p[0] = (byte)v;
	p[1] = (byte)(v >> 8);
}

void Put32(byte *p, ulong v)
{
	Put16(p, (uint)v);
	Put16(p + 2, (uint)(v >> 16));
}

byte IsFat(byte type)
{
	return type == 0x01 || type == 0x04 || type == 0x06 || type == 0x0E ||
	       type == 0x0B || type == 0x0C;
}

/* The file system of a type of partition, FS_* */
byte FsOfType(byte type)
{
	return type == 0x01 ? FS_FAT12 : type == 0x0B || type == 0x0C ? FS_FAT32 : FS_FAT16;
}

char *FatName(byte type)
{
	return fileSystems[FsOfType(type)].name;
}

/* Sector 0 of the selected device: P_*, and the primary FAT partitions
   in parts.  The MBR stays in SECBUF. */
byte ReadTable(void)
{
	byte i, *e;
	Partition *p;

	partCount = 0;
	logical = 0;
	if(DeviceRW(0, 1, SECBUF, 0))
		return P_ERROR;
	if(SECBUF[11] == 0 && SECBUF[12] == 2 && SECBUF[13] != 0 && SECBUF[16] != 0)
		return P_FS;	/* a boot sector: 512 bytes a sector, FATs */
	if(SECBUF[510] != 0x55 || SECBUF[511] != 0xAA)
		return P_NONE;
	for(i = 0; i < 4; i++) {
		e = SECBUF + 446 + i * 16;
		if(e[4] == 0x05 || e[4] == 0x0F)
			logical = 1;
		if(!IsFat(e[4]))
			continue;
		p = &parts[partCount++];
		p->entry = i;
		p->type = e[4];
		p->active = e[0] & 0x80;
		p->first = Get32(e + 8);
		p->count = Get32(e + 12);
	}
	return P_TABLE;
}

/* The size of sectors, as 512K, 32M or 4G */
void SizeText(ulong sectors, char *text)
{
	ulong k = sectors / 2;

	if(k < 10240)
		sprintf(text, "%luK", k);
	else if(k < 10240UL * 1024)
		sprintf(text, "%luM", k >> 10);
	else
		sprintf(text, "%luG", k >> 20);
}

/* What the unit holds, for the list */
void UnitInfo(Unit *u)
{
	byte state;
	char size[8];

	SelectUnit(u);
	if(u->boot) {
		strcpy(u->info, "In use: the system runs on it");
		return;
	}
	if(u->kind == UNIT_FLOPPY) {
		strcpy(u->info, "Floppy: the files are copied");
		return;
	}
	state = ReadTable();
	if(state == P_ERROR)
		strcpy(u->info, "Cannot be read");
	else if(state == P_FS)
		strcpy(u->info, "FAT, no partitions");
	else if(state == P_NONE || partCount == 0)
		strcpy(u->info, "Empty: no partitions");
	else {
		SizeText(parts[0].count, size);
		sprintf(u->info, "%u partition%s, %s %s%s", partCount, partCount > 1 ? "s" : "",
			FatName(parts[0].type), size, partCount > 1 || logical ? "..." : "");
	}
}

/* Every unit: the drives, then the devices of the drivers with no drive;
   and what each one holds */
void FindUnits(void)
{
	byte d, i, n, max;
	Unit *u;

	unitCount = 0;
	bootDevice = 0;
	for(d = 0; d < 8; d++) {
		if(DriveInfo(d) != 0)
			continue;
		slot = drvinfo[1];
		segment = drvinfo[2];
		if(drvinfo[3] != 0xFF) {	/* a drive of a disk ROM */
			u = NewUnit();
			if(u == NULL)
				break;
			u->kind = UNIT_FLOPPY;
			u->drive = d;
			u->slot = slot;
			u->segment = segment;
			strcpy(u->name, "Disk ROM drive");
			continue;
		}
		device = drvinfo[4];
		if(d + 1 == BOOT_DRV) {
			bootSlot = slot;
			bootSegment = segment;
			bootDevice = device;
		}
		AddDevice(d);
	}
	for(i = 1; i <= 8; i++) {
		regs.Bytes.A = i;
		regs.Words.HL = (int)drvinfo;
		if(DoDos(_GDRVR) != 0)
			break;
		if(!(drvinfo[4] & DRIVER_IS_MSXDOS))
			continue;
		slot = drvinfo[0];
		segment = drvinfo[1];
		regs.Bytes.A = DRIVER_QUERY_GET_MAX_DEVICE;
		max = DriverCall(DRIVER_DRIVER_QUERY_ENTRY) == 0 && regs.Bytes.A == 0 ?
		      regs.Bytes.B : DEFAULT_MAX_DEVICE_NUMBER;
		if(max > 7)
			max = 7;
		for(n = 1; n <= max; n++) {
			device = n;
			AddDevice(NODRIVE);
		}
	}
	for(i = 0; i < unitCount; i++) {
		u = &units[i];
		u->boot = (u->drive != NODRIVE && u->drive + 1 == BOOT_DRV) ||
			  (u->kind == UNIT_DEVICE && bootDevice != 0 && u->slot == bootSlot &&
			   u->segment == bootSegment && u->device == bootDevice);
		UnitInfo(u);
	}
}

/* Screen */

void Print(const char *s)
{
	printf("%s", s);
}

void Locate(byte x, byte y)
{
	printf("\x1BY%c%c", 32 + y, 32 + x);
}

/* A key, with no cursor on the screen */
byte GetKey(void)
{
	return BiosKey();
}

/* A clear screen with the title, the step and its text */
void Title(byte step, const char *text)
{
	putchar(12);
	Print("MSXDOS installer");
	if(step)
		printf("              Step %u/3", step);
	Print("\r\n--------------------------------------\r\n");
	Print(text);
	Print("\r\n\r\n");
}

/* The keys of the screen on its last row */
void Help(const char *text)
{
	Locate(0, HELP);
	Print(text);
}

/* A message on row NOTE, until a key is pressed */
void Note(const char *text)
{
	Locate(0, NOTE);
	Print(text);
	Print("\x1BK");
	GetKey();
	Locate(0, NOTE);
	Print("\x1BK");
}

/* The menu of the count items from row top, height rows each, which the
   caller has written from column 2: the cursor keys move the arrow,
   RETURN or SPACE chooses, 1-9 chooses that one, ESC is NOCHOICE */
byte Menu(byte top, byte count, byte height, byte sel)
{
	byte key;

	for(;;) {
		Locate(0, top + sel * height);
		putchar('>');
		key = GetKey();
		Locate(0, top + sel * height);
		putchar(' ');
		if(key == KEY_UP || key == KEY_LEFT)
			sel = sel ? sel - 1 : count - 1;
		else if(key == KEY_DOWN || key == KEY_RIGHT)
			sel = sel + 1 < count ? sel + 1 : 0;
		else if(key == 13 || key == ' ')
			return sel;
		else if(key == ESC)
			return NOCHOICE;
		else if(key > '0' && key <= '0' + count)
			return key - '1';
	}
}

/* Y or N, after text; 1 if Y */
int YesNo(const char *text)
{
	byte key;

	Print(text);
	do
		key = GetKey() | 0x20;
	while(key != 'y' && key != 'n' && key != (ESC | 0x20));
	if(key != 'y')
		return 0;
	Print("Y\r\n\r\n");
	return 1;
}

/* Step 1: the units, and the one chosen: NOCHOICE for ESC */
byte UnitsScreen(byte sel)
{
	byte n, len;
	Unit *u;
	char size[8];

	Title(1, "Where is the system installed?");
	for(n = 0; n < unitCount; n++) {
		u = &units[n];
		if(u->kind == UNIT_DEVICE)
			SizeText(u->sectors, size);
		else
			size[0] = 0;
		len = printf("  %u %c%c %s", n + 1, u->drive == NODRIVE ? '-' : 'A' + u->drive,
			     u->drive == NODRIVE ? '-' : ':', u->name);
		while(len++ < 38 - strlen(size))
			putchar(' ');
		printf("%s\r\n       %s\r\n", size, u->info);
	}
	Help("Arrows+RETURN: choose   ESC: quit");
	for(;;) {
		sel = Menu(TOP, unitCount, 2, sel);
		if(sel == NOCHOICE || !units[sel].boot)
			return sel;
		Note("The system is running on that unit.");
	}
}

/* The text of the unit: "D: SD Mapper dev 2, 1024M" */
void UnitText(Unit *u, char *text)
{
	char size[8];

	text[0] = 0;
	if(u->drive != NODRIVE)
		sprintf(text, "%c: ", 'A' + u->drive);
	strcat(text, u->name);
	if(u->kind == UNIT_DEVICE) {
		SizeText(u->sectors, size);
		strcat(text, ", ");
		strcat(text, size);
	}
}

/* The usual file system for a device: the smallest that holds it all, but
   FAT12 only when there is no other */
byte UsualFileSystem(void)
{
	return devsectors - 1 > fileSystems[FS_FAT16].maxSectors ? FS_FAT32 :
	       devsectors - 1 > fileSystems[FS_FAT12].maxSectors ? FS_FAT16 : FS_FAT12;
}

/* Step 2, for one partition of the whole device: its file system, FS_*,
   or NOCHOICE */
byte ChooseFileSystem(void)
{
	byte n, count = 0, sel = 0, fs[FILE_SYSTEMS];
	const FileSystem *f;

	Title(2, "The file system of the partition:");
	for(n = 0; n < FILE_SYSTEMS; n++) {
		f = &fileSystems[n];
		if(devsectors - 1 < f->minSectors)
			continue;
		if(n == UsualFileSystem())
			sel = count;
		fs[count++] = n;
		printf("  %u %s, up to %s\r\n", count, f->name, f->upTo);
	}
	Locate(0, TOP + count + 1);
	Print("  FAT16 is the usual one; FAT32 is\r\n"
	      "  for units of more than 4G, FAT12\r\n"
	      "  for small ones and for DOS 1.");
	if(count == 0) {
		Note("The unit is too small.");
		return NOCHOICE;
	}
	Help("Arrows+RETURN: choose   ESC: back");
	n = Menu(TOP, count, 1, sel);
	return n == NOCHOICE ? NOCHOICE : fs[n];
}

/* FAT32, as FDISK makes it: 262144 clusters at most while they are not of
   32 KB (the smaller the FAT, the sooner it is read) */
int Geometry32(void)
{
	ulong clusters;

	reserved = 32;
	for(spc = 1; spc < 64 && partsectors / spc > 262144UL; spc <<= 1)
		;
	rootsecs = spc;		/* the root is the first cluster */
	spf = ((partsectors - reserved) / spc + 2 + 127) / 128;
	clusters = (partsectors - reserved - 2 * spf) / spc;
	fssectors = reserved + 2 * spf + clusters * spc;
	return clusters < 65525UL;
}

/* The FAT geometry of partsectors sectors (fatType): spc, spf, reserved,
   rootsecs, fssectors.  0 if it fits. */
int Geometry(void)
{
	uint fat;
	ulong clusters, need, max;
	byte fat16 = fatType == 16;

	if(partsectors < 100)
		return 1;
	if(fatType == 32)
		return partsectors < fileSystems[FS_FAT32].minSectors || Geometry32();
	reserved = 1;

	rootsecs = fat16 ? 32 : 7;	/* 512 entries; 112 */
	/* FAT12 up to 16 MB in 3 sectors a FAT, which DOS 1 can boot */
	max = fat16 ? 65524 : (partsectors <= 32768 ? 1021 : 4084);
	for(spc = 1; spc != 0 && (fat16 || spc <= 64); spc <<= 1) {
		fat = 1;
		for(;;) {
			clusters = (partsectors - 1 - 2UL * fat - rootsecs) / spc;
			if(fat16)
				need = ((clusters + 2) * 2 + 511) / 512;
			else
				need = ((clusters + 2) * 3 / 2 + 511) / 512;
			if(need <= fat)
				break;
			fat = (uint)need;
		}
		fssectors = partsectors;
		if(clusters > max && clusters - max <= max / 64) {
			clusters = max;	/* rather than clusters twice as big, */
			fssectors = 1 + 2UL * fat + rootsecs + clusters * spc;
		}		/* the end of the partition unused */
		if(clusters <= max) {
			spf = fat;
			return fat16 && clusters < 4085;	/* too small for FAT16 */
		}
	}
	return 1;
}

int WriteZeros(ulong s, ulong count)
{
	byte n;

	while(count) {
		n = count > ZEROSECS ? ZEROSECS : (byte)count;
		if(DeviceRW(s, n, ZEROBUF, 1))
			return 1;
		s += n;
		count -= n;
	}
	return 0;
}

/* The code of the MBR in SECBUF, before the disk signature (440 bytes) */
void MbrCode(void)
{
	memset(SECBUF, 0, 440);
	memcpy(SECBUF, mbr_code, mbr_code_size);
}

/* The MBR: one active partition of partsectors from sector 1, of type */
int WriteMbr(byte type)
{
	byte *e = SECBUF + 446;

	memset(SECBUF, 0, 512);
	MbrCode();
	e[0] = 0x80;
	e[4] = type;
	Put32(e + 8, 1);
	Put32(e + 12, partsectors);
	SECBUF[510] = 0x55;
	SECBUF[511] = 0xAA;
	return DeviceRW(0, 1, SECBUF, 1);
}

/* The entry of the MBR becomes the only active one, and the MBR gets the
   code of msxdos */
int SetActive(byte entry)
{
	byte i;

	if(DeviceRW(0, 1, SECBUF, 0))
		return 1;
	MbrCode();
	for(i = 0; i < 4; i++)
		SECBUF[446 + i * 16] = i == entry ? 0x80 : 0;
	return DeviceRW(0, 1, SECBUF, 1);
}

/* The filesystem of the partition (partfirst, partsectors, fatType, with
   the Geometry): the boot sector, as FDISK makes it, the FATs and the
   root */
int Format(void)
{
	byte i, fat32 = fatType == 32;
	byte *ext = SECBUF + (fat32 ? 0x40 : 0x24);
	ulong s;

	memset(ZEROBUF, 0, ZEROSECS * 512);
	/* its code, with the parameters of a partition */
	memcpy(SECBUF, fat32 ? boot32_code : boot_code, 512);
	memset(SECBUF + 0x0B, 0, (fat32 ? 0x5A : 0x3E) - 0x0B);
	Put16(SECBUF + 0x0B, 512);
	SECBUF[0x0D] = spc;
	Put16(SECBUF + 0x0E, reserved);
	SECBUF[0x10] = 2;
	SECBUF[0x15] = 0xF0;
	if(fat32) {
		Put32(SECBUF + 0x20, fssectors);
		Put32(SECBUF + 0x24, spf);
		SECBUF[0x2C] = 2;	/* the root */
		SECBUF[0x30] = 1;	/* the FSInfo */
		SECBUF[0x32] = 6;	/* the copy of this sector */
	} else {
		Put16(SECBUF + 0x11, rootsecs * 16);
		if(fssectors < 0x10000UL)
			Put16(SECBUF + 0x13, (uint)fssectors);
		else
			Put32(SECBUF + 0x20, fssectors);
		Put16(SECBUF + 0x16, (uint)spf);
	}
	ext[0] = 0x80;
	ext[2] = 0x29;
	Put32(ext + 3, fssectors ^ 0x12345678UL);
	memcpy(ext + 7, "MSXDOS     FAT     ", 19);
	ext[21] = '0' + fatType / 10;
	ext[22] = '0' + fatType % 10;
	SECBUF[510] = 0x55;
	SECBUF[511] = 0xAA;
	if(DeviceRW(partfirst, 1, SECBUF, 1))
		return 1;
	if(fat32) {
		if(WriteZeros(partfirst + 1, reserved - 1) ||
		   DeviceRW(partfirst + 6, 1, SECBUF, 1))
			return 1;
		memset(SECBUF, 0, 512);		/* the FSInfo and its copy */
		memcpy(SECBUF, "RRaA", 4);
		memcpy(SECBUF + 484, "rrAa", 4);
		Put32(SECBUF + 488, (fssectors - reserved - 2 * spf) / spc - 1);
		SECBUF[492] = 2;
		SECBUF[510] = 0x55;
		SECBUF[511] = 0xAA;
		if(DeviceRW(partfirst + 1, 1, SECBUF, 1) ||
		   DeviceRW(partfirst + 7, 1, SECBUF, 1))
			return 1;
	}

	s = partfirst + reserved;
	for(i = 0; i < 2; i++) {	/* the FATs: the media byte, the end */
		if(WriteZeros(s, spf))
			return 1;
		memset(SECBUF, 0, 512);
		SECBUF[0] = 0xF0;
		SECBUF[1] = 0xFF;
		SECBUF[2] = 0xFF;
		if(fatType == 16)
			SECBUF[3] = 0xFF;
		if(fat32) {		/* and the root */
			memset(SECBUF, 0xFF, 12);
			SECBUF[0] = 0xF0;
			SECBUF[3] = SECBUF[7] = SECBUF[11] = 0x0F;
		}
		if(DeviceRW(s, 1, SECBUF, 1))
			return 1;
		s += spf;
	}
	if(WriteZeros(s, rootsecs))	/* the root, and its label */
		return 1;
	memset(SECBUF, 0, 512);
	memcpy(SECBUF, "MSXDOS     ", 11);
	SECBUF[11] = 0x08;
	SECBUF[24] = 0x21;	/* 1980-01-01 */
	return DeviceRW(s, 1, SECBUF, 1);
}

/* The target drive with no mapping, its buffers flushed and dropped: a
   drive mapped to the partition already cannot be mapped to it again
   (.PUSED), and its buffers would hold the filesystem before Format */
void UnmapDrive(void)
{
	regs.Bytes.A = target;
	regs.Bytes.B = 0;
	DoDos(_MAPDRV);
}

/* The target drive to the partition */
int MapDrive(void)
{
	memset(drvinfo, 0, 8);
	drvinfo[0] = slot;
	drvinfo[1] = segment;
	drvinfo[2] = device;
	Put32(drvinfo + 4, partfirst);
	regs.Bytes.A = target;
	regs.Bytes.B = 2;
	regs.Words.HL = (int)drvinfo;
	return DoDos(_MAPDRV);
}

/* Copy the file src to dst; 1 if src is not there, 2 on error */
int CopyFile(char *src, char *dst)
{
	byte in, out;
	uint got;

	regs.Words.DE = (int)src;
	regs.Bytes.A = 1;	/* read only */
	if(DoDos(_OPEN) != 0)
		return 1;
	in = regs.Bytes.B;
	regs.Words.DE = (int)dst;
	regs.Bytes.A = 0;
	regs.Bytes.B = 0;
	if(DoDos(_CREATE) != 0) {
		regs.Bytes.B = in;
		DoDos(_CLOSE);
		return 2;
	}
	out = regs.Bytes.B;
	for(;;) {
		regs.Bytes.B = in;
		regs.Words.DE = (int)COPYBUF;
		regs.Words.HL = COPYLEN;
		DoDos(_READ);
		got = regs.UWords.HL;
		if(got == 0)
			break;
		regs.Bytes.B = out;
		regs.Words.DE = (int)COPYBUF;
		regs.Words.HL = got;
		if(DoDos(_WRITE) != 0 || regs.UWords.HL != got) {
			got = 0xFFFF;
			break;
		}
	}
	regs.Bytes.B = in;
	DoDos(_CLOSE);
	regs.Bytes.B = out;
	DoDos(_CLOSE);
	return got == 0xFFFF ? 2 : 0;
}

/* A file of the root of the boot drive to the target, by name */
int CopyRoot(const char *name, byte needed)
{
	int r;

	sprintf(path, "%c:\\%s", '@' + BOOT_DRV, name);
	sprintf(path2, "%c:\\%s", 'A' + target, name);
	r = CopyFile(path, path2);
	if(r == 1 && !needed)
		return 0;
	printf("%s %s\r\n", r ? "Cannot copy" : "Copied", name);
	return r;
}

/* The files of a directory of the root of the boot drive (TOOLS,
   HELP); 0 if the directory is on the target */
int CopyDir(const char *dir)
{
	char name[13];

	sprintf(path, "%c:\\%s", '@' + BOOT_DRV, dir);
	regs.Words.DE = (int)path;
	regs.Bytes.B = 0x10;
	regs.Words.IX = (int)fib;
	if(DoDos(_FFIRST) != 0 || !(fib[14] & 0x10))
		return 1;
	sprintf(path2, "%c:\\%s", 'A' + target, dir);
	regs.Words.DE = (int)path2;
	regs.Bytes.A = 0;
	regs.Bytes.B = _MKDIR_ATTR;
	if(DoDos(_CREATE) != 0 && regs.Bytes.A != _DIRX)
		return 1;
	sprintf(path, "%c:\\%s\\*.*", '@' + BOOT_DRV, dir);
	regs.Words.DE = (int)path;
	regs.Bytes.B = 0;
	regs.Words.IX = (int)fib;
	if(DoDos(_FFIRST) != 0)
		return 0;
	do {
		strcpy(name, (char*)fib + 1);
		sprintf(path, "%c:\\%s\\%s", '@' + BOOT_DRV, dir, name);
		sprintf(path2, "%c:\\%s\\%s", 'A' + target, dir, name);
		if(CopyFile(path, path2) != 0)
			printf("Cannot copy %s\\%s\r\n", dir, name);
		regs.Words.IX = (int)fib;
	} while(DoDos(_FNEXT) == 0);
	printf("Copied %s\r\n", dir);
	return 0;
}

/* A text file of the target, unless it is there */
void MakeFile(const char *name, const char *text)
{
	byte h;

	sprintf(path2, "%c:\\%s", 'A' + target, name);
	regs.Words.DE = (int)path2;
	regs.Bytes.A = 0;
	regs.Bytes.B = 0;
	if(DoDos(_CREATE) != 0)
		return;
	h = regs.Bytes.B;
	regs.Words.DE = (int)text;
	regs.Words.HL = strlen(text);
	regs.Bytes.B = h;
	DoDos(_WRITE);
	regs.Bytes.B = h;
	DoDos(_CLOSE);
	printf("Created %s\r\n", name);
}

/* The files of the system to the target drive */
int CopySystem(void)
{
	bool tools;

	if(CopyRoot("MSXDOS.SYS", 1) || CopyRoot("IO.SYS", 1) || CopyRoot("COMMAND.COM", 1))
		return 1;
	CopyRoot("SDMAPPER.DRV", 0);
	CopyRoot("SUNRISE.DRV", 0);
	CopyRoot("NEXTOR.DRV", 0);
	tools = CopyDir("TOOLS") == 0;
	CopyDir("HELP");
	MakeFile("CONFIG.SYS", "REM CONFIG.SYS of msxdos\r\n");
	/* with TOOLS, in the PATH */
	MakeFile("AUTOEXEC.BAT", tools ?
	    "@ECHO OFF\r\nPATH + %_BOOT%:\\TOOLS\r\n" :
	    "REM AUTOEXEC.BAT of msxdos\r\n");
	regs.Bytes.B = 0xFF;
	regs.Bytes.D = 0;
	DoDos(_FLUSH);
	printf("Done: %c: starts the system\r\n", 'A' + target);
	return 0;
}

/* A drive for a device with none: the first one not assigned */
byte FreeDrive(void)
{
	byte d;

	for(d = 0; d < 8; d++) {
		regs.Bytes.A = d;
		regs.Words.HL = (int)drvinfo;
		if(DoDos(_GDLI) == 0 && drvinfo[0] == 0)
			return d;
	}
	return NODRIVE;
}

/* The system on the selected device: in its partition entry (0-3), which
   becomes the active one, or with entry NOCHOICE in one new partition
   from sector 1 of type */
int InstallOnDevice(byte entry, byte type)
{
	if(target == NODRIVE)
		target = FreeDrive();
	if(target == NODRIVE) {
		printf("No drive for the unit\r\n");
		return 1;
	}
	if(Geometry()) {
		printf("The partition does not fit FAT%u\r\n", fatType);
		return 1;
	}
	printf("Formatting...\r\n");
	UnmapDrive();
	if((entry == NOCHOICE ? WriteMbr(type) : SetActive(entry)) || Format()) {
		printf("Error writing the unit\r\n");
		return 1;
	}
	if(MapDrive() != 0) {
		printf("Cannot map %c:\r\n", 'A' + target);
		return 1;
	}
	return CopySystem();
}

const byte fatTypes[FILE_SYSTEMS] = { 12, 16, 32 };

/* One partition of the whole device, of file system fs */
void WholeDevice(byte fs)
{
	partfirst = 1;
	partsectors = devsectors - 1;
	if(partsectors > fileSystems[fs].maxSectors)
		partsectors = fileSystems[fs].maxSectors;
	fatType = fatTypes[fs];
}

/* Step 3: what is going to be done, and the work if it is confirmed; 1
   once the system is installed */
int ConfirmScreen(Unit *u, const char *what, const char *lost, byte entry, byte type)
{
	char text[40];

	Title(3, "Install the system?");
	UnitText(u, text);
	printf("Unit:  %s\r\n"
	       "Where: %s\r\n"
	       "From:  %c:\r\n\r\n"
	       "%s\r\n\r\n",
	       text, what, '@' + BOOT_DRV, lost);
	if(!YesNo("Install now (Y/N)? "))
		return 0;
	if((u->kind == UNIT_FLOPPY ? CopySystem() : InstallOnDevice(entry, type)) != 0) {
		Note("Not installed. Press a key");
		return 0;
	}
	Print("\r\nA reset starts the system from it.\r\n");
	return 1;
}

/* FDISK of the kernel, which runs from BASIC: Disk BASIC is started with
   CALL FDISK, which opens FDISK on the device and then runs this program
   again at the device */
void RunFdisk(Unit *u)
{
	char text[40];
	byte key;

	Title(2, "The partitions, with FDISK");
	UnitText(u, text);
	printf("FDISK opens on this unit:\r\n"
	       "%s\r\n\r\n"
	       "In FDISK:\r\n"
	       "  T  chooses FAT12, FAT16 or FAT32\r\n"
	       "  A  adds one partition (P: a size)\r\n"
	       "  W  writes the partitions\r\n"
	       "  ESC  back here, to install on the\r\n"
	       "       first partition", text);
	Help("RETURN: open FDISK   ESC: back");
	do
		key = GetKey();
	while(key != ESC && key != 13 && key != ' ');
	if(key == ESC)
		return;
	Title(2, "Opening FDISK...");
	strcpy(path, "PROGRAM");	/* the path of this program */
	regs.Words.HL = (int)path;
	regs.Words.DE = (int)path2;
	regs.Bytes.B = 40;
	if(DoDos(_GENV) != 0 || path2[0] == 0)
		sprintf(path2, "%c:INSTALL", '@' + BOOT_DRV);
	sprintf(path, "_FDISK(\"%s /D:%u,%u,%u\",%u,%u,%u)", path2,
		u->slot, u->segment, u->device, u->slot, u->segment, u->device);
	GoBasic(path);
}

/* Step 2 of a device; 1 once the system is installed */
int DeviceScreen(Unit *u)
{
	byte state, n, fs;
	Partition *p;
	char size[8], text[40];

	for(;;) {
		SelectUnit(u);
		state = ReadTable();
		UnitText(u, text);
		Title(2, text);
		if(state == P_ERROR) {
			Note("The unit cannot be read.");
			return 0;
		}
		if(state != P_TABLE || partCount == 0) {
			Print(state == P_FS ? "It has a FAT filesystem, with no\r\npartitions.\r\n\r\n" :
			      logical ? "It has no primary FAT partition.\r\n\r\n" :
			      "It has no partitions.\r\n\r\n");
			Print("  1 One partition on all of it\r\n"
			      "  2 Partitions of my own, with FDISK\r\n");
			Help("Arrows+RETURN: choose   ESC: back");
			n = Menu(TOP + 2 + (state == P_FS), 2, 1, 0);
			if(n == NOCHOICE)
				return 0;
			if(n == 1) {
				RunFdisk(u);
				continue;
			}
			fs = ChooseFileSystem();
			if(fs == NOCHOICE)
				continue;
			WholeDevice(fs);
			SizeText(partsectors + 1, size);
			sprintf(text, "a new %s partition, %s", fileSystems[fs].name, size);
			if(ConfirmScreen(u, text, "ALL THE DATA OF THE UNIT IS ERASED.",
					 NOCHOICE, fileSystems[fs].type))
				return 1;
			continue;
		}
		Print("On which partition?\r\n\r\n");
		for(n = 0; n < partCount; n++) {
			p = &parts[n];
			SizeText(p->count, size);
			printf("  %u Partition %u, %s %s%s\r\n", n + 1, p->entry + 1, FatName(p->type),
			       size, p->active ? ", active" : "");
		}
		printf("  %u Partitions again, with FDISK\r\n", partCount + 1);
		if(logical)
			Print("\r\nThe logical partitions cannot start\r\nthe system.\r\n");
		Help("Arrows+RETURN: choose   ESC: back");
		n = Menu(TOP + 2, partCount + 1, 1, 0);
		if(n == NOCHOICE)
			return 0;
		if(n == partCount) {
			RunFdisk(u);
			continue;
		}
		p = &parts[n];
		partfirst = p->first;
		partsectors = p->count;
		fatType = fatTypes[FsOfType(p->type)];
		SizeText(p->count, size);
		sprintf(text, "partition %u, %s %s", p->entry + 1, FatName(p->type), size);
		if(ConfirmScreen(u, text, "ALL THE DATA OF THE PARTITION IS\r\nERASED.",
				 p->entry, p->type))
			return 1;
	}
}

/* Step 2 of the unit; 1 once the system is installed */
int UnitScreen(Unit *u)
{
	char text[8];

	if(u->kind == UNIT_DEVICE)
		return DeviceScreen(u);
	sprintf(text, "drive %c:", 'A' + u->drive);
	return ConfirmScreen(u, text, "The disk must be formatted; its files\r\nstay.", 0, 0);
}

/* The unit of slot, segment and device in /D:s,g,d, which FDISK comes
   back with */
Unit *DeviceArgument(char *s)
{
	byte n, v[3], i;

	for(n = 0; n < 3; n++) {
		v[n] = 0;
		while(*s >= '0' && *s <= '9')
			v[n] = v[n] * 10 + *s++ - '0';
		if(*s == ',')
			s++;
	}
	for(i = 0; i < unitCount; i++)
		if(units[i].kind == UNIT_DEVICE && units[i].slot == v[0] &&
		   units[i].segment == v[1] && units[i].device == v[2])
			return &units[i];
	return NULL;
}

int Install(char **argv, int argc)
{
	int i;
	byte yes = 0, sel = 0, drive = NODRIVE, fs;
	char *back = NULL;
	Unit *u = NULL;

	for(i = 0; i < argc; i++) {
		if(argv[i][0] == '/' && (argv[i][1] | 0x20) == 'y')
			yes = 1;
		else if(argv[i][0] == '/' && (argv[i][1] | 0x20) == 'd' && argv[i][2] == ':')
			back = argv[i] + 3;
		else if(argv[i][1] == ':')
			drive = (argv[i][0] | 0x20) - 'a';
		else {
			printf("Usage: INSTALL [d:] [/Y]\r\n");
			return 0;
		}
	}
	Width40();
	Print("Looking for units...");
	FindUnits();
	if(back != NULL)
		u = DeviceArgument(back);
	else if(drive != NODRIVE) {
		for(i = 0; i < unitCount && units[i].drive != drive; i++)
			;
		if(i == unitCount) {
			printf("\r\nNo unit has drive %c:\r\n", 'A' + drive);
			return 0;
		}
		u = &units[i];
		if(yes) {
			if(u->kind != UNIT_DEVICE || u->boot) {
				printf("\r\nNot a drive of a disk device\r\n");
				return 0;
			}
			SelectUnit(u);
			fs = UsualFileSystem();
			if(fs == FS_FAT12)
				fs = FS_FAT16;
			WholeDevice(fs);
			printf("\r\n%c: %s: one %s partition\r\n", 'A' + drive, u->name, fileSystems[fs].name);
			return InstallOnDevice(NOCHOICE, fileSystems[fs].type);
		}
		if(u->boot) {
			printf("\r\nThe system is running on %c:\r\n", 'A' + drive);
			return 0;
		}
	}
	if(unitCount == 0) {
		printf("\r\nNo units found\r\n");
		return 0;
	}
	if(u != NULL) {
		if(UnitScreen(u))
			return 0;
		sel = u - units;
	}
	for(;;) {
		sel = UnitsScreen(sel);
		if(sel == NOCHOICE) {
			putchar(12);
			return 0;
		}
		if(UnitScreen(&units[sel]))
			return 0;
		FindUnits();	/* FDISK or a failed install: as they are now */
	}
}

int main(char **argv, int argc)
{
	int r;

	Print("\x1Bx5");	/* no cursor */
	r = Install(argv, argc);
	Print("\x1By5");
	return r;
}

/* SCREEN 0 in 40 columns, without the function keys: LINL40 and INITXT,
   ERAFNK of the BIOS; only the screen cleared when it is so already */
__asm
	.text
Width40:
	ld	a,(0xFCAF)	; SCRMOD
	or	a
	jr	nz,width40_set
	ld	a,(0xF3B0)	; LINLEN
	cp	40
	jr	nz,width40_set
	ld	a,(0xF3DE)	; CNSDFG: the function keys
	or	a
	jr	nz,width40_set
	ld	e,12
	ld	c,2	; _CONOUT: CLS
	push	ix
	call	5
	pop	ix
	ret
width40_set:
	push	ix
	push	iy
	ld	a,40
	ld	(0xF3AE),a	; LINL40
	ld	iy,(0xFCC0)	; IYh = slot of the BIOS
	ld	ix,0x006C	; INITXT
	call	0x001C	; CALSLT
	ld	iy,(0xFCC0)
	ld	ix,0x00CC	; ERAFNK
	call	0x001C
	ei
	pop	iy
	pop	ix
	ret

/* BiosKey: CHGET of the BIOS once CHSNS says there is a key, so that
   CHGET shows no cursor */
BiosKey:
	push	ix
	push	iy
bioskey_wait:
	ld	iy,(0xFCC0)	; IYh = slot of the BIOS
	ld	ix,0x009C	; CHSNS
	call	0x001C	; CALSLT
	ei
	jr	z,bioskey_wait
	ld	iy,(0xFCC0)
	ld	ix,0x009F	; CHGET
	call	0x001C
	ei
	pop	iy
	pop	ix
	ld	l,a
	ld	h,0
	ret

/* GoBasic(statement): Disk BASIC, as the BASIC command starts it, with
   the statement as its command line at 80h, which it runs with no title
   (a CALL statement: init.c, NOT_BLANK) */
GoBasic:
	ld	hl,2
	add	hl,sp
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	de,0x81
	ld	b,0
gobasic_copy:
	ld	a,(hl)
	ld	(de),a
	or	a
	jr	z,gobasic_end
	inc	hl
	inc	de
	inc	b
	jr	gobasic_copy
gobasic_end:
	ld	a,b
	ld	(0x80),a
	ld	sp,0xF51F
	call	0xF368	; the ROMs of BASIC
	jp	0x4022	; Disk BASIC
__endasm;
