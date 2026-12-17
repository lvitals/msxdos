/* CONFIG.SYS under the DOS 2 kernel of this system, read once, at the
 * first start, before the interpreter starts (it then writes its
 * variables over this code). A line is one of
 *	REM ...		(or a line that starts with ;)
 *	ECHO text
 *	BUFFERS=n	the sector buffers of the kernel (BDOS 69h)
 *	SET name=value	an item of the environment
 *	PATH=dirs	the same as SET PATH=dirs
 *	DEVICE=file [text]	a driver (.DRV), loaded into a segment of
 *			the mapper, with the text after the file as its
 *			initialization data, and its devices given drives
 *	FILES=n, SHELL=...	taken, for the CONFIG.SYS of other systems,
 *			and they do nothing here
 * The messages are those of MS-DOS. */
#include "sh.h"
#include "driver_routines.h"
#include "driver_driver_queries.h"
#include "driver_device_queries.h"
#include "drivers.h"

enum { ConfigMax = 1024 };

/* The file is read over the DOS 1 part, which follows the image (__end)
 * and which this kernel does not use: a buffer here would only make
 * COMMAND.COM longer. */
extern char __end[];
#define cfg	__end

/* the line being read, for "Error in CONFIG.SYS line n" */
static u16 lineno;

static void
lineerror(void)
{
	puts1("Error in CONFIG.SYS line ");
	putnum(lineno, 0);
	crlf();
}

/* --- DEVICE= ------------------------------------------------------------ */

/* The mapper, the DOS and the driver need A and give IX back, which bdos()
 * does not do.  The variables of this file are in page 2, as its
 * constants: mapcall, which runs while page 2 shows the segment of a
 * driver, touches no memory. */
u8 dosr(u8 fn, u8 a, u8 b, u16 de, u16 hl);
u16 mapcall(u16 addr, u8 a, u8 b);
u16 maptable(void);
void segxfer(u16 jumps, u8 seg, u16 to, u16 from, u16 len);
u8 cfg_b;
u16 cfg_ix;

__asm
	.text
	.globl	dosr, mapcall, maptable
; u8 dosr(u8 fn, u8 a, u8 b, u16 de, u16 hl): every argument a word
dosr:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	c,(ix+4)
	ld	a,(ix+6)
	ld	b,(ix+8)
	ld	e,(ix+10)
	ld	d,(ix+11)
	ld	l,(ix+12)
	ld	h,(ix+13)
	push	iy
	call	5
	pop	iy
	ld	(bdos_hl),hl
	ld	(bdos_de),de
	ld	(bdos_bc),bc
	ld	(cfg_ix),ix
	ld	l,a
	ld	h,0
	pop	ix
	ret
; u16 mapcall(u16 addr, u8 a, u8 b): a routine of the mapper support;
; A comes back in L and B in H, 0 if the carry is set
mapcall:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	l,(ix+4)
	ld	h,(ix+5)
	ld	a,(ix+6)
	ld	b,(ix+8)
	push	iy
	ld	de,mapcall_ret
	push	de
	jp	(hl)
mapcall_ret:
	pop	iy
	ld	l,a
	ld	h,b
	jr	nc,mapcall_nc
	ld	h,0
mapcall_nc:
	pop	ix
	ret
; void segxfer(u16 jumps, u8 seg, u16 to, u16 from, u16 len): an LDIR with
; the segment seg in page 2, through the mapper support at jumps (PUT_P2,
; GET_P2); the page goes back as it was.  In assembly, so that no code of
; the compiler, which may be in page 2, runs meanwhile.
segxfer:
	push	ix
	ld	ix,0
	add	ix,sp
	push	iy
	ld	l,(ix+4)
	ld	h,(ix+5)
	ld	de,0x27	; GET_P2
	add	hl,de
	call	segx_jp
	push	af
	ld	l,(ix+4)
	ld	h,(ix+5)
	ld	de,0x24	; PUT_P2
	add	hl,de
	push	hl
	ld	a,(ix+6)
	call	segx_jp
	ld	e,(ix+8)
	ld	d,(ix+9)
	ld	l,(ix+10)
	ld	h,(ix+11)
	ld	c,(ix+12)
	ld	b,(ix+13)
	ld	a,b
	or	c
	jr	z,segx_none
	ldir
segx_none:
	pop	hl
	pop	af
	call	segx_jp
	pop	iy
	pop	ix
	ret
segx_jp:
	jp	(hl)
; u16 maptable(void): the jump table of the mapper support (EXTBIO 04h,
; 02h), 0 if there is none; the slot of the primary mapper in cfg_b
maptable:
	push	ix
	push	iy
	ld	hl,0
	ld	b,0
	ld	de,0x0402
	xor	a
	call	0xFFCA
	ld	a,b
	ld	(cfg_b),a
	pop	iy
	pop	ix
	ret
__endasm;

enum {
	MapAllSeg = 0x00, MapFreSeg = 0x03, MapPutP2 = 0x24, MapGetP2 = 0x27,
	DrvMax = 0x3F00,		/* a driver: 4100h-7FFFh of its segment */
	SegData = 0x8000,		/* the segment, seen in page 2 */
	_OPEN = 0x43, _CLOSE = 0x45, _READ = 0x48, _GDLI = 0x79,
	_MAPDRV = 0x7C, _CDRVR = 0x7B, _DRVRO = 0x7F, _GDRVR = 0x78,
	E_INITE = 0xAF
};

/* the routine through which the driver prints, while it is being set up:
 * CHPUT by CALSLT, keeping HL, DE, BC, IX and IY (the Sunrise driver keeps
 * the address of this routine in IY); copied to the stack (page 3),
 * because the driver is in page 1 then */
static const u8 printcode[] = {
	0xE5, 0xD5, 0xC5, 0xDD, 0xE5, 0xFD, 0xE5,	/* push hl, de, bc, ix, iy */
	0xFD, 0x2A, 0xC0, 0xFC,			/* ld iy,(0FCC0h): BIOS slot */
	0xDD, 0x21, 0xA2, 0x00,			/* ld ix,00A2h: CHPUT */
	0xCD, 0x1C, 0x00,			/* call 001Ch: CALSLT */
	0xFD, 0xE1, 0xDD, 0xE1,			/* pop iy, ix */
	0xC1, 0xD1, 0xE1, 0xC9			/* pop bc, de, hl; ret */
};

static void
badload(const char *name)
{
	puts1("Bad or missing ");
	puts1(name);
	crlf();
}

/* Nonzero if a drive is given to device dev of the driver at slot, seg */
static u8
mapped(u8 slot, u8 seg, u8 dev)
{
	u8 info[64], d;

	for(d = 0; d < 8; d++)
		if(dosr(_GDLI, d, 0, 0, (u16)info) == 0 && info[0] == 1
		    && info[1] == slot && info[2] == seg && info[4] == dev)
			return 1;
	return 0;
}

/* The segment of a RAM driver already installed in slot whose code starts
 * as code (64 bytes from 4100h): the same driver, which the boot firmware
 * of the interface made IO.SYS install; 0 if none.  info, 128 bytes in
 * page 3, is for _GDRVR and that code. */
static u8
installed(u8 slot, u8 seg, const u8 *code, u16 mt, u8 *info)
{
	u8 i, k;

	for(i = 1; i < 16; i++) {
		if(dosr(_GDRVR, i, 0, 0, (u16)info) != 0)
			break;
		if(info[1] == 0xFF || info[0] != slot || info[1] == seg)
			continue;
		segxfer(mt, info[1], (u16)(info + 64), SegData + 0x100, 64);
		for(k = 0; k < 64 && info[64 + k] == code[k]; k++)
			;
		if(k == 64)
			return info[1];
	}
	return 0;
}

/* the devices of the driver at slot, segment: each one with 512-byte
 * sectors gets the first free drive, with no partition yet (start sector
 * FFFFFFFFh): the kernel looks for one on the first access, a FAT
 * partition of the MBR or a filesystem without partitions */
static void
mapdevices(u8 slot, u8 seg)
{
	u16 regs[4];
	u8 info[64], max, dev, d;	/* _GDLI fills 64 bytes */

	regs[0] = DRIVER_QUERY_GET_MAX_DEVICE << 8;
	regs[1] = regs[2] = regs[3] = 0;
	if(dosr(_CDRVR, slot | CDRVR_V3_FLAG, seg, DRIVER_DRIVER_QUERY_ENTRY, (u16)regs) != 0)
		return;
	max = (u8)(bdos_bc >> 8);
	if((cfg_ix >> 8) != 0 || max == 0)
		max = 4;
	for(dev = 1; dev != 0 && dev <= max; dev++) {
		regs[0] = DEVICE_QUERY_GET_PARAMS << 8;
		regs[1] = dev;
		regs[2] = 0;
		regs[3] = (u16)info;
		if(dosr(_CDRVR, slot | CDRVR_V3_FLAG, seg, DRIVER_DEVICE_QUERY_ENTRY, (u16)regs) != 0
		    || (cfg_ix >> 8) != 0 || info[0] != 0 || info[1] != 0 || info[2] != 2
		    || mapped(slot, seg, dev))
			continue;
		for(d = 0; d < 8; d++)
			if(dosr(_GDLI, d, 0, 0, (u16)info) == 0 && info[0] == 0)
				break;
		if(d == 8) {
			puts1("Too many Block Devices");
			crlf();
			return;
		}
		info[0] = slot;
		info[1] = seg;
		info[2] = dev;
		info[3] = 0;
		info[4] = info[5] = info[6] = info[7] = 0xFF;
		if(dosr(_MAPDRV, d, 2, 0, (u16)info) != 0)
			lineerror();
	}
}

static void
device(char *p)
{
	char name[64], data[128];
	u8 buf[256];	/* in page 3, as the stack: the DOS reads into */
			/* the TPA, not into what page 2 shows */
	u8 *prt = buf;
	u16 mt, n, k, got;
	u8 slot, seg, h, len, sig = 0, old;
	u8 *code = (u8 *)data;	/* once in the segment, data is free */

	for(k = 0; *p && *p != ' ' && *p != '\t' && k < sizeof name - 1; k++)
		name[k] = *p++;
	name[k] = 0;
	while(*p == ' ' || *p == '\t')
		p++;
	for(len = 0; *p && len < sizeof data; len++)
		data[len] = *p++;
	if(name[0] == 0) {
		lineerror();
		return;
	}
	mt = maptable();
	k = mt != 0 ? mapcall(mt + MapAllSeg, 1, cfg_b) : 0;	/* a system */
	seg = (u8)k;		/* segment of the primary mapper */
	slot = (u8)(k >> 8);
	if(slot == 0) {
		puts1("Configuration too large for memory");
		crlf();
		return;
	}
	if(bdos(_OPEN, (u16)name, 0) != 0) {
		badload(name);
		goto free;
	}
	h = (u8)(bdos_bc >> 8);
	for(k = 0; k < 0x100; k++)	/* the initialization data at 4000h */
		buf[k] = 0;
	buf[0] = len;
	for(k = 0; k < len; k++)
		buf[1 + k] = (u8)data[k];
	segxfer(mt, seg, SegData, (u16)buf, 0x100);
	for(n = 0; ; n += got) {	/* 256 bytes at a time, and one */
		bdos2(_READ, (u16)buf, n < DrvMax ? 256 : 1, h);	/* past it */
		got = bdos_hl;
		if(got == 0 || n == DrvMax)
			break;
		segxfer(mt, seg, SegData + 0x100 + n, (u16)buf, got);
		if(n == 0)
			for(sig = 0; sig < 15 && buf[sig] == (u8)"MSXDOSv3_DRIVER"[sig]; sig++)
				;
		if(sig != 15)
			break;
	}
	bdos2(_CLOSE, 0, 0, h);
	if(sig != 15) {
		badload(name);
		goto free;
	}
	if(got != 0) {	/* more than the segment holds */
		puts1("Configuration too large for memory");
		crlf();
		goto free;
	}
	/* the same driver already there: its devices that have no drive yet */
	segxfer(mt, seg, (u16)code, SegData + 0x100, 64);
	if((old = installed(slot, seg, code, mt, buf)) != 0) {
		mapcall(mt + MapFreSeg, seg, slot);
		mapdevices(slot, old);
		return;
	}
	for(k = 0; k < sizeof printcode; k++)
		prt[k] = printcode[k];
	if((k = dosr(_DRVRO, slot, seg, (u16)prt, 0x100)) != 0) {
		if(k != E_INITE)	/* (the driver says why it refused) */
			lineerror();
		goto free;
	}
	mapdevices(slot, seg);
	return;
free:
	mapcall(mt + MapFreSeg, seg, slot);
}

static char *
strchr1(char *s, char c)
{
	for(; *s; s++)
		if(*s == c)
			return s;
	return 0;
}

static u8
word(const char *line, const char *w1)
{
	for(; *w1; w1++, line++)
		if((*line >= 'a' && *line <= 'z' ? *line - 32 : *line) != *w1)
			return 0;
	return *line == 0 || *line == ' ' || *line == '=';
}

static char *
value(char *p)
{
	while(*p && *p != '=' && *p != ' ')
		p++;
	while(*p == ' ' || *p == '=')
		p++;
	return p;
}

static void
senv(char *name, char *val)
{
	char *p;

	for(p = name; *p; p++)
		if(*p >= 'a' && *p <= 'z')
			*p -= 32;
	bdos(0x6C, (u16)val, (u16)name);	/* _SENV: HL = name, DE = value */
}

static void
line1(char *p)
{
	char *v;

	while(*p == ' ' || *p == '\t')
		p++;
	if(*p == 0 || *p == ';' || word(p, "REM"))
		return;
	if(word(p, "ECHO")) {
		puts1(p[4] ? p + 5 : "");
		crlf();
	} else if(word(p, "BUFFERS")) {
		u16 n = 0;

		for(v = value(p); *v >= '0' && *v <= '9'; v++)
			n = n * 10 + (u16)(*v - '0');
		if(n)
			bdos2(0x69, 0, 0, (u8)n);
	} else if(word(p, "SET")) {
		char *name = p + 3, *eq;

		while(*name == ' ')
			name++;
		eq = strchr1(name, '=');
		if(eq) {
			*eq = 0;
			senv(name, eq + 1);
		}
	} else if(word(p, "PATH")) {
		char path[5] = "PATH";

		senv(path, value(p));
	} else if(word(p, "DEVICE")) {
		device(value(p));
	} else if(!word(p, "FILES") && !word(p, "SHELL")) {
		puts1("Unrecognized command in CONFIG.SYS");
		crlf();
		lineerror();
	}
}

/* the first start: 0080h holds the command of AUTOEXEC.BAT that
 * MSXDOS.SYS left there, "A:\AUTOEXEC.BAT A:" */
void
config2(void)
{
	char name[14] = "A:\\CONFIG.SYS";
	u16 n, k;
	u8 h;
	char *p, *q;

	if(*(u8 *)0x80 < 8)
		return;
	for(k = 0; k < 8; k++)
		if(((u8 *)0x84)[k] != (u8)"AUTOEXEC"[k])
			return;
	name[0] = *(char *)0x81;
	if(bdos(0x43, (u16)name, 0))		/* _OPEN */
		return;
	h = (u8)(bdos_bc >> 8);
	bdos2(0x48, (u16)cfg, ConfigMax, h);	/* _READ, HL = bytes */
	n = bdos_hl > ConfigMax ? 0 : bdos_hl;
	bdos2(0x45, 0, 0, h);			/* _CLOSE */
	cfg[n] = 0;
	lineno = 1;
	for(p = cfg, k = 0; k < n && *p && *p != 0x1A; p = q) {
		u16 lf = 0;

		for(q = p; *q && *q != '\r' && *q != '\n' && *q != 0x1A; q++)
			;
		if(*q == '\n')
			lf++;
		if(*q && *q != 0x1A)
			*q++ = 0;
		else
			*q = 0;
		for(; *q == '\r' || *q == '\n'; q++)
			if(*q == '\n')
				lf++;
		line1(p);
		lineno += lf;
		k = (u16)(q - cfg);
	}
}
