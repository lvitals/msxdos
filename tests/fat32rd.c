/* A program for the tests fat32-read and fat32-big: what the kernel reads
 * from a FAT32 volume in C:.  With no argument the files of C: (NEAR) and of
 * C:HIGH, whose clusters are above FFFFh, are compared with the same one in
 * A:, read in every way; with "big" the position that mkdsk writes in every
 * 16 MB of C:BIG.BIN is looked for, and "far" is for a volume of more than
 * 8 GB.  A line is what a call gave, in
 * hexadecimal, its error first. */
#include <stdio.h>

typedef struct Regs Regs;
struct Regs {
	unsigned af, bc, de, hl, ix;	/* A is the high byte of af */
};

static Regs r;
static unsigned char buf[2048], ref[2048], fib[64], fib2[64], info[32], fcb[37];

__asm
	.text
	.globl	dos
; void dos(Regs *r, unsigned fn)
dos:
	pop	hl
	pop	de
	pop	bc
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	push	de
	push	de
	pop	ix
	ld	a,(ix+8)
	ld	(ixval),a
	ld	a,(ix+9)
	ld	(ixval+1),a
	ld	a,(ix+1)
	ld	b,(ix+3)
	ld	e,(ix+4)
	ld	d,(ix+5)
	ld	l,(ix+6)
	ld	h,(ix+7)
	ld	ix,(ixval)
	call	5
	pop	ix
	ld	(ix+1),a
	ld	(ix+2),c
	ld	(ix+3),b
	ld	(ix+4),e
	ld	(ix+5),d
	ld	(ix+6),l
	ld	(ix+7),h
	pop	iy
	pop	ix
	ret
ixval:
	.dw	0
__endasm;
void dos(Regs *, unsigned);

static void
hex(unsigned v, int n)
{
	while(n-- > 0)
		printf("%c", "0123456789ABCDEF"[(v >> (n * 4)) & 15]);
}

/* the n bytes at p, the last one first */
static void
num(unsigned char *p, int n)
{
	printf(" ");
	while(n-- > 0)
		hex(p[n], 2);
}

static unsigned
call(unsigned fn, unsigned a, unsigned bc, unsigned de, unsigned hl)
{
	r.af = a << 8;
	r.bc = bc;
	r.de = de;
	r.hl = hl;
	dos(&r, fn);
	return r.af >> 8;
}

static void
nl(void)
{
	printf("\r\n");
}

static int
differ(unsigned char *a, unsigned char *b, unsigned n)
{
	while(n-- > 0)
		if(*a++ != *b++)
			return 1;
	return 0;
}

static unsigned
open(char *name)
{
	if(call(0x43, 0, 0, (unsigned)name, 0))
		return 0xFF;
	return r.bc >> 8;
}

/* read name in blocks of n bytes, and compare it with the file of A: */
static void
compare(char *name, char *with, unsigned n)
{
	unsigned a, c, k, bad = 0, blocks = 0;

	a = open(with);
	c = open(name);
	for(;;) {
		call(0x48, 0, a << 8, (unsigned)ref, n);
		k = r.hl;
		call(0x48, 0, c << 8, (unsigned)buf, n);
		if(r.hl != k || differ(ref, buf, k))
			bad++;
		if(k == 0)
			break;
		blocks++;
	}
	call(0x45, 0, a << 8, 0, 0);
	call(0x45, 0, c << 8, 0, 0);
	printf("%s: %s\r\n", name, bad != 0 ? "BAD" : blocks > 2 ? "same" : "short");
}

static void
setfcb(int drive)
{
	int i;

	for(i = 0; i < 37; i++)
		fcb[i] = i > 0 && i < 12 ? "xREADME  MD "[i] : 0;
	fcb[0] = drive;
}

/* the same with the functions of the FCB, in the current directory of C: */
static void
compfcb(int block)
{
	static unsigned char fcba[37];
	unsigned a, k, bad = 0, n = 0;
	int i;

	setfcb(1);
	call(0x0F, 0, 0, (unsigned)fcb, 0);
	for(i = 0; i < 37; i++)
		fcba[i] = fcb[i];
	setfcb(3);
	call(0x0F, 0, 0, (unsigned)fcb, 0);
	printf("fcb open %u", r.hl);
	num(fcb + 24, 2);
	num(fcb + 26, 4);
	num(fcb + 30, 2);
	fcba[14] = fcb[14] = block & 255;	/* record size */
	fcba[15] = fcb[15] = block >> 8;
	for(;;) {
		for(k = 0; k < 1000; k++)
			ref[k] = buf[k] = 0;
		call(0x1A, 0, 0, (unsigned)ref, 0);
		a = block ? call(0x27, 0, 0, (unsigned)fcba, 1) : call(0x14, 0, 0, (unsigned)fcba, 0);
		if(block)
			a = r.hl;
		call(0x1A, 0, 0, (unsigned)buf, 0);
		k = block ? call(0x27, 0, 0, (unsigned)fcb, 1) : call(0x14, 0, 0, (unsigned)fcb, 0);
		if(block)
			k = r.hl;
		if(a != k || differ(ref, buf, block ? block : 128))
			bad++;
		n++;
		if(block ? a == 0 : a != 0)
			break;
		if(n > 2000)
			break;
	}
	printf(" %s\r\n", bad ? "BAD" : n > 5 && n < 2000 ? "same" : "short");
}

static void
find(char *what, char *in, unsigned char *f)
{
	r.ix = (unsigned)f;
	printf("find %s: ", in ? in : what);
	hex(in ? call(0x40, 0, 0x1000, (unsigned)what, (unsigned)in)
	       : call(0x40, 0, 0x1000, (unsigned)what, 0), 2);
	printf(" %s", f + 1);
	num(f + 19, 2);
	num(f + 56, 4);
	nl();
}

static void
getclus(unsigned drive, unsigned hi, unsigned lo)
{
	info[12] = hi;
	info[13] = hi >> 8;
	printf("clus ");
	hex(call(0x7E, drive, 0, lo, (unsigned)info), 2);
	if(r.af >> 8 == 0) {
		num(info + 14, 2);
		num(info, 2);
		num(info + 2, 2);
		num(info + 4, 4);
		num(info + 12, 2);
		num(info + 8, 2);
		num(info + 11, 1);
	}
	nl();
}

static void
volume(void)
{
	printf("dparm ");
	hex(call(0x31, 0, 0, (unsigned)info, 3), 2);
	num(info + 3, 1);
	num(info + 7, 2);
	num(info + 13, 2);
	num(info + 15, 2);
	num(info + 17, 2);
	num(info + 24, 4);
	num(info + 28, 1);
	printf("\r\nalloc ");
	hex(call(0x1B, 0, 0, 3, 0), 2);
	printf(" %u %u %u\r\n", r.bc & 255, r.de, r.hl);
}

/* read 4 bytes at the position n * 16 MB */
static int
mark(unsigned h, unsigned n)
{
	call(0x4A, 0, h << 8, n << 8, 0);
	if(call(0x48, 0, h << 8, (unsigned)buf, 4))
		return 1;
	return buf[0] != 0 || buf[1] != 0 || buf[2] != 0 || buf[3] != n;
}

static void
big(void)
{
	static unsigned char where[3] = { 131, 2, 128 };
	unsigned h, n, bad = 0;

	h = open("C:\\BIG.BIN");
	for(n = 0; n < 132; n++)
		bad += mark(h, n);
	printf("forward: %u bad\r\n", bad);
	bad = 0;
	for(n = 0; n < 3; n++)
		bad += mark(h, where[n]);
	printf("about: %u bad\r\n", bad);
	printf("past the end: %d\r\n", mark(h, 132));
	call(0x4A, 2, h << 8, 0, 0);
	printf("size ");
	hex(r.de, 4);
	hex(r.hl, 4);
	/* 4 bytes across 2 GB: 0, 0 and the first two of 80000000h */
	call(0x4A, 0, h << 8, 0x7FFF, 0xFFFE);
	printf(" read %u", call(0x48, 0, h << 8, (unsigned)buf, 1024));
	printf(" %u %u %u\r\n", r.hl, buf[4], buf[5]);
}

/* a volume of more than 8 GB: the sector of C:\FAR, read by its number (of
 * more than 24 bits) and written back, which must fail */
static void
far(void)
{
	unsigned lo, hi;

	find("C:\\FAR", 0, fib);
	getclus(0x83, fib[58] | fib[59] << 8, fib[56] | fib[57] << 8);
	lo = info[4] | info[5] << 8;
	hi = info[6] | info[7] << 8;
	call(0x1A, 0, 0, (unsigned)buf, 0);
	printf("rddrv ");
	hex(call(0x73, 2, 1 << 8, lo, hi), 2);
	printf(" %c%c %c%c%c\r\nwrdrv ", buf[0], buf[1], buf[32], buf[33], buf[34]);
	hex(call(0x74, 2, 1 << 8, lo, hi), 2);
	nl();
}

int
main(char **argv, int argc)
{
	volume();
	if(argc > 0) {
		if(argv[0][0] == 'f' || argv[0][0] == 'F')
			far();
		else
			big();
		return 0;
	}
	getclus(3, 2, 2);
	find("C:\\HIGH", 0, fib);
	if(fib[56] | fib[57] | fib[58]) {
		getclus(0x83, fib[58] | fib[59] << 8, fib[56] | fib[57] << 8);
		find((char *)fib, "README.MD", fib2);
		getclus(0x83, fib2[58] | fib2[59] << 8, fib2[56] | fib2[57] << 8);
	}
	getclus(0x83, 0x7F, 0);
	compare("C:\\NEAR.MD", "A:README.MD", 2048);
	compare("C:\\HIGH\\README.MD", "A:README.MD", 700);
	compare("C:\\HIGH\\COMMAND.COM", "A:COMMAND.COM", 2048);
	printf("chdir ");
	hex(call(0x5A, 0, 0, (unsigned)"C:\\HIGH", 0), 2);
	hex(call(0x59, 0, 3 << 8, (unsigned)buf, 0), 2);
	printf(" %s\r\n", buf);
	compare("C:README.MD", "A:README.MD", 512);
	compfcb(0);
	compfcb(1000);
	return 0;
}
