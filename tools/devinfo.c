#include "tools.h"

__asm
	.globl	GET_INFO_4, GOT_DEV_INFO
	.text
DEVINFO_STRLEN = 64

	jp	START

	.db	13
USAGE_S:
	.ascii	"DEVINFO v1.3 - displays information about the devices handled by a disk driver"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: DEVINFO <slot>[-<subslot>][:<segment>]|0"
	.db	13, 10
	.db	13, 10
	.ascii	"If 0 is specified, the primary disk controller slot is assumed"
	.db	13, 10
	.db	13, 10
	.db	0x1A
	.db	0

START:
	call	CHK_MSXDOS

/* --- Get slot, subslot, segment */

	ld	de,BUF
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

	ld	hl,BUF
	call	GETSLOT
	or	a
	jr	nz,NO_PRIMARY
	ld	a,(0xF348)
NO_PRIMARY:
	ld	(SLOT),a
	ld	a,b
	ld	(SEGMENT),a

/* --- Check that the driver exists and is a msxdos driver */

/* ld	a,(SEGMENT) */
	ld	e,a
	ld	a,(SLOT)
	ld	d,a
	xor	a
	ld	hl,BUF_INFO
	ld	c,_GDRVR
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

	ld	a,(BUF_INFO+4)
	and	128
	cp	128
	ld	b,E_IDRVR
	ld	c,_TERM
	jp	nz,5

/* --- Loop for all devices */

	ld	iy,BUF_REG
	ld	(iy+1),DEVICE_QUERY_GET_STRING
	ld	(iy+2),1	/* Device number */
	ld	(iy+5),255	/* Buffer size */
	ld	hl,BUF_INFO
	ld	(iy+6),l
	ld	(iy+7),h

DEV_LOOP:

	ld	iy,BUF_REG

/* * Get and display manufacturer name */

GET_INFO_1:
	ld	(iy+3),DEVICE_QUERY_STR_MANUFACTURER
	call	CALL_DEV_QUERY
	push	ix
	pop	af
	cp	DRIVER_RESULT_INVALID_DEVICE
	jp	z,DEV_LOOP_NEXT2

	push	af
	ld	a,(iy+2)
	ld	ix,BUF_NUMBER
	call	BYTE2ASC
	ld	(ix),0
	ld	de,DEV_MSG
	ld	c,_ZSTROUT
	call	5
	ld	de,BUF_NUMBER
	ld	c,_ZSTROUT
	call	5
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5
	pop	af

	or	a
	jr	nz,GET_INFO_2

	ld	de,MANUF_MSG
	ld	c,_ZSTROUT
	call	5
	ld	hl,BUF_INFO
	ld	bc,DEVINFO_STRLEN
	call	PRPAD
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

/* * Get and display device name */

GET_INFO_2:
	ld	(iy+3),DEVICE_QUERY_STR_DEVICE_NAME
	call	CALL_DEV_QUERY
	push	ix
	pop	af
	or	a
	jr	nz,GET_INFO_3

	ld	de,NAME_MSG
	ld	c,_ZSTROUT
	call	5
	ld	hl,BUF_INFO
	ld	bc,DEVINFO_STRLEN
	call	PRPAD
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

/* * Get and display medium name */
/* (only available when the driver can retrieve it from the medium itself) */

GET_INFO_3:
	ld	(iy+3),DEVICE_QUERY_STR_MEDIUM_NAME
	call	CALL_DEV_QUERY
	push	ix
	pop	af
	or	a
	jr	nz,GET_INFO_4

	ld	de,MEDIUM_MSG
	ld	c,_ZSTROUT
	call	5
	ld	hl,BUF_INFO
	ld	bc,DEVINFO_STRLEN
	call	PRPAD
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

/* * Get and display serial number */

GET_INFO_4:
	ld	(iy+3),DEVICE_QUERY_STR_SERIAL_NUMBER
	call	CALL_DEV_QUERY
	push	ix
	pop	af
	or	a
	jr	nz,GET_INFO_5

	ld	de,SERIAL_MSG
	ld	c,_ZSTROUT
	call	5

	ld	de,BUF_INFO
	ld	c,_ZSTROUT
	call	5
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5
GET_INFO_5:

/* --- Get and display device parameters */

	ld	a,(iy+2)
	ld	iy,BUF_REG2
	ld	(iy+2),a
	ld	(iy+1),DEVICE_QUERY_GET_PARAMS
	ld	hl,BUF_INFO
	ld	(iy+6),l
	ld	(iy+7),h

	ld	de,DRIVER_DEVICE_QUERY_ENTRY
	ld	hl,BUF_REG2
	call	CALL_DRIVER
	push	ix
	pop	af
	or	a
	jr	z,GOT_DEV_INFO
	cp	DRIVER_RESULT_NOT_IMPLEMENTED
	jr	z,DEFAULT_DEV_INFO
	jp	DEV_LOOP_NEXT

DEFAULT_DEV_INFO:
	ld	hl,BUF_INFO
	push	hl
	pop	de
	ld	(hl),0
	ld	bc,12-1
	ldir

GOT_DEV_INFO:

/* * Check if device is available */

	ld	iy,BUF_REG
	ld	a,(iy+2)
	ld	iy,BUF_REG2
	ld	(iy+2),a
	ld	(iy+1),DEVICE_QUERY_GET_AVAILABILITY
	ld	hl,BUF_REG2
	ld	de,DRIVER_DEVICE_QUERY_ENTRY
	call	CALL_DRIVER
	push	ix
	pop	af
	or	a
	jr	z,GOT_DEVICE_AVAILABILITY
	cp	DRIVER_RESULT_NOT_IMPLEMENTED
	ld	b,1
	jr	z,GOT_DEVICE_AVAILABILITY
	jp	DEV_LOOP_NEXT

GOT_DEVICE_AVAILABILITY:
	ld	a,b
	ld	(BUF_DEV_IS_ONLINE),a

/* * Device type */

	ld	a,(BUF_INFO)
	ld	de,BLOCK_MSG
	or	a
	jr	z,OK_DEV_TYPE
	ld	de,CDROM_MSG
	dec	a
	jr	z,OK_DEV_TYPE
	ld	de,UNKNOWN_MSG
OK_DEV_TYPE:
	ld	c,_ZSTROUT
	call	5

/* * Device capacity, if device is online and it's a block device with 512 byte sectors */

	ld	a,(BUF_DEV_IS_ONLINE)
	or	a
	jr	nz,DEVICE_IS_ONLINE

	ld	de,OFFLINE_MSG
	ld	c,_ZSTROUT
	call	5
	jp	NO_CAPACITY

DEVICE_IS_ONLINE:
	ld	a,(BUF_INFO)
	or	a
	jp	nz,NO_CAPACITY
	ld	hl,(BUF_INFO+1)
	ld	de,512
	or	a
	sbc	hl,de
	jp	nz,NO_CAPACITY

	ld	ix,BUF_INFO+3
	ld	a,(ix)	/* Total sectors = 0 means the capacity is */
	or	(ix+1)	/* unknown/not available (e.g. floppy drives), */
	or	(ix+2)	/* so skip printing it altogether. */
	or	(ix+3)
	jp	z,NO_CAPACITY
	ld	e,(ix)
	ld	d,(ix+1)
	ld	l,(ix+2)
	ld	h,(ix+3)
	srl	h	/* HLDE=Capacity in KB */
	rr	l
	rr	d
	rr	e

	ld	a,h
	or	l
	jr	nz,DIVIDE1
	push	de
	ex	de,hl
	ld	bc,10240
	or	a
	sbc	hl,bc
	pop	de
	ld	hl,0
	jr	c,DISPLAY

DIVIDE1:
	ld	e,d	/* Divide by 1024 to obtain MB */
	ld	d,l
	ld	l,h
	srl	l
	rr	d
	rr	e
	srl	l
	rr	d
	rr	e
	ld	a,77
	ld	(CAPAUNIT),a

	ld	a,l
	or	a
	jr	nz,DIVIDE2
	push	de
	ex	de,hl
	ld	bc,10240
	or	a
	sbc	hl,bc
	pop	de
	ld	hl,0
	jr	c,DISPLAY

DIVIDE2:
	ld	e,d	/* Divide by 1024 to obtain GB */
	ld	d,l
	srl	d
	rr	e
	srl	d
	rr	e
	ld	a,71
	ld	(CAPAUNIT),a

DISPLAY:
	ex	de,hl
	ld	de,CAPACITY_MSG+2
	call	Num2Dec
	ld	a,(CAPAUNIT)
	ld	(de),a
	inc	de
	ld	a,66
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ld	de,CAPACITY_MSG
	ld	c,_ZSTROUT
	call	5
NO_CAPACITY:

/* * Device flags */

	ld	ix,BUF_INFO+7
	bit	0,(ix)
	ld	de,FIXED_MSG
	jr	z,DO_REMFIXED
	ld	de,REMOVABLE_MSG
DO_REMFIXED:
	ld	c,_ZSTROUT
	call	5

	bit	1,(ix)
	jr	z,NO_READONLY
	ld	de,READONLY_MSG
	ld	c,_ZSTROUT
	call	5
NO_READONLY:

	bit	2,(ix)
	jr	z,NO_FLOPPY
	ld	de,FLOPPY_MSG
	ld	c,_ZSTROUT
	call	5
NO_FLOPPY:

/* * Separating blank line */

	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5

/* --- Go for next device */

DEV_LOOP_NEXT:
	ld	de,CRLF
	ld	c,_ZSTROUT
	call	5
DEV_LOOP_NEXT2:
	ld	iy,BUF_REG
	ld	a,(iy+2)
	inc	a
	ld	(iy+2),a
	cp	255
	jp	c,DEV_LOOP

	ld	b,0
	ld	c,_TERM
	jp	5

CALL_DEV_QUERY:
	ld	de,DRIVER_DEVICE_QUERY_ENTRY
	ld	b,255
	ld	hl,BUF_REG

CALL_DRIVER:
	ld	a,(SEGMENT)
	ld	b,a
	ld	a,(SLOT)
	or	16	/* msxdos 3 awareness flag */
	ld	c,_CDRVR
	call	5
	jr	nz,CALL_DRIVER_ERROR
	cp	DRIVER_RESULT_TRUNCATED_STRING
	ret	nz
	xor	a
	ret
CALL_DRIVER_ERROR:
	ld	b,a
	ld	c,_TERM
	jp	5

Num2Dec:
	xor	a
	ld	(de),a
	ld	bc,-10000
	call	Num1
	ld	bc,-1000
	call	Num1
	ld	bc,-100
	call	Num1
	ld	c,-10
	call	Num1
	ld	c,-1
	call	Num1
	xor	a
	ld	(Num3),a
	ld	(Num3+1),a
	ret

Num1:
	ld	a,48-1
Num2:
	inc	a
	add	hl,bc
	jr	c,Num2
	sbc	hl,bc

Num3:
	nop
	nop
	cp	48
	ret	z
	ld	(de),a
	inc	de
	ld	a,0x18	/* jr code */
	ld	(Num3),a
	ld	a,Num4-Num3-2
	ld	(Num3+1),a
	ret
Num4:
	ld	(de),a
	inc	de
	ret

DEV_MSG:
	.ascii	"Device number "
	.db	0
CRLF:
	.db	13, 10, 0

NAME_MSG:
	.ascii	"  Device name: "
	.db	0
MEDIUM_MSG:
	.ascii	"  Medium name: "
	.db	0
MANUF_MSG:
	.ascii	"  Device manufacturer: "
	.db	0
SERIAL_MSG:
	.ascii	"  Device serial number: "
	.db	0
BLOCK_MSG:
	.ascii	"  Block device"
	.db	0
CDROM_MSG:
	.ascii	"  CD-ROM"
	.db	0
UNKNOWN_MSG:
	.ascii	"  Unknown type"
	.db	0
REMOVABLE_MSG:
	.ascii	", removable"
	.db	0
FIXED_MSG:
	.ascii	", fixed"
	.db	0
READONLY_MSG:
	.ascii	", read-only"
	.db	0
FLOPPY_MSG:
	.ascii	", floppy disk"
	.db	0
CAPAUNIT:
	.db	75
CAPACITY_MSG:
	.ascii	", 00000KB"
	.db	0
OFFLINE_MSG:
	.ascii	", offline"
	.db	0

SLOT:
	.db	-1
SEGMENT:
	.db	255

L_BUF = 0x2000
BUF_DEV_IS_ONLINE = L_BUF
BUF_REG = BUF_DEV_IS_ONLINE+1
BUF_REG2 = BUF_REG+8
BUF_NUMBER = BUF_REG2+8
BUF_INFO = BUF_NUMBER+4
__endasm;
