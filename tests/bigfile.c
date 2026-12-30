/* A program for the test big-file: C:BIG.DAT has more than 2 GB in
 * clusters of 64 KB, so more than 32768 of them.  Each line is a call and
 * what it gave: its error, and a size or a position in the file. */
#include <stdio.h>

typedef struct Regs Regs;
struct Regs {
	unsigned af, bc, de, hl;	/* A is the high byte of af */
};

static Regs r;
static unsigned char handle;
static char buf[16];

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
	ld	a,(ix+1)
	ld	b,(ix+3)
	ld	e,(ix+4)
	ld	d,(ix+5)
	ld	l,(ix+6)
	ld	h,(ix+7)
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
__endasm;
void dos(Regs *, unsigned);

/* n hexadecimal digits of v */
static void
hex(unsigned v, int n)
{
	while(n-- > 0)
		printf("%c", "0123456789ABCDEF"[(v >> (n * 4)) & 15]);
}

static void
seek(unsigned method, unsigned hi, unsigned lo)
{
	r.af = method << 8;
	r.bc = handle << 8;
	r.de = hi;
	r.hl = lo;
	dos(&r, 0x4A);
}

static void
size(void)
{
	seek(2, 0, 0);
	printf(" size ");
	hex(r.de, 4);
	hex(r.hl, 4);
	printf("\r\n");
}

/* read (48h) or write (49h) n bytes at hi:lo */
static void
rw(unsigned fn, unsigned hi, unsigned lo, unsigned n)
{
	seek(0, hi, lo);
	r.bc = handle << 8;
	r.de = (unsigned)buf;
	r.hl = n;
	dos(&r, fn);
	printf("%s ", fn == 0x48 ? "R" : "W");
	hex(hi, 4);
	hex(lo, 4);
	printf(": ");
	hex(r.af >> 8, 2);
	printf(" %u", r.hl);
	size();
}

static void
getclus(unsigned c)
{
	static unsigned char info[16];

	r.af = 3 << 8;
	r.de = c;
	r.hl = (unsigned)info;
	dos(&r, 0x7E);
	printf("cluster ");
	hex(c, 4);
	printf(": ");
	hex(r.af >> 8, 2);
	printf(" next ");
	hex(info[9], 2);
	hex(info[8], 2);
	printf("\r\n");
}

int
main(char **argv, int argc)
{
	int i;

	r.af = 0;
	r.de = (unsigned)"C:BIG.DAT";
	dos(&r, 0x43);
	handle = r.bc >> 8;
	printf("open: ");
	hex(r.af >> 8, 2);
	size();
	getclus(1);
	getclus(2);
	getclus(0x8001);
	getclus(0x8002);
	getclus(0x9000);
	rw(0x48, 0x7FFF, 0xFFF8, 16);	/* across 2 GB */
	for(i = 0; i < 16; i++)
		buf[i] = 'A' + i;
	rw(0x49, 0x7FFF, 0xFFF8, 16);
	rw(0x49, 0x9000, 0, 16);
	for(i = 0; i < 16; i++)
		buf[i] = 0;
	rw(0x48, 0x7FFF, 0xFFF8, 16);
	printf("%c%c\r\n", buf[0], buf[15]);
	rw(0x48, 0xA27F, 0xFFF8, 16);	/* the last 8 bytes */
	rw(0x49, 0xA27F, 0xFFF8, 16);	/* 8 more than the file */
	rw(0x49, 0x9FFF, 0, 0);		/* no bytes: it stays */
	rw(0x49, 0xFFFF, 0xFFF8, 16);	/* past 4 GB */
	r.bc = handle << 8;
	dos(&r, 0x45);
	printf("close: ");
	hex(r.af >> 8, 2);
	printf("\r\n");
	return 0;
}
