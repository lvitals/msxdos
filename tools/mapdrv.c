#include "tools.h"

__asm
	.globl	OK_ADJUST_PARTITION
	.text
FIB = 0x3000

/* Extended partition type codes */
/* PT_EXT = 5: in the headers */
/* PT_EXT_LBA = 15: in the headers */

	jp	START

	.db	13
	.ascii	"MAPDRV v1.4 - map a drive to a driver, device and partition,"
	.db	13, 10
	.ascii	"         or mount a file on a drive"
	.db	13, 10
	.ascii	"Usage:"
	.db	13, 10
	.db	13, 10
	.ascii	"MAPDRV [/L] <drive>: <partition>|d|u|s [<device>] [<slot>[-<subslot>][:<seg>]]"
	.db	13, 10
	.ascii	"MAPDRV [/L] <drive>: <partition>|d|u|s [<device>] [0]"
	.db	13, 10
	.ascii	"MAPDRV <drive>: [/]<filename> [/ro]"
	.db	13, 10
	.db	13, 10
	.ascii	"Maps the drive to the specified partition of the specified device"
	.db	13, 10
	.ascii	"of the driver in the specified slot (must be a MSXDOS driver)."
	.db	13, 10
	.db	13, 10
	.ascii	"/L locks the drive immediately after doing the mapping."
	.db	13, 10
	.db	13, 10
	.ascii	"<partition> can be any number starting at 1, or 0 to map the drive directly"
	.db	13, 10
	.ascii	"to the device (needed for partitionless devices such as floppy disks)."
	.db	13, 10
	.ascii	"If primary partition K is extended, partition numbers K and above refer to"
	.db	13, 10
	.ascii	"extended partitions K-1, K-2..., otherwise they refer to primary partitions."
	.db	13, 10
	.db	13, 10
	.ascii	"<device> must be a number from 1 to 255."
	.db	13, 10
	.db	13, 10
	.ascii	"<slot> and <subslot> must be a number from 0 to 3. If 0 is specified instead,"
	.db	13, 10
	.ascii	"the primary disk controller slot is assumed."
	.db	13, 10
	.ascii	"<seg> (segment) must be a number from 0 to 255, only used for RAM drivers."
	.db	13, 10
	.db	13, 10
	.ascii	"If device information is provided but slot is omitted, the drive is mapped to"
	.db	13, 10
	.ascii	"the specified partition of the specified device in the driver already"
	.db	13, 10
	.ascii	"controlling the drive (this works only if the drive is currently mapped"
	.db	13, 10
	.ascii	"to a MSXDOS driver)."
	.db	13, 10
	.db	13, 10
	.ascii	"If both device and slot information are omitted, the drive is mapped to the"
	.db	13, 10
	.ascii	"specified partition of the device it is already mapped to (this works only if"
	.db	13, 10
	.ascii	"the drive is currently mapped to a MSXDOS driver)."
	.db	13, 10
	.db	13, 10
	.ascii	"'d' will revert the drive to its default mapping (the mapping at boot time)."
	.db	13, 10
	.ascii	"'u' will leave the drive unmapped. Other parameters are ignored in both cases."
	.db	13, 10
	.ascii	"'s' will map the drive to the device but skip the partition assignment;"
	.db	13, 10
	.ascii	"    a suitable partition will be searched on each access to the drive"
	.db	13, 10
	.ascii	"    (useful for removable devices that are currently offline)."
	.db	13, 10
	.db	13, 10
	.ascii	"If a valid filename is supplied after <drive>, the specified file will be"
	.db	13, 10
	.ascii	"mapped to the drive. A file cannot be mapped to its own drive, or to a drive"
	.db	13, 10
	.ascii	"that contains a file that has been mapped. Prepend the filename with '/'"
	.db	13, 10
	.ascii	"if the first character of its name is a digit."
	.db	13, 10
	.db	0x1A

USAGE_S:
	.ascii	"MAPDRV - map a drive to a driver, device and partition"
	.db	13, 10
	.ascii	"         or mount a file on a drive"
	.db	13, 10
	.db	13, 10
	.ascii	"MAPDRV [/L] <drive>: <partition>|d|u|s [<device>] [<slot>[-<subslot>][:<seg>]]"
	.db	13, 10
	.ascii	"MAPDRV [/L] <drive>: <partition>|d|u|s [<device>] [0]"
	.db	13, 10
	.ascii	"MAPDRV <drive>: [/]<filename> [/ro]"
	.db	13, 10
	.db	13, 10
	.ascii	"TYPE MAPDRV.COM for more details."
	.db	13, 10
	.db	0

START:
	call	CHK_MSXDOS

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

/* --- Get parameters */

/* * Check for /L */

	ld	iy,2

	ld	a,(BUF)
	cp	47
	jr	nz,NO_LOCK
	inc	hl
	ld	a,(BUF+1)
	or	32
	cp	108
	jr	nz,NO_LOCK

	ld	a,-1
	ld	(DO_LOCK),a

	ld	de,L_BUF
	ld	a,2
	call	EXTPAR
	ld	b,E_NOPAR
	ld	c,_TERM
	jp	c,5

	inc	iy
NO_LOCK:

/* * Drive letter */

	ld	hl,BUF
	call	CHKLET
	dec	a
	ld	(DRIVE),a

/* * Partition number, or "d", "u", or file name */

	call	GET_NEXT_PARAM
	ld	b,E_NOPAR
	ld	c,_TERM
	jp	c,5

	ld	a,(de)
	cp	47
	inc	de
	jp	z,IS_FILE_DE

	ld	hl,BUF	/* Try to get first parameter as a number */
	call	EXT8
	jr	nc,IS_PART

	ld	a,(BUF+1)
	or	a
	jp	nz,IS_FILE
	ld	a,(BUF)	/* Check fo special values "d", "u" and "s" */
	or	0x20
	cp	100
	ld	b,1
	jp	z,DO_MAP_DU
	cp	117
	ld	b,0
	jp	z,DO_MAP_DU
	cp	115
	jr	z,IS_SKIP_PART
	jp	IS_FILE

/* * "s": skip the partition assignment, */
/* then parse device and slot as for a partition number */

IS_SKIP_PART:
	ld	a,-1
	ld	(SKIP_PART),a
	jr	IS_PART2

IS_PART:
	ld	(PARTITION),a
IS_PART2:

/* * Device */

	call	GET_NEXT_PARAM
	jp	c,DO_MAP

	ld	hl,BUF
	call	EXT8
	jp	c,IPARM_TERM
	ld	(DEVICE),a

/* * Slot, subslot, segment */

	call	GET_NEXT_PARAM
	jp	c,DO_MAP

	ld	hl,BUF
	call	GETSLOT
	or	a
	jr	nz,NO_MAIN
	ld	a,(0xF348)
NO_MAIN:
	ld	(SLOT),a
	ld	a,b
	ld	(SEGMENT),a

	jr	DO_MAP

/* --- Do the mapping to default value, or unmap the drive */
/* Input: B=0 to unmap, B=1 to map to default value */

DO_MAP_DU:
	ld	a,(DRIVE)
	ld	c,_MAPDRV
	call	5
	ld	b,a
	ld	c,_TERM
	jp	5

/* --- Do the mapping to partition and device */

DO_MAP:

/* * If no slot specified, get the current drive mapping */

	ld	a,(SLOT)
	inc	a
	jr	nz,OK_GETCURMAP

	ld	a,(DRIVE)
	ld	hl,BUF_LETTER
	ld	c,_GDLI
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

	ld	a,(BUF_LETTER)
	cp	1
	ld	b,E_IDRV
	ld	c,_TERM
	jp	nz,5	/* Error if not assigned to a block device */

	ld	a,(DEVICE)
	or	a
	jr	nz,OK_DEVICE
	ld	a,(BUF_LETTER+4)
	ld	(DEVICE),a
OK_DEVICE:

	xor	a
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	e,(hl)
	ld	hl,BUF_DRIVER
	ld	c,_GDRVR
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

	ld	a,(BUF_DRIVER+4)
	and	1
	ld	b,E_IDRVR
	ld	c,_TERM
	jp	z,5	/* Error if not assigned to a msxdos driver */

	ld	a,(BUF_DRIVER)
	ld	(SLOT),a
	ld	a,(BUF_DRIVER+1)
	ld	(SEGMENT),a
OK_GETCURMAP:

/* * If skipping the partition assignment ("s"), use mapping sector */
/* FFFFFFFFh: the drive will be attached to the device with no */
/* partition assigned, and a suitable partition will be searched */
/* on the first access to the drive */

	ld	a,(SKIP_PART)
	or	a
	jr	z,NO_SKIP_PART
	ld	hl,-1
	ld	de,-1
	jp	OK_PARTINFO

NO_SKIP_PART:

/* * Convert partition to primary or extended as appropriate */

/* If the first extended partition in the primary partition table */
/* is primary partition K, partitions K and above are its logical */
/* partitions K-1, K-2...; otherwise the partition is primary. */
/* Only primary partitions 1 to <partition> need to be examined. */

	ld	a,(PARTITION)
	or	a
	jp	z,OK_ADJUST_PARTITION

	ld	b,0	/* Primary partition being examined */
FIND_EXT_LOOP:
	inc	b
	ld	a,b
	cp	5
	jr	nc,IS_PRIM_PART	/* No extended partition in the primary partition table */
	dec	a
	ld	hl,PARTITION
	cp	(hl)
	jr	nc,IS_PRIM_PART	/* Partition is before the first extended partition */

	push	bc
	ld	ix,DRIVE
	ld	a,(ix+3)	/* Slot */
	ld	h,b	/* Primary partition */
	ld	l,0	/* Extended partition */
	ld	b,(ix+4)	/* Segment */
	ld	d,(ix+5)	/* Device */
	ld	e,0
	ld	c,_GPART
	call	5
	pop	de	/* D = primary partition examined */
	cp	E_IPART
	jr	z,FIND_EXT_NEXT	/* Empty primary partition: keep searching */
	ld	h,b
	ld	b,a
	ld	c,_TERM
	or	a
	jp	nz,5

	ld	a,h
	cp	PT_EXT	/* Is extended? */
	jr	z,IS_EXT_PART
	cp	PT_EXT_LBA
	jr	z,IS_EXT_PART
FIND_EXT_NEXT:
	ld	b,d
	jr	FIND_EXT_LOOP

IS_PRIM_PART:
	ld	a,(PARTITION)
	cp	5
	jr	c,IS_PRIM_PART_2
	ld	a,5	/* Non existing primary partition (and keep bit 7 of H clear) */
IS_PRIM_PART_2:
	ld	(PRIMARY),a
	xor	a
	ld	(EXTENDED),a
	jr	OK_ADJUST_PARTITION

IS_EXT_PART:
	ld	a,d
	ld	(PRIMARY),a
	ld	a,(PARTITION)
	sub	d
	inc	a
	ld	(EXTENDED),a

OK_ADJUST_PARTITION:

/* * Obtain the partition information */

	ld	hl,0
	ld	de,0
	ld	a,(PRIMARY)
	or	a
	jr	z,OK_PARTINFO
	ld	ix,DRIVE
	ld	a,(ix+3)	/* Slot */
	ld	b,(ix+4)	/* Segment */
	ld	d,(ix+5)	/* Device */
	ld	h,(ix+1)	/* Primary partition */
	ld	l,(ix+2)	/* Extended partition */
	ld	c,_GPART
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5
OK_PARTINFO:

/* * Finally, do the actual mapping and lock if necessary */

	ld	(SLOT+4),de
	ld	(SLOT+6),hl
	ld	a,(DRIVE)
	ld	b,2
	ld	hl,SLOT	/* Information is already in the right order for _MAPDRV */
	ld	c,_MAPDRV
	call	5
	ld	b,a
	or	a
	jr	nz,DO_LOCK_OK

	ld	a,(DO_LOCK)
	or	a
	jr	z,DO_LOCK_OK
	ld	a,(DRIVE)
	ld	e,a
	ld	a,1
	ld	b,0xFF
	ld	c,_LOCK
	call	5
	ld	b,a
DO_LOCK_OK:

	ld	c,_TERM
	jp	5

/* --- Do the mapping to a file. */
/* FIB is appropriately filled already. */

IS_FILE:
	ld	de,BUF
IS_FILE_DE:
	ld	b,22	/* Include directories, hidden and system files */
	ld	c,_FFIRST
	ld	ix,FIB
	call	5
	jp	nz,DO_TERM

	call	CHKNEX21

/* * First, extract "/ro" parameter if present */

	ld	de,FIB+64
	ld	a,3
	call	EXTPAR
	ld	d,0
	jp	c,DO_FILE

	ld	a,(FIB+64)
	cp	47
	jp	nz,IPARM_TERM
	ld	a,(FIB+65)
	or	32
	cp	114
	jp	nz,IPARM_TERM
	ld	a,(FIB+66)
	or	32
	cp	111
	jp	nz,IPARM_TERM
	ld	a,(FIB+67)
	or	a
	jp	nz,IPARM_TERM
	ld	d,1

DO_FILE:
	ld	a,(DRIVE)
	ld	bc,_MAPDRV+3*256
	ld	hl,FIB
	call	5
DO_TERM:
	ld	b,a
	ld	c,_TERM
	jp	5

EXTNUM_TERM:
	call	EXT8
	ret	nc
IPARM_TERM:
	ld	b,E_IPARM
	ld	c,_TERM
	jp	5

NOPARM_TERM:
	ld	b,E_NOPAR
	ld	c,_TERM
	jp	5

/* Get the next command-line parameter. */
/* Input:   IY = parameter index in IYl */
/* Output:  same as EXTPAR##, with IY advanced past this parameter */
/* Corrupts: HL (in addition to whatever EXTPAR## corrupts) */

GET_NEXT_PARAM:
	ld	de,BUF
	push	iy
	pop	hl
	ld	a,l
	inc	iy
	jp	EXTPAR

CHKNEX21:
	ld	b,0x5A
	ld	hl,0x1234
	ld	de,0xABCD
	ld	c,_DOSVER
	ld	ix,0
	call	5

	ld	a,b
	cp	2
	jr	c,CHK21_ERR
	push	ix
	pop	bc
	ld	a,b
	cp	1	/* MSXDOS_ID */
	jr	nz,CHK21_ERR
	ld	a,c
	cp	2
	jr	c,CHK21_ERR
	ret	nz	/* msxdos 3 or later */

	push	iy	/* msxdos 2: require 2.1+ */
	pop	bc
	ld	a,b
	or	a
	ret	nz

CHK21_ERR:
	ld	de,BADKER21_MSG
	ld	c,_STROUT
	call	5
	ld	c,_TERM0
	jp	5

BADKER21_MSG:
	.ascii	"*** File mounting requires MSXDOS 2.1 or later"
	.db	13, 10, 36

PARTITION:
	.db	0
SKIP_PART:
	.db	0
DO_LOCK:
	.db	0
DRIVE:
	.db	0
PRIMARY:
	.db	0
EXTENDED:
	.db	0
SLOT:
	.db	-1
SEGMENT:
	.db	255
DEVICE:
	.db	0
FILE_FLAGS:
	.db	0

L_BUF = 0x2000
BUF_DRIVER = L_BUF
BUF_LETTER = L_BUF
__endasm;
