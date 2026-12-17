#include "tools.h"

__asm
	.text
	jp	START

	.db	13
	.ascii	"DRVINFO v1.1 - displays information about the driver and drive/device"
	.db	13, 10
	.ascii	"for all drive letters"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: DRVINFO"
	.db	13, 10
	.db	0x1A

START:
	call	CHK_MSXDOS

	xor	a
	ld	(DRVINDEX),a

/* --- Loop for all drive letters */

MAIN_LOOP:
	ld	a,(DRVINDEX)
	ld	hl,BUF_LETTER
	ld	c,_GDLI
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

/* * Skip if unassigned drive */

	ld	a,(BUF_LETTER)
	or	a
	jp	z,NEXT_DRIVE

	ld	a,(DRVINDEX)
	add	a,65
	ld	(DRIVE_MSG),a
	ld	de,DRIVEIS_MSG
	ld	c,_ZSTROUT
	call	5

	ld	a,(BUF_LETTER)
	cp	4
	jr	nz,NORDISK
	ld	de,RAMDISK_MSG
	ld	c,_ZSTROUT
	call	5
	jp	NEXT_DRIVE
NORDISK:

/* * If ghost drive, print appropriate info */

	ld	a,(BUF_LETTER)
	cp	5
	jr	nz,NOGHOST
	ld	de,GHOST_MSG
	ld	c,_ZSTROUT
	call	5
	ld	a,(BUF_LETTER+1)
	add	a,65
	ld	e,a
	ld	c,_CONOUT
	call	5
	ld	e,58
	ld	c,_CONOUT
	call	5
	ld	de,TWOCRLF
	ld	c,_ZSTROUT
	call	5
	jp	NEXT_DRIVE
NOGHOST:

/* * If mounted file, print appropriate info */

	ld	a,(BUF_LETTER)
	cp	3
	jr	nz,NOMOUNT

	ld	de,FILE_S
	ld	c,_ZSTROUT
	call	5

	ld	de,BUF_LETTER+4
	ld	c,_ZSTROUT
	call	5

	ld	a,(BUF_LETTER+1)
	add	a,65
	ld	(DRV_S),a
	ld	de,ONDRV_S
	ld	c,_ZSTROUT
	call	5

	ld	a,(BUF_LETTER+2)
	and	1
	jr	z,NO_RDONLY
	ld	de,RO_S
	ld	c,_ZSTROUT
	call	5
NO_RDONLY:

	ld	de,TWOCRLF
	ld	c,_ZSTROUT
	call	5

	ld	a,0xFF
	ld	(BUF_LETTER),a
	jp	NEXT_DRIVE

NOMOUNT:
/* * Get information about the associated driver */

	ld	ix,BUF_LETTER
	ld	d,(ix+1)
	ld	e,(ix+2)
	ld	ix,BUF_DRIVER
	ld	h,(ix)
	ld	l,(ix+1)
	or	a
	sbc	hl,de	/* Do not get info again */
	jr	z,OK_INFO	/* if it is the same driver as previous drive */

	xor	a
	ld	hl,BUF_DRIVER
	ld	c,_GDRVR
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5
OK_INFO:

/* * Print driver name and version number */

	bit	7,(ix+4)
	jr	z,IS_LEGACY

	ld	hl,BUF_DRIVER+8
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

/* * Print relative unit number or device */

	ld	ix,BUF_LETTER
	ld	a,(BUF_DRIVER+4)
	and	1
	jr	z,SHOW_REL

	ld	a,(ix+4)
	push	ix
	ld	ix,BUF_DEVNUM
	call	BYTE2ASC
	ld	(ix),0
	pop	ix
	ld	de,DEVLUN_MSG
	ld	c,_ZSTROUT
	call	5
	ld	de,BUF_DEVNUM
	ld	c,_ZSTROUT
	call	5
	ld	de,TWOCRLF
	ld	c,_ZSTROUT
	call	5
	jr	OK_DEVLUN

SHOW_REL:
	ld	a,(ix+3)
	add	a,48
	ld	(RELUNIT),a
	ld	de,RELUNIT_MSG
	ld	c,_ZSTROUT
	call	5
OK_DEVLUN:

/* * Go to the next drive */

NEXT_DRIVE:
	ld	a,(DRVINDEX)
	inc	a
	ld	(DRVINDEX),a
	cp	8
	jp	c,MAIN_LOOP

	ld	bc,_TERM
	jp	5

RAMDISK_MSG:
	.ascii	"RAM disk"
	.db	13, 10, 10, 0
GHOST_MSG:
	.ascii	"Ghost drive of "
	.db	0
DEVLUN_MSG:
	.ascii	"Device "
	.db	0
RELUNIT_MSG:
	.ascii	"Relative unit "
RELUNIT:
	.db	48, 13, 10, 10, 0
LEGACY_MSG:
	.ascii	"Legacy MSX-DOS driver"
	.db	0
DRIVEIS_MSG:
	.ascii	"Drive "
DRIVE_MSG:
	.ascii	"A: is assigned to:"
	.db	13, 10, 0
ONSLOT_S:
	.ascii	" on slot "
	.db	0
FILE_S:
	.ascii	"File "
	.db	0
ONDRV_S:
	.ascii	" on drive "
DRV_S:
	.ascii	"X:"
	.db	0
RO_S:
	.ascii	" (read only)"
	.db	0
TWOCRLF:
	.db	13, 10
CRLF:
	.db	13, 10, 0

DRVINDEX = 0x2000
BUF_DRIVER = DRVINDEX+1
BUF_DEVNUM = BUF_DRIVER+64
BUF_LETTER = BUF_DEVNUM+4
__endasm;
