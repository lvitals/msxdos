/* A program for the test open-file: OPEN.DAT, open, cannot be created again,
 * deleted or renamed.  Each call comes with its error: CA is "File is
 * already in use", 00 none. */
#include <stdio.h>

typedef struct Regs Regs;
struct Regs {
	unsigned af, bc, de, hl, ix;	/* A is the high byte of af */
};

static Regs r;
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


static unsigned char fib[64], newfib[64];
static char name[] = "OPEN.DAT";

static void
call(char *what, unsigned fn, unsigned b, void *de, void *hl, void *ix)
{
	r.af = fn == 0x43;	/* _OPEN: not write */
	r.af <<= 8;
	r.bc = b << 8;
	r.de = (unsigned)de;
	r.hl = (unsigned)hl;
	r.ix = (unsigned)ix;
	dos(&r, fn);
	printf("%s %c%c, ", what, "0123456789ABCDEF"[(r.af >> 12) & 15],
	    "0123456789ABCDEF"[(r.af >> 8) & 15]);
}

int
main(void)
{
	unsigned handle;

	call("open", 0x43, 0, name, 0, 0);
	handle = r.bc >> 8;
	call("create", 0x44, 0, name, 0, 0);
	call("delete", 0x4D, 0, name, 0, 0);
	call("rename", 0x4E, 0, name, "OTHER.DAT", 0);
	call("find first", 0x40, 0, name, name, fib);
	call("delete the FIB", 0x4D, 0, fib, 0, 0);
	call("find new", 0x42, 0, name, "", newfib);
	call("close", 0x45, handle, 0, 0, 0);
	call("rename", 0x4E, 0, name, "OTHER.DAT", 0);
	call("delete", 0x4D, 0, "OTHER.DAT", 0, 0);
	printf("\r\n");
	return 0;
}
