#include "tools.h"

__asm
	.text
	jp	START

	.db	13
	.ascii	"RALLOC - Enable or disable the reduced allocation information mode for a drive"
	.db	13, 10
	.db	13, 10
	.ascii	"When the reduced allocation information mode for a drive is enabled,"
	.db	13, 10
	.ascii	"MSX-DOS function ALLOC will return the total and/or free space information"
	.db	13, 10
	.ascii	"for that drive reduced if necessary, so that the sector count fits in 16 bits"
	.db	13, 10
	.ascii	"(that is, the space information returned will be smaller than 32MB)."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: RALLOC [<drive letter>: ON|OFF]"
	.db	13, 10
	.db	0x1A

START:
	call	CHK_MSXDOS

	ld	de,L_BUF
	ld	a,1
	call	EXTPAR
	jr	c,DO_GET

/* --- Set value */

/* * Get drive letter as a bit mask */
/* (1=A, 10b=B, 100b=C ...) */

	ld	hl,L_BUF
	call	CHKLET_NOTERM
	cp	E_IPARM
	ld	b,a
	jp	z,DO_TERM
	dec	a
	ld	b,a
	ld	a,1
	jr	z,LET_OK
LET_LOOP:
	rlca
	djnz	LET_LOOP
LET_OK:
	push	af

/* * Get ON/OFF switch */

	ld	a,2
	ld	hl,L_BUF
	call	EXTPAR
	ld	b,E_NOPAR
	jp	c,DO_TERM

	ld	hl,L_BUF
	call	CHKONOFF
	push	af

/* * Get current RALLOC vector */

	xor	a
	ld	c,_RALLOC
	call	5
	ld	b,a
	jp	nz,DO_TERM

	pop	af	/* A=0 for OFF, FFh for ON */
	pop	bc	/* B=Drive letter mask */
	or	a
	jr	z,DO_OFF

/* * Set ON */

	ld	a,l	/* L=Current mask */
	or	b
	jr	DO_SET

/* * Set OFF */

DO_OFF:
	ld	a,b
	cpl
	and	l

/* * Write new vector */

DO_SET:
	ld	l,a
	ld	a,1
	ld	c,_RALLOC
	call	5
	ld	b,a
	jp	nz,DO_TERM

/* --- Get current vector and print it */

DO_GET:
	xor	a
	ld	c,_RALLOC
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

	ld	a,l
	or	a
	jr	nz,DO_PRINT

/* * No drives in RALLOC mode */

	ld	de,NORALLOC_MSG
	ld	c,_ZSTROUT
	call	5
	ld	b,a
	ld	c,_TERM
	jp	5
DO_PRINT:

/* * There are drives in RALLOC mode: print them */

	push	hl
	ld	de,RALLOC_MSG
	ld	c,_ZSTROUT
	call	5
	pop	hl

	ld	b,8
	ld	h,65
PRINT_LOOP:
	rr	l
	jr	nc,PRINT_NEXT

	push	hl
	push	bc
	ld	a,h
	ld	(DRIVE_MSG),a
	ld	de,DRIVE_MSG
	ld	c,_ZSTROUT
	call	5
	pop	bc
	pop	hl

PRINT_NEXT:
	inc	h
	djnz	PRINT_LOOP

	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

	ld	b,a
	ld	c,_TERM
	jp	5

DO_TERM:
	ld	a,b
	or	a
	ld	c,_TERM
	jp	z,5

	push	bc
	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	5
	pop	bc
	ld	c,_TERM
	jp	5

USAGE_S:
	.ascii	"Usage: RALLOC [<drive letter>: ON|OFF]"
	.db	13, 10
	.db	13, 10
	.ascii	"TYPE RALLOC.COM for more details."
	.db	13, 10
	.db	0

NORALLOC_MSG:
	.ascii	"There are no drives in reduced allocation information mode."
CRLF:
	.db	13, 10, 0

RALLOC_MSG:
	.ascii	"The following drives are in reduced allocation information mode:"
	.db	13, 10, 0
DRIVE_MSG:
	.ascii	"A: "
	.db	0

L_BUF:
__endasm;
