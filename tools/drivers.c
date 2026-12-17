#include "tools.h"

__asm
	.text
	jp	START

	.db	13
	.ascii	"DRIVERS v1.1- displays information about the disk drivers present in the system"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: DRIVERS"
	.db	13, 10
	.db	0x1A

START:
	call	CHK_MSXDOS

	ld	a,1
	ld	(INDEX),a

/* --- Loop for all available drivers, until GDRVR returns error */

MAIN_LOOP:
	ld	a,(INDEX)
	ld	hl,L_BUF
	ld	c,_GDRVR
	call	5
	ld	b,0
	ld	c,_TERM
	jp	nz,5
	ld	ix,L_BUF

/* * Print driver name and version number */

	bit	7,(ix+4)
	jr	z,IS_LEGACY

	ld	hl,L_BUF+8
	ld	bc,32
	call	PRPAD

	ld	e,32
	ld	c,_CONOUT
	call	5
	ld	e,118
	ld	c,_CONOUT
	call	5

	ld	a,(ix+5)
	add	a,48
	ld	e,a
	ld	c,_CONOUT
	call	5	/* Main version number */

	ld	e,46
	ld	c,_CONOUT
	call	5

	ld	a,(ix+6)
	add	a,48
	ld	e,a
	ld	c,_CONOUT
	call	5	/* Secondary version number */

	ld	a,(ix+7)
	or	a
	jr	z,OK_NAME

	ld	e,46
	ld	c,_CONOUT
	call	5

	ld	a,(ix+7)
	add	a,48
	ld	e,a
	ld	c,_CONOUT
	call	5	/* Revision number, only if not zero */

	jr	OK_NAME

IS_LEGACY:
	ld	de,LEGACY_MSG
	ld	c,_ZSTROUT
	call	5
OK_NAME:

/* * Print slot number */

	ld	de,ONSLOT_S
	ld	c,_ZSTROUT
	call	5

	ld	a,(ix)
	ld	b,(ix+1)
	call	PRSLOT

	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

/* * Print number of assigned drives */

	ld	a,(ix+2)
	or	a
	jr	nz,HAS_DRIVES

	ld	de,NODRIVES_MSG
	ld	c,_ZSTROUT
	call	5
	jr	OK_PRINT_DRIVES
HAS_DRIVES:

	cp	1
	jr	nz,HAS_MANY_DRIVES
	ld	a,(ix+3)
	add	a,65
	ld	(ONEDRIVE),a
	ld	de,ONEDRIVE_MSG
	ld	c,_ZSTROUT
	call	5
	jr	OK_PRINT_DRIVES

HAS_MANY_DRIVES:
	ld	b,a
	add	a,48
	ld	(NUMDRIVES),a

	ld	a,(ix+3)
	add	a,65
	ld	c,a
	ld	(FIRSTDRIVE),a

	ld	a,b
	add	a,c
	dec	a
	ld	(LASTDRIVE),a

	ld	de,DRVASSIGN_MSG
	ld	c,_ZSTROUT
	call	5
OK_PRINT_DRIVES:

/* * Go to the next driver */

	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

	ld	hl,INDEX
	inc	(hl)
	jp	MAIN_LOOP

LEGACY_MSG:
	.ascii	"Legacy MSX-DOS driver"
	.db	0
ONSLOT_S:
	.ascii	" on slot "
	.db	0
NODRIVES_MSG:
	.ascii	"No drives assigned at boot time"
	.db	13, 10, 0
ONEDRIVE_MSG:
	.ascii	"Drives assigned at boot time: 1, "
ONEDRIVE:
	.ascii	"A:"
	.db	13, 10, 0
DRVASSIGN_MSG:
	.ascii	"Drives assigned at boot time: "
NUMDRIVES:
	.ascii	"0, from "
FIRSTDRIVE:
	.ascii	"A: to "
LASTDRIVE:
	.ascii	"Z:"
CRLF:
	.db	13, 10, 0

INDEX:
	.db	0
L_BUF:
__endasm;
