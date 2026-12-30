/* A program for the test dos1-error: a file of B:, which has no disk.  First
 * with an error routine of the program (F323h), which tells what it gets
 * and gives up trying: retry, then ignore.  Then with the one of the
 * kernel: the keys are R and A, and the program ends there. */
#include <string.h>

typedef unsigned char u8;
typedef unsigned int u16;

static u8 fcb[40], tries;
static u16 vec;
u8 e_drive, e_code;

__asm
	.text
	.globl	bdos, handler
; u8 bdos(u8 fn, void *de)
bdos:
	pop	hl
	pop	bc
	pop	de
	push	de
	push	bc
	push	hl
	push	ix
	push	iy
	call	5
	pop	iy
	pop	ix
	ld	l,a
	ld	h,0
	ret
; the error routine: A = drive, C = error; C := what to do
handler:
	ld	(e_drive),a
	ld	a,c
	ld	(e_code),a
	call	answer
	ld	c,l
	ret
__endasm;
u8 bdos(u8 fn, void *de);
void handler(void);

static void
s(const char *t)
{
	while(*t)
		bdos(2, (void *)*t++);
}

static void
hex(u8 v)
{
	static const char h[] = "0123456789ABCDEF";

	bdos(2, (void *)h[v >> 4]);
	bdos(2, (void *)h[v & 15]);
}

u8
answer(void)
{
	s("drive ");
	hex(e_drive);
	s(" error ");
	hex(e_code);
	s("\r\n");
	return tries++ == 0;		/* 1 retry, 0 ignore */
}

int
main(void)
{
	u16 old = *(u16 *)0xF323;

	memcpy(fcb + 1, "X       DAT", 11);
	fcb[0] = 2;
	vec = (u16)handler;
	*(u16 *)0xF323 = (u16)&vec;
	bdos(0x23, fcb);		/* ends: the errors are ignored */
	s("tries ");
	hex(tries > 2 ? 2 : tries);
	s("\r\n");
	*(u16 *)0xF323 = old;
	bdos(0x0D, 0);
	bdos(0x0F, fcb);
	s("not here\r\n");
	return 0;
}
