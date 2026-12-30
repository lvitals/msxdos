/* MKDSK file [size[K|M]] [label]: makes a disk image, an empty disk with
 * FAT12 or FAT16 and no partitions, to mount with MAPDRV.  Up to 32 MB, the
 * most that can be mounted.  Built by the Makefile (make tools). */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "asmcall.h"
#include "types.h"
#include "dos_functions.h"
#include "dos_errors.h"

enum {
	SecSize = 512,
	BufSecs = 8,
	MinSecs = 16,			/* 8 KB: below it there is no room for data */
	MaxFat12 = 4084,		/* clusters */
	MaxFat16 = 65524
};

static char usage[] =
	"MKDSK file [size[K|M]] [label]\r\n"
	"\r\n"
	"Makes a disk image: an empty disk,\r\n"
	"to mount with MAPDRV. 720K if there\r\n"
	"is no size, 32M at most.\r\n";

void print(char *s);

static Z80_registers r;
static byte buf[BufSecs * SecSize];
static byte handle;

static byte
dos(byte fn)
{
	DosCall(fn, &r, REGS_ALL, REGS_ALL);
	return r.Bytes.A;
}

static void
put16(byte *p, uint v)
{
	p[0] = (byte)v;
	p[1] = (byte)(v >> 8);
}

static byte
put(uint n)
{
	r.Bytes.B = handle;
	r.Words.DE = (int)buf;
	r.Words.HL = (int)n;
	return dos(_WRITE);
}

/* the size in sectors; 0: it is not one */
static ulong
sectors(const char *s)
{
	ulong v = 0;
	byte n = 0;

	while(isdigit(*s)) {
		if(++n > 7)
			return 0;
		v = v * 10 + (ulong)(*s++ - '0');
	}
	if(toupper(*s) == 'M') {
		if(v > 32)
			return 0;
		v *= 1024;
	} else if(toupper(*s) != 'K' || v > 32768UL)
		return 0;
	return s[1] ? 0 : v * 2;
}

/* everything of the image: the error, 0 if there was none */
static byte
image(ulong total, const char *label)
{
	uint root, spf, spc, start, n;
	ulong clus;
	byte fat16, media, e, k;

	/* a floppy as FORMAT makes it; the rest, with the smallest cluster
	 * the FAT has room for */
	root = 112;
	media = total == 720 ? 0xF8 : total == 1440 ? 0xF9 : 0xF0;
	fat16 = total > 32768UL;
	spc = fat16 ? 4 : 2;
	if(total > 5760)
		root = fat16 ? 512 : 256;
	for(;;) {
		clus = total / spc;
		spf = fat16 ? (uint)((clus + 2 + 255) / 256)
			    : (uint)(((clus + 2) * 3 / 2 + SecSize) / SecSize);
		start = 1 + 2 * spf + root / 16;
		clus = (total - start) / spc;
		if(clus <= (fat16 ? MaxFat16 : MaxFat12))
			break;
		spc *= 2;
	}
	if(total == 720)
		spf = 2;
	if(total == 1440)
		spf = 3;
	start = 1 + 2 * spf + root / 16;

	memset(buf, 0, sizeof buf);
	buf[0] = 0xEB;
	buf[1] = 0xFE;
	buf[2] = 0x90;
	memcpy(buf + 3, "MSXDOS  ", 8);
	put16(buf + 11, SecSize);
	buf[13] = (byte)spc;
	put16(buf + 14, 1);
	buf[16] = 2;
	put16(buf + 17, root);
	if(total < 65536UL)
		put16(buf + 19, (uint)total);
	buf[21] = media;
	put16(buf + 22, spf);
	put16(buf + 24, 9);
	put16(buf + 26, total == 720 ? 1 : 2);
	buf[30] = 0xC9;			/* booted from it: back to BASIC */
	/* the serial number: the time */
	dos(_GTIME);
	n = r.Words.HL;
	k = r.Bytes.D;
	dos(_GDATE);
	put16(buf + 39, n & 0x7F7F);
	put16(buf + 41, (uint)((k << 8 ^ r.Words.DE) & 0x7F7F));
	if(fat16) {
		if(total >= 65536UL)
			put16(buf + 34, (uint)(total >> 16));
		buf[36] = 0x80;
		buf[38] = 0x29;
		memcpy(buf + 43, "NO NAME    FAT16   ", 19);
	} else
		memcpy(buf + 32, "VOL_ID", 6);
	buf[510] = 0x55;
	buf[511] = 0xAA;
	if(fat16 && label)
		memcpy(buf + 43, label, 11);
	if((e = put(SecSize)) != 0)
		return e;
	for(k = 0; k < 2; k++) {
		memset(buf, 0, sizeof buf);
		buf[0] = media;
		buf[1] = buf[2] = 0xFF;
		if(fat16)
			buf[3] = 0xFF;
		for(n = spf; n; ) {
			uint m = n > BufSecs ? BufSecs : n;

			if((e = put(m * SecSize)) != 0)
				return e;
			memset(buf, 0, 4);
			n -= m;
		}
	}
	if(label) {
		memcpy(buf, label, 11);
		buf[11] = 0x08;
	}
	for(n = root / 16; n; ) {
		uint m = n > BufSecs ? BufSecs : n;

		if((e = put(m * SecSize)) != 0)
			return e;
		memset(buf, 0, 32);
		n -= m;
	}
	/* the data: only its last sector, the file grows up to it */
	r.Bytes.B = handle;
	r.Bytes.A = 0;
	r.Words.HL = (int)(uint)((total - 1) * SecSize);
	r.Words.DE = (int)(uint)((total - 1) * SecSize >> 16);
	if((e = dos(_SEEK)) != 0)
		return e;
	return put(SecSize);
}

extern uint dosentry, d2hook;	/* lib/dos2on1.c and lib/dos2file.c */
void D2CALL(void);
uint d2file(uint fn);

int
main(char **argv, int argc)
{
	static const char bad[] = "\"*+,./:;<=>?[\\]|";
	static char label[12];
	ulong total = 1440;
	byte e, k;

	dosentry = (uint)D2CALL;	/* it runs on a DOS 1 kernel too */
	d2hook = (uint)d2file;
	if(argc == 0 || argc > 3) {
		print(usage);
		return 0;
	}
	dos(_DOSVER);
	if(r.Bytes.B < 2) {
		print("*** This program requires MSX-DOS 2\r\n");
		return 0;
	}
	if(argc > 1 && ((total = sectors(argv[1])) < MinSecs))
		return _IPARM;
	if(argc > 2) {
		if(strlen(argv[2]) > 11)
			return _IPARM;
		memset(label, ' ', 11);
		for(k = 0; argv[2][k]; k++) {
			for(e = 0; e < sizeof bad - 1; e++)
				if(argv[2][k] == bad[e])
					return _IPARM;
			label[k] = (char)toupper(argv[2][k]);
		}
	}
	r.Words.DE = (int)argv[0];
	r.Bytes.A = 0;
	r.Bytes.B = 0x80;		/* not over another file */
	if((e = dos(_CREATE)) != 0)
		return e;
	handle = r.Bytes.B;
	e = image(total, argc > 2 ? label : NULL);
	if(e) {				/* nothing stays if it is not whole */
		r.Bytes.B = handle;
		dos(_HDELETE);
		return e;
	}
	r.Bytes.B = handle;
	return dos(_CLOSE);
}
