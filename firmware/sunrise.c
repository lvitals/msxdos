/* The hardware of the boot firmware of the Sunrise IDE: the master and the
 * slave of its ATA port, in its own slot, for firmware/core.c.  Bit 0 of
 * 4104h puts the IDE registers in 7C00h-7FFFh (the other bits choose the
 * bank of the flash, 0 for this firmware), so this code runs below 7C00h,
 * and the registers are switched off again before returning.  LBA (28
 * bits) only, as the SUNRISE.DRV driver (drivers/sunrise.c). */
#include "firmware.h"

__asm
	.globl	HW_INIT, HW_READ, HW_DRVNAME, HW_TITLE, HW_RAM, HW_ID
	.text

IDE_BANK = 0x4104	/* bit 0: IDE registers on; bits 5-7: flash bank */
IDE_DATA = 0x7C00	/* 512 bytes */
IDE_ERROR = 0x7E01
IDE_SECCNT = 0x7E02
IDE_LBALOW = 0x7E03
IDE_LBAMID = 0x7E04
IDE_LBAHIGH = 0x7E05
IDE_HEAD = 0x7E06	/* bit 4: slave; bit 6: LBA; bits 0-3: LBA 24-27 */
IDE_STATUS = 0x7E07
IDE_CMD = 0x7E07

M_BSY = 0x80
M_DRDY = 0x40
M_DRQ = 0x08
M_ERR = 0x01

/* --- The RAM of the interface, at the boot: none */
HW_RAM:
	ret

HW_TITLE:
	.ascii	"Sunrise IDE"
	.db	0
/* The name of the image, pointed to from 4012h (core.c) */
HW_ID:
	.ascii	"SUNRISE"
	.db	0
HW_DRVNAME:
	.ascii	"SUNRISE "
	.ascii	"DRV"

/* --- Device A (1 = master, 2 = slave): V_CARDS gets bit A-1 when it is */
/* there and ready.  Output: Cy if not.  Corrupts all but IY, IX. */
HW_INIT:
	ld	(iy+V_HWDEV),a
	call	ide_bit
	cpl
	and	(iy+V_CARDS)
	ld	(iy+V_CARDS),a
	call	ide_on
	call	ide_head	/* select it, LBA, sector 0 */
	ld	(IDE_HEAD),a
	ld	a,(IDE_STATUS)	/* no device: the bus floats */
	inc	a
	scf
	jr	z,ide_off
	call	ide_wait	/* not busy, ready */
	jr	c,ide_off
	ld	a,(IDE_STATUS)
	and	M_DRDY
	scf
	jr	z,ide_off
	call	ide_bit
	or	(iy+V_CARDS)
	ld	(iy+V_CARDS),a
	or	a
ide_off:	/* the master selected again, IDE registers off; Cy kept */
	push	af
	ld	a,0xE0
	ld	(IDE_HEAD),a
	xor	a
	ld	(IDE_BANK),a
	pop	af
	ret

ide_on:
	ld	a,1
	ld	(IDE_BANK),a
	ret

/* --- Read the sector V_LBA (absolute) of device A to HL.  Output: Cy on */
/* error.  Corrupts all but IY, IX. */
HW_READ:
	ld	(iy+V_HWDEV),a
	call	ide_bit
	and	(iy+V_CARDS)
	scf
	ret	z
	ld	a,(iy+V_LBA+3)	/* 28 bits */
	and	0xF0
	scf
	ret	nz
	push	hl
	call	ide_on
	call	ide_wait
	jr	c,hw_read_err
	call	ide_head
	or	(iy+V_LBA+3)
	ld	(IDE_HEAD),a
	call	ide_wait
	jr	c,hw_read_err
	ld	a,1
	ld	(IDE_SECCNT),a
	ld	a,(iy+V_LBA)
	ld	(IDE_LBALOW),a
	ld	a,(iy+V_LBA+1)
	ld	(IDE_LBAMID),a
	ld	a,(iy+V_LBA+2)
	ld	(IDE_LBAHIGH),a
	ld	a,0x20	/* READ SECTORS */
	ld	(IDE_CMD),a
	call	ide_wait
	jr	c,hw_read_err
	ld	a,(IDE_STATUS)
	and	M_DRQ|M_ERR
	cp	M_DRQ
	jr	nz,hw_read_err
	pop	de
	ld	hl,IDE_DATA
	ld	bc,512
	ldir
	or	a
	jr	ide_off
hw_read_err:
	pop	hl
	scf
	jr	ide_off

/* A := the bit of the device in V_HWDEV */
ide_bit:
	ld	a,(iy+V_HWDEV)
	cp	2
	ld	a,1
	ret	nz
	inc	a
	ret

/* A := the head register for V_HWDEV: LBA, master or slave */
ide_head:
	ld	a,(iy+V_HWDEV)
	cp	2
	ld	a,0xE0
	ret	nz
	or	0x10
	ret

/* Wait until the device is not busy (a few seconds at most).  Cy if it */
/* stays busy. */
ide_wait:
	ld	de,0
	ld	b,8
ide_wait_l:
	ld	a,(IDE_STATUS)
	and	M_BSY
	ret	z
	dec	de
	ld	a,d
	or	e
	jr	nz,ide_wait_l
	djnz	ide_wait_l
	scf
	ret
__endasm;
