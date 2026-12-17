#include "kernel.h"

__asm
	.globl	MAPBIO
	.globl	INIT_KERNEL_DATA_SEG, INIT_KERNEL_SOURCE
	.globl	INIT_KERNEL_TABLES, INIT_KERNEL
	.text
P0_REG = 0xFC
P1_REG = 0xFD
P2_REG = 0xFE
P3_REG = 0xFF

MSXVER = 0x2D
CHGCPU = 0x180


/* Initialize the page-2 kernel work segment selected above.  The caller must
 * already expose the primary mapper RAM slot in page 2; this is true after the
 * ROM MAP_INIT setup and is an explicit COMMON_INIT precondition. */
/* Validate the media-neutral source that COMMON_INIT will retain for KINIT.
 * What the kernel requires of a block source is the same for a floppy, an IDE
 * partition or a ROM: that some adapter owns it, that the adapter has already
 * delivered a canonical bank through its own ABI, and that it passed every
 * internal test.  Media descriptors, geometry and the rest belong to the
 * adapter that filled them in and are never inspected here.
 * Entry: HL = KERNEL_INSTALL_STATE. Return Z on success. */
INIT_KERNEL_SOURCE:
	push	hl
	pop	iy
	ld	a,(iy+KIS_DRIVER)
	or	a
	jr	z,init_kernel_source_bad
	ld	a,(iy+KIS_DRIVER_STATUS)
	and	1
	jr	z,init_kernel_source_bad
	ld	a,(iy+KIS_SELFTEST)
	cp	KST_ALL
	jr	nz,init_kernel_source_bad
	xor	a
	ret
init_kernel_source_bad:
	or	1
	ret

/* Everything a package whose banks are already in their segments needs before
 * the kernel is published: the mapper tables, then the state that depends on
 * nothing else (INIT_KERNEL_STATE).
 * Entry: HL = KINI descriptor.  Return A = 0 and Z on success, and page 2
 * left with the kernel data segment. */
INIT_KERNEL:
	push	hl
	call	INIT_KERNEL_TABLES
	pop	hl
	ret	nz
	push	iy
	push	hl
	pop	iy
	call	INIT_KERNEL_STATE
	call	z,INIT_KERNEL_RUN
	call	z,INIT_KERNEL_READY
	pop	iy
	ret

/* Build the kernel's definitive mapper records, MAP_TBL and segment lists
 * from an accepted descriptor, for a package whose banks are already in their
 * segments.  MAP_SCAN cannot be used here: its probe writes into the first
 * byte of every segment, which would destroy the loaded banks, and the public
 * mapper interface of the bootstrap already knows what the hardware has.
 * The records go to the page-3 area the bootstrap reserved for them, because
 * that is where they must still be when the kernel answers EXTBIO; MAP_TBL
 * and the segment lists go to the kernel's own data segment, initialized here
 * first.  The fixed page-3 variables, MAP_TAB among them, still belong to the
 * bootstrap KBDOS and are not written: publishing them is a later step.
 * Entry: HL = KINI descriptor.  Return A = 0 and Z on success, and page 2
 * left with the kernel data segment. */
INIT_KERNEL_TABLES:
	push	iy
	push	hl
	pop	iy
	ld	l,(iy+KID_MAP_RECORDS)
	ld	h,(iy+KID_MAP_RECORDS+1)
	ld	a,h
	or	l
	jp	z,init_tables_bad
	ld	e,(iy+KID_MAP_VARS)
	ld	d,(iy+KID_MAP_VARS+1)
	ld	b,(iy+KID_MAP_CAPACITY)
	ld	a,b
	or	a
	jp	z,init_tables_bad	/* Not even the null record fits. */
init_tables_copy:
	ld	a,(de)
	or	a
	jr	z,init_tables_null
	ld	a,b
	sub	8	/* This record, with room left for */
	jp	c,init_tables_bad	/* the null record after it. */
	jp	z,init_tables_bad
	ld	b,a
	ld	a,(de)
	ld	(hl),a	/* Slot address of the mapper. */
	inc	de
	inc	hl
	ld	a,(de)
	ld	(hl),a	/* Total segments. */
	inc	hl
	ld	(hl),a	/* Free: none of them is the kernel's yet. */
	inc	hl
	ld	c,5
init_tables_zero:
	ld	(hl),0	/* System and user counts, and the spare bytes. */
	inc	hl
	dec	c
	jr	nz,init_tables_zero
	ld	a,e
	add	a,7
	ld	e,a
	jr	nc,init_tables_copy
	inc	d
	jr	init_tables_copy
init_tables_null:
	ld	(hl),a	/* A is zero: the record that ends the table. */

	ld	l,(iy+KID_SEGMENTS)
	ld	h,(iy+KID_SEGMENTS+1)
	push	hl
	ld	de,8
	add	hl,de
	ld	a,(hl)	/* Entry 8 of the table: the data segment. */
	call	INIT_KERNEL_DATA_SEG
	call	PUT_P2	/* Through the mapper too, so that its */
	set	3,(iy+KID_FLAGS)	/* variable says so. */
	ld	l,(iy+KID_MAP_RECORDS)
	ld	h,(iy+KID_MAP_RECORDS+1)
	ld	a,(hl)	/* The first record is the primary mapper. */
	inc	hl
	push	hl
	pop	ix	/* Its segment counts. */
	call	SETUP_MAP_TBL	/* DE -> its segment list. */

/* The primary mapper owns everything this package keeps: the basic 64k, which
 * both packages number 0 to 3, and the nine segments of the seven canonical
 * banks, the code segment and the data segment. */

	ld	b,4
init_tables_64k:
	ld	a,b
	dec	a
	call	init_tables_mark
	jr	c,init_tables_bad_pop
	djnz	init_tables_64k
	pop	hl	/* The nine segment identifiers. */
	ld	b,9
init_tables_own:
	ld	a,(hl)
	and	0x7F	/* (bit 7: a window shared by banks) */
	call	init_tables_mark
	jr	c,init_tables_bad
	inc	hl
	djnz	init_tables_own
	ld	l,(iy+KID_RUN_SEGS)	/* And those the banks take once */
	ld	h,(iy+KID_RUN_SEGS+1)	/* published, if not all fit now. */
	ld	a,h
	or	l
	jr	z,init_tables_run_done
	ld	b,7
init_tables_run:
	ld	a,(hl)
	and	0x7F
	call	init_tables_mark
	jr	c,init_tables_bad
	inc	hl
	djnz	init_tables_run
init_tables_run_done:
/* No free segment may be left: with 128k the TPA, the code and data segments,
 * bank 0 and the window take all eight, which is enough for the system. */

/* On a turbo R the last four segments hold the copies of the BIOS, sub-ROM
 * and Kanji ROM that R800 DRAM mode runs from, and the system keeps them, as
 * MAP_INIT does when the kernel starts from ROM.  Page 0 is not the BIOS
 * here, so MSXVER is read through the slot. */
	push	de
	ld	a,(EXPTBL)
	ld	hl,MSXVER
	call	RDSLT
	pop	de
	cp	3
	jr	nz,init_tables_not_tr
	ld	a,(ix+0)	/* total segments */
	ld	b,4
init_tables_tr:
	dec	a
	push	af
	call	init_tables_mark
	jr	c,init_tables_tr_bad
	pop	af
	djnz	init_tables_tr
init_tables_not_tr:

	push	ix
	pop	hl
	ld	bc,7
	add	hl,bc
init_tables_extra:
	ld	a,(hl)	/* The remaining mappers hold no kernel segment. */
	or	a
	jr	z,init_tables_done
	inc	hl
	push	hl
	call	SETUP_MAP_TBL
	pop	hl
	ld	bc,7
	add	hl,bc
	jr	init_tables_extra
init_tables_done:
	set	5,(iy+KID_FLAGS)
	pop	iy
	xor	a
	ret
init_tables_tr_bad:
init_tables_bad_pop:
	pop	hl
init_tables_bad:
	pop	iy
	or	1
	ret

/* Mark segment A of this mapper as allocated to the system, which is what the
 * segment list records with the owning process FFh.
 * Entry: A = segment, DE -> segment list, IX -> segment counts.
 * Return: carry set if the segment is not in the mapper. */
init_tables_mark:
	cp	(ix+0)
	jr	nc,init_tables_mark_bad
	push	hl
	ld	l,a
	ld	h,0
	add	hl,de
	ld	a,(hl)
	or	a
	jr	nz,init_tables_marked	/* Already the system's. */
	dec	(hl)
	dec	(ix+1)	/* One fewer free segment. */
	inc	(ix+2)	/* One more system segment. */
init_tables_marked:
	pop	hl
	or	a
	ret
init_tables_mark_bad:
	scf
	ret

/* Same, for the segment in A.  Touches only page 2 (the segment is left
 * there): COMMON_INIT uses it on the loader's private DATA_SEG while the
 * page-3 kernel variables still belong to the bootstrap KBDOS. */
INIT_KERNEL_DATA_SEG:
	out	(P2_REG),a
	ld	hl,VAR_TOP-1
init_kernel_data_zero:
	ld	(hl),0
	dec	hl
	bit	7,h
	jr	nz,init_kernel_data_zero
	ld	hl,VAR_BOT
	ld	(RAM_PTR),hl
	ret

not_exp_slot:

SETUP_MAP_TBL:

/* This  routine  is  called in order to set up the MAP_TBL pointers and the */
/* segment list in the kernel data segment for a particular mapper.  The  slot */
/* address  is  used to find the correct entry in MAP_TBL and the two pointers */
/* in here set up (one to point to the segment counts in page-3 and one to the */
/* segment  list  in  page-2).  The space for the segment list is allocated by */
/* moving RAM_PTR downwards.  This memory will already be zero so the  segment */
/* list  does  not  need to be initialized.  The pointers are returned just to */
/* make the reservation of segments for the primary mapper slot easier. */

/* Entry:     A  =  Slot address of mapper */
/* HL -> counters for this slot */
/* Returns:   DE -> first byte of segment list */
/* HL -> byte after last byte of segment list */
/* Corrupts:  AF,BC,DE,HL */

	ex	de,hl	/* DE -> segment counts */
	and	15
	add	a,a	/* Multiply slot number by 4 */
	add	a,a	/* to get offset from start of */
	ld	c,a	/* MAP_TBL and add this base */
	ld	b,0	/* on to get HL -> correct */
	ld	hl,MAP_TBL	/* entry in MAP_TBL. */
	add	hl,bc
	ld	(hl),e	/* Store the segment counts */
	inc	hl	/* pointer in MAP_TBL. */
	ld	(hl),d
	inc	hl

	ex	de,hl
	ld	c,(hl)	/* BC = total segments. */
	ld	b,0
	ld	hl,(RAM_PTR)	/* Adjust the RAM pointer down */
	or	a	/* by enough to reserve space */
	sbc	hl,bc	/* for the segment list. */
	ld	(RAM_PTR),hl
	inc	hl	/* Leave the null "end of chain" */
	inc	hl	/* pointer. */
	ex	de,hl
	ld	(hl),e	/* Store pointer to segment list */
	inc	hl	/* in MAP_TBL. */
	ld	(hl),d

	ld	h,d
	ld	l,e	/* Return with: */
	add	hl,bc	/* HL -> end of segment list */
	ret	/* DE -> start of segment list */

MAP_DEV = 0x4	/* Device code of Mapper Support */

MAPBIO:

/* This routine  hooks the Extended BIOS  entry at FFCAh and supports various */
/* kind of mapper support MSX Extended BIOS functions. */

/* D = 0 (Broadcast) */
/* E = 0   Build device number table */

/* D = 4 (Mapper device) */
/* E = 0   Build device table */
/* E = 1   Return Mapper record */
/* E = 2   Return Vector address */

/* For other values of D, the EXTBIO hook on the driver bank is called with IYl=1. */
/* This must return IYl=1 if old hook must be called, IYl=0 otherwise. */

	push	de	/* DE must always be preserved */
	call	MAPBDO
	pop	de
	ret

MAPBDO:
	ld	iy,1	/* IY=1: continue calling hooks */

/* Check if master driver has EXTBIO flag in its KERNEX entry */

	exx
	ex	af,af

	ld	hl,KERNEX
	ld	a,(MASTER_SLOT)
	ld	c,a
	ld	b,4
MAPBDO_CHK:
	ld	a,(hl)
	and	143
	cp	c
	jr	z,MAPBDO_FOUND
	inc	hl
	djnz	MAPBDO_CHK
	jr	MAPBDO_SKIP	/* Not found, skip */
MAPBDO_FOUND:
	bit	5,(hl)
	jr	z,MAPBDO_SKIP	/* No EXTBIO flag */

	exx

	ld	ix,DRIVER_EXTBIO_ENTRY
/* ex	af,af' */
	ld	a,DV_BANK
	call	DH_CABNK
	ex	af,af	/* Save driver's AF */
	ld	a,iyl
	or	a
	jr	nz,MAPBIO2
	ex	af,af	/* Restore driver's AF */
	ret
MAPBDO_SKIP:
	exx
MAPBIO2:
	ex	af,af	/* Restore driver's AF */
MAPBDO_SK2:
	call	EXB_NEX
	ex	af,af
	ld	a,iyl
	or	a
	jr	nz,MAPBIO22
	ex	af,af
	ret
MAPBIO22:
	ex	af,af

/* Call EXTBIO of RAM-loaded drivers */

	ex	af,af
	ld	a,(DOS_VER)	/* Skip in DOS 1 mode */
	or	a
	jr	z,MAPBIO3
	ex	af,af

	call	EXB_RAM_DRV
	ex	af,af	/* Save driver's AF */
	ld	a,iyl
	or	a
	jr	nz,MAPBIO3

MAPB22_STOP:
	ex	af,af	/* Restore driver's AF */
	ret

MAPBIO3:
	ex	af,af

/* Need to push EXACTLY these registers and in this order, */
/* since CHK_DEV changes the pushed values */
	ld	iy,1
	push	de
	push	af
	call	CHK_DEV
	ex	af,af
	ld	a,iyl
	or	a
	jr	z,MAPB_DONT_CALL_OLD

	ex	af,af	/* IYl=0 at return: must call old hook with original registers */
	pop	af
	pop	de
	ret

MAPB_DONT_CALL_OLD:
	pop	af	/* IYl=1 at return: don't call old hook, keep returned registers */
	pop	af
	ex	af,af
	ret

EXB_NEX:

/* Call the EXTBIO routine of msxdos kernels other than the master one */
/* Out: IYl=1 if system hook must be called, 0 otherwise */

	exx
	ex	af,af

	ld	de,(D_SECBUF)
	push	de

	ld	hl,EXB_RAM
	ld	bc,EXB_RAM_END-EXB_RAM
	ldir

	ld	hl,+(EXB_SLOT_RESTORE+1)-EXB_RAM_END
	add	hl,de
	ex	de,hl

	ld	hl,+(EXB_SLOT_BACKUP+1)-(EXB_SLOT_RESTORE+1)
	add	hl,de
	ld	(hl),e
	inc	hl
	ld	(hl),d

	ex	af,af
	exx

	ret

/* --- From here is copied to RAM */
EXB_RAM:
	ex	af,af
	ld	a,1
	ld	(EXTBIO_SAVE),a	/* IYl=1: system hook must be called */
	ex	af,af

	ld	ix,KERNEX
	ld	iy,0x400
EXB_LOOP:
	exx
	ex	af,af
	ld	a,(ix)
	or	a	/* Zero if empty entry */
	jr	z,EXB_DJNZ
	and	143
	ld	c,a
	ld	a,(MASTER_SLOT)
	cp	c
	jr	z,EXB_DJNZ	/* Skip master (already called) */
	bit	5,(ix)
	jr	z,EXB_DJNZ	/* Skip if EXTBIO flag not set */

	push	ix
	push	iy
	ex	af,af
	exx
	push	af
	push	bc
	push	de
	push	hl

/* This weird thing is to allow JR EXB_LOOP from code beyond EXB_LOOP+127 bytes */
	jr	EXB_LOOP_PROXY+2
EXB_LOOP_PROXY:
	jr	EXB_LOOP

	ld	a,(ix)
	ld	d,a
	and	0x80
	jr	z,EXB_SLOT_BACKUP

	ld	a,d
	and	3
	ld	e,a
	ld	hl,SLTTBL
	add	a,l
	ld	l,a
	ld	a,(hl)
	and	0xC
	or	e
	or	0x80

EXB_SLOT_BACKUP:
	ld	(EXB_SLOT_RESTORE+1),a
	ld	a,d
	and	143

	ld	h,0x40
	call	ENASLT
	ld	hl,DRIVER_EXTBIO_ENTRY
	ld	(BK4_ADD),hl
	ld	iy,1	/* IY=1: continue calling hooks */
	pop	hl
	pop	de
	pop	bc
	pop	af
	call	CALDRV

	push	af

EXB_SLOT_RESTORE:
	ld	a,0x0
	or	a
	jr	z,EXB_SKIP_RESTORE

	push	bc
	push	de
	push	hl
	push	iy

	ld	h,0x40
	call	ENASLT
	ld	(EXTBIO_SAVE),iy

	pop	iy
	pop	hl
	pop	de
	pop	bc

EXB_SKIP_RESTORE:

	pop	af

	pop	iy
	pop	ix
	exx
	ex	af,af
	ld	a,(EXTBIO_SAVE)
	or	a
	jr	z,EXB_RAM_FIN

EXB_DJNZ:
	push	iy
	pop	af
	dec	a
	jr	z,EXB_RAM_FIN
	push	af
	pop	iy
	inc	ix
	ex	af,af
	exx
	jr	EXB_LOOP_PROXY

EXB_RAM_FIN:
	ld	iy,(EXTBIO_SAVE)	/* IYl=1: system hook must be called */
	ex	af,af
	exx
	push	af
	push	bc
	push	de
	push	hl
	ld	a,(MASTER_SLOT)
	ld	h,0x40
	call	ENASLT
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret
EXB_RAM_END:
/* --- Up to here is copied to RAM */

CHK_DEV:
	ld	a,d
	or	e
	jr	nz,CHK_UNAPI

BROADCAST_BIO:
	ld	a,MAP_DEV	/* Build device number table function. */
	call	EXTWRT	/* +0 set our device number */
	call	EXTWRT	/* +1 reserved field */
	jp	RESET_EXX_D

CHK_UNAPI:
	ld	a,d
	cp	0x22
	jr	nz,CHK_MAPDEV
	ld	a,e
	cp	0x22
	jr	nz,CHK_MAPDEV

	ld	a,h
	or	l
	ret	nz

	pop	de
	pop	af
	cp	0xFF
	push	af
	push	de
	ld	de,0x2222
	ret	nz

	ld	hl,MAP_VECT+0x30
	ld	bc,0
	ld	a,4	/* Number of RAM helper compatible routines */
	jp	RESET_EXX_D

CHK_MAPDEV:
	ld	a,d
	cp	MAP_DEV	/* Mapper device? */
	ret	nz

	ld	a,e
	or	a
	jr	z,MAPBIO_0	/* Build table function */
	dec	a
	jr	z,MAPBIO_1	/* Return mapper record function */
	dec	a
	jr	z,MAPBIO_2	/* Return vector address function */
	ret

MAPBIO_0:
	push	hl	/* Build table function. */
	ld	hl,(MAP_TAB)
	ld	c,(hl)	/* C = primary mapper slot */
	inc	hl
	ld	d,(hl)	/* D = number of primary mapper segments */
	inc	hl
	ld	e,(hl)	/* E = number of free segments */
	pop	hl

	ld	a,c
	call	EXTWRT	/* +0 set mapper RAM slot */
	ld	a,0+(((MAP_VECT))&0xFF)
	call	EXTWRT	/* +1 set mapper support entry (low) */
	ld	a,0+(((MAP_VECT))>>8)
	call	EXTWRT	/* +2 set mapper support entry (high) */
	ld	a,e
	call	EXTWRT	/* +3 set number of free segments */
	ld	a,d
	call	EXTWRT	/* +4 set number of available segments */
	call	EXTWRT	/* +5 reserved field */
	call	EXTWRT	/* +6 reserved field */
	call	EXTWRT	/* +7 reserved field */
	jp	RESET_EXX_D

MAPBIO_1:
	pop	de
	pop	af	/* Pop off saved AF */
	ld	hl,(MAP_TAB)
	ld	a,(hl)
	push	af
	push	de
	jp	RESET_EXX_D

MAPBIO_2:
	pop	de
	pop	af	/* Pop off saved AF */
	ld	hl,(MAP_TAB)
	ld	b,(hl)	/* B = primary mapper slot */
	inc	hl
	ld	a,(hl)	/* A = number of available segments */
	inc	hl
	ld	c,(hl)	/* C = number of free segments */
	ld	hl,MAP_VECT	/* HL = address of jump vector */
	push	af
	push	de
	jp	RESET_EXX_D

/* Fill the table entry B:HL with [A], then advance HL. */

EXTWRT:
	push	bc
	push	de
	ld	e,a	/* Set data to write */
	ld	a,b	/* Set slot address of table */
	call	WRSLT	/* Fill [HL] with [E], HL is preserved */
	pop	de
	pop	bc
	inc	hl
	xor	a
	ret

RESET_EXX_D:
	ld	iy,0
	ret

/* Call the EXTBIO routine of each registered RAM-loaded driver. */
/* Uses EXB_RAM_SAVE (page 3 system RAM, see kvar.c) as scratch space for */
/* saving/restoring the EXTBIO params across the inter-segment driver calls. */

/* Input:  AF/BC/DE/HL = EXTBIO parameters */
/* Output: AF/BC/DE/HL = results (possibly modified by driver) */
/* IYl bit 0 = 0 if a driver consumed the request, 1 otherwise */

EXB_RAM_DRV:
	push	af
	ld	a,(MFLAGS)	/* Any RAM drivers installed? */
	and	RDRVM	/* Any RAM drivers installed? */
	jr	nz,ERAMX_READY
	pop	af
	ret	/* No RAM drivers, return with regs unchanged */
ERAMX_READY:
	pop	af

	ld	(EXB_RAM_SAVE+2),bc
	ld	(EXB_RAM_SAVE+4),de
	ld	(EXB_RAM_SAVE+6),hl
	push	af
	pop	hl
	ld	(EXB_RAM_SAVE),hl	/* Save AF (H=A, L=F) */

	call	GET_P2	/* Save current page 2 segment */
	push	af
	ld	a,(DATA_SEG)
	call	PUT_P2	/* Map kernel data segment to page 2 */
	ld	hl,(RDRV_PTR)
	ld	a,h
	or	l
	jr	z,ERAMX_REST	/* No RAM drivers */

ERAMX_CL:
	push	hl	/* Save cluster base */
	ld	b,4
ERAMX_ENT:
	ld	a,(hl)
	or	a
	jr	z,ERAMX_NXT	/* Empty entry */
	bit	5,a
	jr	z,ERAMX_NXT	/* Skip if EXTBIO flag not set */

	push	hl
	push	bc
	and	143	/* Mask to slot number */
	ld	d,a
	inc	hl
	ld	e,(hl)	/* E = segment */
	push	de
	pop	iy	/* IY = slot:segment for CALL_MAP */
	ld	ix,DRIVER_EXTBIO_ENTRY

/* Restore EXTBIO params for the driver call */
	ld	hl,(EXB_RAM_SAVE)
	push	hl
	pop	af
	ld	bc,(EXB_RAM_SAVE+2)
	ld	de,(EXB_RAM_SAVE+4)
	ld	hl,(EXB_RAM_SAVE+6)
	call	CALL_MAP

/* Save driver's results to EXB_RAM_SAVE for next iteration/return */
	ld	(EXB_RAM_SAVE+2),bc
	ld	(EXB_RAM_SAVE+4),de
	ld	(EXB_RAM_SAVE+6),hl
	push	af
	pop	hl
	ld	(EXB_RAM_SAVE),hl
/* Check IYl (A is free since results already saved) */
	ld	a,iyl
	bit	0,a
	pop	bc
	pop	hl
	jr	z,ERAMX_FOUND	/* IYl bit 0 = 0: driver consumed it */

ERAMX_NXT:
	inc	hl
	inc	hl
	djnz	ERAMX_ENT

	pop	af	/* Discard saved cluster base */
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a	/* HL = next cluster */
	or	h
	jr	nz,ERAMX_CL

ERAMX_REST:
/* No driver handled it, restore page 2 and original params */
	pop	af
	call	PUT_P2	/* Restore original page 2 segment */
	ld	hl,(EXB_RAM_SAVE)
	push	hl
	pop	af
	ld	bc,(EXB_RAM_SAVE+2)
	ld	de,(EXB_RAM_SAVE+4)
	ld	hl,(EXB_RAM_SAVE+6)
	ret

ERAMX_FOUND:
	pop	af	/* Discard saved cluster base */
	pop	af
	call	PUT_P2	/* Restore original page 2 segment */
	ld	iy,0	/* IY=0 (request consumed) */
/* Restore driver's results from EXB_RAM_SAVE */
	ld	hl,(EXB_RAM_SAVE)
	push	hl
	pop	af
	ld	bc,(EXB_RAM_SAVE+2)
	ld	de,(EXB_RAM_SAVE+4)
	ld	hl,(EXB_RAM_SAVE+6)
	ret
__endasm;
