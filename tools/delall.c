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
	call	CHK_MSXDOS

/* --- Get drive letter */

	ld	de,L_BUF
	ld	a,1
	call	EXTPAR
	jr	nz,FOUND_PARAMS

	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	5
	ld	b,a
	ld	c,_TERM
	jp	5
FOUND_PARAMS:

	ld	hl,L_BUF
	call	CHKLET

	push	af	/* Check that the drive actually exists */
	ld	l,a
	ld	de,L_BUF
	ld	c,_DPARM
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5
	pop	af

/* --- Show a warning message and ask for confirmation */

	push	af
	add	a,65-1
	ld	(DRIVE),a
	ld	de,WARNING_MSG
	ld	c,_ZSTROUT
	call	5

	ld	c,_CONIN
	call	5
	or	32
	cp	121
	ld	b,E_ABORT
	ld	c,_TERM
	jp	c,5

/* --- Do the disk cleaning */

	pop	bc
	ld	c,_FORMAT
	ld	a,0xFB
	ld	hl,L_BUF
	ld	de,0
	call	5

	ld	b,a
	ld	c,_TERM
	jp	5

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
__endasm;
