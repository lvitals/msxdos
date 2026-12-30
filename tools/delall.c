#include "tools.h"

__asm
	.text
	jp	START

	.db	13
USAGE_S:
	.ascii	"DELALL - Deletes all the data in a drive"
	.db	13, 10
	.db	13, 10
	.ascii	"Deletes all files and directories in the specified drive, leaving the media"
	.db	13, 10
	.ascii	"completely empty. Deletion is done by cleaning the FAT and root directory"
	.db	13, 10
	.ascii	"areas of the media, therefore there is no way to undo the operation."
	.db	13, 10
	.ascii	"Use with care."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: DELALL <drive letter>:"
	.db	13, 10
	.db	0x1A
	.db	0

START:
	call	D2TOP	/* the stack below the sector buffer */
	ld	sp,hl
	ld	a,(0xF313)	/* A DOS 1 kernel: lib/dos2on1.c, and */
	or	a	/* lib/dos2fmt.c, do what is needed. */
	ld	hl,d2format
	ld	(d2hook),hl
	call	nz,CHK_MSXDOS

/* --- Get drive letter */

	ld	de,L_BUF
	ld	a,1
	call	EXTPAR
	jr	nz,FOUND_PARAMS

	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	D2CALL
	ld	b,a
	ld	c,_TERM
	jp	D2CALL
FOUND_PARAMS:

	ld	a,(0xF313)
	or	a
	ld	hl,L_BUF
	jr	z,LETTER1
	call	CHKLET
	jr	LETTER
LETTER1:	/* (CHKLET ends the program itself) */
	ld	a,(hl)
	and	0xDF
	sub	65-1
	inc	hl
	ld	b,a
	ld	a,(hl)
	cp	58
	ld	a,b
	jr	z,LETTER
	ld	b,E_IDRV
	ld	c,_TERM
	jp	D2CALL
LETTER:

	push	af	/* Check that the drive actually exists */
	ld	l,a
	ld	de,L_BUF
	ld	c,_DPARM
	call	D2CALL
	ld	b,a
	ld	c,_TERM
	jp	nz,D2CALL
	pop	af

/* --- Show a warning message and ask for confirmation */

	push	af
	add	a,65-1
	ld	(DRIVE),a
	ld	de,WARNING_MSG
	ld	c,_ZSTROUT
	call	D2CALL

	ld	c,_CONIN
	call	D2CALL
	or	32
	cp	121
	ld	b,E_ABORT
	ld	c,_TERM
	jp	c,D2CALL

/* --- Do the disk cleaning */

	pop	bc
	ld	c,_FORMAT
	ld	a,0xFB
	ld	hl,L_BUF
	ld	de,0
	call	D2CALL

	ld	b,a
	ld	c,_TERM
	jp	D2CALL

WARNING_MSG:
	.db	13, 10
	.ascii	"WARNING!!"
	.db	13, 10
	.db	13, 10
	.ascii	"ALL data on drive "
DRIVE:
	.ascii	"X: will be permanently deleted."
	.db	13, 10
	.ascii	"There is no way to undo this operation."
	.db	13, 10
	.db	13, 10
	.ascii	"Are you sure? (y/n) "
	.db	0

L_BUF:
	.ds	128
__endasm;
