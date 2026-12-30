/* A program for the tests of the DOS 1 kernel (dos1-fn): every function of
 * MSX-DOS 1, with its normal and its error cases, on the disk in B: (the
 * Makefile makes it, always the same).  The results go to the
 * printer, a line each: the registers that the function defines, what it
 * leaves in the FCB and in memory.  The same lines must come from the
 * kernel of a Disk ROM and from ours (kernel/dos1); compiled with -DROM, it
 * leaves out where ours is different on purpose: 24h (the ROM always gives
 * record 1), read only files, and a file with the name of a directory. */
#include <string.h>

typedef unsigned char u8;
typedef unsigned int u16;

u16 r_af, r_bc, r_de, r_hl;
static u8 fcb[40], fcb2[40], fcb3[40];
static u8 dta[64];
static u8 buf[4096];

__asm
	.text
	.globl	call, lpt
; void call(u16 fn, u16 de, u16 hl)
call:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	c,(ix+6)
	ld	b,0
	ld	e,(ix+8)
	ld	d,(ix+9)
	ld	l,(ix+10)
	ld	h,(ix+11)
	xor	a
	call	5
	ld	(r_hl),hl
	ld	(r_de),de
	ld	(r_bc),bc
	push	af
	pop	hl
	ld	(r_af),hl
	pop	iy
	pop	ix
	ei
	ret
; void lpt(u8 c): straight to the port
lpt:
	pop	hl
	pop	de
	push	de
	push	hl
	ld	a,e
	out	(0x91),a
	xor	a
	out	(0x90),a
	inc	a
	out	(0x90),a
	ret
__endasm;
void call(u16 fn, u16 de, u16 hl);
void lpt(u8 c);

#define A	((u8)(r_af >> 8))
#define P(x)	((u16)(x))

static void
s(const char *t)
{
	while(*t)
		lpt(*t++);
}

static void
x1(u8 v)
{
	static const char h[] = "0123456789ABCDEF";

	lpt(h[v >> 4]);
	lpt(h[v & 15]);
}

static void
x2(u16 v)
{
	x1((u8)(v >> 8));
	x1((u8)v);
}

static void
nl(void)
{
	lpt('\r');
	lpt('\n');
}

static void
xs(const u8 *p, u16 n)
{
	while(n--)
		x1(*p++);
}

static u16
sum(const u8 *p, u16 n)
{
	u16 v = 0;

	while(n--)
		v = (v << 1 | v >> 15) ^ *p++;
	return v;
}

/* the name of the case and A */
static void
ra(const char *t)
{
	s(t);
	s(" A=");
	x1(A);
}

static void
rah(const char *t)
{
	ra(t);
	s(" HL=");
	x2(r_hl);
}

/* the FCB, without the date and the time */
static void
xf(const u8 *f)
{
	s(" [");
	xs(f, 1);
	lpt(' ');
	xs(f + 12, 8);
	lpt(' ');
	xs(f + 24, 1);
	lpt(' ');
	xs(f + 32, 5);
	s("]");
}

/* the disks to the start; that makes A: the current one */
static void
reset(void)
{
	call(0x0D, 0, 0);
	call(0x0E, 1, 0);
}

static void
name(u8 *f, const char *n)
{
	memset(f, 0, 40);
	memcpy(f + 1, n, 11);
}

static u8
open(u8 *f, const char *n)
{
	name(f, n);
	call(0x0F, P(f), 0);
	return A;
}

static void
fill(u8 seed)
{
	u16 i;

	for(i = 0; i < sizeof buf; i++)
		buf[i] = (u8)(i * 7 + (i >> 8) + seed);
}

static void
rec(u8 *f, u16 size, u16 lo, u16 hi)
{
	*(u16 *)(f + 14) = size;
	*(u16 *)(f + 33) = lo;
	*(u16 *)(f + 35) = hi;
}

static void
find(u8 fn, u8 *f)
{
	memset(dta, 0xEE, sizeof dta);
	call(fn, P(f), 0);
	ra(fn == 0x11 ? "sfirst" : "snext");
	if(A == 0) {
		s(" ");
		xs(dta, 1);
		s(" ");
		xs(dta + 1, 12);		/* name and attributes */
		s(" ");
		xs(dta + 29, 4);		/* size */
	} else {
		s(" ");
		xs(dta, 4);
	}
	nl();
}

static void
findall(const char *n)
{
	u8 k = 0;

	name(fcb, n);
	s(n);
	nl();
	find(0x11, fcb);
	while(A == 0 && ++k < 12)
		find(0x12, fcb);
}

static void
alloc(void)
{
	call(0x1B, 0, 0);
	ra("alloc");
	s(" BC=");
	x2(r_bc);
	s(" DE=");
	x2(r_de);
	s(" HL=");
	x2(r_hl);
	nl();
}

#ifdef DUMP
static void
dump(u16 a, u16 n)
{
	while(n) {
		x2(a);
		s(": ");
		xs((u8 *)a, 16);
		nl();
		a += 16;
		n -= 16;
	}
}
#endif

static void
console(void)
{
	u8 *line = (u8 *)0x9000;	/* in page 1 a Disk ROM would lose it */

	memset(line, 0, 20);

	s("- console");
	nl();
	call(0x0C, 0, 0);
	rah("ver");
	nl();
	call(0x02, 'a', 0);
	call(0x02, 9, 0);
	call(0x02, 'b', 0);
	s("csrx ");
	x1(*(u8 *)0xF3DD);
	nl();
	call(0x06, 'c', 0);
	call(0x09, P("text\tT$no"), 0);
	call(0x0B, 0, 0);
	ra("const");
	nl();
	call(0x06, 0xFF, 0);
	ra("dirio");
	nl();
	s("lstout ");
	call(0x05, 'L', 0);
	nl();
	/* keys, put in the buffer of the BIOS as if typed: PUTPNT, GETPNT */
#define KEYS(t)	do { \
		u8 *kp = (u8 *)0xFBF0; const char *q = t; \
		__asm__("di"); \
		while(*q) *kp++ = (u8)*q++; \
		*(u16 *)0xF3FA = 0xFBF0; *(u16 *)0xF3F8 = P(kp); \
		__asm__("ei"); \
	} while(0)
	KEYS("xyzw");
	call(0x0B, 0, 0);
	ra("const");
	nl();
	call(0x01, 0, 0);
	ra("conin");
	nl();
	call(0x06, 0xFF, 0);
	ra("dirio");
	nl();
	call(0x07, 0, 0);
	ra("dirin");
	nl();
	call(0x08, 0, 0);
	ra("innoe");
	nl();
	KEYS("abc\bd\r");
	line[0] = 16;
	line[1] = 0;
	call(0x0A, P(line), 0);
	s("bufin ");
	xs(line, 8);
	nl();
	KEYS("abcdefgh\r");
	memset(line, 0, 20);
	line[0] = 5;
	call(0x0A, P(line), 0);
	s("bufin ");
	xs(line, 10);
	nl();
	KEYS("qq\x1Bzz\x7F\tk\r");
	memset(line, 0, 20);
	line[0] = 16;
	call(0x0A, P(line), 0);
	s("bufin ");
	xs(line, 14);
	nl();
	KEYS("\x1C\x1CX\r");			/* the last line: right, right */
	line[0] = 16;
	call(0x0A, P(line), 0);
	s("bufin ");
	xs(line, 10);
	nl();
	s("csrx ");
	x1(*(u8 *)0xF3DD);
	nl();
	{
		static const char *const ed[] = {
			"\x1F\r",		/* the rest of the line */
			"\x18" "e\r",		/* up to e */
			"\x18" "eXX\x1F\r",	/* over two */
			"\x18" "e\x12YY\x1F\r",	/* inserted */
			"\x7F\x7F\x1F\r",	/* less two */
			"\x0C" "f\x1F\r",		/* less those before f */
			"ab\x1D\x1D\x1F\r",	/* and back */
			"zz\x1E\x1F\r",		/* void */
			"zz\x15\x1F\r",
			"123\x0B\x1F\r",		/* new template */
			"12\n34\r",
			"\x18" "q\x1F\r",		/* not there */
			"\x01\x02x\r",		/* control characters */
		};
		u8 k;

		for(k = 0; k < sizeof ed / sizeof *ed; k++) {
			memcpy(line, "\x10\x08" "abcdefgh\r        ", 19);
			KEYS(ed[k]);
			call(0x0A, P(line), 0);
			s("edit ");
			xs(line, 18);
			s(" ");
			x1(*(u8 *)0xF3DD);
			nl();
		}
	}
}

/* with a clock chip that cannot be set, as the one of an emulator, there is
 * nothing to compare */
static void
gdate(void)
{
	if(*(u8 *)0xF338) {
		s("gdate");
	} else {
		rah("gdate");
		s(" DE=");
		x2(r_de);
	}
	nl();
}

static void
clock(void)
{
	s("- clock");
	nl();
	call(0x2B, 0x0B1E, 2026);
	ra("sdate");
	nl();
	call(0x2A, 0, 0);
	gdate();
	call(0x2B, 0x021D, 2023);
	ra("sdate bad");
	nl();
	call(0x2B, 0x021D, 2024);
	ra("sdate leap");
	nl();
	call(0x2A, 0, 0);
	gdate();
	call(0x2B, 0x0D01, 2024);
	ra("sdate bad");
	nl();
	call(0x2B, 0x0101, 1979);
	ra("sdate bad");
	nl();
	call(0x2B, 0x0101, 1980);
	ra("sdate");
	nl();
	call(0x2A, 0, 0);
	gdate();
	call(0x2B, 0x0C1F, 2079);
	ra("sdate");
	nl();
	call(0x2A, 0, 0);
	gdate();
	call(0x2B, 0x061E, 2026);
	call(0x2D, 0x0A00, 0x173B);		/* 23:59:10 */
	ra("stime");
	nl();
	call(0x2C, 0, 0);
	s("gtime");
	if(*(u8 *)0xF338 == 0) {
		s(" ");
		x2(r_hl);
		x2(r_de);
	}
	nl();
	call(0x2D, 0, 0x1800);
	ra("stime bad");
	nl();
	call(0x2D, 0, 0x003C);
	ra("stime bad");
	nl();
	call(0x2D, 0x3C00, 0);
	ra("stime bad");
	nl();
	call(0x2D, 0x0000, 0x0C00);
	ra("stime");
	nl();
	call(0x2E, 1, 0);
	call(0x2E, 0, 0);
}

static void
disk(void)
{
	static const u16 secs[] = { 0, 1, 7, 14, 719, 1439 };
	u8 k;

	s("- disk");
	nl();
	call(0x18, 0, 0);
	rah("login");
	nl();
	call(0x19, 0, 0);
	ra("curdrv");
	nl();
	call(0x0E, 1, 0);
	ra("seldsk");
	nl();
	call(0x0E, 7, 0);
	ra("seldsk 7");
	nl();
	call(0x19, 0, 0);
	ra("curdrv");
	nl();
	alloc();
	call(0x1B, 9, 0);
	ra("alloc bad");
	nl();
	call(0x1A, P(buf), 0);
	for(k = 0; k < 6; k++) {
		memset(buf, 0, 512);
		call(0x2F, secs[k], 0x0101);
		s("rdabs ");
		x2(secs[k]);
		s(r_af & 1 ? " error " : " ok ");
		x2(sum(buf, 512));
		nl();
	}
	memset(buf, 0, sizeof buf);
	call(0x2F, 1, 0x0701);
	s("rdabs 7 ");
	x2(sum(buf, 3584));
	nl();
}

static void
search(void)
{
	s("- search");
	nl();
	call(0x1A, P(dta), 0);
	findall("???????????");
	findall("BIGFILE COM");
	findall("NOTHERE  X ");
	findall("bigfile com");
	name(fcb, "BIG????????");
	fcb[0] = 2;
	find(0x11, fcb);
	fcb[0] = 9;
	find(0x11, fcb);
	name(fcb, "CON        ");
	find(0x11, fcb);
}

static void
files(void)
{
	u8 k;
	u16 i;

	s("- open");
	nl();
	ra("open") ;
	open(fcb, "NOTHERE    ");
	ra(" none");
	xf(fcb);
	nl();
	open(fcb, "BIGFILE COM");
	ra("open");
	xf(fcb);
	s(" ");
	xs(fcb + 26, 6);
	nl();
	{
		static const u8 ex[] = { 3, 4, 5, 32 };

		for(k = 0; k < 4; k++) {
			name(fcb, "BIGFILE COM");
			fcb[12] = ex[k];
			call(0x0F, P(fcb), 0);
			ra("open ex");
			xf(fcb);
			nl();
		}
	}
	open(fcb, "SUB        ");
	ra("open dir");
	nl();
	open(fcb, "HIDDEN  TXT");
	ra("open hidden");
	nl();
	name(fcb, "BIGFILE COM");
	fcb[12] = 1;
	call(0x0F, P(fcb), 0);
	ra("open ex 1");
	xf(fcb);
	nl();
	open(fcb, "BIGF??? COM");
	ra("open ?");
	xs(fcb + 1, 11);
	nl();
	open(fcb, "bigfile com");
	ra("open lower");
	xs(fcb + 1, 11);
	nl();
	open(fcb, "CON        ");
	ra("open CON");
	xf(fcb);
	nl();
	open(fcb, "NUL     TXT");
	ra("open NUL");
	xf(fcb);
	nl();
	open(fcb, "PRN        ");
	ra("open PRN");
	xf(fcb);
	nl();
	open(fcb, "AUX        ");
	ra("open AUX");
	xf(fcb);
	nl();

	s("- create");
	nl();
	alloc();
	name(fcb, "NEW     DAT");
	call(0x16, P(fcb), 0);
	ra("create");
	xf(fcb);
	nl();
	fill(1);
	call(0x1A, P(buf), 0);
	for(k = 0; k < 9; k++) {
		buf[0] = k;
		call(0x15, P(fcb), 0);
		if(A)
			break;
	}
	ra("wrseq");
	xf(fcb);
	nl();
	alloc();
	call(0x10, P(fcb), 0);
	ra("close");
	nl();
	alloc();
	open(fcb, "NEW     DAT");
	ra("open");
	xf(fcb);
	nl();
	memset(buf, 0, sizeof buf);
	for(k = 0; k < 11; k++) {
		call(0x14, P(fcb), 0);
		ra("rdseq");
		s(" ");
		x1(buf[0]);
		x2(sum(buf, 128));
		s(" ");
		x1(fcb[12]);
		x1(fcb[32]);
		nl();
	}

	/* random */
	*(u16 *)(fcb + 33) = 5;
	fcb[35] = 0;
	call(0x21, P(fcb), 0);
	ra("rdrnd 5");
	xf(fcb);
	x1(buf[0]);
	nl();
	*(u16 *)(fcb + 33) = 100;
	call(0x21, P(fcb), 0);
	ra("rdrnd 100");
	xf(fcb);
	nl();
	fill(9);
	*(u16 *)(fcb + 33) = 200;
	call(0x22, P(fcb), 0);
	ra("wrrnd 200");
	xf(fcb);
	nl();
#ifndef ROM
	call(0x24, P(fcb), 0);
	s("setrnd");
	xf(fcb);
	nl();
	{
		static const u8 t[][2] = { { 0, 0 }, { 0, 5 }, { 1, 0 }, { 3, 100 }, { 31, 127 }, { 255, 3 } };

		memcpy(fcb2, fcb, 40);
		for(k = 0; k < 6; k++) {
			memcpy(fcb, fcb2, 40);
			fcb[12] = t[k][0];
			fcb[32] = t[k][1];
			call(0x24, P(fcb), 0);
			s("setrnd");
			xf(fcb);
			nl();
			memcpy(fcb, fcb2, 40);
		}
	}
#endif
	call(0x10, P(fcb), 0);
	ra("close");
	nl();
	name(fcb2, "NEW     DAT");
	call(0x23, P(fcb2), 0);
	ra("fsize");
	xf(fcb2);
	nl();
	name(fcb2, "NOTHERE DAT");
	call(0x23, P(fcb2), 0);
	ra("fsize none");
	nl();
	alloc();

	/* blocks */
	s("- block");
	nl();
	name(fcb, "BLOCK   DAT");
	call(0x16, P(fcb), 0);
	ra("create");
	nl();
	rec(fcb, 1, 0, 0);
	fill(3);
	call(0x26, P(fcb), 3000);
	rah("wrblk 3000");
	xf(fcb);
	nl();
	call(0x26, P(fcb), 1000);
	rah("wrblk 1000");
	xf(fcb);
	nl();
	rec(fcb, 1, 1500, 0);
	call(0x26, P(fcb), 100);
	rah("wrblk middle");
	xf(fcb);
	nl();
	call(0x10, P(fcb), 0);
	ra("close");
	nl();
	open(fcb, "BLOCK   DAT");
	rec(fcb, 1, 0, 0);
	memset(buf, 0, sizeof buf);
	call(0x27, P(fcb), 4096);
	rah("rdblk 4096");
	xf(fcb);
	x2(sum(buf, 4096));
	nl();
	call(0x27, P(fcb), 1);
	rah("rdblk eof");
	xf(fcb);
	nl();
	for(i = 1; i < 700; i += 97) {
		rec(fcb, 100, i / 25, 0);
		memset(buf, 0, 1024);
		call(0x27, P(fcb), 9);
		rah("rdblk 100x9");
		xf(fcb);
		x2(sum(buf, 1024));
		nl();
	}
	rec(fcb, 1000, 3, 0);
	memset(buf, 0xAA, sizeof buf);
	call(0x27, P(fcb), 3);
	rah("rdblk part");
	xf(fcb);
	x2(sum(buf, 4096));
	nl();
	rec(fcb, 300, 13, 0);			/* 100 bytes, then a part */
	memset(buf, 0xAA, sizeof buf);
	call(0x27, P(fcb), 3);
	rah("rdblk part");
	xf(fcb);
	x2(sum(buf, 4096));
	nl();
	rec(fcb, 1, 0, 0);
	call(0x27, P(fcb), 0);
	rah("rdblk 0");
	xf(fcb);
	nl();
	rec(fcb, 1, 2000, 0);			/* 0 records: the new size */
	call(0x26, P(fcb), 0);
	rah("wrblk cut");
	xf(fcb);
	nl();
	alloc();
	rec(fcb, 1, 6000, 0);
	call(0x26, P(fcb), 0);
	rah("wrblk grow");
	xf(fcb);
	nl();
	alloc();
	call(0x10, P(fcb), 0);
	ra("close");
	nl();
	/* a hole: the bytes in it are what the disk had */
	name(fcb, "HOLE    DAT");
	call(0x16, P(fcb), 0);
	fill(5);
	rec(fcb, 128, 40, 0);
	call(0x26, P(fcb), 1);
	rah("wrblk hole");
	xf(fcb);
	nl();
	call(0x10, P(fcb), 0);
	alloc();
	name(fcb, "ZERO    DAT");
	call(0x16, P(fcb), 0);
	*(u16 *)(fcb + 33) = 20;
	call(0x28, P(fcb), 0);
	ra("wrzer");
	xf(fcb);
	nl();
	call(0x10, P(fcb), 0);
	open(fcb, "ZERO    DAT");
	rec(fcb, 1, 0, 0);
	memset(buf, 0x55, sizeof buf);
	call(0x27, P(fcb), 4096);
	rah("rdblk zeros");
	x2(sum(buf, 4096));
	nl();

	/* two files growing in turns, then deleted: chains of the FAT */
	s("- two files");
	nl();
	name(fcb, "ONE     DAT");
	call(0x16, P(fcb), 0);
	name(fcb2, "TWO     DAT");
	call(0x16, P(fcb2), 0);
	rec(fcb, 1, 0, 0);
	rec(fcb2, 1, 0, 0);
	for(k = 0; k < 8; k++) {
		fill(k);
		call(0x26, P(fcb), 1500);
		fill(k + 100);
		call(0x26, P(fcb2), 2500);
	}
	ra("written");
	nl();
	call(0x10, P(fcb), 0);
	call(0x10, P(fcb2), 0);
	alloc();
	open(fcb, "ONE     DAT");
	open(fcb2, "TWO     DAT");
	rec(fcb, 1, 0, 0);
	rec(fcb2, 1, 0, 0);
	for(k = 0; k < 6; k++) {
		call(0x27, P(fcb), 2100);
		rah("one");
		x2(sum(buf, r_hl));
		call(0x27, P(fcb2), 3700);
		rah(" two");
		x2(sum(buf, r_hl));
		nl();
	}

	s("- delete, rename");
	nl();
	name(fcb, "ONE     DAT");
	call(0x13, P(fcb), 0);
	ra("delete");
	nl();
	call(0x13, P(fcb), 0);
	ra("delete none");
	nl();
	alloc();
	name(fcb, "TWO     DAT");
	memcpy(fcb + 17, "SECOND  DAT", 11);
	call(0x17, P(fcb), 0);
	ra("rename");
	nl();
	call(0x17, P(fcb), 0);
	ra("rename none");
	nl();
	name(fcb, "NEW     DAT");
	memcpy(fcb + 17, "ZERO    DAT", 11);
	call(0x17, P(fcb), 0);
	ra("rename over");
	nl();
	name(fcb, "????    DAT");
	memcpy(fcb + 17, "????X   BAK", 11);
	call(0x17, P(fcb), 0);
	ra("rename ?");
	nl();
	call(0x1A, P(dta), 0);
	findall("????????DAT");
	findall("????????BAK");
	name(fcb, "????????BAK");
	call(0x13, P(fcb), 0);
	ra("delete ?");
	nl();
	alloc();
	/* create over a file that exists */
	name(fcb, "SECOND  DAT");
	call(0x16, P(fcb), 0);
	ra("create again");
	xf(fcb);
	nl();
	call(0x10, P(fcb), 0);
	alloc();
	/* the devices as files */
	open(fcb, "PRN        ");
	call(0x1A, P("device\r\n\x1A"), 0);
	rec(fcb, 1, 0, 0);
	call(0x26, P(fcb), 9);
	rah("PRN wrblk");
	nl();
	open(fcb, "NUL        ");
	call(0x1A, P(buf), 0);
	rec(fcb, 1, 0, 0);
	call(0x27, P(fcb), 10);
	rah("NUL rdblk");
	nl();
	call(0x26, P(fcb), 10);
	rah("NUL wrblk");
	nl();
	KEYS("con!\r\x1A\r");
	open(fcb, "CON        ");
	memset(buf, 0, 64);
	rec(fcb, 1, 0, 0);
	call(0x27, P(fcb), 32);
	rah("CON rdblk");
	s(" ");
	xs(buf, 16);
	nl();
}

/* the disk full, and a transfer in page 1 */
static void
full(void)
{
	u8 *p = (u8 *)0x4100;
	u16 i;
	u8 k;

	s("- page 1");
	nl();
	for(i = 0; i < 9000; i++)
		p[i] = (u8)(i ^ (i >> 7));
	name(fcb, "PAGE1   DAT");
	call(0x16, P(fcb), 0);
	call(0x1A, P(p), 0);
	rec(fcb, 1, 0, 0);
	call(0x26, P(fcb), 9000);
	rah("wrblk");
	nl();
	call(0x10, P(fcb), 0);
	memset(p, 0, 9000);
	open(fcb, "PAGE1   DAT");
	rec(fcb, 1, 0, 0);
	call(0x27, P(fcb), 9000);
	rah("rdblk");
	x2(sum(p, 9000));
	nl();
	memset(p, 0, 9000);
	rec(fcb, 1, 3, 0);
	call(0x1A, P(p + 1), 0);
	call(0x27, P(fcb), 8000);
	rah("rdblk odd");
	x2(sum(p, 9000));
	nl();
	s("- full");
	nl();
	name(fcb, "FULL    DAT");
	call(0x16, P(fcb), 0);
	call(0x1A, P(p), 0);
	rec(fcb, 1, 0, 0);
	for(k = 0; k < 90; k++) {
		call(0x26, P(fcb), 9000);
		if(A)
			break;
	}
	x1(k);
	rah(" wrblk");
	xf(fcb);
	nl();
	alloc();
	call(0x10, P(fcb), 0);
	ra("close");
	nl();
	alloc();
	call(0x13, P(fcb), 0);
	ra("delete");
	nl();
	alloc();
	/* the root directory full: 112 entries */
	for(k = 0; k < 120; k++) {
		name(fcb, "D000       ");
		fcb[3] = (u8)('0' + k / 10 % 10);
		fcb[2] = (u8)('0' + k / 100);
		fcb[4] = (u8)('0' + k % 10);
		call(0x16, P(fcb), 0);
		if(A)
			break;
	}
	ra("root full");
	s(" ");
	x1(k);
	nl();
	name(fcb, "D???       ");
	call(0x13, P(fcb), 0);
	ra("delete ?");
	nl();
}

/* the attributes, as the sectors have them: 01 read only, 02 hidden, 04
 * system, 20 archive */
static void
attrs(void)
{
	static const u8 at[] = {
#ifndef ROM
		0x01,
#endif
		0x02, 0x04, 0x20
	};
	u8 k;
	u16 sec, o;

	s("- attributes");
	nl();
	for(k = 0; k < sizeof at; k++) {
		name(fcb, "ATTR    DAT");
		call(0x16, P(fcb), 0);
		call(0x10, P(fcb), 0);
		reset();
		call(0x1A, P(buf), 0);
		for(sec = 7; sec < 14; sec++) {
			call(0x2F, sec, 0x0101);
			for(o = 0; o < 512; o += 32)
				if(memcmp(buf + o, "ATTR    DAT", 11) == 0)
					goto found;
		}
		s("not found");
		nl();
		return;
found:
		buf[o + 11] = at[k];
		call(0x30, sec, 0x0101);
		x1(at[k]);
		s(r_af & 1 ? " error" : " ok");
		nl();
		call(0x1A, P(dta), 0);
		name(fcb, "ATTR    DAT");
		find(0x11, fcb);
		open(fcb, "ATTR    DAT");
		ra("open");
		nl();
		name(fcb, "ATTR    DAT");
		memcpy(fcb + 17, "ATTR2   DAT", 11);
		call(0x17, P(fcb), 0);
		ra("rename");
		nl();
		memcpy(fcb + 1, "ATTR2   DAT", 11);
		memcpy(fcb + 17, "ATTR    DAT", 11);
		call(0x17, P(fcb), 0);
		name(fcb, "ATTR    DAT");
		call(0x16, P(fcb), 0);
		ra("create");
		nl();
		name(fcb, "ATTR    DAT");
		call(0x13, P(fcb), 0);
		ra("delete");
		nl();
		/* off, whatever happened */
		reset();
		call(0x1A, P(buf), 0);
		call(0x2F, sec, 0x0101);
		if(memcmp(buf + o, "ATTR", 4) == 0) {
			buf[o] = 0xE5;
			call(0x30, sec, 0x0101);
		}
	}
	name(fcb, "A?      DAT");
	call(0x16, P(fcb), 0);
	ra("create ?");
	nl();
#ifndef ROM
	name(fcb, "SUB        ");
	call(0x16, P(fcb), 0);
	ra("create over dir");
	nl();
#endif
	name(fcb, "SUB        ");
	call(0x13, P(fcb), 0);
	ra("delete dir");
	nl();
	name(fcb, "SUB        ");
	memcpy(fcb + 17, "SUB2       ", 11);
	call(0x17, P(fcb), 0);
	ra("rename dir");
	nl();
	name(fcb, "           ");
	call(0x16, P(fcb), 0);
	ra("create blank");
	nl();
	call(0x13, P(fcb), 0);
	ra("delete");
	nl();
	/* 128 records: the end of an extent */
	name(fcb, "EXT     DAT");
	call(0x16, P(fcb), 0);
	*(u16 *)(fcb + 33) = 127;
	call(0x22, P(fcb), 0);
	ra("wrrnd 127");
	xf(fcb);
	nl();
	call(0x15, P(fcb), 0);
	ra("wrseq");
	xf(fcb);
	nl();
	call(0x15, P(fcb), 0);
	ra("wrseq");
	xf(fcb);
	nl();
	call(0x10, P(fcb), 0);
	for(k = 0; k < 4; k++) {
		name(fcb, "EXT     DAT");
		fcb[12] = k;
		call(0x0F, P(fcb), 0);
		ra("open ex");
		xf(fcb);
		nl();
	}
	open(fcb, "EXT     DAT");
	fcb[32] = 127;
	call(0x14, P(fcb), 0);
	ra("rdseq");
	xf(fcb);
	nl();
	call(0x14, P(fcb), 0);
	ra("rdseq");
	xf(fcb);
	nl();
	/* the current drive and the reset of the disks */
	call(0x0D, 0, 0);
	call(0x19, 0, 0);
	ra("reset: drive");
	nl();
	call(0x0E, 1, 0);
	/* functions that do not exist */
	call(0x1C, 0, 0);
	rah("1C");
	nl();
	call(0x20, 0, 0);
	rah("20");
	nl();
	call(0x25, 0, 0);
	rah("25");
	nl();
	call(0x29, 0, 0);
	rah("29");
	nl();
	call(0x31, 0, 0);
	rah("31");
	nl();
}

/* the disk as it was left: the FATs, and the directory without the times and
 * the deleted files */
static void
image(void)
{
	u16 i, j;

	s("- image");
	nl();
	reset();
	call(0x1A, P(buf), 0);
	for(i = 1; i < 14; i++) {
		call(0x2F, i, 0x0101);
		if(i >= 7)
			for(j = 0; j < 512; j += 32)
				if(buf[j] == 0xE5)
					memset(buf + j, 0, 32);
				else
					memset(buf + j + 22, 0, 4);
		x2(i);
		s(" ");
		x2(sum(buf, 512));
		nl();
#ifdef DUMP
		for(j = 0; i == 7 && j < 512; j += 32) {
			xs(buf + j, 32);
			nl();
		}
#endif
	}
}

int
main(void)
{
#ifdef DUMP
	s("DUMP");
	nl();
	dump(0xF1C0, 0x01C0);
	dump(*(u16 *)0xF355, 32);
	dump(*(u16 *)(*(u16 *)0xF355 + 19) - 16, 32);
	call(0x1B, 0, 0);
	dump(0xF230, 0x20);
	dump(*(u16 *)(*(u16 *)0xF355 + 19) - 16, 32);
	dump(0xF340, 0x20);
	dump(0xFB20, 0x20);
	dump(0x0000, 0x60);
#endif
	reset();
	console();
	clock();
	disk();
	search();
	files();
	full();
	attrs();
	image();
	s("- end");
	nl();
	return 0;
}
