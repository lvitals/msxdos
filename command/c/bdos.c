/* The DOS through 0005h, and the console. */
#include "sh.h"

u16 bdos_hl, bdos_de, bdos_bc;

__asm
	.text
	.globl	bdos
; u8 bdos(u8 fn, u16 de, u16 hl): every argument a word on the stack
; u8 bdos2(u8 fn, u16 de, u16 hl, u8 b): the same with B
	.globl	bdos2
bdos2:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	b,(ix+10)
	jr	bdos1
bdos:
	push	ix
	ld	ix,0
	add	ix,sp
bdos1:
	ld	c,(ix+4)
	ld	e,(ix+6)
	ld	d,(ix+7)
	ld	l,(ix+8)
	ld	h,(ix+9)
	xor	a		; A = 0: the open mode, attributes, method ...
	push	iy		; of the DOS 2 functions that take it
	call	5
	pop	iy
	ld	(bdos_hl),hl
	ld	(bdos_de),de
	ld	(bdos_bc),bc
	ld	l,a
	ld	h,0
	pop	ix
	ret
__endasm;

void
putch(char c)
{
	bdos(2, (u8)c, 0);
}

void
puts1(const char *s)
{
	while(*s)
		putch(*s++);
}

void
crlf(void)
{
	putch('\r');
	putch('\n');
}

void
putnum(u32 v, u8 width)
{
	char b[11];
	u8 n = 0;

	do {
		b[n++] = (char)('0' + v % 10);
		v /= 10;
	} while(v);
	while(width-- > n)
		putch(' ');
	while(n)
		putch(b[--n]);
}

u8
getkey(void)
{
	return bdos(8, 0, 0);
}
