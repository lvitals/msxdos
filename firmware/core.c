/* The boot firmware of a disk interface: what goes in the flash of the SD
 * Mapper or of the Sunrise IDE, with the hardware of each one in
 * firmware/<name>.c.  It works as the BIOS of a PC: it knows no
 * filesystem and no file names, it only reads sector 0 of a device and
 * runs it.  Whatever system that sector starts then finds its own files,
 * and SDMAPPER.DRV or SUNRISE.DRV, loaded by it, owns the interface.
 *
 * At the INIT of the cartridge, unless ESC is held, the devices are
 * initialized and the first one whose sector 0 is a boot record is the
 * boot device, and H.STKE is hooked.  A boot record is a sector of Z80
 * code: it begins with a jump (JR, 18h, or JP, C3h) and ends with the
 * signature 55h AAh of a PC boot sector.  (A disk partitioned on a PC has
 * the signature too, with x86 code that a Z80 cannot run, and an empty MBR
 * has zeros: the first byte tells them apart.)  The disk ROMs, if any, set
 * their drives up as always and leave the boot to H.STKE, which BASIC
 * calls once every cartridge is initialized.  There the firmware puts its
 * page-3 part under HIMEM, sets up the environment of a system (RAM in
 * pages 0-2, the slot routines and the interrupt entry in page 0, a BDOS
 * for the console at 0005h and F37Dh), loads sector 0 at C000h and jumps
 * to C000h with A = the device and IX = the descriptor.
 *
 * The descriptor ("MSXBOOT2", 32 bytes below the BDOS entry that (0006h)
 * points to, so also found from there) is what the boot code and the
 * system read the device with, as a PC uses INT 13h:
 *   +0   "MSXBOOT2"
 *   +8   JP: read A sectors, from sector BC DE (B the highest byte) plus
 *        the base at +14, of the device at +19, to HL (not in page 1);
 *        A = 0 if read, else 1
 *   +11  JP: reserved (A = FFh)
 *   +14  4: the base of the sectors of +8: 0 at the boot; the MBR puts
 *        the first sector of the partition it starts there
 *   +18  the slot of the interface
 *   +19  the device of +8: the boot device (1 or 2)
 *   +20  11: the driver file of the interface for the system, as in a
 *        directory entry ("SDMAPPERDRV")
 *   +31  the slot of the RAM
 *   +32  the BDOS entry: the console functions only
 * The system may write +14 and +19 to read another partition or the other
 * device (both are initialized).
 *
 * Page 1 of this slot is the firmware; the hardware code runs above 4900h
 * (4000h-48FFh is the SPI port of the SD Mapper while it is on) and below
 * 7C00h (the IDE registers of the Sunrise). */
#include "firmware.h"

__asm
	.globl	FW_BOOT, FW_READ, BDOS_DISP, GETSLOT, GET3SLOT
	.text

CHSNS = 0x009C
CHGET = 0x009F
CHPUT = 0x00A2
INITXT = 0x006C
ERAFNK = 0x00CC
RSLREG = 0x0138
SNSMAT = 0x0141
ENASLT = 0x0024
EXPTBL = 0xFCC1
SLTTBL = 0xFCC5
H_STKE = 0xFEDA
HIMEM = 0xFC4A
DOSHIM = 0xF34B
HIMSAV = 0xF349
D_SECBUF = 0xF34D
D_MAXSEC = 0xF34F
D_DIRBUF = 0xF351
RAMAD0 = 0xF341
DRVTBL = 0xFB21
P3BDOS = 0xF37D
KBUF = 0xF41F
BOOTSEC = 0xC000	/* where sector 0 runs; its code may use up to C3FFh */

ROMSTART:
	.ascii	"AB"
	.dw	FW_INIT
	.dw	0, 0, 0
	.ds	6
	.ascii	"MSXDOSFW"	/* 4010h: what the updater (SDMUPD.COM) checks: */
	.dw	HW_ID	/* the name of the interface the image is for */
	.ds	0x900-(.-ROMSTART)	/* past the SPI port of the SD Mapper */

FAIL_S:
	.db	13, 10
	.ascii	"Boot from the disk failed"
	.db	13, 10, 0

/* --- INIT of the cartridge */
FW_INIT:
	push	iy
	ld	a,7	/* ESC held: leave the boot to the disk ROM */
	call	SNSMAT
	and	4
	jr	z,fw_init_end
	ld	iy,FWTEMP
	ld	hl,FWTEMP	/* no device initialized, V_BASE = 0 */
	ld	de,FWTEMP+1
	ld	bc,V_SIZE-1
	ld	(hl),0
	ldir
	call	FIND_BOOT
	jr	c,fw_init_end
	call	GETSLOT
	ld	hl,H_STKE
	ld	(hl),0xF7	/* RST 30h */
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),+(FW_BOOT)&0xFF
	inc	hl
	ld	(hl),+(FW_BOOT)>>8
	inc	hl
	ld	(hl),0xC9
fw_init_end:
	pop	iy
	ret

FW_BOOT:
	di
	ld	a,0xC9
	ld	(H_STKE),a
	call	ERAFNK	/* the text screen, as a disk ROM leaves it */
	call	INITXT	/* (with none, BASIC has not set it up yet: */
	di	/* the logo of the BIOS is still there) */
	call	HW_RAM	/* the RAM of the interface, if it has some */
	di	/* (not at INIT: the BIOS calls it by CALSLT, */
		/* which gives page 3 its slot back) */
	ld	hl,(HIMEM)	/* the page-3 part, under HIMEM; when the */
	call	fw_boot_base	/* stack is in that area (with no disk */
	ld	b,h	/* ROM, BASIC has its stack right under */
	ld	c,l	/* HIMEM), under the stack instead */
	ld	hl,0
	add	hl,sp
	ex	de,hl	/* DE = SP */
	ld	h,b
	ld	l,c
	or	a
	sbc	hl,de	/* base - SP */
	ld	h,b
	ld	l,c
	jr	nc,fw_boot_top	/* SP at or below the base */
	ld	hl,(HIMEM)
	or	a
	sbc	hl,de	/* HIMEM - SP */
	ld	h,b
	ld	l,c
	jr	c,fw_boot_top	/* SP above HIMEM */
	jr	z,fw_boot_top
	ld	hl,0-0x40
	add	hl,sp
	call	fw_boot_base
fw_boot_top:
	ld	a,h	/* sector 0 runs at C000h-C3FFh */
	cp	+(BOOTSEC+0x400)>>8
	jp	c,fw_boot_fail
	push	hl
	ex	de,hl
	ld	hl,P3_ROM
	ld	bc,P3_CODE_END
	ldir
	pop	de	/* DE = base */
	ld	hl,P3_ADJ	/* its absolute addresses */
fw_boot_adj:
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	a,b
	or	c
	jr	z,fw_boot_adjd
	push	hl
	ld	h,b
	ld	l,c
	add	hl,de
	ld	a,(hl)
	add	a,e
	ld	(hl),a
	inc	hl
	ld	a,(hl)
	adc	a,d
	ld	(hl),a
	pop	hl
	jr	fw_boot_adj
fw_boot_adjd:
	ld	ixh,d
	ld	ixl,e	/* IX = base: the descriptor */
	ld	hl,S_VARS
	add	hl,de
	push	hl
	pop	iy
	push	hl	/* zero the variables */
	ld	(hl),0
	pop	de
	push	de
	inc	de
	ld	bc,V_SIZE-1
	ldir
	pop	hl
	ld	a,ixl
	ld	(iy+V_BASE),a
	ld	a,ixh
	ld	(iy+V_BASE+1),a
	call	FIND_BOOT	/* the same device as at INIT; S_PART is 0 */
	jp	c,fw_boot_fail
	ld	a,(iy+V_BASE)
	ld	ixl,a
	ld	a,(iy+V_BASE+1)
	ld	ixh,a

	call	GETSLOT
	ld	(ix+S_FWSLOT),a
	ld	a,(iy+V_DEV)
	ld	(ix+S_DEV),a
	push	ix
	pop	hl
	ld	de,S_DRV
	add	hl,de
	ex	de,hl
	ld	hl,HW_DRVNAME
	ld	bc,11
	ldir

	ld	a,(DRVTBL)	/* the RAM: that of the disk ROM, or the */
	or	a	/* slot of page 3 in all pages */
	ld	a,(RAMAD0+3)
	jr	nz,fw_boot_ram
	ld	hl,RAMAD0	/* no disk ROM: nothing set its variables */
	ld	de,RAMAD0+1	/* up (BASIC used that memory), so no */
	ld	bc,P3BDOS-RAMAD0-1	/* drive and no DPB yet */
	ld	(hl),0
	ldir
	call	GET3SLOT
	ld	hl,RAMAD0
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
fw_boot_ram:
	ld	(ix+S_RAMSLOT),a
	push	ix
	pop	hl
	ld	(DOSHIM),hl	/* the system goes under it */
	ld	a,(DRVTBL)	/* with no disk ROM, the sector buffer */
	or	a	/* it would have given goes under it too, */
	jr	nz,fw_boot_buf	/* and BASIC ends there */
	ld	de,0-512
	add	hl,de
	ld	(D_SECBUF),hl
	ld	(D_DIRBUF),hl
	ld	(HIMSAV),hl
	ld	(HIMEM),hl
	ld	(DOSHIM),hl
	ld	hl,512
	ld	(D_MAXSEC),hl
fw_boot_buf:

	push	iy	/* page 0 of RAM: the template in V_BUF */
	pop	hl
	ld	de,V_BUF
	add	hl,de
	push	hl
	ld	(hl),0
	ld	d,h
	ld	e,l
	inc	de
	ld	bc,255
	ldir
	pop	hl
	push	hl
	ld	bc,0x0000
	ld	de,S_WBOOT
	call	fw_p0jp
	ld	c,0x05
	ld	de,S_BDOS
	call	fw_p0jp
	ld	c,0x0C
	ld	de,S_RDSLT
	call	fw_p0jp
	ld	c,0x14
	ld	de,S_WRSLT
	call	fw_p0jp
	ld	c,0x1C
	ld	de,S_CALSLT
	call	fw_p0jp
	ld	c,0x24
	ld	de,S_ENASLT
	call	fw_p0jp
	ld	c,0x30
	ld	de,S_CALLF
	call	fw_p0jp
	ld	c,0x38
	ld	de,S_IRQ
	call	fw_p0jp
	pop	hl	/* to 0000h, with the RAM in page 0 */
	ld	bc,256
	ld	de,S_P0COPY
	call	CALL_STUB

	ld	a,0xC3	/* F37Dh: the BDOS too */
	ld	(P3BDOS),a
	push	ix
	pop	hl
	ld	de,S_BDOS
	add	hl,de
	ld	(P3BDOS+1),hl

	push	iy	/* sector 0 again (V_BUF was the template), */
	pop	hl	/* through the descriptor, as its code reads */
	ld	de,V_BUF
	add	hl,de
	push	hl
	ld	bc,0
	ld	de,0
	ld	a,1
	call	FW_READ
	pop	hl
	or	a
	jr	nz,fw_boot_fail
	push	hl
	call	IS_BOOT
	pop	hl
	jr	c,fw_boot_fail
	ld	sp,KBUF+0x100	/* the stack may be at C000h (a disk ROM */
	ld	de,BOOTSEC	/* has it under C200h): the one of the */
	ld	bc,512	/* system, and sector 0 at C000h */
	ldir
	push	ix
	pop	hl
	ld	de,S_START
	add	hl,de
	jp	(hl)

fw_boot_fail:
	ld	hl,FAIL_S
fw_boot_fail_l:
	ld	a,(hl)
	or	a
	ret	z
	call	CHPUT
	inc	hl
	jr	fw_boot_fail_l

/* HL := the base of the page-3 part under HL, page aligned */
fw_boot_base:
	ld	de,0-P3_SIZE
	add	hl,de
	ld	l,0
	ret

/* A "JP base+DE" at offset C of the template HL; HL is kept */
fw_p0jp:
	push	hl
	ld	b,0
	add	hl,bc
	ld	(hl),0xC3
	inc	hl
	push	ix
	ex	(sp),hl
	add	hl,de
	ex	de,hl
	pop	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	hl
	ret

/* A := the slot of page 1 (this firmware) */
GETSLOT:
	call	RSLREG
	rrca
	rrca
	and	3
	ld	c,a
	ld	b,0
	ld	hl,EXPTBL
	add	hl,bc
	bit	7,(hl)
	ld	a,c
	ret	z
	ld	hl,SLTTBL
	add	hl,bc
	ld	a,(hl)
	and	0x0C
	or	c
	or	0x80
	ret

/* A := the slot of page 3 */
GET3SLOT:
	in	a,(0xA8)
	rlca
	rlca
	and	3
	ld	c,a
	ld	b,0
	ld	hl,EXPTBL
	add	hl,bc
	bit	7,(hl)
	ld	a,c
	ret	z
	ld	hl,SLTTBL
	add	hl,bc
	ld	a,(hl)
	rrca
	rrca
	rrca
	rrca
	and	0x0C
	or	c
	or	0x80
	ret

/* --- The boot device: the first one that has the system.  Output: Cy if */
/* none; else V_DEV, V_PART and the filesystem are set. */
/* --- The boot device: every device is initialized, and the first one */
/* whose sector 0 is a boot record is it.  Output: Cy if none; else V_DEV */
/* and that sector in V_BUF. */
FIND_BOOT:
	ld	a,1
find_boot_init:
	push	af
	call	HW_INIT
	pop	af
	inc	a
	cp	FW_DEVICES+1
	jr	nz,find_boot_init
	ld	a,1
find_boot_l:
	ld	(iy+V_DEV),a
	xor	a	/* sector 0 to V_BUF */
	ld	(iy+V_LBA),a
	ld	(iy+V_LBA+1),a
	ld	(iy+V_LBA+2),a
	ld	(iy+V_LBA+3),a
	push	iy
	pop	hl
	ld	de,V_BUF
	add	hl,de
	push	hl
	ld	a,(iy+V_DEV)
	call	HW_READ
	pop	hl
	call	nc,IS_BOOT
	ret	nc
	ld	a,(iy+V_DEV)
	inc	a
	cp	FW_DEVICES+1
	jr	nz,find_boot_l
	scf
	ret

/* NC if the sector at HL is a boot record: Z80 code that begins with a */
/* jump (JR or JP), and the signature 55h AAh at its end */
IS_BOOT:
	ld	a,(hl)
	cp	0x18
	jr	z,is_boot_sig
	cp	0xC3
	scf
	ret	nz
is_boot_sig:
	ld	de,510
	add	hl,de
	ld	a,(hl)
	cp	0x55
	scf
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	0xAA
	scf
	ret	nz
	or	a
	ret

SET_LBA:
	ld	a,(iy+V_PART)
	add	a,e
	ld	(iy+V_LBA),a
	ld	a,(iy+V_PART+1)
	adc	a,d
	ld	(iy+V_LBA+1),a
	ld	a,(iy+V_PART+2)
	adc	a,c
	ld	(iy+V_LBA+2),a
	ld	a,(iy+V_PART+3)
	adc	a,b
	ld	(iy+V_LBA+3),a
	ret

/* Read the sector V_LBA to HL; a destination in page 0 (the RAM there, at */
/* the boot) is written with the RAM in page 0.  Output: Cy on error. */
READ_ABS:
	ld	a,h
	cp	0x40
	jr	nc,read_abs_d
	ld	a,(iy+V_BASE+1)
	or	a
	jr	z,read_abs_d
	ld	de,S_P0RAM
	call	CALL_STUB
	ld	a,(iy+V_DEV)
	call	HW_READ
	ld	de,S_P0BIOS
	jp	CALL_STUB
read_abs_d:
	ld	a,(iy+V_DEV)
	jp	HW_READ

/* Call the routine DE of the page-3 part; AF and the others are kept */
CALL_STUB:
	push	hl
	push	af
	ld	l,(iy+V_BASE)
	ld	h,(iy+V_BASE+1)
	add	hl,de
	pop	af
	ex	(sp),hl
	ret


/* --- What the boot code and the system call, through the page-3 part */
/* (page 0 is the BIOS) */

/* Read A sectors from the sector BC DE plus the base of the descriptor */
/* (S_PART), of its device (S_DEV), to HL.  Output: A = 0, or 1 on error. */
FW_READ:
	ld	(iy+V_TMP),a
	push	hl
	push	de
	ld	l,(iy+V_BASE)
	ld	h,(iy+V_BASE+1)
	ld	de,S_PART
	add	hl,de
	ld	a,(hl)
	ld	(iy+V_PART),a
	inc	hl
	ld	a,(hl)
	ld	(iy+V_PART+1),a
	inc	hl
	ld	a,(hl)
	ld	(iy+V_PART+2),a
	inc	hl
	ld	a,(hl)
	ld	(iy+V_PART+3),a
	ld	de,S_DEV-S_PART-3
	add	hl,de
	ld	a,(hl)
	ld	(iy+V_DEV),a
	pop	de
	pop	hl
	dec	a	/* devices 1 to FW_DEVICES */
	cp	FW_DEVICES
	ld	a,1
	ret	nc
fw_read_l:
	push	bc
	push	de
	push	hl
	call	SET_LBA
	pop	hl
	push	hl
	call	READ_ABS
	pop	hl
	pop	de
	pop	bc
	ld	a,1
	ret	c
	inc	h
	inc	h
	inc	e
	jr	nz,fw_read_n
	inc	d
	jr	nz,fw_read_n
	inc	bc
fw_read_n:
	dec	(iy+V_TMP)
	jr	nz,fw_read_l
	xor	a
	ret

BDOS_DISP:
	ld	a,c
	cp	2
	jr	z,bdos_conout
	cp	1
	jr	z,bdos_conin
	cp	6
	jr	z,bdos_dirio
	cp	7
	jr	z,bdos_in
	cp	8
	jr	z,bdos_in
	cp	0x0B
	jr	z,bdos_const
	cp	0x0C
	jr	z,bdos_ver
	cp	0x19
	jr	z,bdos_zero
	cp	0x1A
	jr	z,bdos_zero
	cp	0x6F	/* _DOSVER: B as it was (a DOS 1 BDOS) */
	jr	z,bdos_zero
	ld	a,0xFF
	ret
bdos_conout:
	ld	a,e
	jp	CHPUT
bdos_conin:
	call	CHGET
	push	af
	call	CHPUT
	pop	af
	ld	l,a
	ret
bdos_dirio:
	ld	a,e
	inc	a
	jr	nz,bdos_conout
	call	CHSNS
	jr	z,bdos_zero
bdos_in:
	call	CHGET
	ld	l,a
	ret
bdos_const:
	call	CHSNS
	jr	z,bdos_zero
	ld	a,0xFF
	ret
bdos_ver:
	ld	hl,0x0022
bdos_zero:
	xor	a
	ret

/*----------------------------------------------------------------------------*/
/* The page-3 part: copied under HIMEM at the boot, with the addresses in    */
/* P3_ADJ moved there.  The descriptor first, then the BDOS entry: the      */
/* system finds the descriptor 32 bytes below (0006h).                      */
/*----------------------------------------------------------------------------*/

P3_ROM:
	.phase	0
S_DESC:
	.ascii	"MSXBOOT2"
S_JREAD:	/* 8: read BC DE (plus S_PART), A sectors, to HL */
a01:	jp	S_READ
S_JRES:	/* 11: reserved */
a02:	jp	S_NONE
S_PART:	/* 14: the base of the sectors of S_JREAD: 0 at the boot */
	.ds	4
S_FWSLOT:	/* 18: the slot of the interface */
	.db	0
S_DEV:	/* 19: the device of S_JREAD: the boot device */
	.db	0
S_DRV:	/* 20: the driver file, as in a directory entry */
	.ds	11
S_RAMSLOT:	/* 31: the slot of RAM */
	.db	0

S_BDOS:	/* 32 */
	ld	a,c
	cp	9
	jr	z,s_strout
	push	ix
	ld	ix,BDOS_DISP
	jr	s_fwc
s_strout:	/* _STROUT: the string may be in page 0 */
	ld	a,(de)
	cp	0x24
	ret	z
	push	de
	ld	e,a
	ld	c,2
a03:	call	S_BDOS
	pop	de
	inc	de
	jr	s_strout

S_NONE:
	ld	a,0xFF
	ret
S_READ:
	push	ix
	ld	ix,FW_READ
s_fwc:
a05:	call	S_FWCALL
	pop	ix
	ret

/* Call IX of the firmware: BIOS in page 0, the firmware in page 1, IY */
/* the variables; AF, BC, DE, HL go and come back */
S_FWCALL:
	push	iy
a06:	ld	iy,S_VARS
	ld	(iy+V_TMP),a
	di
a07:	call	S_P0BIOS
	push	hl
	push	de
	push	bc
a08:	ld	a,(S_FWSLOT)
	ld	h,0x40
	call	ENASLT
	pop	bc
	pop	de
	pop	hl
	ld	a,(iy+V_TMP)
a09:	call	s_jpix
	push	af
	push	hl
	push	de
	push	bc
a10:	ld	a,(S_RAMSLOT)
	ld	h,0x40
	call	ENASLT
	pop	bc
	pop	de
	pop	hl
	pop	af
a11:	call	S_P0RAM
	pop	iy
	ei
	ret
s_jpix:
	jp	(ix)

/* Page 0 := the BIOS or the RAM; every register is kept.  The secondary */
/* slot register is written only for the primary slot of page 3 (another */
/* one keeps what the BIOS selected). */
S_P0BIOS:
	push	af
	ld	a,(EXPTBL)
	jr	s_p0set
S_P0RAM:
	push	af
a12:	ld	a,(S_RAMSLOT)
s_p0set:
	push	bc
	push	hl
	ld	b,a
	and	3
	ld	c,a
	bit	7,b
	jr	z,s_p0prim
	in	a,(0xA8)
	rlca
	rlca
	and	3
	cp	c
	jr	nz,s_p0prim
	ld	a,b
	rrca
	rrca
	and	3
	ld	l,a
	ld	a,(0xFFFF)
	cpl
	and	0xFC
	or	l
	ld	(0xFFFF),a
	push	af	/* and the BIOS copy of it */
	ld	a,+(SLTTBL)&0xFF
	add	a,c
	ld	l,a
	ld	h,+(SLTTBL)>>8
	pop	af
	ld	(hl),a
s_p0prim:
	in	a,(0xA8)
	and	0xFC
	or	c
	out	(0xA8),a
	pop	hl
	pop	bc
	pop	af
	ret

S_RDSLT:
a13:	call	S_P0BIOS
	call	0x000C
a14:	jp	S_P0RAM
S_WRSLT:
a15:	call	S_P0BIOS
	call	0x0014
a16:	jp	S_P0RAM
S_CALSLT:
a17:	call	S_P0BIOS
	call	0x001C
a18:	jp	S_P0RAM
S_ENASLT:
a19:	call	S_P0BIOS
	call	0x0024
a20:	jp	S_P0RAM
S_CALLF:	/* RST 30h, slot, address */
	ex	(sp),hl
	push	af
	push	de
	ld	a,(hl)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	push	de
	pop	ix
	push	af
	pop	iy
	pop	de
	pop	af
	ex	(sp),hl
a21:	jp	S_CALSLT
S_IRQ:
	push	af
a22:	call	S_P0BIOS
	call	0x0038
	di
a23:	call	S_P0RAM
	pop	af
	ei
	ret
S_WBOOT:
a24:	call	S_P0BIOS
	jp	0
S_P0COPY:	/* HL (page 3) to 0000h (page 0), BC bytes */
a25:	call	S_P0RAM
	ld	de,0
	ldir
a26:	jp	S_P0BIOS
S_START:	/* RAM in page 1 and page 0, and sector 0 */
a27:	ld	a,(S_RAMSLOT)
	ld	h,0x40
	call	ENASLT
a28:	call	S_P0RAM
	ld	sp,KBUF+0x100
a04:	ld	ix,S_DESC
a29:	ld	a,(S_DEV)
	ei
	jp	BOOTSEC
P3_CODE_END:
S_VARS = P3_CODE_END
P3_SIZE = S_VARS+V_ALL
	.dephase

P3_ADJ:
	.dw	a01+1, a02+1, a03+1, a04+2, a05+1, a06+2, a07+1, a08+1, a09+1
	.dw	a10+1, a11+1, a12+1, a13+1, a14+1, a15+1, a16+1, a17+1, a18+1
	.dw	a19+1, a20+1, a21+1, a22+1, a23+1, a24+1, a25+1, a26+1, a27+1
	.dw	a28+1, a29+1
	.dw	0
__endasm;
