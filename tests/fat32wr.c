/* A program for the tests of writing to a FAT32 volume in C:.
 *   files  two files that grow in turns, writes in the middle and past the
 *          end, truncation, an FCB file, and deletion
 *   dirs   a root directory and a sub-directory that grow, and a move
 *   full   a write that fills the disk
 *   huge   C:BIG.DAT, of 4095 MB, grows up to the biggest size, and is cut
 * A line has what was tested and what is wrong with it: 0 is nothing. */
#include <stdio.h>

typedef struct Regs Regs;
struct Regs {
	unsigned af, bc, de, hl, ix;	/* A is the high byte of af */
};

static Regs r;
static unsigned char buf[4096], fib[64], fcb[37];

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


enum {
	Seek = 0x4A, Read = 0x48, Write = 0x49, Close = 0x45, Create = 0x44, Open = 0x43,
	Delete = 0x4D, Rename = 0x4E, Move = 0x4F, First = 0x40, Next = 0x41,
	FcbOpen = 0x0F, FcbClose = 0x10, FcbCreate = 0x16, SetDta = 0x1A,
	FcbWrite = 0x26, FcbRead = 0x27
};

static int bad;

static void
say(char *what)
{
	printf("%s: %d\r\n", what, bad);
	bad = 0;
}

/* the first byte of a file in the position pos: they go up to 250, and back
 * to 0, so that no two sectors are equal */
static unsigned char
first(unsigned id, unsigned long pos)
{
	return (unsigned char)((pos + id) % 251);
}

static void
fill(unsigned id, unsigned long pos, unsigned n)
{
	unsigned char *p = buf, c = first(id, pos);

	for(; n > 0; n--) {
		*p++ = c;
		if(++c == 251)
			c = 0;
	}
}

static int
differ(unsigned id, unsigned long pos, unsigned n)
{
	unsigned char *p = buf, c = first(id, pos);

	for(; n > 0; n--) {
		if(*p++ != c)
			return 1;
		if(++c == 251)
			c = 0;
	}
	return 0;
}

static unsigned
create(char *name, unsigned attr)
{
	if(call(Create, 0, attr << 8, (unsigned)name, 0))
		bad++;
	return r.bc >> 8;
}

static unsigned
open(char *name)
{
	if(call(Open, 0, 0, (unsigned)name, 0))
		bad++;
	return r.bc >> 8;
}

static void
close(unsigned h)
{
	if(call(Close, 0, h << 8, 0, 0))
		bad++;
}

static void
seek(unsigned h, unsigned long pos)
{
	if(call(Seek, 0, h << 8, (unsigned)(pos >> 16), (unsigned)pos))
		bad++;
}

/* writes n bytes in the position pos; what was written */
static unsigned
put(unsigned h, unsigned id, unsigned long pos, unsigned n)
{
	fill(id, pos, n);
	call(Write, 0, h << 8, (unsigned)buf, n);
	return r.hl;
}

/* the size of a file must be size, and its bytes in [from, to) the ones of
 * the file id */
static void
check(char *name, unsigned id, unsigned long size, unsigned long from, unsigned long to)
{
	unsigned h, n;
	unsigned long pos;

	h = open(name);
	if(call(Seek, 2, h << 8, 0, 0))
		bad++;
	if(((unsigned long)r.de << 16 | r.hl) != size)
		bad++;
	seek(h, from);
	for(pos = from; pos < to; pos += n) {
		n = to - pos > 3000 ? 3000 : (unsigned)(to - pos);
		call(Read, 0, h << 8, (unsigned)buf, n);
		if(r.hl != n) {
			bad++;
			break;
		}
		if(differ(id, pos, n))
			bad++;
	}
	close(h);
}

static void
setfcb(char *name)
{
	unsigned i;

	for(i = 0; i < sizeof fcb; i++)
		fcb[i] = 0;
	fcb[0] = 3;
	for(i = 0; i < 11; i++)
		fcb[1 + i] = name[i];
}

/* a block operation of an open FCB in records of 1 byte */
static unsigned
block(unsigned fn, unsigned long record, unsigned n)
{
	fcb[14] = 1;
	fcb[15] = 0;
	fcb[33] = (unsigned char)record;
	fcb[34] = (unsigned char)((unsigned)record >> 8);
	fcb[35] = (unsigned char)(record >> 16);
	fcb[36] = 0;
	call(SetDta, 0, 0, (unsigned)buf, 0);
	return call(fn, 0, 0, (unsigned)fcb, n);
}

static void
files(void)
{
	unsigned h1, h2, i;
	unsigned long pos;

	h1 = create("C:ONE.DAT", 0);
	h2 = create("C:TWO.DAT", 0);
	for(i = 0, pos = 0; i < 40; i++, pos += 1100)
		if(put(h1, 1, pos, 1100) != 1100 || put(h2, 2, pos, 1100) != 1100)
			bad++;
	close(h1);
	close(h2);
	check("C:ONE.DAT", 1, 44000, 0, 44000);
	check("C:TWO.DAT", 2, 44000, 0, 44000);
	say("grow");

	h1 = open("C:ONE.DAT");
	seek(h1, 10000);
	if(put(h1, 9, 10000, 3000) != 3000)
		bad++;
	seek(h1, 100000);
	if(put(h1, 1, 100000, 10) != 10)
		bad++;
	close(h1);
	check("C:ONE.DAT", 1, 100010, 0, 10000);
	check("C:ONE.DAT", 9, 100010, 10000, 13000);
	check("C:ONE.DAT", 1, 100010, 13000, 44000);
	check("C:ONE.DAT", 1, 100010, 100000, 100010);
	say("seek");

	setfcb("TWO     DAT");	/* no records: this is the new size */
	if(call(FcbOpen, 0, 0, (unsigned)fcb, 0) || block(FcbWrite, 20000, 0) ||
	   call(FcbClose, 0, 0, (unsigned)fcb, 0))
		bad++;
	check("C:TWO.DAT", 2, 20000, 0, 20000);
	say("shorten");
	h2 = open("C:TWO.DAT");
	seek(h2, 20000);
	if(put(h2, 2, 20000, 4000) != 4000)
		bad++;
	close(h2);
	check("C:TWO.DAT", 2, 24000, 0, 24000);
	say("append");
	setfcb("TWO     DAT");
	if(call(FcbOpen, 0, 0, (unsigned)fcb, 0) || block(FcbWrite, 0, 0) ||
	   call(FcbClose, 0, 0, (unsigned)fcb, 0))
		bad++;
	check("C:TWO.DAT", 2, 0, 0, 0);
	say("empty");

	setfcb("THREE   DAT");
	if(call(FcbCreate, 0, 0, (unsigned)fcb, 0))
		bad++;
	for(pos = 0; pos < 20000; pos += 1000) {
		fill(3, pos, 1000);
		if(block(FcbWrite, pos, 1000))
			bad++;
	}
	if(call(FcbClose, 0, 0, (unsigned)fcb, 0))
		bad++;
	check("C:THREE.DAT", 3, 20000, 0, 20000);
	say("fcb");

	h1 = create("C:ONE.DAT", 0);	/* over the old one */
	if(put(h1, 5, 0, 2500) != 2500)
		bad++;
	close(h1);
	check("C:ONE.DAT", 5, 2500, 0, 2500);
	if(call(Delete, 0, 0, (unsigned)"C:TWO.DAT", 0))
		bad++;
	if(call(Open, 0, 0, (unsigned)"C:TWO.DAT", 0) != 0xD7)
		bad++;
	say("delete");
}

static char insub[] = "C:\\SUB\\F00.TXT", inroot[] = "C:\\F00.TXT";

/* the name of the file i, in the root or in SUB */
static char *
nth(int sub, unsigned i)
{
	char *n = sub ? insub : inroot, *p = sub ? insub + 8 : inroot + 4;

	p[0] = (char)('0' + i / 10);
	p[1] = (char)('0' + i % 10);
	return n;
}

static unsigned
count(char *pattern)
{
	unsigned n = 0, e;

	r.ix = (unsigned)fib;
	for(e = call(First, 0, 0, (unsigned)pattern, 0); e == 0; e = call(Next, 0, 0, 0, 0))
		n++;
	if(e != 0xD7)
		bad++;
	return n;
}

static void
dirs(void)
{
	unsigned i, h, sub;

	create("C:\\SUB", 0x10);
	for(sub = 0; sub < 2; sub++)
		for(i = 0; i < 50; i++) {
			h = create(nth(sub, i), 0);
			if(put(h, i, 0, 600) != 600)
				bad++;
			close(h);
		}
	say("create");
	for(sub = 0; sub < 2; sub++)
		for(i = 0; i < 50; i++) {
			check(nth(sub, i), i, 600, 0, 600);
		}
	printf("files: %u %u\r\n", count("C:\\F*.TXT"), count("C:\\SUB\\F*.TXT"));
	say("read");
	for(i = 0; i < 50; i += 2) {
		if(call(Delete, 0, 0, (unsigned)nth(0, i), 0))
			bad++;
		if(call(Delete, 0, 0, (unsigned)nth(1, i), 0))
			bad++;
	}
	printf("files: %u %u\r\n", count("C:\\F*.TXT"), count("C:\\SUB\\F*.TXT"));
	say("delete");
	create("C:\\SUB\\DEEP", 0x10);
	h = create("C:\\SUB\\DEEP\\X.DAT", 0);
	if(put(h, 7, 0, 3000) != 3000)
		bad++;
	close(h);
	if(call(Move, 0, 0, (unsigned)"C:\\SUB\\DEEP", (unsigned)"\\"))
		bad++;
	check("C:\\DEEP\\X.DAT", 7, 3000, 0, 3000);
	if(call(Rename, 0, 0, (unsigned)"C:\\DEEP", (unsigned)"DEEPER"))
		bad++;
	check("C:\\DEEPER\\..\\DEEPER\\X.DAT", 7, 3000, 0, 3000);
	say("move");
}

static void
full(void)
{
	unsigned h, n;
	unsigned long pos;

	h = create("C:FILL.DAT", 0);
	for(pos = 0; (n = put(h, 4, pos, 4096)) == 4096; pos += n)
		;
	printf("error %x after %lu\r\n", r.af >> 8, pos + n);
	close(h);
	check("C:FILL.DAT", 4, pos + n, 0, pos + n);
	say("fill");
	h = create("C:MORE.DAT", 0);
	if(put(h, 4, 0, 4096) != 0)
		bad++;
	close(h);
	if(call(Delete, 0, 0, (unsigned)"C:FILL.DAT", 0))
		bad++;
	h = open("C:MORE.DAT");
	if(put(h, 6, 0, 4096) != 4096)
		bad++;
	close(h);
	check("C:MORE.DAT", 6, 4096, 0, 4096);
	say("again");
}

static void
huge(void)
{
	unsigned h;

	h = open("C:BIG.DAT");
	seek(h, 0xFFFF0000UL);
	if(put(h, 1, 0xFFFF0000UL, 4096) != 4096)
		bad++;
	seek(h, 0xFFFFFF00UL);
	if(put(h, 2, 0xFFFFFF00UL, 255) != 255)
		bad++;
	put(h, 2, 0xFFFFFFFFUL, 1);	/* the position is the end: too big */
	if(r.af >> 8 == 0)
		bad++;
	close(h);
	check("C:BIG.DAT", 1, 0xFFFFFFFFUL, 0xFFFF0000UL, 0xFFFF1000UL);
	check("C:BIG.DAT", 2, 0xFFFFFFFFUL, 0xFFFFFF00UL, 0xFFFFFFFFUL);
	say("grow");
	setfcb("BIG     DAT");
	h = (unsigned)call(FcbOpen, 0, 0, (unsigned)fcb, 0);
	if(h || block(FcbWrite, 70000, 0) || call(FcbClose, 0, 0, (unsigned)fcb, 0))
		bad++;
	check("C:BIG.DAT", 0, 70000, 0, 0);
	say("cut");
}

int
main(char **argv, int argc)
{
	int c = argc > 0 ? argv[0][1] | 0x20 : 0;	/* the second letter */

	if(c == 'u' && (argv[0][0] | 0x20) == 'h')
		huge();
	else if(c == 'u')
		full();
	else if((argv[0][0] | 0x20) == 'd')
		dirs();
	else
		files();
	return 0;
}
