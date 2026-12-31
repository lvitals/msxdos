#include "kernel.h"

__asm
	.globl	Q_P3_BUILD, Q_P3_SIZE, Q_P3_ROM_SIZE
	.text
/* The page-3 part of the kernel: the interrupt stack, the stack for calling
 * KBDOS, the RAM resident code (mapper support, page-0 and general slot
 * switching, interrupt entry) and the fixed jumps of the page-3 data area
 * that lead to it.  The ROM builds it in place, in the page-3 RAM it has just
 * allocated; a bootstrap that still runs on another kernel builds it in the
 * kernel data segment, for the page-3 address it has reserved, to be copied
 * there when the kernel is published.  Both run this same code. */

Q_P3_SIZE:

/* Return the size of the area, both stacks and the code, and where the hook */
/* gateways are in the code. */
/* Returns:   HL = size */
/* DE = Offset of the timer interrupt gateway in the code */
/* BC = Offset of the extended BIOS gateway in the code */

	ld	hl,IRQS_SZ+BDS_SZ+P3_RAM_SIZE
	ld	de,_KG_TIMI
	ld	bc,_KG_EXTBIO
	ret

Q_P3_ROM_SIZE:

/* Return the size of the area of a kernel in ROM, without the code only */
/* a kernel loaded into RAM has. */
/* Returns:   HL = size */

	ld	hl,IRQS_SZ+BDS_SZ+P3_COMMON_SIZE
	ret

Q_P3_BUILD:

/* Build the area and patch the code for the machine and the kernel. */

/* Entry:     HL = Where the area is written (load address) */
/* DE = Where it will run, in page-3 (run address) */
/* BC = Where the fixed data area (DATABASE...) is written */
/* A = Kernel code segment */
/* IY = Address of the current-bank variable of a kernel loaded into */
/* RAM, or 0 for a kernel in ROM */
/* Returns:   Carry clear */
/* Corrupts:  AF,BC,DE,HL,IX */

	push	hl	/* (ix+6) load address */
	push	af	/* (ix+5) code segment */
	push	hl
	ld	hl,-DATABASE
	add	hl,bc
	ex	(sp),hl	/* (ix+2) fixed data offset */
	ex	de,hl
	ld	bc,IRQS_SZ+BDS_SZ
	add	hl,bc
	ex	de,hl
	push	de	/* (ix+0) where the code runs */
	ld	ix,0
	add	ix,sp

/* +++++  ALLOCATE INTERRUPT STACK  +++++ */

	ld	(hl),0	/* Zero the whole of the stack */
	ld	e,l	/* to make checking for stack */
	ld	d,h	/* overflow easier. */
	inc	de
	ld	bc,IRQS_SZ
	ldir
	push	hl	/* Set up a pointer to the */
	ld	hl,-BDS_SZ	/* top of the stack. */
	ld	bc,IRQ_STACK
	call	p3_fixed_run
	pop	hl

/* +++++  ALLOCATE STACK FOR CALLING BDOS  +++++ */

	ld	bc,BDS_SZ
	ldir
	push	hl	/* Set up a pointer to the */
	ld	hl,0	/* top of the stack. */
	ld	bc,BDOS_STACK
	call	p3_fixed_run
	pop	hl

	ex	de,hl
	ld	bc,P3_RAM_SIZE	/* Copy RAM resident code */
	call	p3_is_ram	/* into the new RAM: a kernel */
	jr	nz,p3_copy	/* in ROM has no use for the */
	ld	bc,P3_COMMON_SIZE	/* last part. */
p3_copy:
	ld	hl,P3_RAM_START
	ldir

/* +++++  CREATE THE JUMP TABLE IN PAGE-3  +++++ */

	ld	l,(ix+0)	/* The jumps lead to where the */
	ld	h,(ix+1)	/* code will run. */
	push	hl
	ld	bc,JUMPBASE
	call	p3_fixed
	ld	hl,P3_OFFSET_TAB
map_jump_loop:
	ld	e,(hl)	/* Get next offset from table */
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	e
	jr	z,map_jumps_done	/* Exit at end of table */
	ex	(sp),hl
	ex	de,hl	/* Add address of start of */
	add	hl,de	/* RAM code (in (SP)) to */
	ex	de,hl	/* this offset in DE. */
	ex	(sp),hl
	ld	a,0xC3	/* Put a jump instruction in */
	ld	(bc),a
	inc	bc
	ld	a,e
	ld	(bc),a	/* Put the destination address */
	inc	bc	/* of the jump in. */
	ld	a,d
	ld	(bc),a
	inc	bc
	jr	map_jump_loop	/* Loop for next one. */

map_jumps_done:
	ld	hl,_IRQ
	pop	de	/* Get RAM code address back */
	add	hl,de
	ex	de,hl
	ld	bc,D_IRQ
	call	p3_fixed
	ld	a,0xC3
	ld	(hl),a
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d

/* From here on DE is where the code was written, and the patches go there. */

	ld	l,(ix+6)
	ld	h,(ix+7)
	ld	de,IRQS_SZ+BDS_SZ
	add	hl,de
	ex	de,hl

/* +++++  ADJUST ALL ABSOLUTE REFERENCES  +++++ */

	ld	hl,P3_ADJUST_TAB
	call	p3_adjust
	call	p3_is_ram
	ld	hl,P3_ADJUST_RAM
	call	nz,p3_adjust
	jr	adjust_done

p3_adjust:
	ld	c,(hl)	/* Loop to adjust all absolute */
	inc	hl	/* references within the */
	ld	b,(hl)	/* downloaded code. */
	inc	hl
	ld	a,b	/* BC := offset of next to adjust */
	or	c
	ret	z	/* Zero => end of table */
	push	hl
	ld	h,b
	ld	l,c
	add	hl,de	/* HL := address to adjust */
	ld	a,(hl)
	add	a,(ix+0)	/* Add the address the code */
	ld	(hl),a	/* runs at onto the offset */
	inc	hl	/* which is already at this */
	ld	a,(hl)	/* address. */
	adc	a,(ix+1)
	ld	(hl),a
	pop	hl
	jr	p3_adjust	/* Loop for next entry. */

adjust_done:
/* [HF] an interim solution while kernel is paged in. */
	ld	a,(ix+5)
	ld	hl,_patch_53+1	/* Patch segment number of */
	add	hl,de	/* kernel code int IRQ. */
	ld	(hl),a

/* +++++  KERNEL LOADED INTO RAM  +++++ */

	push	iy
	pop	bc
	ld	a,b
	or	c
	jr	z,p3_not_ram
	ld	hl,_kbank_1+1	/* The current bank variable, */
	call	p3_patch_word
	ld	hl,_kbank_2+1
	call	p3_patch_word
	ld	hl,_kbank_3+1
	call	p3_patch_word
	ld	hl,_kbank_4+1
	call	p3_patch_word
	ld	hl,_kbank_5+1
	call	p3_patch_word
	ld	hl,_kbank_6+1
	call	p3_patch_word
	ld	hl,_kcalslt	/* and CALSLT and ENASLT go */
	ld	bc,_CALSLT	/* through the kernel slot */
	call	p3_patch_jump	/* routines. */
	ld	hl,_kenaslt
	ld	bc,_ENASLT
	call	p3_patch_jump
	ld	hl,_krdwr	/* and RDSLT and WRSLT too; */
	ld	bc,_rdslt_wrslt
	call	p3_patch_jump
	ld	hl,_kput_user	/* PUT_USER gives page-1 back. */
	ld	bc,_put_user_tpa
	call	p3_patch_jump
p3_not_ram:

/* +++++  PATCH P0_RAM SWITCHING ROUTINE  +++++ */

	ld	a,(RAMAD3)
	and	3	/* Patch primary RAM slot */
	ld	hl,_patch_15+1	/* number into P0_RAM code */
	add	hl,de
	ld	(hl),a
	ld	c,a	/* Save primary slot number */
	ld	b,0	/* in BC. */
	rlca
	rlca
	rlca
	rlca
	or	c
	ld	hl,_patch_65+1	/* Patch primary RAM slot */
	add	hl,de	/* number into PUT_BDOS */
	ld	(hl),a

	ld	a,(RAMAD3)
	bit	7,a	/* Skip if RAM slot is not */
	jr	z,ram_not_exp	/* expanded. */
	ld	hl,_patch_11
	add	hl,de
	ld	(hl),b	/* If RAM slot is expanded then */
	inc	hl	/* patch out the relative jump. */
	ld	(hl),b
	ld	hl,_patch_60
	add	hl,de
	ld	(hl),b
	inc	hl
	ld	(hl),b
	ld	hl,_patch_62
	add	hl,de
	ld	(hl),b
	inc	hl
	ld	(hl),b

	ld	hl,_patch_16
	add	hl,de
	.db	0x36	/* Patch the RET at RE_RAM. */
	.db	0x32	/* sta */

	rrca
	rrca	/* Patch secondary RAM slot */
	and	3	/* number into the P0_RAM */
	ld	hl,_patch_13+1	/* code. */
	add	hl,de
	ld	(hl),a
	ld	l,a
	rlca
	rlca
	rlca
	rlca
	or	l
	ld	hl,_patch_63+1	/* Patch secondary RAM slot */
	add	hl,de	/* number into PUT_BDOS */
	ld	(hl),a

	push	de
	ld	hl,SLTTBL	/* Work out the address of the */
	add	hl,bc	/* correct secondary slot reg */
	ex	de,hl	/* image variable depending */
	ld	bc,_patch_14+1
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	bc,_patch_16-_patch_14-1	/* ... also patch it into */
	add	hl,bc	/* the RE_RAM code. */
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	bc,_patch_61-_patch_16-1
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	bc,_patch_64-_patch_61-1
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	de

ram_not_exp:

/* +++++  PATCH P0_BIOS SWITCHING ROUTINE & other bits  +++++ */

	ld	a,(EXPTBL)
	and	3	/* Patch primary BIOS slot */
	ld	hl,_patch_25+1	/* number into P0_BIOS code */
	add	hl,de
	ld	(hl),a
	ld	c,a	/* Save primary slot number */
	ld	b,0	/* in BC. */

	rrca	/* Patch primary BIOS slot */
	rrca	/* number in page-3 position */
	ld	hl,_patch_52+1	/* into RE_BIOS routine. */
	add	hl,de
	ld	(hl),a

	ld	a,(EXPTBL)
	bit	7,a	/* Skip if BIOS slot is not */
	jr	z,bios_not_exp	/* expanded. */
	ld	hl,_patch_20
	add	hl,de
	ld	(hl),b	/* If BIOS slot is expanded then */
	inc	hl	/* patch out the relative jump. */
	ld	(hl),b

	rrca
	rrca	/* Patch secondary BIOS slot */
	and	3	/* number into the P0_BIOS */
	ld	hl,_patch_23+1	/* code. */
	add	hl,de
	ld	(hl),a

	ld	a,(RAMAD3)	/* If BIOS is in same primary */
	xor	c	/* slot as RAM then patch out */
	and	3	/* a jump to enable special */
	jr	nz,bios_not_ram	/* case code to directly */
	ld	hl,_patch_26	/* access the secondary slot */
	add	hl,de	/* register in page-3. */
	.db	0x36	/* mvi m */
	.db	0x32	/* sta */
	inc	hl
	ld	(hl),0xFF
	inc	hl
	ld	(hl),0xFF
	jr	bios_is_ram

bios_not_ram:
	.db	0x3E	/* If BIOS slot is expanded and */
	.db	0xF5	/* is in a different primary */
	ld	hl,_patch_30	/* slot from the RAM then */
	add	hl,de	/* enable the saving of the BIOS */
	ld	(hl),a	/* secondary slot register. */
	ld	hl,_patch_40	/* Put a "PUSH AF" in "P0_CALL" */
	add	hl,de
	ld	(hl),a	/* .... also in "FLUSH" */
	ld	hl,_patch_50
	add	hl,de
	ld	(hl),a	/* .... also in "GO_IRQ" */
	ld	hl,_patch_51
	add	hl,de	/* Change "JP P0_RAM" into a */
	.db	0x36	/* "CALL" in "GO_IRQ" */
	.db	0xCD	/* call */
	ld	hl,_patch_31
	add	hl,de	/* Patch the "JR" out of */
	ld	(hl),b	/* "P0_CALL" */
	inc	hl
	ld	(hl),b
	ld	hl,_patch_41
	add	hl,de	/* .... also patch it out */
	ld	(hl),b	/* of "FLUSH" */
	inc	hl
	ld	(hl),b

bios_is_ram:
	push	de
	ld	hl,SLTTBL	/* Work out the address of the */
	add	hl,bc	/* correct secondary slot reg */
	ex	de,hl	/* image variable depending */
	ld	bc,_patch_22+1	/* on the primary BIOS slot. */
	add	hl,bc
	ld	(hl),e	/* Patch this address into */
	inc	hl	/* the P0_BIOS code in both */
	ld	(hl),d	/* places where it occurs. */
	ld	bc,_patch_24-_patch_22
	add	hl,bc
	ld	(hl),d
	dec	hl
	ld	(hl),e
	pop	de

bios_not_exp:

/* +++++  SET UP SUPPORT SUPER TURBO MODE RUTINE  +++++ */

#if STURBO

/* This code has been removed in msxdos. */
/* Now the Z80 mode will be enabled for disk access */
/* only on legacy drivers that have the Z80 mode enabled. */
/* This mode is enabled by default for all legacy drivers, */
/* and can be disabled by using the Z80MODE function call. */

#if 0

	ld	a,(0x2D)	/* VERSION */
	cp	3
	jr	c,bios_not_superturbo
	ld	hl,_patch_70
	add	hl,de
	ld	(hl),0	/* set nop * 2 */
	inc	hl
	ld	(hl),0
	ld	hl,_patch_71
	add	hl,de
	ld	(hl),0	/* set nop * 2 */
	inc	hl
	ld	(hl),0

#endif

bios_not_superturbo:
#endif

/* +++++  SET UP AUXIN, AUXOUT AND BDOS JUMPS  +++++ */

	ld	e,(ix+0)	/* The jumps lead to where the */
	ld	d,(ix+1)	/* code will run. */
	ld	hl,P3_JUMP_TABLE	/* Loop to set up the page-3 */
jump_tab_loop:
	ld	c,(hl)	/* fixed jumps. */
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	a,b
	or	c	/* Exit if address of jump is */
	jr	z,jump_tab_done	/* zero. */
	push	hl
	call	p3_fixed
	pop	hl
	ld	a,0xC3
	ld	(bc),a	/* Put the jump instruction in. */
	inc	bc
	push	de
	ld	e,(hl)
	inc	hl	/* Get offset into downloaded */
	ld	d,(hl)	/* code. */
	inc	hl
	ex	(sp),hl
	ex	de,hl
	bit	7,h	/* If this is the page-3 entry */
	jr	nz,absolute_jump	/* it it an absolute address. */
	add	hl,de	/* Add on base address to get */
absolute_jump:
	ld	a,l	/* actual destination address. */
	ld	(bc),a
	inc	bc	/* Store destination address as */
	ld	a,h	/* destination of jump. */
	ld	(bc),a
	pop	hl
	jr	jump_tab_loop
jump_tab_done:
	pop	hl	/* Drop the frame. */
	pop	hl
	pop	af
	pop	hl
	or	a
	ret	/* Return NC to indicate success */

/* Is this a kernel loaded into RAM (IY not zero)?  Return NZ if it is. */
/* Corrupts:  AF */

p3_is_ram:
	push	hl
	push	iy
	pop	hl
	ld	a,h
	or	l
	pop	hl
	ret

/* Store BC at offset HL of the code being written (DE). */
/* Corrupts:  HL */

p3_patch_word:
	add	hl,de
	ld	(hl),c
	inc	hl
	ld	(hl),b
	ret

/* Put at offset BC of the code a jump to offset HL of the code where it */
/* runs. */
/* Corrupts:  AF,BC,HL */

p3_patch_jump:
	push	de
	ld	e,(ix+0)
	ld	d,(ix+1)
	add	hl,de	/* HL := where the target runs */
	pop	de
	push	hl
	ld	h,b
	ld	l,c
	add	hl,de	/* HL := where the jump is written */
	pop	bc
	ld	(hl),0xC3
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),b
	ret

/* Where fixed address BC is in the data area being written. */
/* Returns:   BC = HL = that address */
/* Corrupts:  F */

p3_fixed:
	ld	l,(ix+2)
	ld	h,(ix+3)
	add	hl,bc
	ld	b,h
	ld	c,l
	ret

/* Store at fixed address BC the address HL bytes after where the code runs. */
/* Corrupts:  AF,BC,HL */

p3_fixed_run:
	push	de
	ld	e,(ix+0)
	ld	d,(ix+1)
	add	hl,de
	ex	de,hl
	call	p3_fixed
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	de
	ret

P3_JUMP_TABLE:
	.dw	D_DOSON, S_DOSON
	.dw	D_DOSOFF, S_DOSOFF
	.dw	XFER, _XFER
	.dw	D_AUXIN, AUXBODY
	.dw	D_AUXOUT, AUXBODY+5
	.dw	GO_BIOS, _GO_BIOS
	.dw	GO_BDOS, _GO_BDOS
	.dw	BDOS, _BDOS_JUMP
	.dw	0

P3_RAM_START:

	.phase 0

SLOT_REG = 0xA8
P0_REG = 0xFC
P1_REG = 0xFD
P2_REG = 0xFE
P3_REG = 0xFF

/* These are the routines which switch page-1 between the  master  disk  ROM */
/* and  the  page-1 TPA RAM segment.  They are provided for use by disk drivers */
/* for compatability with MSX-DOS 1.0. */

S_DOSON:
	push	af
	ld	a,i
	push	af
	ld	a,(MASTER_SLOT)	/* Get master cartridge slot */
	jr	_dos_on_off	/* address. */

S_DOSOFF:
	push	af
	ld	a,i
	push	af
	ld	a,(RAMAD1)	/* Get RAM slot address */

_dos_on_off:
	push	hl
	push	de
	push	bc
	ld	h,0x40	/* Enable either the master */
	call	ENASLT	/* cartridge or the RAM slot */
	pop	bc	/* in page-1. */
	pop	de
	pop	hl
	pop	af
_adjust_1:
	jp	pe,_doson_was_ei
	ei
_doson_was_ei:
	pop	af
	ret

_XFER:

/* This is the routine which does an LDIR into user's RAM in page-1.  It  is */
/* provided  for  compatability with earlier versions of the system although it */
/* should  not  really be needed for disk drivers running under the new system */
/* since all transfers are done to page-2.  It contains a gross  hack  to  get */
/* around the secondary slot problems (the extra call to $DOSON). */

	push	af
	push	hl
	push	de
	push	bc
	call	GETSLOT	/* Find our current slot */
	push	af	/* address. */
	ld	a,(RAMAD1)
	ld	h,0x40
	call	ENASLT	/* Enable RAM slot in page-1 */
	pop	af
	pop	bc
	pop	de
	pop	hl
	ldir	/* Do the transfer */
	push	hl
	push	de
	push	bc
	ld	h,0x40	/* Re-enable the original */
	call	ENASLT	/* slot in page-1. */
	pop	bc
	pop	de
	pop	hl
	pop	af
	ret

_RD_LDIR:

/* This routine is used by the RAMdisk device in order to copy data to  and */
/* from  segments  in  non-primary  mapper  slots.   The required segment will */
/* already be paged in so this routine just selects the required slot,  copies */
/* the  data in the appropriate direction and then restore the master disk ROM */
/* slot and returns.  Note that this process can corrupt  the  secondary  slot */
/* register of the RAM slot and so the secondary slot  registers must be saved */
/* before calling this function and restored afterwards. */

	push	de
	push	hl
	ld	a,b
	ld	h,0x40	/* Select required slot into */
	call	ENASLT	/* page-1. */

/* Unless we enable interrupt here, interrupt will be disabled for about  105ms */
/* in  the  worst  (full  page  transfer)  case.   This  is  too  much  for the */
/* communication devices.  [HF] */

	ei
	pop	de
	pop	bc
	ld	hl,(RD_ADDR)
	ex	af,af
	jr	c,write_noswap	/* Swap source and destination */
	ex	de,hl	/* addresses if reading. */

write_noswap:
	ex	af,af
	ldir	/* Copy the data */
	ld	a,(MASTER_SLOT)
	ld	h,0x40	/* Restore master disk ROM to */
	call	ENASLT	/* page-1 and return */
	ei
	ret

_BDOS_JUMP:
	ld	(IX_BDOS),ix	/* IX doesn't survive inter-slot call. */
	ld	iy,(MASTER_SLOT-1)
	ld	ix,(D_BDOS)
	jp	CALSLT

/* These routines are used by MSX-DOS version 1 simulator. */

_JP_VECT:
	ei
	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	pop	de
	push	hl
	ld	hl,(ERR_EX_SECTOR)
	ret

_GO_DRV:

/* I don't like these routines loose sync.  [HF] */

	ex	af,af
_adjust_2:
	call	_drv_prompt

#if STURBO
_patch_70:
	jr	_go_drv_skip1_super_turbo
	push	ix
	ld	ix,0x183	/* GETCPU */
	call	P0_CALL
	push	af
	xor	a
	ld	ix,0x180	/* CHGCPU */
	call	P0_CALL
	pop	af
	pop	ix
	push	af
_go_drv_skip1_super_turbo:
#endif
	ex	af,af

	call	CALSLT

#if STURBO
_patch_71:
	jr	_go_drv_skip2_super_turbo
	ex	af,af
	pop	af
	push	ix
	ld	ix,0x180	/* CHGCPU */
	call	P0_CALL
	pop	ix
	ex	af,af
_go_drv_skip2_super_turbo:
#endif

_app_prompt:
	ex	af,af
	ld	a,(D_DOSOFF)	/* Restore $DOSON routine. */
_adjust_3:
	call	_swap_prompt
	ex	af,af
	ret

/* -------------------------------- */

_PROMPT:
	pop	af	/* Prepare to return direct to the disk */
/* driver, i.e. skip prompt routine of */
/* slave. */

_adjust_4:
	call	_app_prompt

	push	iy
	push	de
	call	GETSLOT
	push	af
_adjust_5:
	call	_GET_P2
	push	af
_adjust_6:
	call	_PUT_USER

	ld	iy,(MASTER_SLOT-1)
	ld	hl,(BK4_ADD)	/* Call prompt routine with user hook */
	push	hl	/* active, via CALLB0 since bank 4 or 6 */
	ld	hl,(D_PROMPT)	/* may be selected in the master slot */
	ld	(BK4_ADD),hl	/* (when the disk driver is called from */
	ld	ix,CALLB0	/* code in one of these banks). */
	call	CALSLT
	pop	hl
	ld	(BK4_ADD),hl

_adjust_7:
	call	_PUT_BDOS
	pop	af
_adjust_8:
	call	_PUT_P2
	pop	af
	ld	h,0x40
	call	ENASLT
	pop	de
	pop	iy

_drv_prompt:
	.db	0x3E	/* Kill $DOSON routine while disk driver */
	.db	0xC9	/* is active. */

_swap_prompt:
	ld	(D_DOSON),a
	exx
	ld	hl,H_PROMPT
_adjust_9:
	ld	de,_prompt_save
	ld	b,3
_swap_loop:
	ld	c,(hl)
	ld	a,(de)
	ld	(hl),a
	ld	a,c
	ld	(de),a
	inc	hl
	inc	de
	djnz	_swap_loop
	exx
	ret

_prompt_save:
_adjust_10:
	jp	_PROMPT

/* This routine enables the kernel code and its data segments into  page-0  and */
/* page-2 place regardless of which slot is in page-0 and page-2 currently. */
/* This also saves current slots and segments in fixed work area. */

/* Corrupts: None */

_GO_BIOS:
_adjust_11:
	call	_PUT_BDOS
	call	_JP_HL
	jr	_PUT_USER

/* ---------------------------------------- */

_GO_BDOS:
_adjust_12:
	call	_PUT_BDOS
	call	KBDOS

/* ---------------------------------------- */

_PUT_USER:
	di
	push	af
_patch_60:
	jr	_ram_not_exp1

	ld	a,(SS_BDOS)	/* Select the original slots */
_patch_61:
	ld	(0),a	/* into page-0 and page-2. */
	ld	(0xFFFF),a

_ram_not_exp1:
	ld	a,(PS_BDOS)
	out	(SLOT_REG),a

_put_user_tpa:
	ld	a,(P0_TPA)	/* Restore the original segments */
_put_user_p0:
_adjust_13:
	call	_PUT_P0
	ld	a,(P2_TPA)
_adjust_14:
	call	_PUT_P2
	pop	af
	ei
_at_the_moment:
	ret

/* ---------------------------------------- */

_PUT_BDOS:
	di
	push	af
_patch_62:
	jr	_ram_not_exp2
	ld	a,(0xFFFF)	/* Get current RAM secondary */
	cpl	/* slot and save it in SS_BDOS. */
	ld	(SS_BDOS),a
	and	204	/* Page the RAM secondary slot */
_patch_63:
	or	0	/* in page-0 and page-2. */
_patch_64:
	ld	(0),a
	ld	(0xFFFF),a

_ram_not_exp2:
	in	a,(SLOT_REG)	/* Get current primary slot */
	ld	(PS_BDOS),a	/* and save it in PS_BDOS. */
	and	204	/* Page the RAM primary slot */
_patch_65:
	or	0	/* in page-0 and page-2. */
	out	(SLOT_REG),a

_adjust_15:
	call	_GET_P0
	ld	(P0_TPA),a	/* (page 3 should never change */
_adjust_16:
	call	_GET_P1
	ld	(P1_TPA),a	/* be set up). */
_adjust_17:
	call	_GET_P2
	ld	(P2_TPA),a

	ld	a,(CODE_SEG)	/* Page the KBDOS segment into */
_adjust_18:
	call	_PUT_P0
	ld	a,(DATA_SEG)	/* into page-2. */
_adjust_19:
	call	_PUT_P2
	pop	af
	ei
	ret

_P0_LDIR:

/* This routine is used by the read/write code in FISH to copy data  between */
/* disk  buffers  and  DTA segments.  The DTA segment number will be paged into */
/* page-0 and so the addresses passed must be set appropriately.   It  disables */
/* interrupts  since  it  is paging out the interrupt entry jump at 38h, and it */
/* always restores the kernel  code  segment  to  page-0  afterwards  and  then */
/* re-anables interrupts. */

/* Entry:      A = DTA segment number */
/* BC,DE,HL = LDIR parameters */
/* Returns:   BC,DE,HL = results from LDIR */
/* Corrupts:  BC,DE,HL */

	push	af
	di	/* Put required segment */
_adjust_20:
	call	_PUT_P0
	ldir	/* Do the transfer. */
	ld	a,(CODE_SEG)	/* Restore the KBDOS code */
_adjust_21:
	call	_PUT_P0
	ei
	pop	af
	ret

_P0_CALL:

/* This routine calls an MSX BIOS routine at an address  specified  in  (IX) */
/* (must be in page-0), from the kernel code segment.  All registers apart from */
/* AF' are passed to and returned from the called routine.  AF'  is  preserved. */
/* The  same  effect could be achieved by the "CALSLT" routine but this is very */
/* much quicker because it is not general purpose. */

	ex	af,af
	push	af	/* Enable the BIOS ROM in page-0 */
_adjust_22:
	call	_P0_BIOS
_patch_30:
	nop	/* register if BIOS slot is */
/* expanded. */

/* We  set  the  mapper  segments to the TPA segments, in anticipation that the */
/* called BIOS is hooked and the hook calls/refers/modifies the  page-0  and/or */
/* page-2  RAM.  Unless we switch the mapper, they are not the application RAM. */
/* However, this still encounters a problem  when  the  application  ROM  (i.e. */
/* other  than  RAM  slot) had been enabled in page-2 and the hook is JUMPED to */
/* it. */
/* This  should  be made AFTER calling P0_BIOS with interrupt disabled, because */
/* slot switching routine or interrupt vector may not be in the TPA segment. */
/* [HF] */

#if BUILTIN
_adjust_23:
	call	_GET_P2
	push	af
_adjust_24:
	call	_GET_P0
	push	af
#endif
	ld	a,(P0_TPA)	/* Put the application segments */
_adjust_25:
	call	_PUT_P0
	ld	a,(P2_TPA)
_adjust_26:
	call	_PUT_P2
	ei

	ex	af,af
	call	_JP_IX	/* Call the routine */
	ex	af,af
_adjust_27:
	call	_P0_RAM

#if BUILTIN
	pop	af
_adjust_28:
	call	_PUT_P0
	pop	af
_adjust_29:
	call	_PUT_P2
#else
	ld	a,(CODE_SEG)	/* Restore page-0 & page-2 to */
_adjust_30:
	call	_PUT_P0
	ld	a,(DATA_SEG)
_adjust_31:
	call	_PUT_P2
#endif

_patch_31:
	jr	_bios_not_exp2	/* If BIOS slot is expanded then */
	pop	af	/* restore the secondary slot */
_adjust_32:
	call	_RE_BIOS
_bios_not_exp2:
	pop	af
	ex	af,af
	ei
	ret

L__FLUSH:

/* This routine is used by the KBIOS to flush the screen output buffer.  It */
/* is  passed  a  pointer to the buffer in HL and a count in B (which is never */
/* zero).  It enables the BIOS slot in page-0 and then calls the  BIOS  output */
/* routine  for  each  character  in turn and finally restores the RAM slot to */
/* page-0.  This avoid having to do slot switching on each character and so is */
/* faster. */

/* Same problem arises as the P0_CALL routine.  [HF] */

_adjust_33:
	call	_P0_BIOS
_patch_40:
	nop	/* save old secondary slot */
/* value if expanded */

	ld	a,(P0_TPA)	/* Put the application segments */
_adjust_34:
	call	_PUT_P0

_flush_loop:
	push	hl	/* Loop to write out each */
	push	bc	/* character from the buffer */

	ld	b,(hl)	/* in turn using the CHPUT */
	ld	a,(P2_TPA)
_adjust_35:
	call	_PUT_P2
	ld	a,b
	ei

	call	0xA2	/* routine in the MSX BIOS */

	di
	ld	a,(DATA_SEG)
_adjust_36:
	call	_PUT_P2

	pop	bc	/* ROM. */
	pop	hl
	inc	hl
	djnz	_flush_loop

	ld	a,(CODE_SEG)	/* Restore page-0 to kernel */
_adjust_37:
	call	_PUT_P0

_adjust_38:
	call	_P0_RAM
_patch_41:
	jr	_bios_not_exp3	/* If BIOS slot is expanded then */
	pop	af	/* restore the secondary slot */
_adjust_39:
	call	_RE_BIOS
_bios_not_exp3:
	ei
	ret

_IRQ:

/* This is the interrupt entry routine which is  called  when  an  interrupt */
/* occurs  with the kernel code segment or the TPA page-0 segment in page-0. It */
/* does a stack switch to the interrupt stack in page-3 unless  this  stack  is */
/* already active.  After this it calls the normal MSX interrupt routine at 38h */
/* in the BIOS ROM and restores the stack if required. */

	di	/* For fail safe */
	push	af	/* Must preserve everything */
	push	hl
	push	bc
	ld	a,(IRQ_STATE)	/* Tell TIME_IRQ that a new interrupt */
	push	af	/* starts (see there). */
	ld	a,1
	ld	(IRQ_STATE),a

	ld	hl,(IRQ_STACK)	/* If the stack is already */
	or	a	/* in the IRQ_STACK area then */
	sbc	hl,sp	/* must not do another stack */
	jr	c,_irq_do_switch	/* switch so skip. */
	ld	bc,IRQS_SZ
	sbc	hl,bc
	jr	c,_irq_no_switch

_irq_do_switch:
	ld	(SP_IRQ),sp	/* Switch to the IRQ stack */
	ld	sp,(IRQ_STACK)	/* in page-3. */
_adjust_40:
	call	_GO_IRQ
	ld	sp,(SP_IRQ)	/* Restore user's stack and */
	jr	_irq_return	/* jump to return. */

_irq_no_switch:
_adjust_41:
	call	_GO_IRQ
_irq_return:
	pop	af
	ld	(IRQ_STATE),a
	pop	bc
	pop	hl	/* Restore registers and return */
	pop	af	/* with interrupts enabled. */
	ei
	ret

/* -------------------------------- */

_GO_IRQ:
_adjust_42:
	call	_P0_BIOS
_patch_50:
	nop	/* save sec. slot register if expanded */

/* We  set  the  mapper  segments  to the application, in anticipation that the */
/* interrupts are hooked and are directed to the application  RAM.   This  will */
/* not  solve  the  problem when the application ROM (i.e. other than RAM slot) */
/* had been enabled into page-2 and the hook is JUMPED to it.  [HF] */

_adjust_43:
	call	_GET_P0

_patch_53:
	cp	0	/* If page-0 was not the kernel segment */
	jr	nz,_tpa_irq	/* leave segments untouched because */
/* Px_TPA values are not up to date. */
/* I DO WANT MORE ELEGANT WAY. */

	push	af
_adjust_44:
	call	_GET_P1
	push	af	/* and set them to the application. */
_adjust_45:
	call	_GET_P2
	push	af	/* to P0_BIOS above, because we are not */
	ld	a,(P2_TPA)	/* sure that page-0 slot switching */
_adjust_46:
	call	_PUT_P2
	ld	a,(P1_TPA)
_adjust_47:
	call	_PUT_P1
	ld	a,(P0_TPA)	/* P0_BIOS, is in the TPA segment. */
_adjust_48:
	call	_PUT_P0

	call	INTRPT	/* Call main interrupt routine (38h) */

	di
	pop	af	/* Restore the page-2 segment */
_adjust_49:
	call	_PUT_P2
	pop	af
_adjust_50:
	call	_PUT_P1
	pop	af	/* Restore the page-0 segment */
_adjust_51:
	call	_PUT_P0
	jr	_p0_not_kernel
_tpa_irq:

	call	INTRPT	/* Call main interrupt routine (38h) */

_p0_not_kernel:
_patch_51:
_adjust_52:
	jp	_P0_RAM
/* to a CALL if BIOS slot expanded). */
	pop	af	/* Restore old secondary slot register */
/* ; */
/* ; */
/* -------------------------------- */

/* Restores the BIOS secondary slot register to the value in  A.   This  is */
/* only  called  if the BIOS slot is expanded, and is a different primary slot */
/* from the mapper RAM slot. */

_RE_BIOS:
	push	bc	/* Must only corrupt AF. */
	push	de
	ld	e,a	/* E := old value to restore */
	in	a,(SLOT_REG)
	ld	b,a	/* B=current primary slot */
	and	63	/* A=temporary primary slot value */
_patch_52:
	or	0	/* to select BIOS slot in page-3 */
	call	SSLOTE	/* Call RAM routine to write */
	pop	de	/* register E out to the */
	pop	bc	/* secondary slot register. */
	ret

_P0_BIOS:

/* This routine enables the  MSX  BIOS  ROM  slot  in  page-0.   It  uses  a */
/* secondary  slot switching routine in page-0 and so will only work if this is */
/* present in the current page-0 which effectively means that it must be either */
/* the  normal  page-0 RAM segment (only allowed if MSX-DOS is running), or the */
/* MSX-DOS kernel code RAM segment.  There is a special  case  handled  if  the */
/* BIOS  ROM  and the RAM slot are both in the same primary slot, in which case */
/* the page-0 routine cannot be called, but the secondary slot register can  be */
/* accessed directly in page-3. */

/* If  the  BIOS ROM is in a secondary slot then it returns the old setting */
/* of the secondary slot register in register A so that  it  can  be  restored */
/* afterwards because of the MSX secondary slot problems. */

	di	/* This jump will be patched */
_patch_20:
	jr	_bios_not_exp	/* out if the slot is expanded. */

_patch_22:
	ld	a,(0)	/* Get current secondary slot */
	ld	(SS_TEMP),a	/* register image variable, */
	and	252	/* save it for return and put */
_patch_23:
	or	0	/* BIOS secondary slot number */
_patch_24:
	ld	(0),a	/* in page-0. */

_patch_26:
_adjust_53:
	call	_RE_BIOS
/* BIOS is in same primary */
/* slot as RAM. */

_bios_not_exp:
	in	a,(SLOT_REG)
	and	252	/* Select required primary slot */
_patch_25:
	or	0	/* in primary slot register. */
	out	(SLOT_REG),a
	ld	a,(SS_TEMP)	/* A := old secondary slot value */
	ret

_P0_RAM:

/* This routine enables the RAM slot in page-0.  It will work regardless  of */
/* which  slot  is in page-0 currently and it makes no attempt to remember this */
/* slot number.  It is shorter than you would expect because it knows that  the */
/* correct  slot is already in page-3 (since this code is in RAM) and so it can */
/* access the secondary slot register directly. */

/* If the RAM is in a secondary slot then it returns the old setting of the */
/* secondary slot register in register A so that it can be restored afterwards */
/* because of the MSX secondary slot problems.  The routine "_RE_RAM" which is */
/* also here is called to restore the secondary slot register. */

	di	/* This jump will be patched */
_patch_11:
	jr	_ram_not_exp3	/* out if slot is expanded. */

	ld	a,(0xFFFF)	/* Get secondary slot register */
	cpl
	ld	(SS_TEMP),a	/* image variable, remember it */
	and	252	/* for returning and insert */
_patch_13:
	or	0	/* required slot in page-0. */
_patch_14:
	ld	(0),a
	ld	(0xFFFF),a	/* Write it to the register. */

_ram_not_exp3:
	in	a,(SLOT_REG)
	and	252	/* Select required primary slot */
_patch_15:
	or	0	/* in primary slot register. */
	out	(SLOT_REG),a
	ld	a,(SS_TEMP)	/* A := old secondary slot value */
	ret

/* ---------------------------------------- */

_RE_RAM:
_patch_16:
	ret	/* Patched to "ld (??????),a" */
/* if RAM slot is expanded. */
	.dw	0	/* Just write the value to the */
	ld	(0xFFFF),a	/* register and the image */
	ret	/* variable. */

/* The "ALL_SEG" and "FRE_SEG" routine  are in the disk ROM slot and  so  are */
/* called from here with inter-slot calls, after preserving loads of registers. */
/* They  can be called with any slot and page selection, but the current page-0 */
/* must have a "CALSLT" entry point.  These  routines  return  with  interrupts */
/* disabled. */
/* The "ALL_SEG" and "FRE_SEG" routine are  moved to the  kernel code  and  are */
/* called through normal BIOS calling procedure.  [HF] */

_ALL_SEG:
	push	hl
	ld	hl,D_ALL_SEG	/* HL := address of "allocate */
	jr	_all_fre_go	/* segment" routine in kernel. */

_FRE_SEG:
	push	hl	/* HL := address of "free */
	ld	hl,D_FRE_SEG	/* segment" routine in kernel. */

_all_fre_go:
	push	de	/* Must preserve everything */
/* (however, other registers */
/* are not altered). */
	call	GO_BIOS
	pop	de
	pop	hl
	ret

/* UNAPI RAM helper compatible routines */

/* --- Routine to call code in a RAM segment */
/* Input: */
/* IYh = Slot number */
/* IYl = Segment number */
/* IX = Target routine address (must be a page 1 address) */
/* AF, BC, DE, HL = Parameters for the target routine */
/* Output: */
/* AF, BC, DE, HL, IX, IY = Parameters returned from the target */
/* routine */

_U_CALLRAM:
	ex	af,af
_adjust_54:
	call	_GET_P1
	push	af
	ld	a,iyl
_adjust_55:
	call	_PUT_P1
	ex	af,af
	call	CALSLT
	ex	af,af
	pop	af
_adjust_56:
	call	_PUT_P1
	ex	af,af
	ret

/* --- Routines to read or writea byte from a RAM segment */
/* Input: */
/* A = Slot number */
/* B = Segment number */
/* E = Data to write (only WRITERAM) */
/* HL = Address to be read/written from */
/* (higher two bits will be ignored) */
/* Output: */
/* A = Data read from the specified address (only READRAM) */
/* BC, DE, HL preserved */

_U_READRAM:
	push	ix
	ld	ix,RDSLT
	jr	_U_RW

_U_WRITERAM:
	push	ix
	ld	ix,WRSLT

_U_RW:
	push	bc
	push	de
	push	hl
	ex	af,af
_adjust_57:
	call	_GET_P1
	push	af
	ld	a,b
_adjust_58:
	call	_PUT_P1
	res	7,h
	set	6,h
	ex	af,af
_adjust_59:
	call	_U_JPIX
	ex	af,af
	pop	af
_adjust_60:
	call	_PUT_P1
	ex	af,af
	pop	hl
	pop	de
	pop	bc
	pop	ix
	ret

_U_JPIX:
	jp	(ix)

/* --- Routine to call code in a RAM segment */
/* (code location specified in the stack) */
/* Input: */
/* AF, BC, DE, HL = Parameters for the target routine */
/* Output: */
/* AF, BC, DE, HL, IX, IY = Parameters returned from the target */
/* routine */
/* Call as: */
/* CALL CALLRAM2 */

/* CALLRAM2: */
/* CALL <routine address> */
/* DB bMMAAAAAA */
/* DB <segment number> */

/* MM = Slot as the index of the entry in the mapper table. */
/* AAAAAA = Routine address index: */
/* 0=4000h, 1=4003h, ..., 63=40BDh */

_U_CALLRAM2:
	exx
	ex	af,af

	pop	ix
	ld	e,(ix+1)	/* Segment number */
	ld	d,(ix)	/* Slot and entry point number */
	dec	ix
	dec	ix
	push	ix
	ld	iyl,e

	ld	a,d
	and	63
	ld	b,a
	add	a,a
	add	a,b	/* A = Address index * 3 */
	ld	l,a
	ld	h,0x40
	push	hl
	pop	ix	/* IX = Address to call */

	ld	a,d
	and	192
	rlca
	rlca
	rlca	/* A = Mapper table index * 8 */
	rlca
	rlca
	ld	l,a
	ld	h,0
	ld	bc,(MAP_TAB)
	add	hl,bc
	ld	a,(hl)	/* A = Slot to call */
	ld	iyh,a

	ex	af,af
	exx
	inc	sp
	inc	sp

/* The NO_UNDOC variants of `ld_ iyl,e` and `ld_ iyh,a` above */
/* expand by 5 bytes each, pushing the target out of jr range. */

#ifdef NO_UNDOC_CPU_INSTRUCTIONS
	jp	_U_CALLRAM
#else
	jr	_U_CALLRAM
#endif

/* These are the inter-segment read and write routines.  They must be called */
/* with  the RAM slot in page-2.  This ensures that they can be reasonably fast */
/* because no slot switching is necessary.  Interrupts are  disabled  by  these */
/* routines and not enabled again.  All registers except AF are preserved. */

_RD_SEG:
	di
	push	hl
	push	bc
	ld	b,a
_adjust_61:
	call	_GET_P2
	ld	c,a	/* number and save it in C. */
	ld	a,b
_adjust_62:
	call	_PUT_P2
	res	6,h	/* page-2 and force address */
	set	7,h	/* to page-2. */
	ld	b,(hl)	/* Get the byte. */
	ld	a,c
_adjust_63:
	call	_PUT_P2
	ld	a,b	/* A := byte value read */
	pop	bc
	pop	hl
	ret

_WR_SEG:
	di
	push	hl
	push	bc
	ld	b,a
_adjust_64:
	call	_GET_P2
	ld	c,a	/* segment & save it in C. */
	ld	a,b
_adjust_65:
	call	_PUT_P2
	res	6,h	/* in page-2 and force the */
	set	7,h	/* address into page-2. */
	ld	(hl),e	/* Store the byte. */
	ld	a,c
_adjust_66:
	call	_PUT_P2
	pop	bc	/* to page-2. */
	pop	hl
	ret

/* These are the routines for doing inter-segment calls.   They  are  almost */
/* identical  to  the  inter-slot  call  routines  except that they use segment */
/* switching routines rather than slot switching routines.  They can be used to */
/* call  any  segment  in  any page (except page-3).  However the RAM slot must */
/* already be selected in the desired page since these routines do not  do  any */
/* slot switching at all in order to keep them fast. */

_CALLS:
	exx
	ex	(sp),hl
	ld	d,(hl)
	inc	hl	/* Extract parameters from in- */
	push	de	/* line after the "CALL CALLS" */
	pop	iy	/* instruction, and adjust */
	ld	e,(hl)	/* the return address. */
	inc	hl
	ld	d,(hl)
	inc	hl
	push	de
	pop	ix
	ex	(sp),hl
	exx

_CAL_SEG:
	exx	/* Preserve main register set. */
	ex	af,af
	push	ix
	pop	hl	/* HL := address to call and get */
_adjust_67:
	call	_GET_PH
	push	af	/* and save it for return. */
	push	hl
	push	iy
	pop	af	/* Enable required segment for */
_adjust_68:
	call	_PUT_PH
	ex	af,af
	exx
	call	_JP_IX	/* Call the routine via IX */
	exx
	ex	af,af
	pop	hl	/* Restore the original */
	pop	af	/* segment to the appropriate */
_adjust_69:
	call	_PUT_PH
	ex	af,af
	exx
	ret

_PUT_PH:
	bit	7,h	/* Jump to appropriate "PUT_Pn" */
	jr	nz,_put_p2_or_p3	/* routine, depending on the */
	bit	6,h	/* top two bits of H. */
	jr	z,_PUT_P0
	jr	_PUT_P1
_put_p2_or_p3:
	bit	6,h
	jr	z,_PUT_P2
	jr	_PUT_P3

_GET_PH:
	bit	7,h	/* Jump to appropriate "GET_Pn" */
	jr	nz,_get_p2_or_p3	/* routine, depending on the */
	bit	6,h	/* top two bits of H. */
	jr	z,_GET_P0
	jr	_GET_P1
_get_p2_or_p3:
	bit	6,h
	jr	z,_GET_P2
	jr	_GET_P3

_PUT_P0:
	ld	(P0_SEG),a
	out	(P0_REG),a
	ret
_GET_P0:
	ld	a,(P0_SEG)
	ret

_PUT_P1:
	ld	(P1_SEG),a
	out	(P1_REG),a
	ret
_GET_P1:
	ld	a,(P1_SEG)
	ret

_PUT_P2:
	ld	(P2_SEG),a
	out	(P2_REG),a
	ret
_GET_P2:
	ld	a,(P2_SEG)
	ret

_GET_P3:
	ld	a,(P3_SEG)	/* Cannot alter page-3. */
_PUT_P3:
	ret

/* These are the inter-slot read and write routines.  They  are  compatible */
/* with  the  standard  MSX  BIOS  ROM routines although they work differently */
/* internally.  WRSLT and RDSLT are done by the same routine, with a  flag  to */
/* control  the  whether  the  value  is  read  or  written.  Both primary and */
/* secondary slots are handled and the routine is very similar in principle to */
/* the CALSLT routine. */

/* RDSLT - Entry:      A = Slot number */
/* HL = Address within slot */
/* Returns:    A = Value */
/* Corrupts:  AF,BC,DE */

/* WRSLT - Entry:      A = Slot number */
/* HL = Address within slot */
/* E = Value to write */
/* Returns:    None */
/* Corrupts:  AF,BC,D */

RDPRIM = 0xF380	/* Inter-slot read, write and call primitives */
WRPRIM = 0xF385	/* in the MSX data area. */
CLPRIM = 0xF38C
_JP_IX = CLPRIM+12	/* Where "JP (IX)" instruction is stored */
_JP_HL = _JP_IX+1	/* Where "JP (HL)" instruction is stored */

_RDSLT:
	res	6,d	/* Set or clear the WRSLT flag */
	jr	_rdslt_wrslt	/* appropriately. */
_WRSLT:
	set	6,d
_rdslt_wrslt:
	di

_adjust_70:
	ld	(_rdwrslt_addr+1),hl
_rdwr_after:
	ex	de,hl
_adjust_71:
	ld	(_rdwrslt_value+1),hl
	ld	c,a	/* C := slot number */
	ld	b,d	/* B := page number */
_adjust_72:
	call	_GET_SLT_MASK
	bit	7,c	/* if the slot is expanded. */
	jr	z,_rdwrslt_prim

_rdwrslt_exp:
_adjust_73:
	call	_2NDARY_SLOT
	push	de	/* Save all required information */
	push	bc	/* for restoring secondary slot */
	push	af	/* after doing the read/write. */

_adjust_74:
	call	_rdwrslt_prim
	ld	c,a	/* C := result temporarily */

	pop	af	/* Z flag set => RAM slot */
/* A = primary slot setting for */
/* accessing secondary slot. */
	pop	de	/* E = secondary slot value */
	ld	b,d	/* B = primary slot setting */
	ex	(sp),hl	/* HL -> image variable */
	jr	nz,_not_ram_slot1	/* Restore secondary slot */
	ld	a,e	/* register setting directly if */
	ld	(0xFFFF),a	/* RAM primary slot, or with */
_not_ram_slot1:
	call	nz,SSLOTE	/* page-0 routine if not. */
	ld	(hl),e	/* Restore image variable */

	pop	hl	/* Must preserve HL */
	ld	a,c	/* Return with result in both */
	ld	e,c	/* register A and E. */
	ret

_rdwrslt_prim:
	in	a,(SLOT_REG)
	ld	b,a	/* Save current primary slot. */
	and	(hl)
	inc	hl	/* Mask required slot into the */
	or	(hl)	/* correct page, */
	di
_rdwrslt_addr:
	ld	hl,0	/* Get address back */
_rdwrslt_value:
	ld	de,0	/* Get WRSLT flag & value back */
	bit	6,d	/* Test whether read or write */
	ld	d,b
	jp	nz,WRPRIM	/* Do the primitive read or */
	call	RDPRIM	/* write operation. */
	ld	a,e
	ret

/* This routine does an inter-slot call and is compatible with the  standard */
/* MSX  routine  including the amount of stack which it uses.  CALLF is passed */
/* the parameters in line after the call, and CALSLT is passed the  parameters */
/* in IX and IYh.  The routine "GET_SLT_MASK" is used to find the AND/OR masks */
/* from  a table depending on the slot and page number.  For an expanded slot, */
/* "2NDARY_SLOT" is used to enable the secondary slot and this returns  enough */
/* information to allow the original value to be easily restored. */

_CALLF:
	exx
	ex	af,af
	pop	hl	/* Extract parameters from in- */
	ld	a,(hl)	/* line after the "RST 30h" */
	inc	hl	/* instruction, and adjust */
	ld	c,(hl)	/* the return address. */
	inc	hl
	ld	b,(hl)
	inc	hl
	push	hl
	push	bc
	pop	ix	/* IX := BC = address to call */
	jr	_calslt_join

_CALSLT:
	exx
	ex	af,af
	push	ix
_calslt_body:
	pop	bc	/* BC := address to call */
	push	iy
	pop	af	/* A := slot number to call */

_calslt_join:
	ld	c,a	/* C := slot number to call */
_adjust_75:
	call	_GET_SLT_MASK
	bit	7,c	/* Skip to handle secondary */
	jr	z,_calslt_prim	/* slot register if expanded. */

_calslt_exp:
_adjust_76:
	call	_2NDARY_SLOT
	push	bc	/* Save all required information */
	push	de	/* for restoring secondary slot */
	push	af	/* after doing the call. */

_adjust_77:
	call	_calslt_prim
	exx
	ex	af,af	/* Save results */

	pop	bc
	pop	hl	/* HL -> image variable */

	ld	a,i	/* Get current interrupt flag. */
	di

	pop	de	/* E = secondary slot value */

	push	af	/* A = primary slot setting for */
	ld	a,b	/* accessing secondary slot. */
	cp	d	/* Z flag set => RAM slot */

	ld	b,d	/* B = primary slot setting */
	jr	nz,_not_ram_slt2	/* Restore secondary slot */
	ld	a,e	/* register setting directly if */
	ld	(0xFFFF),a	/* RAM primary slot, or with */
_not_ram_slt2:
	call	nz,SSLOTE	/* page-0 routine if not. */
	ld	(hl),e	/* Restore image variable */

	pop	af	/* Restore interrupt flag. */
_adjust_78:
	jp	po,_calslt_was_di
	ei
_calslt_was_di:
	ex	af,af	/* Restore results to main */
	exx	/* registers. */
	ret

_calslt_prim:
	in	a,(SLOT_REG)
	push	af	/* Save current primary slot. */
	and	(hl)
	inc	hl	/* Mask required slot into the */
	or	(hl)	/* correct page, */
	exx
	di
	jp	CLPRIM	/* Jump to the call primitive */

_ENASLT:

/* This general routine enables a specified slot into a specified page.  It */
/* will work with any slot, expanded or not, but should not be used  to  alter */
/* page-3  (although  it will have a go).  It does not check the parameters at */
/* all.  It is table driven to keep the code as quick as possible. */

/* Entry:    A = Slot number required -   b7   - set if expanded slot */
/* b6..b4 - ignored */
/* b3..b2 - secondary slot number */
/* b1..b0 - primary slot number */
/* H = Required page - b7..b6 - specify page */
/* b5..b0 - Ignored */
/* Returns:  None */
/* Corrupts: AF,BC,DE */

	push	hl	/* Must preserve HL */
	ld	c,a	/* C := slot number to enable */
	ld	b,h	/* B := page number to enable */
_enaslt_body:
_adjust_79:
	call	_GET_SLT_MASK
	bit	7,c	/* Enable the secondary slot */
_adjust_80:
	call	nz,_2NDARY_SLOT

	in	a,(SLOT_REG)
	and	(hl)
	inc	hl	/* Mask required slot into the */
	or	(hl)	/* correct page. */
	di
	out	(SLOT_REG),a	/* Select the new slot. */
	pop	hl
	ret	/* Return with HL intact */

_2NDARY_SLOT:

/* This is an internal routine which is used by the "ENASLT" and "CALSLT" */
/* routines to enable a particular secondary slot.  Enough information is */
/* returned to allow "CALSLT" to easily restore the the old secondary */
/* slot register. */

/* Entry:          C = Slot number (b0,1=primary, b2,3=sec, b4...7=undefined) */
/* A = Primary slot number (b0,1=primary, b2...7=undefined)) */
/* B = Page number to be called */
/* D = 0 */
/* Returns:        A = Primary slot setting required to access secondary slot */
/* Z-flag - set => secondary slot register can be accessed directly */
/* B = Current primary slot setting */
/* C = Value to restore secondary slot register to */
/* DE = Address of secondary slot register image variable */
/* Corrupts:   AF,BC,DE */

	push	hl	/* Save primary slot pointer */
	and	3
	ld	e,a	/* Find the correct secondary */
	ld	hl,SLTTBL	/* slot image variable for */
	add	hl,de	/* the primary slot and */
	push	hl	/* save its address. */

	ld	a,c
	rrca	/* Find the AND/OR masks for */
	rrca	/* the secondary slot number */
	ld	c,a	/* C bits 6 & 7 = primary slot */
_adjust_81:
	call	_GET_SLT_MASK
	di
	pop	de	/* DE -> secondary slot reg. */
	ld	a,(de)	/* Get current setting of the */
	ld	(SS_TEMP),a	/* seconadry slot register, */
	and	(hl)	/* save it and mask required */
	inc	hl	/* slot into the correct page. */
	or	(hl)
	ld	(de),a	/* Update image variable */
	ld	l,a	/* L := new secondary slot value */

	in	a,(SLOT_REG)	/* Save current main slot */
	ld	b,a	/* register in register B */
	xor	c
	and	63	/* Mask the required slot into */
	xor	c	/* page-3 in A, and put in H */
	ld	h,a	/* for later. */
	cp	b	/* If the result is the same as */
	jr	nz,_not_ram_slt	/* the current setting then can */
	ld	a,l	/* access the secondary slot */
	ld	(0xFFFF),a	/* register directly, otherwise */
_not_ram_slt:
	call	nz,SSLOTL	/* call a little routine in */
/* page-0 to do it. */

	ld	a,(SS_TEMP)	/* C := secondary slot register */
	ld	c,a	/* value to restore */
	ld	a,h	/* A := primary slot setting for */
/* accesing secondary slot. */
	pop	hl
	ret

_GET_SLT_MASK:

/* This routine is used by the slot handling routines to find  the  correct */
/* entry  in  SLOT_TABLE  for  a particular slot/page combination.  It returns */
/* with HL pointing at the AND mask, and (HL+1) will be the OR mask. */

/* Entry:          A =  Slot number required (bits 0 & 1) */
/* B =  Required page (bits 6 & 7) */
/* Returns:       HL -> AND/OR masks for this combination. */
/* E=A =  Index into SLOT_TABLE - b0,1 = slot number */
/* b2,3 = page number */
/* D =  0 */
/* Corrupts:   AF,DE,HL */

	and	3	/* Save slot number in */
	ld	d,a	/* register D. */
	ld	a,b
	rrca
	rrca	/* Get page number from top */
	rrca	/* two bits of B into bits */
	rrca	/* 2 & 3. */
	and	12
	or	d	/* Insert primary slot number */
	ld	e,a	/* in bits 0 & 1. */
	ld	d,0
_adjust_82:
	ld	hl,_SLOT_TABLE
	add	hl,de	/* return pointer to the */
	add	hl,de	/* AND/OR mask for this */
	ret	/* page/slot combination. */

_SLOT_TABLE:
	.db	0xFC, 0x0, 0xFC, 0x1, 0xFC, 0x2, 0xFC, 0x3	/* Page-0 */
	.db	0xF3, 0x0, 0xF3, 0x4, 0xF3, 0x8, 0xF3, 0xC	/* Page-1 */
	.db	0xCF, 0x0, 0xCF, 0x10, 0xCF, 0x20, 0xCF, 0x30	/* Page-2 */
	.db	0x3F, 0x0, 0x3F, 0x40, 0x3F, 0x80, 0x3F, 0xC0	/* Page-3 */


/* From here on, code only a kernel loaded into RAM has: a kernel in ROM */
/* allocates, copies and adjusts only what comes before. */

P3_RAM_ONLY:

/* A kernel loaded into RAM has its banks in segments of the page-1 RAM */
/* slot, and the slot of the kernel (MASTER_SLOT) is that slot with bit 6 */
/* set, a bit that slot numbers ignore.  P3_BUILD then replaces the first */
/* three bytes of CALSLT and ENASLT with jumps to these, which put the */
/* current bank of the kernel in page-1 for the kernel slot, and the TPA */
/* segment back for the plain RAM slot.  The current bank is the variable */
/* the bank switching of the bootstrap keeps; its address is patched in. */

_kcalslt:
	push	hl
	push	af
	push	iy
	pop	hl	/* H := slot to call */
	bit	6,h
	jr	z,_kc_plain
	push	ix
	pop	hl
	ld	a,h
	and	0xC0
	cp	0x40
	jr	nz,_kc_plain	/* Not page-1 of the kernel. */
	ld	a,(P1_SEG)
	ld	l,a
	pop	af
	ex	(sp),hl	/* HL := caller's HL, (SP) := page-1 segment */
	push	af
_kbank_1:
	ld	a,(0)	/* The current bank of the kernel */
_adjust_83:
	call	_PUT_P1
	pop	af
_adjust_84:
	call	_kc_body
	ex	(sp),hl	/* The page-1 segment back */
	push	af
	ld	a,l
_adjust_85:
	call	_PUT_P1
	pop	af
	pop	hl
	ret
_kc_plain:
	pop	af
	pop	hl
_kc_body:
	exx
	ex	af,af
	push	ix
_adjust_86:
	jp	_calslt_body

_kenaslt:
	push	af
	push	hl
_adjust_87:
	call	_kena_body	/* Enable the slot, */
	pop	hl
	pop	af
	push	hl
	ld	b,a
	ld	a,h
	and	0xC0
	cp	0x40
	jr	nz,_ke_done	/* then, for page-1, */
	bit	6,b
	jr	z,_ke_plain
_kbank_2:
	ld	a,(0)	/* the kernel bank for the kernel slot, */
	jr	_ke_put
_ke_plain:
	ld	a,(RAMAD1)
	xor	b
	and	0x8F
	jr	nz,_ke_done
	ld	a,(P1_SEG)	/* or the TPA for the RAM slot, if */
	ld	c,a	/* page-1 was showing the kernel. */
_kbank_3:
	ld	a,(0)
	cp	c
	jr	nz,_ke_done
	ld	a,(P1_TPA)
_ke_put:
_adjust_88:
	call	_PUT_P1
_ke_done:
	pop	hl
	ret
_kena_body:
	push	hl
	ld	c,a
	ld	b,h
_adjust_89:
	jp	_enaslt_body

/* PUT_USER gives page-1 back to the caller by its slot alone; for a kernel */
/* in RAM the slot may still show a bank of the kernel, which is then */
/* replaced by the TPA segment. */

_kput_user:
	push	hl	/* (HL goes to the routine) */
	ld	a,(P1_SEG)
_kbank_5:
	ld	hl,0
	cp	(hl)
	pop	hl
	jr	nz,_kpu_tpa
	ld	a,(P1_TPA)
_adjust_96:
	call	_PUT_P1
_kpu_tpa:
	ld	a,(P0_TPA)
_adjust_97:
	jp	_put_user_p0

/* The same for RDSLT and WRSLT: a byte of page-1 of the kernel slot is a */
/* byte of the current bank. */

_krdwr:
	bit	6,a
	jr	z,_krw_body
	bit	7,h
	jr	nz,_krw_body
	bit	6,h
	jr	z,_krw_body	/* Not page-1 of the kernel. */
	ld	c,a
	ld	a,(P1_SEG)
	push	af
_kbank_4:
	ld	a,(0)
_adjust_91:
	call	_PUT_P1
	ld	a,c
_adjust_92:
	call	_krw_body
	ld	c,a
	pop	af
_adjust_93:
	call	_PUT_P1
	ld	a,c
	ret
_krw_body:
	di
_adjust_94:
	ld	(_rdwrslt_addr+1),hl
_adjust_95:
	jp	_rdwr_after

/* The hooks the BIOS calls, timer interrupt and extended BIOS, lead here and */
/* not to the kernel slot directly: the BIOS has its own inter-slot call, */
/* which would find the TPA in page-1 of a kernel loaded into RAM. */

/* The gateway must be reentrant: a bank read into the window may enable */
/* interrupts, and the timer interrupt then comes through here while an */
/* EXTBIO call is still inside.  The caller's SP is kept in IY and on the */
/* stack in use, never in a variable that a nested call would overwrite. */

_KG_TIMI:
	push	ix
	ld	ix,A_TIME_IRQ
	jr	_kgate
_KG_EXTBIO:
	push	ix
	ld	ix,A_EXTBIO
_kgate:
	push	af
_kbank_6:
	ld	a,(0)	/* No current bank while one is being */
	or	a	/* read into the window: the kernel */
	jr	z,_kgate_busy	/* is not entered then. */
	push	iy	/* (SP): IY, AF, IX, return */
	ld	iy,0
	add	iy,sp	/* IY := the caller's stack */
	push	iy
	pop	af	/* A := its high byte */
	cp	0xC0	/* A bank read into the window passes */
	jr	nc,_kg_page3	/* through page 2, so a caller with the */
_adjust_100:	/* stack below page 3 (a program calling */
	ld	sp,_kg_stack_top	/* EXTBIO, with a small TPA) is given */
	push	iy	/* this one for the call. */
	push	hl
	ld	l,(iy+2)	/* The caller's AF back. */
	ld	h,(iy+3)
	ex	(sp),hl
	pop	af
	ld	iy,(MASTER_SLOT-1)
_adjust_90:
	call	_CALSLT
	pop	iy	/* The caller's stack, */
	ld	sp,iy
	pop	iy	/* its IY, */
	inc	sp	/* AF as the call left it, */
	inc	sp
	pop	ix
	ret
_kg_page3:
	pop	iy
	pop	af
	push	iy
	ld	iy,(MASTER_SLOT-1)
_adjust_102:
	call	_CALSLT
	pop	iy
	pop	ix
	ret
_kgate_busy:
	pop	af
	pop	ix
	ret
_kg_stack:
	.ds	160
_kg_stack_top:

	.dephase

P3_RAM_SIZE = .-P3_RAM_START
P3_COMMON_SIZE = P3_RAM_ONLY

P3_OFFSET_TAB:
	.dw	_RD_LDIR
	.dw	_P0_LDIR
	.dw	_P0_CALL
	.dw	L__FLUSH
	.dw	_GO_DRV
	.dw	_JP_VECT

/* defw	_IRQ    ;We set this one manually */

	.dw	_RDSLT
	.dw	_WRSLT
	.dw	_CALSLT
	.dw	_ENASLT
	.dw	_CALLF

	.dw	_PUT_BDOS
	.dw	_PUT_USER
	.dw	_P0_RAM

	.dw	_ALL_SEG
	.dw	_FRE_SEG
	.dw	_RD_SEG
	.dw	_WR_SEG
	.dw	_CAL_SEG
	.dw	_CALLS

	.dw	_PUT_PH
	.dw	_GET_PH
	.dw	_PUT_P0
	.dw	_GET_P0
	.dw	_PUT_P1
	.dw	_GET_P1
	.dw	_PUT_P2
	.dw	_GET_P2
	.dw	_PUT_P3
	.dw	_GET_P3

	.dw	_U_CALLRAM
	.dw	_U_READRAM
	.dw	_U_CALLRAM2
	.dw	_U_WRITERAM
	.dw	0

/* ---------------------------------------- */

/* Addresses within the downloaded code which need to be adjusted */
/* (absolute references): one for each _adjust_ label. */

P3_ADJUST_TAB:
	.dw	_adjust_1+1
	.dw	_adjust_2+1
	.dw	_adjust_3+1
	.dw	_adjust_4+1
	.dw	_adjust_5+1
	.dw	_adjust_6+1
	.dw	_adjust_7+1
	.dw	_adjust_8+1
	.dw	_adjust_9+1
	.dw	_adjust_10+1
	.dw	_adjust_11+1
	.dw	_adjust_12+1
	.dw	_adjust_13+1
	.dw	_adjust_14+1
	.dw	_adjust_15+1
	.dw	_adjust_16+1
	.dw	_adjust_17+1
	.dw	_adjust_18+1
	.dw	_adjust_19+1
	.dw	_adjust_20+1
	.dw	_adjust_21+1
	.dw	_adjust_22+1
	.dw	_adjust_23+1
	.dw	_adjust_24+1
	.dw	_adjust_25+1
	.dw	_adjust_26+1
	.dw	_adjust_27+1
	.dw	_adjust_28+1
	.dw	_adjust_29+1
#if !BUILTIN
	.dw	_adjust_30+1
	.dw	_adjust_31+1
#endif
	.dw	_adjust_32+1
	.dw	_adjust_33+1
	.dw	_adjust_34+1
	.dw	_adjust_35+1
	.dw	_adjust_36+1
	.dw	_adjust_37+1
	.dw	_adjust_38+1
	.dw	_adjust_39+1
	.dw	_adjust_40+1
	.dw	_adjust_41+1
	.dw	_adjust_42+1
	.dw	_adjust_43+1
	.dw	_adjust_44+1
	.dw	_adjust_45+1
	.dw	_adjust_46+1
	.dw	_adjust_47+1
	.dw	_adjust_48+1
	.dw	_adjust_49+1
	.dw	_adjust_50+1
	.dw	_adjust_51+1
	.dw	_adjust_52+1
	.dw	_adjust_53+1
	.dw	_adjust_54+1
	.dw	_adjust_55+1
	.dw	_adjust_56+1
	.dw	_adjust_57+1
	.dw	_adjust_58+1
	.dw	_adjust_59+1
	.dw	_adjust_60+1
	.dw	_adjust_61+1
	.dw	_adjust_62+1
	.dw	_adjust_63+1
	.dw	_adjust_64+1
	.dw	_adjust_65+1
	.dw	_adjust_66+1
	.dw	_adjust_67+1
	.dw	_adjust_68+1
	.dw	_adjust_69+1
	.dw	_adjust_70+1
	.dw	_adjust_71+1
	.dw	_adjust_72+1
	.dw	_adjust_73+1
	.dw	_adjust_74+1
	.dw	_adjust_75+1
	.dw	_adjust_76+1
	.dw	_adjust_77+1
	.dw	_adjust_78+1
	.dw	_adjust_79+1
	.dw	_adjust_80+1
	.dw	_adjust_81+1
	.dw	_adjust_82+1

	.dw	0

/* And those of the code only a kernel loaded into RAM has. */

P3_ADJUST_RAM:
	.dw	_adjust_83+1
	.dw	_adjust_84+1
	.dw	_adjust_85+1
	.dw	_adjust_86+1
	.dw	_adjust_87+1
	.dw	_adjust_88+1
	.dw	_adjust_89+1
	.dw	_adjust_90+1
	.dw	_adjust_91+1
	.dw	_adjust_92+1
	.dw	_adjust_93+1
	.dw	_adjust_94+1
	.dw	_adjust_95+1
	.dw	_adjust_96+1
	.dw	_adjust_97+1
	.dw	_adjust_100+1
	.dw	_adjust_102+1
	.dw	0
__endasm;
