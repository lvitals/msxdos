/* MEDIACHG.DRV: a driver for the tests media-change and media-mount.  Its
 * device, the number 64, is removable: a disk of 14 KB in the segment of
 * the driver, with an MBR and two FAT12 partitions, DISK1P1 and DISK1P2.
 * The GRAPH key changes the disk: the next status of the device says so,
 * once.  Each change is the next of these:
 *   1  DISK2P1 and DISK2P2, both partitions active, as at the start
 *   2  DISK1P1 and DISK1P2, only the first active
 *   3  the same, and the disk cannot be read
 * Linked at 4100h, as drivers/ramdisk.c, which documents the driver
 * interface. */

__asm
	.text

RESULT_INVALID_DEVICE = 2
RESULT_NOT_IMPLEMENTED = 0xFF
DEVICE = 64
NRDY = 0xFC
IDEVN = 0xB5
DISKERR = 0xF0
NEWKEY = 0xFBE5		; the keyboard matrix, 0: pressed
DATA = 0x4800		; the sectors of the disk
SECTORS = 28
PARTSIZE = 13		; boot sector, FAT, root directory, 10 clusters
PART1 = DATA+512
PART2 = PART1+PARTSIZE*512

	.ascii	"MSXDOSv3_DRIVER"
	.db	0
	jp	TIMER
	jp	NOTHING		; CALL statements
	jp	NOTHING		; BASIC devices
	jp	EXTENDED
	jp	DRIVER_QUERY
	jp	DEVICE_QUERY
	jp	NOT_IMPLEMENTED
	jp	NOT_IMPLEMENTED
	jp	READ_WRITE

NOTHING:
	scf
	ret
EXTENDED:
	ret
NOT_IMPLEMENTED:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

; GRAPH, when it goes down, changes the disk
TIMER:
	ld	a,(NEWKEY+6)
	and	4
	ld	hl,GRAPHUP
	cp	(hl)
	ret	z
	ld	(hl),a
	or	a
	ret	nz
	inc	a
	ld	(CHANGED),a
	ret
GRAPHUP:
	.db	4
CHANGED:
	.db	0
CHANGES:
	.db	0

DRIVER_QUERY:
	dec	a
	jr	z,VERSION
	dec	a
	jr	z,DRIVER_STRING
	sub	3
	jr	z,MAX_DEVICE
	dec	a
	jr	z,INIT
	dec	a
	jp	nz,NOT_IMPLEMENTED
	ret
VERSION:
	ld	bc,0x100
	ld	d,0
	ret			; A = 0
MAX_DEVICE:
	ld	b,DEVICE
	ret			; A = 0
DRIVER_STRING:
	dec	b
	jp	nz,NOT_IMPLEMENTED
	jr	STRING

INIT:
	ld	hl,DATA
	ld	de,DATA+1
	ld	bc,SECTORS*512-1
	ld	(hl),0
	ldir
	ld	hl,MBR
	ld	de,DATA+446
	ld	bc,MBR_END-MBR
	ldir
	ld	hl,PART1
	ld	a,'1'
	call	FORMAT
	ld	hl,PART2
	ld	a,'2'
	call	FORMAT
	xor	a
	ld	b,1		; the timer interrupt
	ret

; A partition at HL, whose name ends in A
FORMAT:
	ld	(LABEL_PART),a
	push	hl
	ex	de,hl
	ld	hl,BPB
	ld	bc,BPB_END-BPB
	ldir
	pop	hl
	inc	h
	inc	h
	ld	(hl),0xF0	; FAT
	inc	hl
	ld	(hl),0xFF
	inc	hl
	ld	(hl),0xFF
	dec	hl
	dec	hl
	inc	h
	inc	h
	ex	de,hl
	ld	hl,LABEL	; root directory
	ld	bc,12
	ldir
	ret

DEVICE_QUERY:
	ld	e,a
	ld	a,c
	cp	DEVICE
	ld	a,RESULT_INVALID_DEVICE
	ret	nz
	ld	a,e
	dec	a
	jr	z,DEVICE_STRING
	dec	a
	jr	z,PARAMS
	dec	a
	jr	z,STATUS
	dec	a
	jp	nz,NOT_IMPLEMENTED
	ld	b,1		; available
	ret

DEVICE_STRING:
	ld	a,b
	cp	4
	jp	nz,NOT_IMPLEMENTED
STRING:				; to HL, with room for D bytes
	ld	b,d
	ex	de,hl
	ld	hl,NAME
STRING1:
	ld	a,(hl)
	ld	(de),a
	or	a
	ret	z
	inc	hl
	inc	de
	djnz	STRING1
	ret

PARAMS:
	ld	a,h
	or	l
	ret	z
	ex	de,hl
	ld	hl,PARAMETERS
	ld	bc,12
	ldir
	xor	a
	ret

STATUS:
	ld	hl,CHANGED
	ld	a,(hl)
	ld	(hl),0
	or	a
	ld	b,1		; not changed
	ret	z
	ld	hl,CHANGES
	inc	(hl)
	ld	a,(hl)
	ld	bc,0x8000+'2'	; the first change
	dec	a
	jr	z,STATUS1
	ld	bc,'1'
STATUS1:
	ld	a,c
	ld	(PART1+1024+4),a	; DISK1Pn, DISK2Pn
	ld	(PART2+1024+4),a
	ld	a,b
	ld	(DATA+446+16),a	; the active flag of the second partition
	ld	b,2		; changed
	xor	a
	ret

; Cy: write; A device, B sectors, HL memory, DE: address of the sector number
READ_WRITE:
	push	af
	sbc	a,a
	ld	(WRITING),a
	pop	af
	cp	DEVICE
	ld	c,0		; C: sectors done
	ld	a,IDEVN
	jr	nz,RW_END
	ld	a,(CHANGES)
	cp	3
	ld	a,NRDY
	jr	nc,RW_END
	push	hl
	ex	de,hl
	ld	e,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	or	(hl)
	inc	hl
	or	(hl)
	pop	hl
	ld	a,DISKERR
	jr	nz,RW_END
RW_LOOP:
	ld	a,e
	cp	SECTORS
	ld	a,DISKERR
	jr	nc,RW_END
	push	bc
	push	de
	ld	a,e
	add	a,a
	add	a,DATA/256
	ld	d,a
	ld	e,0		; DE: the sector
	ld	bc,512
	ld	a,(WRITING)
	or	a
	jr	nz,RW_COPY
	ex	de,hl
	ldir
	ex	de,hl
	jr	RW_NEXT
RW_COPY:
	ldir
RW_NEXT:
	pop	de
	pop	bc
	inc	e
	inc	c
	djnz	RW_LOOP
	xor	a
RW_END:
	ld	b,c
	ret
WRITING:
	.db	0

NAME:
	.ascii	"Media change test"
	.db	0
PARAMETERS:
	.db	0		; block device
	.dw	512
	.dw	SECTORS, 0
	.db	1		; removable
	.dw	SECTORS
	.db	1, 1
LABEL:
	.ascii	"DISK1P"
LABEL_PART:
	.ascii	"1    "
	.db	8
MBR:
	.db	0x80, 0, 0, 0, 1, 0, 0, 0
	.dw	1, 0, PARTSIZE, 0
	.db	0x80, 0, 0, 0, 1, 0, 0, 0
	.dw	1+PARTSIZE, 0, PARTSIZE, 0
	.dw	0, 0, 0, 0, 0, 0, 0, 0
	.dw	0, 0, 0, 0, 0, 0, 0, 0
	.db	0x55, 0xAA
MBR_END:
BPB:
	.db	0xEB, 0xFE, 0x90
	.ascii	"MSXDOS  "
	.dw	512
	.db	1		; sectors per cluster
	.dw	1		; reserved
	.db	1		; FATs
	.dw	16		; root entries
	.dw	PARTSIZE
	.db	0xF0
	.dw	1		; sectors per FAT
	.dw	1, 1, 0
BPB_END:
__endasm;
