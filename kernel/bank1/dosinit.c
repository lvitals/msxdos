#include "kernel.h"

__asm
	.globl	INIT_KERNEL_STATE, INIT_KERNEL_RUN
	.globl	INIT_KERNEL_READY
	.text
start:
MAXDRV = 8	/* max number of drives supported by disk */


/* The fixed page-3 variables the kernel sets up for itself, written into */
/* the fixed data area at DE: DATABASE itself, or an image of it. */
/* Entry:     A = ID byte of the BIOS (002Bh of the main ROM) */
/* DE = Where the fixed data area (DATABASE...) is written */
/* Corrupts:  AF,BC,DE,HL */

INIT_FIXED_VARS:
	ld	hl,TIM_RATE-DATABASE
	add	hl,de
	rlca	/* Extract interrupt frequency */
	sbc	a,a	/* and record it as a counter */
	add	a,6	/* for every 10-th second */
	ld	(hl),a	/* timer interrupt */
/* through to the kernel. */
	ld	bc,RANDOM-TIM_RATE
	add	hl,bc
	ld	(hl),a	/* Initialise random number */
/* seed (any non-zero value */
/* will do). */

	ld	hl,CUR_DRV-DATABASE	/* Set default drive to "A:" */
	add	hl,de	/* initially. */
	ld	(hl),1

	ld	hl,P0_64K-DATABASE
	add	hl,de
	push	hl
	ld	hl,P0_TPA-DATABASE
	add	hl,de
	ex	de,hl
	pop	hl	/* Set the four TPA segments to */
	ld	bc,4	/* the initial 64k of RAM. */
	ldir
	ret

/* The variables of the data segment that come from the drives the disk */
/* ROMs set up: the default media byte of each drive, from its DPB, and on a */
/* turbo R the legacy drivers that need the Z80 mode. */
/* Entry:     page-2 = kernel data segment */
/* Corrupts:  AF,BC,DE,HL,IX */

INIT_DRIVE_VARS:
	ld	hl,D_DPBLIST	/* Set the default media bytes table */
	ld	ix,MB_DEF
	ld	b,MAXDRV
DEFMBYTE_LOOP:
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	e
	ld	a,0
	jr	z,DEFMBYTE_SET

	inc	de
	ld	a,(de)

DEFMBYTE_SET:
	ld	(ix),a
	inc	ix
	djnz	DEFMBYTE_LOOP

MSXVER = 0x2D

	ld	a,(EXPTBL)
	ld	hl,MSXVER
	call	RDSLT
	cp	3
	ret	c

	ld	ix,TURBO_VECT	/* Build the table of drivers that need Z80 mode */
	ld	hl,DRVTBL	/* enabled to work in Turbo-R, initially */
	ld	b,4	/* with the slots of all the legacy drivers found */
NEEDZ80_LOOP:
	ld	a,(hl)
	or	a
	ret	z

	inc	hl
	ld	c,(hl)
	ld	de,(KERNEX)
	ld	a,d
	and	143
	cp	c
	jr	z,NEEDZ80_NEXT
	ld	a,e
	and	143
	cp	c
	jr	z,NEEDZ80_NEXT
	ld	de,(KERNEX+2)
	ld	a,d
	and	143
	cp	c
	jr	z,NEEDZ80_NEXT
	ld	a,e
	and	143
	cp	c
	jr	z,NEEDZ80_NEXT

	ld	(ix),c
	inc	ix

NEEDZ80_NEXT:
	inc	hl
	djnz	NEEDZ80_LOOP
	ret

/* Same, with the ID byte of the BIOS in A. */
BUILD_UC_TAB_A:
	and	15	/* generator type for upper */
	ld	(CH_TYPE),a	/* casing routine. */

	ld	hl,UC_TAB
	xor	a
	ld	b,a
buc_loop:
	push	af
	call	UPPER_CASE
	ld	(hl),a
	pop	af
	inc	a
	inc	hl
	djnz	buc_loop
	ret

UPPER_CASE:

/* This  routine  upper  cases a character passed in register A.  It behaves */
/* differently for  different  country  versions,  depending  on  the  type  of */
/* character generator which is specified at address 0002Bh in the main ROM and */
/* copied to the variable "CH_TYPE"  in  system  RAM  at  initialisation  time. */
/* Currently it supports the following codes (which must be checked): */

/* 0 - Japanese */
/* 1 - International */
/* 2 - Korean */
/* 3 - Russian */

/* Entry:      A = character to be uppercased */
/* Returns:    A = suitable upper case character */
/* Corrupts:   AF */

	push	hl
	push	bc
	push	af	/* Find out the character */
	ld	a,(CH_TYPE)	/* generator type and use */
	and	3	/* it to index into a table */
	add	a,a	/* of pointers. */
	ld	c,a
	ld	b,0
	ld	hl,UP_CASE_TABLE
	add	hl,bc
	ld	a,(hl)
	inc	hl	/* HL := pointer for the */
	ld	h,(hl)	/* correct version. */
	ld	l,a

	pop	af
	ld	b,(hl)	/* B := entry counter */
	inc	hl
up_test_loop:
	cp	(hl)
	inc	hl	/* Compare with this lower limit */
	jr	c,up_too_low	/* and if OK then compare with */
	cp	(hl)	/* upper limit and skip if */
	jr	c,up_in_range	/* that is OK as well. */
up_too_low:
	inc	hl
	inc	hl	/* Point to next entry and loop */
	djnz	up_test_loop	/* back until tried all entries */

	cp	0x80	/* If character is in range */
	jr	c,up_case_ret	/* 080h...0BFh then must look */
	cp	0xC0	/* up in a conversion table. */
	jr	nc,up_case_ret
	ld	c,(hl)	/* Get address of conversion */
	inc	hl	/* table for this country. */
	ld	h,(hl)
	ld	l,c
	ld	c,a	/* Index into the table */
	add	hl,bc
	ld	a,(hl)	/* Get upper-case code from */
	jr	up_case_ret	/* the table and return it. */

up_in_range:
	inc	hl	/* Add offset to turn character */
	add	a,(hl)	/* into upper case. */
up_case_ret:
	pop	bc
	pop	hl	/* Restore registers and return */
	ret

/* ---------------------------------------- */

UP_CASE_TABLE:
	.dw	up_case_japan
	.dw	up_case_inter
	.dw	up_case_korea
	.dw	up_case_russia

/* ---------------------------------------- */

up_case_japan:
	.db	1
	.db	97, 122+1, 65-97
	.dw	no_conv_table

up_case_inter:
	.db	1
	.db	97, 122+1, 65-97
	.dw	inter_conv_table	/* Table for 80h...BFh */

up_case_korea:
	.db	1
	.db	97, 122+1, 65-97
	.dw	no_conv_table

up_case_russia:
	.db	2
	.db	97, 122+1, 65-97
	.db	0xC0, 0xDE+1, 0xC0-0xE0	/* Cyrillic alphabet */
	.dw	no_conv_table

no_conv_table = .-0x80
	.db	0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87
	.db	0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F
	.db	0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97
	.db	0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F
	.db	0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7
	.db	0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF
	.db	0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7
	.db	0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF

inter_conv_table = .-0x80
	.db	0x80, 0x9A, 69, 65, 0x8E, 65, 0x8F, 0x80
	.db	69, 69, 69, 73, 73, 73, 0x8E, 0x8F
	.db	0x90, 0x92, 0x92, 79, 0x99, 79, 85, 85
	.db	89, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F
	.db	65, 73, 79, 85, 0xA5, 0xA5, 0xA6, 0xA7
	.db	0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF
	.db	0xB0, 0xB0, 0xB2, 0xB2, 0xB4, 0xB4, 0xB6, 0xB6
	.db	0xB8, 0xB8, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF


/* Set up, for a bootstrap that still runs on another kernel, what the */
/* start-up, DOSINIT and KINIT set up that depends neither on drives and */
/* devices nor on hooks: the upper casing table, the character, CP/M and */
/* sector buffers of the data segment, and an image of the page-3 part of */
/* the kernel - its fixed variables, TPA segments, stacks, RAM resident code */
/* and the buffers of BDOS_GO - built for the page-3 area the bootstrap */
/* reserved.  Page 3 still belongs to the other kernel and is only read; the */
/* image goes there when the kernel is published.  It is in the data segment, */
/* at KID_STAGE: the fixed data area (DATASIZE bytes), then the area as it */
/* must be at KID_P3_AREA. */
/* The work needs the code segment in page-0, where the bootstrap and the */
/* descriptor are, so what it needs from the descriptor is kept in the stack */
/* and the results go to the descriptor after page-0 is restored. */

/* Entry:     IY = KINI descriptor, page-2 = kernel data segment */
/* Returns:   A = 0 and Z-flag set on success */
/* Corrupts:  AF,BC,DE,HL,IX,AF',BC',DE',HL' */

IKS_P0 = 0	/* Offsets in the stack, from SP: page-0 segment of */
IKS_AREA = 2	/* the bootstrap, page-3 area, */
IKS_DATA = 4	/* data segment, */
IKS_CODE = 5	/* code segment. */

IKS_BUFS = LEN_1+LEN_2+LEN_3+64	/* The buffers of BDOS_GO, */
IKS_DPBSIZE = 21	/* the DPB of the RAM disk, */
IKS_DRVDPBS = 8	/* and one for each drive the disk ROMs */
			/* leave without one (MAPDRV maps a drive */
			/* only if it has one), */
IKS_EXTRA = IKS_BUFS+IKS_DPBSIZE*(1+IKS_DRVDPBS)	/* follow the code. */

IKS_BIOS = UPB_BUF	/* Scratch: what is read from the BIOS, */
IKS_KANJI = IKS_BIOS	/* the Kanji range (4 bytes), */
IKS_ID = IKS_BIOS+4	/* the ID byte */
IKS_MSXVER = IKS_BIOS+5	/* and the MSX version; */
IKS_SLOT = IKS_BIOS+6	/* the slot of the kernel, */
IKS_RMDPB = IKS_BIOS+7	/* where the RAM disk DPB runs */
IKS_STDPB = IKS_BIOS+9	/* and where its image is, */
IKS_HOOKS = IKS_BIOS+11	/* the hook record, */
IKS_MAPREC = IKS_BIOS+13	/* the mapper records, */
IKS_BANKVAR = IKS_BIOS+15	/* the current-bank variable, */
IKS_AREAV = IKS_BIOS+17	/* the page-3 area, */
IKS_SYSSEGS = IKS_BIOS+19	/* the basic 64k segments; */
IKS_P0SAVE = IKS_BIOS+32	/* the page-0 entries of the code segment */
				/* while it has those of the bootstrap. */

INIT_KERNEL_STATE:
	ld	a,i	/* P/V := interrupts were enabled. */
	push	af
	di
	ld	ix,P3_SIZE
	ld	a,6
	call	CALBNK	/* HL := size of the page-3 area. */
	ld	de,IKS_EXTRA
	add	hl,de
	ld	e,(iy+KID_P3_CAPACITY)
	ld	d,(iy+KID_P3_CAPACITY+1)
	ex	de,hl
	or	a
	sbc	hl,de
	jp	c,ikstate_bad	/* The reserved area is too small. */
	ld	l,(iy+KID_P3_AREA)
	ld	h,(iy+KID_P3_AREA+1)
	ld	a,h
	cp	0xC0
	jp	c,ikstate_bad	/* It is not in page 3. */
	add	hl,de
	jp	c,ikstate_bad
	ld	bc,-DATABASE-1
	add	hl,bc
	jp	c,ikstate_bad	/* It runs into the fixed data area. */

	ld	hl,0x34	/* Page-0 is not the BIOS here. */
	ld	de,IKS_KANJI
	call	ikstate_bios
	ld	hl,0x35
	call	ikstate_bios
	ld	hl,0x36
	call	ikstate_bios
	ld	hl,0x37
	call	ikstate_bios
	ld	hl,ID_BYTE
	call	ikstate_bios
	ld	hl,0x2D
	call	ikstate_bios
	ld	a,(iy+KID_MASTER_SLOT)
	ld	(IKS_SLOT),a
	ld	l,(iy+KID_MAP_RECORDS)
	ld	h,(iy+KID_MAP_RECORDS+1)
	ld	(IKS_MAPREC),hl
	ld	l,(iy+KID_SOURCE)	/* The bootstrap keeps the bank */
	ld	h,(iy+KID_SOURCE+1)	/* the kernel has selected. */
	ld	de,KIS_BANK
	add	hl,de
	ld	(IKS_BANKVAR),hl
	ld	l,(iy+KID_P3_AREA)
	ld	h,(iy+KID_P3_AREA+1)
	ld	(IKS_AREAV),hl
	push	iy
	pop	hl
	ld	de,KID_SYS_SEGS
	add	hl,de
	ld	de,IKS_SYSSEGS
	ld	bc,4
	ldir

	ld	l,(iy+KID_SEGMENTS)
	ld	h,(iy+KID_SEGMENTS+1)
	ld	bc,7
	add	hl,bc
	ld	b,(hl)	/* Code segment */
	inc	hl
	ld	c,(hl)	/* Data segment */
	push	bc
	ld	l,(iy+KID_P3_AREA)
	ld	h,(iy+KID_P3_AREA+1)
	push	hl
	call	GET_P0
	push	af
	ld	hl,0	/* The page-0 entries of the bootstrap */
	ld	de,IKS_P0SAVE	/* (slot calls, interrupt), for its */
	ld	bc,KPR_P0_SIZE	/* page-3 is the one in place: those of */
	ldir	/* the kernel lead to its own page-3 */
	ld	hl,IKS_CODE	/* layout, which a DOS 1 bootstrap does */
	add	hl,sp	/* not share, and a bank read from disk */
	ld	a,(hl)	/* goes through CALSLT and may enable */
	call	PUT_P0	/* interrupts.  The routines of bank 2 */
	ld	hl,0	/* are in the code segment: it gets the */
	ld	de,IKS_P0SAVE	/* entries of the bootstrap, and its */
	ld	b,KPR_P0_SIZE	/* own go to IKS_P0SAVE until the end. */
ikstate_p0_swap:
	ld	a,(de)
	ld	c,(hl)
	ld	(hl),a
	ld	a,c
	ld	(de),a
	inc	hl
	inc	de
	djnz	ikstate_p0_swap

	ld	hl,(IKS_BANKVAR)	/* GO_EXIT tells the kernel bank */
	ld	(K_GE_BANK_VAR+1),hl	/* from the TPA by this variable. */

	push	iy
	ld	iy,RAM_BASE
	call	KINIT_BUFFERS
	pop	iy
	ld	a,b
	cp	DEFAULT_SECTOR_BUFFERS
	jp	nz,ikstate_fail

	ld	a,(CH_TYPE)	/* The BIOS work area is not the */
	push	af	/* kernel's yet: leave it as it is. */
	ld	a,(IKS_ID)
	call	BUILD_UC_TAB_A
	pop	af
	ld	(CH_TYPE),a

	ld	ix,P3_SIZE
	ld	a,6
	call	CALBNK
	push	hl	/* Size of the stacks and code. */
	ld	bc,DATASIZE+IKS_EXTRA+KHR_SIZE+IKS_KPR_SIZE
	add	hl,bc
	call	K_ALL_P2	/* Room for the image, hooks and record. */
	pop	bc
	jp	nz,ikstate_fail
	push	bc
	push	hl	/* (from here the offsets are 4 more) */
	ex	de,hl	/* It starts as what page 3 has */
	ld	hl,DATABASE	/* now, except that everything */
	ld	bc,DATASIZE	/* below RAMAD0 is zero: that */
	ldir	/* part is laid out by each */
	push	de	/* kernel its own way, and this */
	ld	hl,-DATASIZE	/* one sets all of it. */
	add	hl,de
	ld	(hl),0
	ld	d,h
	ld	e,l
	inc	de
	push	hl
	ld	bc,RAMAD0-DATABASE-1
	ldir
	pop	hl
	ld	de,P0_64K-DATABASE	/* The basic 64k segments, as */
	add	hl,de	/* the bootstrap has them. */
	ex	de,hl
	ld	hl,IKS_SYSSEGS
	ld	bc,4
	ldir
	pop	de
	push	de	/* Where the area is written. */
	ld	hl,IKS_CODE+6
	add	hl,sp
	ld	a,(hl)
	ex	af,af
	ld	hl,IKS_AREA+6
	add	hl,sp
	ld	e,(hl)
	inc	hl
	ld	d,(hl)	/* Where it runs. */
	pop	hl
	pop	bc	/* The fixed data area. */
	push	bc
	push	iy
	ld	iy,(IKS_BANKVAR)	/* A kernel loaded into RAM. */
	ld	a,6
	ld	ix,P3_BUILD
	call	CALBNK
	pop	iy

	ld	a,(IKS_ID)
	pop	de
	push	de
	call	INIT_FIXED_VARS
	ld	a,(IKS_MSXVER)
	ld	c,a
	ld	a,(IKS_ID)
	ex	af,af
	pop	de
	push	de
	ld	hl,IKS_KANJI
	ld	a,0
	ld	ix,INIT_FIXED_DOS2
	call	CALBNK

	pop	hl
	push	hl	/* A DOS 1 bootstrap uses F34Fh as a pointer to its */
	ld	de,D_MAXSEC-DATABASE	/* data-sector buffer.  In the DOS 2 image */
	add	hl,de	/* it is the maximum sector size instead; do not */
	ld	(hl),+(R_SECLEN)&0xFF	/* inherit the incompatible DOS 1 value. */
	inc	hl
	ld	(hl),+(R_SECLEN)>>8
	pop	hl
	pop	bc	/* The buffers of BDOS_GO follow */
	push	hl	/* the code. */
	ex	de,hl
	ld	hl,IKS_AREA+2
	add	hl,sp
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	add	hl,bc
	ex	de,hl	/* DE := BUF_1 */
	push	hl
	add	hl,bc	/* The DPB of the RAM disk follows */
	ld	bc,DATASIZE+IKS_BUFS	/* the buffers: the drive */
	add	hl,bc	/* number of the RAM disk and */
	ld	(IKS_STDPB),hl	/* the dummy FAT buffer, the */
	ld	(hl),0xFF	/* rest zero as allocated; */
	ld	bc,IKS_DPBSIZE*(1+IKS_DRVDPBS)	/* the drives' DPBs and the */
				/* hook record after it. */
	add	hl,bc
	ld	(IKS_HOOKS),hl
	push	de
	ld	bc,KHR_SIZE+KPR_SIZE+KPUB_RANGES_SIZE+KPUB_P0_RANGES_SIZE
	add	hl,bc	/* The page-0 jumps of the code */
	ex	de,hl	/* segment, kept in IKS_P0SAVE while */
	ld	hl,IKS_P0SAVE	/* the bootstrap's are in page-0, are */
	ld	bc,KPR_P0_SIZE	/* the ones of the TPA. */
	ldir
	pop	de
	ld	hl,(IKS_STDPB)
	ld	bc,19
	add	hl,bc
	ld	bc,(D_SECBUF)
	ld	(hl),c
	inc	hl
	ld	(hl),b
	pop	hl	/* The image of the fixed data area. */
	push	hl
	push	de
	call	ikstate_dpbs
	pop	de
	ld	hl,IKS_BUFS
	add	hl,de
	ld	(IKS_RMDPB),hl
	pop	hl
	ld	bc,BUF_1-DATABASE
	add	hl,bc
	ld	b,4
ikstate_bufs:
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	a,b
	cp	4
	push	hl
	ld	hl,LEN_1
	jr	z,ikstate_buf_len
	cp	3
	ld	hl,LEN_2
	jr	z,ikstate_buf_len
	ld	hl,LEN_3
ikstate_buf_len:
	add	hl,de
	ex	de,hl
	pop	hl
	djnz	ikstate_bufs

	pop	hl
	push	hl
	ld	bc,ST_COUNT-DATABASE
	add	hl,bc
	ld	(hl),1	/* Console status check counter. */
	ld	bc,DATA_SEG-ST_COUNT
	add	hl,bc
	ex	de,hl
	ld	hl,IKS_DATA+2
	add	hl,sp
	ldi	/* DATA_SEG and CODE_SEG */
	ldi
	pop	hl
	push	hl
	ld	bc,MASTER_SLOT-DATABASE
	add	hl,bc
	ld	a,(IKS_SLOT)
	ld	(hl),a
	ld	bc,RM_DPB-MASTER_SLOT
	add	hl,bc
	ld	de,(IKS_RMDPB)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	hl
	push	hl
	ld	bc,MAP_TAB-DATABASE	/* The records INIT_KERNEL_TABLES */
	add	hl,bc	/* built. */
	ld	de,(IKS_MAPREC)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	hl
	push	hl
	ld	bc,MFLAGS-DATABASE	/* A kernel loaded into RAM has no */
	add	hl,bc	/* driver bank, and so no drives */
	ld	(hl),1<<NODRV	/* of msxdos drivers of its own: */
	ld	bc,KERNEX-MFLAGS	/* the flags of a first start and */
	add	hl,bc	/* no msxdos kernel slots. */
	xor	a
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	pop	hl
	push	hl
	ld	bc,D_DOSON-DATABASE	/* $DOSON, $DOSOFF and XFER are */
	add	hl,bc	/* active, as the boot of the ROM */
	ld	(hl),0xC3	/* leaves them once MSXDOS.SYS */
	ld	bc,D_DOSOFF-D_DOSON	/* runs: COMMAND.COM enters */
	add	hl,bc	/* BASIC through $DOSON. */
	ld	(hl),0xC3
	ld	bc,MM_P1_COPY-D_DOSOFF
	add	hl,bc
	ld	(hl),0xC3

	push	iy	/* The drives, from DRVTBL and */
	ld	iy,RAM_BASE	/* the DPBs, and the devices. */
	ld	de,IKS_STDPB
	ld	a,(IKS_SLOT)
	call	KINIT_UNITS
	jr	nz,ikstate_units_end
	ld	hl,(RM_UD)	/* The RAM disk unit points where */
	ld	bc,UD_DPB_ADDRESS	/* its DPB will run. */
	add	hl,bc
	ld	de,(IKS_RMDPB)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	call	KINIT_DEVICES
ikstate_units_end:
	pop	iy
	pop	de	/* The image, for the descriptor. */
	jp	nz,ikstate_fail

	push	de
	ld	ix,P3_SIZE	/* Where the gateways of the hooks */
	ld	a,6	/* run: after both stacks, at */
	call	CALBNK	/* their offsets in the code. */
	ld	hl,(IKS_AREAV)
	push	bc
	ld	bc,IRQS_SZ+BDS_SZ
	add	hl,bc
	pop	bc
	push	hl
	add	hl,bc
	ex	(sp),hl
	add	hl,de
	ld	b,h	/* BC := timer interrupt gateway */
	ld	c,l
	pop	hl
	pop	de
	push	de
	push	iy
	push	hl
	pop	iy	/* IY := extended BIOS gateway */
	ld	hl,(IKS_HOOKS)
	xor	a
	ld	ix,STAGE_KERNEL_HOOKS
	call	CALBNK
	pop	iy
	pop	de
	xor	a
	jr	ikstate_restore
ikstate_fail:
	ld	a,1
ikstate_restore:
	di
	push	af
	push	de
	ld	hl,IKS_P0SAVE	/* The kernel's own entries again. */
	ld	de,0
	ld	bc,KPR_P0_SIZE
	ldir
	pop	de
	pop	af
	pop	bc	/* B := page-0 segment of the bootstrap */
	ld	c,a
	push	bc	/* The mapper routine need not */
	push	de	/* keep any register. */
	ld	a,b
	call	PUT_P0
	pop	de
	pop	bc
	pop	hl	/* Page-3 area */
	pop	hl	/* Segments */
	ld	a,c
	or	a
	jr	nz,ikstate_ret
	ld	(iy+KID_STAGE),e
	ld	(iy+KID_STAGE+1),d
	ld	hl,(IKS_HOOKS)	/* (page-2 is still the data segment) */
	ld	(iy+KID_HOOKS),l
	ld	(iy+KID_HOOKS+1),h
	set	6,(iy+KID_FLAGS)
	set	7,(iy+KID_FLAGS)	/* Hooks staged. */
	jr	ikstate_ret
ikstate_bad:
	ld	a,1
ikstate_ret:
	ld	b,a
	pop	af
	jp	po,ikstate_di
	ei
ikstate_di:
	ld	a,b
	or	a
	ret

/* Run, for a bootstrap that still runs on another kernel, the steps of */
/* DOSINIT and KINIT that need the page-3 of the kernel itself: the drive */
/* variables, the drives of msxdos drivers and the ghost drive, the handles */
/* of the first process (JOIN 0, which reaches bank 4 through MASTER_SLOT), */
/* the RAM disk, the console counter and the clock.  They run on a copy of */
/* page-3 in a segment of the bootstrap's own: the copy gets the staged image */
/* and hooks, page-3 is switched to it with interrupts disabled, the steps run */
/* as in the ROM, the fixed data area they leave is taken back into the */
/* image, and the real page-3 - never written - is switched back.  Anything */
/* else the steps write to page-3 is lost with the copy, so DRVTBL, the one */
/* table outside the image they could change, must come out unchanged. */
/* The stack is in page-3: everything kept in it is pushed before the copy */
/* is made, and nothing pushed on the copy is left there when switching back. */

/* Entry:     IY = KINI descriptor (state staged), page-2 = kernel data segment */
/* Returns:   A = 0 and Z-flag set on success */
/* Corrupts:  AF,BC,DE,HL,IX,AF',BC',DE',HL' */

IKR_P3 = 0	/* Offsets in the stack: page-3 segment of the system, */
IKR_TEMP = 1	/* the copy, */
IKR_P0 = 3	/* page-0 segment of the bootstrap, */
IKR_DATA = 4	/* data segment, */
IKR_CODE = 5	/* code segment, */
IKR_STAGE = 6	/* the staged image, */
IKR_AREA = 8	/* where its page-3 area runs, */
IKR_LEN = 10	/* how long the area is, */
IKR_HOOKS = 12	/* the hook record, */
IKR_WINDOW = 16	/* where the bank in the window is recorded. */

INIT_KERNEL_RUN:
	ld	l,(iy+KID_SOURCE)
	ld	h,(iy+KID_SOURCE+1)
	ld	de,KIS_WINDOW_BANK
	add	hl,de
	push	hl
	ld	a,i	/* P/V := interrupts were enabled. */
	push	af
	di
	ld	l,(iy+KID_HOOKS)
	ld	h,(iy+KID_HOOKS+1)
	push	hl
	ld	ix,P3_SIZE
	ld	a,6
	call	CALBNK
	ld	de,IKS_EXTRA
	add	hl,de
	push	hl
	ld	l,(iy+KID_P3_AREA)
	ld	h,(iy+KID_P3_AREA+1)
	push	hl
	ld	l,(iy+KID_STAGE)
	ld	h,(iy+KID_STAGE+1)
	push	hl
	ld	l,(iy+KID_SEGMENTS)
	ld	h,(iy+KID_SEGMENTS+1)
	ld	bc,7
	add	hl,bc
	ld	b,(hl)	/* Code segment */
	inc	hl
	ld	c,(hl)	/* Data segment */
	push	bc
	call	GET_P0
	push	af
	ld	a,(iy+KID_TEMP_SEG)	/* A segment the bootstrap lends, */
	or	a
	jr	nz,ikrun_lent
	xor	a	/* or a user segment from the */
	ld	b,a	/* primary mapper, for the copy. */
	call	ALL_SEG
	di	/* The mapper of the other kernel enables them. */
	jp	c,ikrun_noseg
ikrun_lent:
	push	af
	call	GET_P3
	pop	de	/* D := the copy */
	ld	e,a	/* E := page-3 of the system */
	push	de

	ld	a,d	/* The copy. */
	call	PUT_P2
	ld	hl,0xC000
	ld	de,0x8000
	ld	bc,0x4000
	ldir
	ld	hl,IKR_DATA
	add	hl,sp
	ld	a,(hl)
	call	PUT_P2
	di	/* A bank read from disk may enable them. */
	ld	hl,IKR_CODE
	add	hl,sp
	ld	a,(hl)	/* The routines of bank 2 are in */
	call	PUT_P0	/* the code segment. */
	ld	hl,IKR_TEMP
	add	hl,sp
	ld	a,(hl)
	out	(0xFF),a	/* Page-3 is the copy from here. */

	ld	ix,0
	add	ix,sp
	ld	l,(ix+IKR_STAGE)	/* It gets the image: fixed data */
	ld	h,(ix+IKR_STAGE+1)	/* area, page-3 area, hooks. */
	ld	de,DATABASE
	ld	bc,DATASIZE
	ldir
	ld	e,(ix+IKR_AREA)
	ld	d,(ix+IKR_AREA+1)
	ld	c,(ix+IKR_LEN)
	ld	b,(ix+IKR_LEN+1)
	ldir
	ld	a,0xC9	/* No timer on the copy: a bank read */
	ld	(H_TIMI),a	/* from disk may enable interrupts, */
	ld	l,(ix+IKR_HOOKS)	/* and the timer would read bank 0 */
	ld	h,(ix+IKR_HOOKS+1)	/* over the bank that runs. */
	ld	bc,KHR_BEXT
	add	hl,bc
	ld	de,EXTBIO
	ld	bc,5
	ldir
	ld	l,(ix+IKR_HOOKS)
	ld	h,(ix+IKR_HOOKS+1)
	ld	bc,KHR_KABJ
	add	hl,bc
	ld	de,KABJ_CODE
	ld	bc,KABJ_HOOKS_SIZE
	ldir
	ld	a,(ix+IKR_CODE)	/* The paging of the copy is the real */
	ld	(P0_SEG),a	/* one: code segment, the bank the */
	ld	l,(ix+IKR_WINDOW)	/* bootstrap mapped last, data */
	ld	h,(ix+IKR_WINDOW+1)	/* segment and the copy itself. */
	dec	hl	/* (KIS_BANK) */
	ld	a,(hl)
	ld	(P1_SEG),a
	ld	a,(ix+IKR_DATA)
	ld	(P2_SEG),a
	ld	a,(ix+IKR_TEMP)
	ld	(P3_SEG),a

	push	iy
	ld	iy,RAM_BASE
	call	INIT_DRIVE_VARS
	call	KINIT_DRIVERS
	call	KINIT_FINISH
	pop	iy

	ld	ix,0
	add	ix,sp
	ld	e,(ix+IKR_STAGE)	/* The fixed data area back into */
	ld	d,(ix+IKR_STAGE+1)	/* the image. */
	ld	hl,DATABASE
	ld	bc,DATASIZE
	ldir
	ld	hl,DRVTBL
	ld	de,UPB_BUF
	ld	bc,8
	ldir
	ld	a,(ix+IKR_P3)
	di
	out	(0xFF),a	/* The real page-3 again. */
	ld	l,(ix+IKR_WINDOW)	/* Banks read into the window on the */
	ld	h,(ix+IKR_WINDOW+1)	/* copy were recorded there: the */
	ld	a,(0x40FF)	/* window holds the bank running */
	ld	(hl),a	/* now. */

	ld	hl,DRVTBL
	ld	de,UPB_BUF
	ld	bc,8*256	/* C := 0, unless DRVTBL changed. */
ikrun_drvtbl:
	ld	a,(de)
	cp	(hl)
	jr	z,ikrun_drvtbl_same
	ld	c,1
ikrun_drvtbl_same:
	inc	hl
	inc	de
	djnz	ikrun_drvtbl
	ld	a,(ix+IKR_P0)
	push	bc
	call	PUT_P0
	pop	bc
	ld	a,(iy+KID_TEMP_SEG)	/* A lent segment goes back as */
	or	a	/* it came. */
	jr	nz,ikrun_kept
	ld	a,(ix+IKR_TEMP)
	push	bc
	ld	b,0
	call	FRE_SEG
	di
	pop	bc
ikrun_kept:
	pop	de
	ld	a,c
	jr	ikrun_ret
ikrun_noseg:
	ld	a,1
ikrun_ret:
	ld	c,a
	pop	af	/* Page-0 segment */
	pop	hl	/* Segments */
	pop	hl	/* Stage */
	pop	hl	/* Area */
	pop	hl	/* Length */
	pop	hl	/* Hooks */
	pop	af
	pop	hl	/* Window record */
	jp	po,ikrun_di
	ei
ikrun_di:
	ld	a,c
	or	a
	ret	nz
	set	0,(iy+KID_FLAGS2)	/* KINIT complete. */
	ret

/* Make the state ready for publication: the publication record (KPR_*), */
/* after the hook record in the stage, with the ranges of the fixed data */
/* area the kernel owns.  Nothing is published: page 3, 0005h and F37Dh */
/* still lead to the other kernel. */

/* Entry:     IY = KINI descriptor (KINIT run), page-2 = kernel data segment */
/* Returns:   A = 0 and Z-flag set */
/* Corrupts:  AF,BC,DE,HL,IX,AF',BC',DE',HL' */

INIT_KERNEL_READY:
	ld	ix,P3_SIZE
	ld	a,6
	call	CALBNK
	ld	de,IKS_EXTRA
	add	hl,de
	push	hl	/* Length of the page-3 area */
	ld	l,(iy+KID_HOOKS)
	ld	h,(iy+KID_HOOKS+1)
	ld	de,KHR_SIZE
	add	hl,de
	ld	(iy+KID_PUBLISH),l
	ld	(iy+KID_PUBLISH+1),h
	push	hl
	pop	ix
	ld	(ix+KPR_MAGIC),75	/* 'K' */
	ld	(ix+KPR_MAGIC+1),80	/* 'P' */
	ld	(ix+KPR_MAGIC+2),85	/* 'U' */
	ld	(ix+KPR_MAGIC+3),66	/* 'B' */
	ld	(ix+KPR_VERSION),KPR_VERSION_1
	ld	l,(iy+KID_STAGE)
	ld	h,(iy+KID_STAGE+1)
	ld	(ix+KPR_IMAGE),l
	ld	(ix+KPR_IMAGE+1),h
	ld	de,DATASIZE
	add	hl,de
	ld	(ix+KPR_AREA_IMAGE),l
	ld	(ix+KPR_AREA_IMAGE+1),h
	ld	a,(iy+KID_P3_AREA)
	ld	(ix+KPR_AREA),a
	ld	a,(iy+KID_P3_AREA+1)
	ld	(ix+KPR_AREA+1),a
	pop	hl
	ld	(ix+KPR_AREA_LEN),l
	ld	(ix+KPR_AREA_LEN+1),h
	ld	a,(iy+KID_HOOKS)
	ld	(ix+KPR_HOOKS),a
	ld	a,(iy+KID_HOOKS+1)
	ld	(ix+KPR_HOOKS+1),a
	push	ix
	pop	hl
	ld	de,KPR_SIZE
	add	hl,de
	ld	(ix+KPR_RANGES),l
	ld	(ix+KPR_RANGES+1),h
	ex	de,hl
	ld	hl,KPUB_RANGES
	ld	bc,KPUB_RANGES_SIZE
	ldir
	ld	(ix+KPR_P0_RANGES),e
	ld	(ix+KPR_P0_RANGES+1),d
	ld	hl,KPUB_P0_RANGES
	ld	bc,KPUB_P0_RANGES_SIZE
	ldir
	ld	(ix+KPR_P0_IMAGE),e	/* Copied by INIT_KERNEL_STATE. */
	ld	(ix+KPR_P0_IMAGE+1),d
	set	1,(iy+KID_FLAGS2)
	xor	a
	ret

/* The ranges of the fixed data area the kernel owns.  Below RAMAD0 the */
/* area is laid out by each kernel its own way - the other kernel's values */
/* there mean nothing to this one - and so all of it is this kernel's, set */
/* by the start-up, DOSINIT and KINIT; the bootstrap adds, when it */
/* publishes, what only it knows: the current paging, the boot drive and */
/* the DTA.  From RAMAD0 on are the variables of the disk ROMs every kernel */
/* shares, which keep their value, except for the kernel's own entries. */

/* Give a DPB to each drive whose entry of D_DPBLIST the disk ROMs left */
/* empty, as the start-up of the ROM did: number, no medium, and the dummy */
/* FAT buffer; the DPBs run after the one of the RAM disk.  The image of */
/* D_DPBLIST gets their addresses, and is published with RM_DPB. */
/* Entry:     HL = image of the fixed data area, DE = where BUF_1 runs */
/* Corrupts:  AF,BC,DE,HL */

ikstate_dpbs:
	push	ix
	ld	bc,D_DPBLIST-DATABASE
	add	hl,bc
	push	de
	ex	de,hl	/* DE := image of D_DPBLIST */
	ld	hl,(IKS_STDPB)
	ld	bc,IKS_DPBSIZE
	add	hl,bc
	push	hl
	pop	ix	/* IX := image of the next DPB */
	pop	hl
	ld	bc,IKS_BUFS+IKS_DPBSIZE
	add	hl,bc	/* HL := where it runs */
	ld	b,0	/* B := drive number */
ikdpb_loop:
	ld	a,(de)
	inc	de
	ex	de,hl
	or	(hl)
	ex	de,hl
	jr	nz,ikdpb_next	/* The drive has a DPB. */
	ld	a,h
	ld	(de),a
	dec	de
	ld	a,l
	ld	(de),a
	inc	de
	push	bc
	push	hl
	push	ix
	pop	hl
	ld	c,IKS_DPBSIZE
ikdpb_zero:
	ld	(hl),0
	inc	hl
	dec	c
	jr	nz,ikdpb_zero
	pop	hl
	pop	bc
	ld	(ix+0),b	/* DRVNUM */
	push	bc
	push	hl
	ld	hl,(D_SECBUF)	/* The dummy FAT buffer. */
	ld	(ix+19),l
	ld	(ix+20),h
	ld	bc,IKS_DPBSIZE
	add	ix,bc
	pop	hl
	add	hl,bc
	pop	bc
ikdpb_next:
	inc	de
	inc	b
	ld	a,b
	cp	IKS_DRVDPBS
	jr	nz,ikdpb_loop
	pop	ix
	ret

KPUB_RANGES:
	.dw	0	/* Everything below RAMAD0: */
	.db	0xF0	/* each kernel lays it out its own */
	.dw	0xF0	/* way, and this one sets it all. */
	.db	RAMAD0-DATABASE-0xF0
	.dw	D_NUMDRV-DATABASE
	.db	2
	.dw	D_MAXSEC-DATABASE	/* F34Fh is a buffer pointer in DOS 1. */
	.db	2	/* Publish the DOS 2 sector-size value instead. */
	.dw	RM_DPB-DATABASE	/* and D_DPBLIST, right after it */
	.db	2+2*IKS_DRVDPBS
	.dw	RSLREG-DATABASE	/* Slot routines and the BDOS jumps */
	.db	DATABASE+DATASIZE-RSLREG
	.dw	0
	.db	0
KPUB_RANGES_END:
KPUB_RANGES_SIZE = KPUB_RANGES_END-KPUB_RANGES

/* The same for page 0 of the TPA, as TRYBOOT sets it up: the jumps to the */
/* slot routines, the interrupt entry and the secondary slot routines. */

KPUB_P0_RANGES:
	.dw	RDSLT
	.db	3
	.dw	WRSLT
	.db	3
	.dw	CALSLT
	.db	3
	.dw	ENASLT
	.db	3
	.dw	CALLF
	.db	3
	.dw	INTRPT
	.db	3+SSLSZ
	.dw	0
	.db	0
KPUB_P0_RANGES_END:
KPUB_P0_RANGES_SIZE = KPUB_P0_RANGES_END-KPUB_P0_RANGES

IKS_KPR_SIZE = KPR_SIZE+KPUB_RANGES_SIZE+KPUB_P0_RANGES_SIZE+KPR_P0_SIZE

/* Read the byte at HL of the BIOS into (DE) and advance DE. */
/* Corrupts:  AF,BC */

ikstate_bios:
	push	de
	ld	a,(EXPTBL)
	call	RDSLT
	pop	de
	ld	(de),a
	inc	de
	ret


__endasm;
