#include "tools.h"

__asm
	.text
	jp	START

INFO:
	.db	13
	.ascii	"CONCLUS - Check if a file is stored across consecutive clusters"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: CONCLUS <file path>"
	.db	13, 10
	.db	0x1A
	.db	36

	.globl	main		; (the 32-bit routines of the compiler want one)
main:
START:
	call	D2TOP		; the last bytes are for lib/dos2file.c
	ld	de,-1024
	add	hl,de
	ld	sp,hl
	ld	hl,d2file
	ld	(d2hook),hl

	call	CHECK_MSXDOS_21

/* --- Get file info, terminate on any error */

	ld	hl,PARAMETERS_S
	ld	de,L_BUF
	ld	b,255
	ld	c,_GENV
	call	D2CALL

	ld	de,L_BUF
	call	REMOVE_SPACES
	ex	de,hl

	ld	a,(hl)
	or	a
	ld	de,INFO
	jp	z,PRINT_ERR_TERM	/* No filename provided? */

	ld	c,_FFIRST
	ex	de,hl
	push	de
	ld	ix,FIB
	ld	b,0
	call	D2CALL
	pop	de

	ld	b,a
	ld	c,_TERM
	jp	nz,D2CALL	/* Error searching the file? */

	ld	a,(FIB+25)
	ld	(DRIVE),a

	ld	hl,(FIB+19)	/* First cluster of the file */

/* --- Loop to check all the clusters of the file. */
/* Input: HL = Last cluster checked */

GETCLUS_LOOP:
	ex	de,hl
	ld	c,_GETCLUS
	ld	hl,L_BUF
	ld	a,(DRIVE)
	push	de
	call	D2CALL

	ld	b,a
	ld	c,_TERM
	jp	nz,D2CALL	/* Error getting cluster info? */

	ld	e,46
	ld	c,_CONOUT
	call	D2CALL

	ld	a,(L_BUF+11)
	and	8	/* Last cluster of the file? */
	ld	de,YESCON_S
	jp	nz,PRINT_TERM

	ld	de,(L_BUF+8)	/* Value of FAT entry (next cluster number) */
	pop	hl	/* Previous cluster number */
	inc	hl
	push	hl
	or	a
	sbc	hl,de
	ld	a,h
	or	l
	pop	hl
	jr	z,GETCLUS_LOOP

	ld	e,42
	ld	c,_CONOUT
	call	D2CALL
	ld	de,NOCON_S
	jp	PRINT_TERM

/* >>> Subroutines */

/* --- Remove leading spaces from string pointed by DE */
/* (returns DE pointing to first non-space) */

REMOVE_SPACES:
	ld	a,(de)
	cp	32
	ret	nz
	inc	de
	jr	REMOVE_SPACES

/* --- Check msxdos kernel and MSXDOS.SYS versions */

CHECK_MSXDOS_21:
	ld	b,0x5A
	ld	hl,0x1234
	ld	de,0xABCD
	ld	c,_DOSVER
	ld	ix,0
	call	D2CALL
	push	de
	pop	hl

	ld	de,BADKER_MSG
	ld	a,b
	cp	2
	jr	c,PRINT_ERR_TERM	/* Error if MSX-DOS 1 */

	push	ix
	pop	bc
	ld	a,b
	cp	1	/* MSXDOS_ID */
	jr	nz,PRINT_ERR_TERM	/* Not msxdos */
	ld	a,c
	cp	3
	ret	nc	/* msxdos >= 3.0 */
	cp	2
	jr	c,PRINT_ERR_TERM	/* msxdos < 2.0 */
	push	iy
	pop	bc
	ld	a,b
	or	a
	jr	z,PRINT_ERR_TERM	/* msxdos 2.0 */

	ld	de,BADSYS_MSG
	ld	a,h
	cp	2
	jr	c,PRINT_ERR_TERM	/* MSXDOS.SYS < 2.0 */
	ld	a,l
	cp	0x11
	ret	nc	/* MSXDOS>SYS > 2.11: ok */

PRINT_ERR_TERM:
	ld	b,1
PRINT_TERM:
	ld	c,_STROUT
	call	D2CALL
	ld	c,_TERM
	jp	D2CALL

BADKER_MSG:
	.ascii	"*** This program requires MSXDOS 2.1 or later"
	.db	13, 10, 36
BADSYS_MSG:
	.ascii	"*** Bad version of MSXDOS.SYS, version 2.11 or later is required"
	.db	13, 10, 36

/* >>> Strings and data */

PARAMETERS_S:
	.ascii	"PARAMETERS"
	.db	0

YESCON_S:
	.db	13, 10
	.ascii	"The file is stored across consecutive clusters :-)"
	.db	13, 10, 36

NOCON_S:
	.db	13, 10
	.ascii	"The file is NOT stored across consecutive clusters! :-("
	.db	13, 10, 36

DRIVE:
	.db	0
FIB:
	.ds	64
L_BUF:
	.ds	256
__endasm;
