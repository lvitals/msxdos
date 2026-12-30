/* The function _FORMAT of MSX-DOS 2 on a DOS 1 kernel (dos2on1.c), for DELALL
 * and FIXDISK: it does not format, which is a command of the shell.
 *	0	can the drive be formatted?  Yes
 *	FBh	empties the disk: its FATs and its root
 *	FDh	a boot sector as in a PC, with a volume id
 *	FEh	the parameters of the disk, by its media byte
 *	FFh	the boot sector of this system, with a volume id
 * A disk with parameters keeps them. */
#include "dos2on1.h"
#include "bootcode.h"

/* by the media byte from F8h: sectors, and in a cluster, entries / 16 of the
 * root, sectors of a FAT, of a track, sides */
static const struct {
	uint total;
	byte spc, root, spf, track, sides;
} media[8] = {
	{ 720, 2, 7, 2, 9, 1 }, { 1440, 2, 7, 3, 9, 2 },
	{ 640, 2, 7, 1, 8, 1 }, { 1280, 2, 7, 2, 8, 2 },
	{ 360, 1, 4, 2, 9, 1 }, { 720, 2, 7, 2, 9, 2 },
	{ 320, 1, 4, 1, 8, 1 }, { 640, 2, 7, 1, 8, 2 }
};
static byte par[32];
static byte boot[SectorSize];

static void
put16(byte *p, uint v)
{
	p[0] = (byte)v;
	p[1] = (byte)(v >> 8);
}

static byte
empty(byte drive)
{
	byte *b = D2TOP(), m = par[11], e;
	uint s, k, root = par[13] | (uint)par[14] << 8;
	uint data = par[15] | (uint)par[16] << 8;

	for(s = par[4]; s < data; s++) {
		for(k = 0; k < SectorSize; k++)
			b[k] = 0;
		if(s < root && (s - par[4]) % par[12] == 0) {
			b[0] = m;
			b[1] = b[2] = 0xFF;
			if(par[28])
				b[3] = 0xFF;
		}
		e = d2sectors(0x30, drive, s, 1, b);
		if(e)
			return e;
	}
	return 0;
}

/* the parameters in boot[], by the first byte of the FAT */
static byte
bymedia(byte drive)
{
	byte *b = D2TOP(), e, m;

	e = d2sectors(0x2F, drive, 1, 1, b);
	if(e)
		return e;
	m = b[0];
	if(m < 0xF8 || b[1] != 0xFF)
		return ENotDos;
	b = boot + 11;
	put16(b, SectorSize);
	b[2] = media[m - 0xF8].spc;
	put16(b + 3, 1);
	b[5] = 2;
	put16(b + 6, (uint)media[m - 0xF8].root * 16);
	put16(b + 8, media[m - 0xF8].total);
	b[10] = m;
	put16(b + 11, media[m - 0xF8].spf);
	put16(b + 13, media[m - 0xF8].track);
	put16(b + 15, media[m - 0xF8].sides);
	put16(b + 17, 0);
	return 0;
}

static void
volid(void)
{
	uint t = *(uint *)0xFC9E;	/* JIFFY */
	byte k;

	for(k = 0; k < 4; k++) {
		boot[39 + k] = (byte)(t >> 8) & 0x7F;
		t = t * 181 + 359;
	}
}

uint
d2format(uint fn)
{
	byte drive = d2b - 1, how = d2a, valid, e, k;
	byte bpb[19];

	if(fn != 0x67)
		return NotMine;
	d2l = d2b;
	d2de = (uint)par;
	e = (byte)d2dparm();
	valid = e == 0;
	if(e && (e != ENotDos || how == 0xFB || how == 0xFD))
		return e;
	switch(how) {
	case 0:
		return 0;
	case 0xFB:
		return empty(drive);
	case 0xFD:
	case 0xFE:
	case 0xFF:
		break;
	default:
		return EParam;
	}
	e = d2sectors(0x2F, drive, 0, 1, boot);
	if(e)
		return e;
	if(!valid) {
		e = bymedia(drive);
		if(e)
			return e;
	}
	if(how == 0xFF) {
		d2copy(bpb, boot + 11, 19);
		d2copy(boot, boot_code, SectorSize);
		d2copy(boot + 11, bpb, 19);
		volid();
	} else if(how == 0xFD) {
		boot[0] = 0xEB;
		boot[1] = 0x3C;
		boot[2] = 0x90;
		for(k = 28; k < 36; k++)
			boot[k] = 0;
		boot[36] = 0xC9;	/* the ROM calls 1Eh: back to BASIC */
		boot[37] = 0;
		boot[38] = 0x29;
		volid();
		d2copy(boot + 43, par[28] ? "NO NAME    FAT16   " : "NO NAME    FAT12   ", 19);
	}
	return d2sectors(0x30, drive, 0, 1, boot);
}
