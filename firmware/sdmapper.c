/* The hardware of the boot firmware of the SD Mapper (msxsdmapper): its
 * two SD cards, through the SPI port of its own slot, for firmware/core.c.
 * The SPI port covers 4000h-48FFh while it is on (bit 0 of 6001h), so
 * this code runs above 4900h, and the port is switched off again before
 * returning.  SD and SDHC cards, in SPI mode, as the SDMAPPER.DRV driver
 * (drivers/sdmapper.c) does it.
 *
 * With SDMV2 defined, the SD Mapper v2 (msxsdmapperv2), which SDMAPPER.DRV
 * drives as well: its SPI port is at 7B00h-7EFFh with page 7 of the flash
 * in 4000h-7FFFh (6000h), so the 16 KB of the firmware are in every page
 * and this code runs below 7B00h; the card select and status register at
 * 7FF0h is there in every page. */
#include "firmware.h"

__asm
	.globl	HW_INIT, HW_READ, HW_DRVNAME, HW_TITLE, HW_RAM, HW_ID
	.text

#ifdef SDMV2
SPI_DATA = 0x7B00	/* 7B00h-7EFFh: as in the v1 */
SPI_CFG = 0x7FF0	/* write: b0,b1 = 1 selects card 1/2; read, none */
			/* selected: b0 = 1 the RAM switch on; one: b1 = 0 */
			/* if it is in */
SPI_PAGE = 0x6000	/* the flash page of 4000h-7FFFh, 7: the SPI port */
CFG_RAM = 0x01
CFG_IN = 0x02
RAM_SUB = 0x84	/* the mapper in subslot 1 */
#else
SPI_DATA = 0x4000	/* 4000h-47FFh: a read gives the byte of the last */
			/* transfer and sends FFh; a write sends the byte */
SPI_CFG = 0x4800	/* read: b0,b1 = 0 if card 1/2 in; write: chip selects */
SPI_MODE = 0x6001	/* bit 0: 1 = SPI port on */
CFG_RAM = 0x10	/* SPI_CFG, read: the RAM switch on */
CFG_MAPPER = 0x20	/* and in Mapper mode (else MegaRAM) */
RAM_SUB = 0x8C	/* the mapper in subslot 3 */
#endif

MSXVER = 0x002D
ENASLT = 0x0024
SLTTBL = 0xFCC5
RAMAD0 = 0xF341

CMD0 = 0x40
CMD8 = 0x48
CMD16 = 0x50
CMD17 = 0x51
CMD55 = 0x77
CMD58 = 0x7A
ACMD41 = 0x69

/* --- At the boot (H.STKE): with its RAM switch on, in Mapper */
/* mode, the SD Mapper has a slot expander, this firmware in subslot 1 and */
/* a mapper of 512 KiB in subslot 3 (v2: subslots 0 and 1, and the switch */
/* is only the RAM).  An MSX1 (the BIOS of an MSX2 takes */
/* the biggest mapper itself) may have kept its own RAM for pages 2 and 3; */
/* they become segments 2 and 3 of the mapper, the values it has after a */
/* reset, page 3 copied there first, as MSX-DOS 2 moves to the biggest */
/* mapper; RAMAD0-3 get the slot, which the disk ROMs set at their INIT. */
/* If the boot fails, the return to BASIC through CALSLT gives page 3 its */
/* slot back, with what it had.  Corrupts all but IX, IY. */
HW_RAM:
	ld	a,(MSXVER)
	or	a
	ret	nz
	call	GETSLOT
	bit	7,a
	ret	z	/* not expanded: the RAM switch is off */
	ld	c,a
#ifdef SDMV2
	xor	a	/* no card selected: the switches */
	ld	(SPI_CFG),a
	ld	a,(SPI_CFG)
	and	CFG_RAM
	ret	z	/* no RAM */
#else
	ld	a,1
	ld	(SPI_MODE),a
	ld	a,(SPI_CFG)
	ld	b,a
	xor	a
	ld	(SPI_MODE),a
	ld	a,b
	and	CFG_RAM|CFG_MAPPER
	cp	CFG_RAM|CFG_MAPPER
	ret	nz	/* no RAM, or a MegaRAM */
#endif
	ld	a,c
	and	3
	or	RAM_SUB	/* the mapper */
	ld	c,a
	push	bc
	call	GET3SLOT
	pop	bc
	cp	c
	ret	z	/* it is the RAM of page 3 already */
	ld	a,i
	push	af
	di
	push	bc
	ld	a,c
	ld	h,0x80
	call	ENASLT	/* page 2: the mapper, segment 2 */
	di
	ld	a,3	/* page 3 to its segment 3 */
	out	(0xFE),a
	ld	hl,0xC000
	ld	de,0x8000
	ld	bc,0x3FFF
	ldir
	ld	a,2
	out	(0xFE),a
	pop	bc
	ld	a,c
	and	3
	ld	b,a	/* B = the primary slot */
	rrca
	rrca
	ld	d,a
	in	a,(0xA8)
	and	0x3F
	or	d
	out	(0xA8),a	/* page 3: that primary slot; no stack */
	ld	a,(0xFFFF)	/* until the subslot of the mapper is there */
	cpl
#ifdef SDMV2
	and	0x3F
	or	0x40	/* subslot 1 */
#else
	or	0xC0	/* subslot 3 */
#endif
	ld	(0xFFFF),a
	ld	hl,SLTTBL
	ld	e,b
	ld	d,0
	add	hl,de
	ld	(hl),a
	ld	hl,RAMAD0
	ld	(hl),c
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),c
	pop	af
	ret	po
	ei
	ret

/* What the device 1 or 2 of this interface is called, and the driver file */
/* that the system loads for it */
HW_TITLE:
	.ascii	"SD Mapper"
	.db	0
/* The name of the image, pointed to from 4012h (core.c) */
HW_ID:
#ifdef SDMV2
	.ascii	"SDMAPPERv2"
#else
	.ascii	"SDMAPPERv1"
#endif
	.db	0
HW_DRVNAME:
	.ascii	"SDMAPPER"
	.ascii	"DRV"

/* --- Initialize the card of device A (1 or 2): V_CARDS gets bit A-1 */
/* when it answers, and V_SDHC bit A-1 when it is addressed by block. */
/* Output: Cy if the card is missing or does not answer.  Corrupts all but */
/* IY, IX. */
HW_INIT:
	ld	(iy+V_HWDEV),a
	call	sd_bit
	cpl
	and	(iy+V_CARDS)
	ld	(iy+V_CARDS),a
	call	sd_on
#ifdef SDMV2
	ld	a,(iy+V_HWBIT)	/* its status, with it selected */
	ld	(SPI_CFG),a
	ld	a,(SPI_CFG)
	and	CFG_IN
#else
	ld	a,(SPI_CFG)
	and	(iy+V_HWBIT)
#endif
	scf
	jp	nz,sd_off	/* no card in that slot */
	call	sd_deselect
	ld	b,10	/* 80 clocks with no card selected */
sd_init_clk:
	ld	a,0xFF
	ld	(SPI_DATA),a
	djnz	sd_init_clk
	ld	b,8
sd_init_cmd0:
	push	bc
	ld	a,CMD0
	ld	bc,0
	ld	de,0
	call	sd_cmd
	pop	bc
	cp	1
	jr	z,sd_init_v
	djnz	sd_init_cmd0
	scf
	jp	sd_off
sd_init_v:
	ld	a,CMD8	/* SD v2 answers CMD8 */
	ld	bc,0
	ld	de,0x1AA
	call	sd_cmd
	ld	hl,0	/* ACMD41 argument: HCS for v2 */
	and	0xFE
	jr	nz,sd_init_41
	call	sd_skip4
	ld	hl,0x4000
sd_init_41:
	ld	(iy+V_HWARG),l
	ld	(iy+V_HWARG+1),h
	ld	hl,0	/* tries */
sd_init_41l:
	push	hl
	ld	a,CMD55
	ld	bc,0
	ld	de,0
	call	sd_cmd
	ld	a,ACMD41
	ld	b,(iy+V_HWARG+1)
	ld	c,(iy+V_HWARG)
	ld	de,0
	call	sd_cmd
	pop	hl
	or	a
	jr	z,sd_init_ready
	dec	hl
	ld	a,h
	or	l
	jr	nz,sd_init_41l
	scf
	jp	sd_off
sd_init_ready:
	ld	a,CMD58	/* OCR: CCS, block addressing */
	ld	bc,0
	ld	de,0
	call	sd_cmd
	or	a
	scf
	jp	nz,sd_off
	ld	a,(SPI_DATA)
	ld	b,a
	call	sd_skip3
	call	sd_bit
	bit	6,b
	jr	z,sd_init_v1
	or	(iy+V_SDHC)
	ld	(iy+V_SDHC),a
	jr	sd_init_ok
sd_init_v1:
	cpl
	and	(iy+V_SDHC)
	ld	(iy+V_SDHC),a
	ld	a,CMD16	/* blocks of 512 bytes */
	ld	bc,0
	ld	de,512
	call	sd_cmd
	or	a
	scf
	jp	nz,sd_off
sd_init_ok:
	call	sd_bit
	or	(iy+V_CARDS)
	ld	(iy+V_CARDS),a
	or	a
sd_off:	/* deselect, SPI port off; Cy kept */
	push	af
	call	sd_deselect
	xor	a
#ifdef SDMV2
	ld	(SPI_PAGE),a	/* page 0, as after a reset */
#else
	ld	(SPI_MODE),a
#endif
	pop	af
	ret

/* The SPI port on */
sd_on:
#ifdef SDMV2
	ld	a,7
	ld	(SPI_PAGE),a
#else
	ld	a,1
	ld	(SPI_MODE),a
#endif
	ret

/* --- Read the sector V_LBA (absolute, 32 bits) of device A to HL. */
/* Output: Cy on error.  Corrupts all but IY, IX. */
HW_READ:
	ld	(iy+V_HWDEV),a
	call	sd_bit
	and	(iy+V_CARDS)
	scf
	ret	z	/* not initialized */
	push	hl
	ld	e,(iy+V_LBA)
	ld	d,(iy+V_LBA+1)
	ld	c,(iy+V_LBA+2)
	ld	b,(iy+V_LBA+3)
	call	sd_bit
	and	(iy+V_SDHC)
	jr	nz,hw_read_blk
	ld	b,c	/* SD v1: the address in bytes */
	ld	c,d
	ld	d,e
	ld	e,0
	sla	d
	rl	c
	rl	b
hw_read_blk:
	call	sd_on
	ld	a,CMD17
	call	sd_cmd
	pop	de
	or	a
	scf
	jp	nz,sd_off
	ld	bc,0	/* the data token, FEh */
hw_read_tok:
	ld	a,(SPI_DATA)
	cp	0xFE
	jr	z,hw_read_data
	dec	bc
	ld	a,b
	or	c
	jr	nz,hw_read_tok
	scf
	jp	sd_off
hw_read_data:
	ld	hl,SPI_DATA
	ld	bc,512
	ldir
	ld	a,(SPI_DATA)	/* the CRC */
	ld	a,(SPI_DATA)
	or	a
	jp	sd_off

/* A := the bit of the card in V_HWDEV; also in V_HWBIT */
sd_bit:
	ld	a,(iy+V_HWDEV)
	cp	2
	ld	a,1
	jr	nz,sd_bit1
	ld	a,2
sd_bit1:
	ld	(iy+V_HWBIT),a
	ret

sd_deselect:
#ifdef SDMV2
	xor	a
#else
	ld	a,0xFF
#endif
	ld	(SPI_CFG),a
	ret

/* Send command A with the argument BC DE (B the highest byte) to the card */
/* of V_HWDEV; A := its R1, FFh if it did not answer */
sd_cmd:
	push	af
	ld	a,(SPI_DATA)	/* a dummy transfer */
	ld	a,(iy+V_HWBIT)
#ifndef SDMV2
	cpl	/* (v1: 0 selects) */
#endif
	ld	(SPI_CFG),a	/* select it */
	pop	af
	ld	(SPI_DATA),a
	ld	h,a
	ld	a,b
	ld	(SPI_DATA),a
	ld	a,c
	ld	(SPI_DATA),a
	ld	a,d
	ld	(SPI_DATA),a
	ld	a,e
	ld	(SPI_DATA),a
	ld	a,h
	cp	CMD0
	ld	a,0x95	/* the CRCs CMD0 and CMD8 need */
	jr	z,sd_cmd_crc
	ld	a,h
	cp	CMD8
	ld	a,0x87
	jr	z,sd_cmd_crc
	ld	a,0xFF
sd_cmd_crc:
	ld	(SPI_DATA),a
	ld	b,0	/* up to 256 bytes for the answer */
sd_cmd_r1:
	ld	a,(SPI_DATA)
	cp	0xFF
	ret	nz
	djnz	sd_cmd_r1
	ret

sd_skip4:
	ld	a,(SPI_DATA)
sd_skip3:
	ld	a,(SPI_DATA)
	ld	a,(SPI_DATA)
	ld	a,(SPI_DATA)
	ret
__endasm;
