/* NEXTOR.DRV: the devices of a Nextor kernel in ROM (by Zetaman).  A disk
 * interface with Nextor 2 in its flash - or an emulator that has one, as the
 * hard disk of WebMSX - keeps working when this kernel takes the place of
 * that one: the driver bank of the ROM knows the hardware, and its routines
 * are called here, whatever the hardware is.
 *
 * IO.SYS loads it by itself when it starts under Nextor, and gives it the
 * drives the ROM had.  By hand it takes the slot of the ROM, "n" or "n-m":
 * DEVICE=NEXTOR.DRV 3-2 in CONFIG.SYS, or IDRIVER.
 *
 * Only drivers that work by devices (bit 0 of their flags) can be used, and
 * only the logical unit 1 of each device.  Their timer and extended BIOS
 * routines are not called.
 *
 * Every address given to the ROM is outside of page 1, where the ROM is:
 * the kernel already sees to that in reads and writes, and what the queries
 * return goes through the stack. */

__asm
	.text
RDSLT = 0x000C
CALSLT = 0x001C

/* The ROM (Nextor 2.x) */
NX_KSIZE = 0x40FE	/* the first bank of the driver, seen in any bank */
NX_CHGBNK = 0x7FD0	/* select bank A, in any bank */
NX_SIGN = 0x4100	/* in the bank of the driver: "NEXTOR_DRIVER", 0 */
NX_FLAGS = 0x410E	/* bit 0: it works by devices */
NX_DEV_RW = 0x4160
NX_DEV_INFO = 0x4163
NX_DEV_STATUS = 0x4166
NX_LUN_INFO = 0x4169

RESULT_OK = 0
RESULT_TRUNCATED_STRING = 1
RESULT_INVALID_DEVICE = 2
RESULT_INIT_ERROR = 3
RESULT_NOT_IMPLEMENTED = 0xFF

ERR_IDEVL = 0xB5	/* Invalid device */

MAX_DEVS = 7

/* (linked at 4100h; what was given after the file name is at 4000h: its
 * length and its characters) */
	.ascii	"MSXDOSv3_DRIVER"
	.db	0
	jp	TIMER_INT
	jp	NO_BASIC	/* OEM statements */
	jp	NO_BASIC	/* BASIC devices */
	jp	NO_EXTBIO
	jp	DRIVER_QUERY
	jp	DEVICE_QUERY
	jp	NOT_IMPLEMENTED	/* custom queries */
	jp	NOT_IMPLEMENTED
	jp	READ_WRITE

NO_BASIC:
	scf
TIMER_INT:
NO_EXTBIO:
	ret

/* ***** The ROM ***** */

/* Call IX in the bank of the driver, with every other register as it is
 * and as the routine returns it (but IX and IY) */
CALL_DRV:
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	ld	a,(NX_BANK)
	call	SET_BANK
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	call	CALL_ROM
	push	af
	push	bc
	xor	a	/* The bank a reset must find. */
	call	SET_BANK
	pop	bc
	pop	af
	ei
	ret

SET_BANK:
	ld	ix,NX_CHGBNK
CALL_ROM:
	ld	iy,(NX_SLOT-1)
	jp	CALSLT

/* A := the byte HL of the ROM.  Keeps HL and DE */
READ_ROM:
	push	hl
	push	de
	ld	a,(NX_SLOT)
	call	RDSLT
	pop	de
	pop	hl
	ret

/* ***** Driver queries ***** */

DRIVER_QUERY:
	dec	a
	jr	z,GET_VERSION
	dec	a
	jr	z,GET_DRV_STRING
	sub	3
	jr	z,GET_MAX_DEVICE
	dec	a
	jp	z,INIT_RAM
	dec	a
	ret	z	/* SHUTDOWN_RAM: nothing to do */
NOT_IMPLEMENTED:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

GET_VERSION:
	ld	bc,0x100
	ld	d,0
	ret	/* (A = 0) */

GET_DRV_STRING:
	ld	a,b
	ld	b,d
	ex	de,hl
	dec	a
	ld	hl,DRV_NAME
	jp	z,OUTPUT_STRING
	dec	a
	ld	hl,DRV_AUTHOR
	jp	z,OUTPUT_STRING
	jp	NOT_IMPLEMENTED

GET_MAX_DEVICE:
	ld	a,(MAX_DEVICE)
	ld	b,a
	xor	a
	ret

/* DE = the routine that prints A.  Returns A, and B = 0: no hooks */
INIT_RAM:
	push	de
	call	FIND_ROM
	pop	de
	push	af
	ld	hl,MSG_OK
	jr	z,INIT_SAY
	ld	hl,MSG_BAD
INIT_SAY:
	call	PRINT
	pop	af
	ld	b,0
	ld	a,RESULT_OK
	ret	z
	ld	a,RESULT_INIT_ERROR
	ret

/* Set NX_SLOT, NX_BANK and MAX_DEVICE; Z if the ROM is there */
FIND_ROM:
	ld	hl,0x4000	/* the slot, "n" or "n-m" */
	ld	b,(hl)
FIND_SKIP:
	ld	a,b
	or	a
	jp	z,FIND_BAD
	inc	hl
	dec	b
	ld	a,(hl)
	cp	' '
	jr	z,FIND_SKIP
	sub	'0'
	cp	4
	jp	nc,FIND_BAD
	ld	c,a
	ld	a,b
	cp	2
	jr	c,FIND_SLOT
	inc	hl
	ld	a,(hl)
	cp	'-'
	jr	nz,FIND_SLOT
	inc	hl
	ld	a,(hl)
	sub	'0'
	cp	4
	jp	nc,FIND_BAD
	rlca
	rlca
	or	c
	or	0x80
	ld	c,a
FIND_SLOT:
	ld	a,c
	ld	(NX_SLOT),a
	ld	hl,NX_CHGBNK	/* A Nextor ROM: LD (nn),A  RET there */
	call	READ_ROM
	cp	0x32
	ret	nz
	ld	hl,NX_KSIZE
	call	READ_ROM
	ld	(NX_BANK),a
	call	SET_BANK
	ld	hl,NX_SIGN
	ld	de,SIGNATURE
FIND_SIGN:
	call	READ_ROM
	ex	de,hl
	cp	(hl)
	ex	de,hl
	jr	nz,FIND_NOT
	inc	hl
	inc	de
	or	a
	jr	nz,FIND_SIGN
	call	READ_ROM	/* (NX_FLAGS) */
	cpl
	and	1
FIND_NOT:
	push	af
	xor	a
	call	SET_BANK
	pop	af
	ret	nz
	ld	c,1	/* The devices: up to the last that answers. */
FIND_DEVS:
	push	bc
	ld	a,c
	ld	hl,-64
	add	hl,sp
	ld	sp,hl
	ld	b,0
	ld	ix,NX_DEV_INFO
	call	CALL_DRV
	ld	hl,64
	add	hl,sp
	ld	sp,hl
	pop	bc
	or	a
	jr	nz,FIND_NODEV
	ld	a,c
	ld	(MAX_DEVICE),a
FIND_NODEV:
	inc	c
	ld	a,c
	cp	MAX_DEVS+1
	jr	nz,FIND_DEVS
	xor	a
	ret
FIND_BAD:
	or	1
	ret

/* ***** Device queries: C = the device ***** */

DEVICE_QUERY:
	push	af
	ld	a,c
	or	a
	jp	z,DEVQ_BAD
	ld	a,(MAX_DEVICE)
	cp	c
	jp	c,DEVQ_BAD
	pop	af
	dec	a
	jp	z,GET_DEV_STRING
	dec	a
	jp	z,GET_PARAMS
	dec	a
	jp	z,GET_STATUS
	dec	a
	jp	z,GET_AVAIL
	jp	NOT_IMPLEMENTED
DEVQ_BAD:
	pop	af
	ld	a,RESULT_INVALID_DEVICE
	ret

/* B = 0: not available, 1: not changed, 2: changed, 3: unknown.  A change
 * that the availability query finds is kept for the next status query. */
GET_STATUS:
	call	DEV_STATUS
	cp	1
	jr	nz,STATUS_KNOWN
	ld	a,(hl)
	or	a
	ld	a,1
	jr	z,STATUS_KNOWN
	inc	a
STATUS_KNOWN:
	ld	(hl),0
	jr	STATUS_RET
GET_AVAIL:
	call	DEV_STATUS
	cp	2
	jr	nz,STATUS_RET
	ld	(hl),a
STATUS_RET:
	ld	b,a
	xor	a
	ret

/* A := the status of device C, HL := its byte in CHANGED */
DEV_STATUS:
	push	bc
	ld	a,c
	ld	b,1
	ld	ix,NX_DEV_STATUS
	call	CALL_DRV
	pop	bc
	ld	b,0
	ld	hl,CHANGED-1
	add	hl,bc
	ret

/* HL = destination, B = string, D = room */
GET_DEV_STRING:
	ld	a,b
	cp	1
	jr	z,DEVS_ROM
	cp	4	/* the name the driver gives it */
	ld	b,2
	jr	z,DEVS_ROM
	cp	2	/* and as that of the medium */
	jr	z,DEVS_ROM
	cp	3
	jp	nz,NOT_IMPLEMENTED
	ld	b,a
DEVS_ROM:
	ld	a,d
	or	a
	ld	a,RESULT_TRUNCATED_STRING
	ret	z
	push	hl
	pop	iy
	ld	hl,-65
	add	hl,sp
	ld	sp,hl
	push	iy
	push	de
	push	hl
	ld	a,c
	ld	ix,NX_DEV_INFO
	call	CALL_DRV
	pop	hl
	pop	bc	/* B := the room */
	pop	de
	or	a
	jr	nz,DEVS_NONE
	push	hl	/* 64 characters, with spaces at the end */
	ld	a,l
	add	a,64
	ld	l,a
	jr	nc,DEVS_TRIM
	inc	h
DEVS_TRIM:
	ld	(hl),0
	ld	c,64
DEVS_SPACE:
	dec	hl
	ld	a,(hl)
	cp	' '+1
	jr	nc,DEVS_COPY
	ld	(hl),0
	dec	c
	jr	nz,DEVS_SPACE
DEVS_COPY:
	pop	hl
	call	OUTPUT_STRING
	jr	DEVS_END
DEVS_NONE:
	ld	a,RESULT_NOT_IMPLEMENTED
DEVS_END:
	ld	hl,65
	add	hl,sp
	ld	sp,hl
	ret

/* HL = destination of the 12 bytes of LUN_INFO, which are the ones of the
 * query, or 0 */
GET_PARAMS:
	ld	a,h
	or	l
	ret	z
	push	hl
	pop	iy
	ld	hl,-12
	add	hl,sp
	ld	sp,hl
	push	iy
	push	hl
	ld	a,c
	ld	b,1
	ld	ix,NX_LUN_INFO
	call	CALL_DRV
	pop	hl
	pop	de
	or	a
	ld	bc,12
	jr	z,PARAMS_COPY
	ld	hl,NO_MEDIUM
PARAMS_COPY:
	ldir
	ld	hl,12
	add	hl,sp
	ld	sp,hl
	xor	a
	ret

/* ***** Reading and writing *****
 * Cy: write, A = device, B = sectors, HL = memory, DE = the sector (4
 * bytes).  A = error, B = sectors done.  It is the call of the ROM, with
 * the logical unit in C. */
READ_WRITE:
	push	af
	or	a
	jr	z,RW_BAD
	ld	c,a
	ld	a,(MAX_DEVICE)
	cp	c
	jr	c,RW_BAD
	pop	af
	ex	af,af
	ld	a,d	/* The number of the sector in page 1 (the kernel */
	and	0xC0	/* has it in page 3) would not be seen. */
	cp	0x40
	jr	z,RW_BAD2
	ex	af,af
	ld	c,b
	push	bc
	ld	c,1
	ld	ix,NX_DEV_RW
	call	CALL_DRV
	pop	de
	or	a
	ret	nz
	ld	b,e	/* All done: the ROM need not say how many. */
	ret
RW_BAD:
	pop	af
RW_BAD2:
	ld	a,ERR_IDEVL
	ld	b,0
	ret

/* ***** Helpers ***** */

/* The string at HL to DE, in B characters with the zero (B > 0) */
OUTPUT_STRING:
	ld	a,(hl)
	ld	(de),a
	or	a
	ret	z
	inc	hl
	inc	de
	djnz	OUTPUT_STRING
	dec	de
	xor	a
	ld	(de),a
	inc	a	/* RESULT_TRUNCATED_STRING */
	ret

/* The string at HL through the routine at DE */
PRINT:
	ld	a,(hl)
	or	a
	ret	z
	push	hl
	push	de
	ld	hl,PRINTED
	push	hl
	push	de
	ret
PRINTED:
	pop	de
	pop	hl
	inc	hl
	jr	PRINT

SIGNATURE:
	.ascii	"NEXTOR_DRIVER"
	.db	0
DRV_NAME:
	.ascii	"Devices of a Nextor ROM"
	.db	0
DRV_AUTHOR:
	.ascii	"Zetaman"
	.db	0
MSG_OK:
	.ascii	"Nextor ROM devices"
	.db	13, 10, 0
MSG_BAD:
	.ascii	"NEXTOR.DRV: no Nextor 2 ROM with"
	.db	13, 10
	.ascii	"devices in the slot given"
	.db	13, 10, 0
NO_MEDIUM:	/* a removable device without a medium */
	.db	0, 0, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0
	.db	0	/* (NX_SLOT-1: the low byte of IY) */
NX_SLOT:
	.db	0
NX_BANK:
	.db	0
MAX_DEVICE:
	.db	0
CHANGED:
	.ds	MAX_DEVS
__endasm;
