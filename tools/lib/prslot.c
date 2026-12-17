#include "tools.h"

__asm
	.globl	PRSLOT
	.text
/* Print a slot+segment number */
/* The output will be <slot>[-<subslot>][:<segment>] */

/* Input: A = Slot number, B = Segment number */
/* Modifies: AF, BC, DE, HL */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

PRSLOT:
	push	bc
	push	af
	and	3
	add	a,48
	ld	e,a
	ld	c,_CONOUT
	call	BDOS	/* Print main slot number */

	pop	af
	bit	7,a
	jr	z,DO_PRINT_SEGMENT
	rrca
	rrca
	and	3
	add	a,48
	ld	e,a
	push	de
	ld	e,45
	ld	c,_CONOUT
	call	BDOS
	pop	de
	ld	c,_CONOUT
	call	BDOS	/* Print sub-slot number */

DO_PRINT_SEGMENT:
	pop	bc
	ld	a,b
	cp	0xFF
	ret	z

	push	ix
	ld	ix,PRSLOT_BUF+1
	call	BYTE2ASC
	ld	(ix),0
	pop	ix
	ld	de,PRSLOT_BUF
	ld	c,_ZSTROUT
	jp	BDOS

PRSLOT_BUF:
	.ascii	":000"
	.db	0
__endasm;
