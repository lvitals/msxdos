/* The start of a tool written in C, at 0100h: clear the variables that
 * start at zero, split the command line and call
 *	int main(char **argv, int argc);
 * with the words of the line (the name of the program is not one of
 * them). The value main returns is the error code the program ends with.
 * This object is the first of the link. */
#include "dos_functions.h"

enum { MaxArgs = 40 };

extern int main(char **argv, int argc);

static char *args[MaxArgs];

__asm
	.text
	.globl	__start
__start:
	ld	hl,__load_end	; the end of the file: the first of them
	ld	de,__end
clear:
	ld	a,l
	cp	e
	jr	nz,clear1
	ld	a,h
	cp	d
	jr	z,cleared
clear1:
	ld	(hl),0
	inc	hl
	jr	clear
cleared:
	ld	a,(0xF313)	; on a DOS 1 kernel, the last 1536 bytes are for
	or	a		; the sectors of tools/lib/dos2on1.c and
	jr	nz,start1	; dos2file.c
	ld	hl,-1536
	add	hl,sp
	ld	sp,hl
start1:
	call	cstart
	ld	a,(0xF313)	; the version of the kernel: 0 is a DOS 1 one,
	or	a	; which has no function to end with an error
	jr	nz,start2	; code: only tools/lib/dos2on1.c knows it
	ld	b,l
	ld	c,_TERM
	ld	hl,(dosentry)
	ld	a,h
	or	a
	jp	z,0
	jp	(hl)
start2:
	ld	de,(6)	; the DOS entry that goes straight to the kernel
	ld	a,e	; (F37Dh): MSXDOS.SYS is only loading programs,
	cp	0x7D	; and the way out is its warm start
	jr	nz,term
	ld	a,d
	cp	0xF3
	jp	z,0
term:
	ld	b,l	; the error code
	ld	c,_TERM
	jp	5
__endasm;

int
cstart(void)
{
	char *p = (char *)0x81;
	int n = 0;

	p[*(unsigned char *)0x80] = 0;
	for(;;) {
		while(*p == ' ')
			p++;
		if(*p == 0 || n == MaxArgs)
			break;
		args[n++] = p;
		while(*p != 0 && *p != ' ')
			p++;
		if(*p != 0)
			*p++ = 0;
	}
	return main(args, n);
}
