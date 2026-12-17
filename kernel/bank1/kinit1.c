#include "kernel.h"

__asm
	.globl	KINIT, KINIT_BUFFERS, KINIT_UNITS, KINIT_DEVICES, KINIT_DRIVERS, KINIT_FINISH
	.text
/* The kernel initialisation (KINIT) used to be in bank 2, which is copied */
/* to the kernel code segment.  Since it's needed only at boot time, it now */
/* runs from bank 1 instead: DOSINIT calls it after copying bank 2 to RAM, and */
/* it calls the bank 2 routines it needs with pcall. */

KINIT:

/* This is the main RAM base  part  of  the  kernel  initialisation.   It  is */
/* entered with the slot selection and paging as follows: */

/* page-0 - RAM slot - Kernel code segment */
/* page-1 - Master disk ROM slot, bank 1 (this code) */
/* page-2 - RAM slot - Kernel data segment */
/* page-3 - RAM slot - System page-3 segment */

/* It sets up all of the kernel data structures in the kernel  RAM  segment. */
/* This  includes  allocating  and setting up unit descriptors and linking them */
/* with the DPB's in system RAM.  Sector buffers are also allocated and set  up */
/* here.  It is passed the address of the RAMDISK DPB in HL. */

/* On error, returns Cy=1 and A=error code starting at 4. */

	ld	iy,RAM_BASE	/* Setup IY for addressability */

	ld	de,RM_DPB	/* Get address of DPB pointer */
	ld	a,(MASTER_SLOT)	/* A := RAM disk slot number */
	call	KINIT_UNITS
	jr	nz,kinit_fail_nz

	call	KINIT_DRIVERS

	call	KINIT_DEVICES
	jr	nz,kinit_fail

	call	KINIT_BUFFERS

	call	KINIT_FINISH

	or	a	/* Return with carry clear to */
	ret	/* indicate success. */

kinit_fail_nz:
kinit_fail:
	scf	/* Return a fatal error if */
	ret	/* anything went wrong with */
/* initialisation. */

KINIT_UNITS:

/* The unit descriptors of the RAM disk and of every drive of DRVTBL, with */
/* the DPBs of D_DPBLIST, and ASG_TAB.  A bootstrap that still runs on */
/* another kernel sets them up with this too, before the kernel is */
/* published: DRVTBL and the DPBs are only read. */

/* Entry:     IY = RAM_BASE, page-0 = kernel code segment, */
/* page-2 = kernel data segment */
/* DE = Address of the pointer to the RAM disk DPB */
/* A = Slot of the kernel, for the RAM disk */
/* Returns:   A = 0 and Z-flag set on success, else A = error code */
/* (4 or 5, as KINIT returns it) */
/* Corrupts:  AF,BC,DE,HL,IX,AF' */

/* +++++  SETUP RAMDISK UNIT DESCRIPTOR  +++++ */

	ld	c,a	/* C := RAM disk slot number */
	ld	l,0	/* L := entry table offset (unused for RAM disk) */
	ld	b,1	/* Only one unit. */
	call	INIT_UNITS	/* Create a unit descriptor */
	ld	a,4
	ret	nz	/* for the RAM disk. */
	set	UF_RDD,(ix+UD_DFLAGS)	/* Mark as built-in RAM disk */

/* +++++  SETUP UNIT DESCRIPTORS FOR ALL DRIVES  +++++ */

	ld	hl,DRVTBL	/* Point to disk driver table */
	ld	de,D_DPBLIST	/* Point to DPB table */
	ld	b,4	/* B=loop count */
init_drv_loop:
	ld	a,(hl)	/* A := number of drives */
	inc	hl	/* in this slot. */
	ld	c,(hl)	/* C := Slot number */
	inc	hl
	or	a	/* Set Z-flag if no drives */
	push	hl
	push	bc
	ld	b,a	/* B := number of units */
	ld	l,0x10	/* L := offset to entry table */
	call	nz,INIT_UNITS	/* Create the unit descriptors */
	pop	bc	/* unless there are none. */
	pop	hl
	ld	a,5
	ret	nz	/* Give up if no more RAM */
	djnz	init_drv_loop	/* Loop back for next driver */

	ld	d,b	/* Initialise ASG_TAB to assign */
	jp	K_F_ASSIGN	/* each unit to itself. */

KINIT_DEVICES:

/* The descriptors of the character devices, linked from DEV_CHAIN.  A */
/* bootstrap that still runs on another kernel sets them up with this too. */

/* Entry:     page-0 = kernel code segment, page-2 = kernel data segment */
/* Returns:   A = 0 and Z-flag set on success, else A = 6 */
/* Corrupts:  AF,BC,DE,HL */

/* +++++  SETUP DEVICE DESCRIPTOR CHAIN  +++++ */

	ld	hl,DEV_LIST
link_dev_loop:
	ld	a,(hl)	/* Look at next device */
	or	a	/* and exit loop if zero */
	jr	z,link_dev_done	/* (end of list). */
	inc	hl

	push	hl
	ld	hl,DD_DESC_SIZE	/* Allocate RAM for another */
	call	K_ALL_P2	/* device descriptor and */
	pop	de	/* die if not enough memory. */
	ld	a,6
	ret	nz
	ld	bc,(DEV_CHAIN)
	ld	(DEV_CHAIN),hl	/* Link it into chain. */
	ld	(hl),c
	inc	hl
	ld	(hl),b
	inc	hl
	ex	de,hl
	ldi	/* Copy address of device */
	ldi	/* handler into descriptor. */
	ex	de,hl
	ld	bc,DD_MODE-(DD_NEXT_DESC_ADDRESS+4)	/* Copy the device flags and */
	add	hl,bc	/* device name into the */
	ex	de,hl	/* device descriptor. */
	ld	bc,1+8+3
	ldir
	ld	a,ATM_DEV	/* Insert an attribute byte to */
	ld	(de),a	/* indicate that it is a device */
	ld	b,32-(8+3+1)	/* directory entry. */
	xor	a
clr_dd_loop:
	inc	de	/* Fill up the rest of the entry */
	ld	(de),a	/* with nulls (date time etc). */
	djnz	clr_dd_loop
	jr	link_dev_loop	/* Loop back for next one. */

link_dev_done:
	xor	a	/* (A was zero anyway) */
	ret

KINIT_DRIVERS:

/* The drives of the msxdos drivers (AUTODRV) and the ghost drive of a */
/* single floppy drive. */

/* Entry:     IY = RAM_BASE, page-0 = kernel code segment, */
/* page-2 = kernel data segment */
/* Corrupts:  AF,BC,DE,HL,IX,AF',BC',DE',HL' */

/* +++++  INITIALIZE UNIT DESCRIPTORS FOR MSXDOS DRIVERS  +++++ */

	push	iy
	ex	af,af
	ld	a,4
	ld	ix,AUTODRV
	call	CALBNK

/* --- Ghost drive setup for DOS 2. */
/* Called here (inside DOSINIT) so page 0 = kernel RAM */
/* and pcall works from bank 6. */

	ex	af,af
	ld	a,6
	ld	ix,SETUP_GHOST_DOS2
	call	CALBNK

	pop	iy

	ret

KINIT_FINISH:

/* The file handles of the first process, the RAM disk, the console status */
/* counter and the clock chip: the last steps, once drives, devices and */
/* buffers exist. */

/* Entry:     IY = RAM_BASE, page-0 = kernel code segment, */
/* page-2 = kernel data segment */
/* Corrupts:  AF,BC,DE,HL,IX,AF',BC',DE',HL' */

/* +++++  INITIALISE FILE HANDLE SYSTEM  +++++ */

	ld	b,0	/* Setup file handles and */
	call	K_F_JOIN	/* file access blocks. */

/* +++++  INITIALISE RAM DISK +++++ */

	push	iy	/* Just kill the RAMdisk boot sector. */
	ex	af,af
	ld	a,4
	ld	ix,ZAP_RAMD
	call	CALBNK
	pop	iy

	ld	a,1	/* Initialise console status */
	ld	(ST_COUNT),a	/* check counter. */

	push	iy
	ex	af,af
	ld	a,4
	ld	ix,CLK_INIT
	call	CALBNK
	pop	iy
/* pcall	CLK_INIT		;Initialise clock chip */

	ret

KINIT_BUFFERS:

/* The buffers and internal variables of the kernel data segment that */
/* depend on nothing else: a bootstrap that still runs on another kernel */
/* sets them up with this too, before the kernel is published. */

/* Entry:     IY = RAM_BASE, page-0 = kernel code segment, */
/* page-2 = kernel data segment */
/* Returns:   B = number of sector buffers allocated */
/* Corrupts:  AF,BC,DE,HL */

	ld	(iy+IY_RW_FLAGS),0

/* +++++  INITIALISE BIOS CHARACTER I/O VARIABLES  +++++ */

	call	K_CHAR_INIT

/* +++++  INITIALISE CP/M FILE FUNCTIONS  +++++ */

	ld	(iy+IY_BUF_UNIT),0xFF	/* Nothing in file buffer */

/* +++++  SETUP SECTOR BUFFER CHAIN  +++++ */

	ld	b,DEFAULT_SECTOR_BUFFERS	/* Allocate the default number */
	jp	K_F_BUFFER	/* of sector buffers. */

/* ---------------------------------------- */

DEV_LIST:
	.db	0xFF	/* List of devices for */
	.dw	K_DEV_CON	/* setting up the */
	.db	163	/* descriptor chain. */
	.ascii	"CON     "
	.ascii	"   "

	.db	0xFF
	.dw	K_DEV_LST
	.db	160
	.ascii	"LST     "
	.ascii	"   "

	.db	0xFF
	.dw	K_DEV_LST
	.db	160
	.ascii	"PRN     "
	.ascii	"   "

	.db	0xFF
	.dw	K_DEV_NUL
	.db	160
	.ascii	"NUL     "
	.ascii	"   "

	.db	0xFF
	.dw	K_DEV_AUX
	.db	160
	.ascii	"AUX     "
	.ascii	"   "

	.db	0

INIT_UNITS:

/* This routine creates and  initialises  all  the  unit  descriptors  for  a */
/* particular disk driver (including the RAM disk). A pointer to the MSX DPB is */
/* put in the unit descriptor.  The unit descriptor has its UD_SLOT, */
/* UD_DPB_ADDRESS,  UD_RELATIVE_UNIT_NUMBER and UD_PHYSICAL_UNIT fields set up and UD_CURRENT_DIR_FIRST_CLUSTER is set -ve to indicate */
/* the root directory.  The rest of the unit descriptor is zeroed.   A  pointer */
/* to  the unit descriptor is store in the appropriate place in UNIT_TAB unless */
/* it is the RAM unit being initialised (physical unit zero) in which  case  it */
/* is  stored  in the variable RM_UD.  The physical unit number (less one) must */
/* be set up in the MSX DPB. */

/* Entry:       DE = Address of array of pointers to the MSX DPBs */
/* C = Slot address of the disk driver */
/* L = Offset of entry table from 4000h in that slot */
/* B = Number of units required */
/* Returns:     Z-flag set (and A=0) if succesful. */
/* cler (and A<>0) if insufficient memory */
/* HL = Pointer to next entry in DPB pointer array (if A=0) */
/* IX = Pointer to the last allocated unit descriptor */
/* Corrupts:    AF,BC,DE,HL,IX,AF' */

	xor	a	/* Start at relative unit 0 */
init_unit_loop:
	ex	af,af
	push	hl	/* Save entry table offset */

	ld	hl,UD_SIZE	/* Allocate RAM for a unit */
	call	K_ALL_P2	/* descriptor. */
	jr	nz,init_unit_fail	/* Error if not enough RAM. */
	ex	de,hl	/* Get UD address into DE and */
	push	de	/* IX, and DPB address pointer */
	pop	ix	/* into HL. */

	push	bc	/* Save loop count & slot */
	ld	c,(hl)
	inc	hl	/* Get DPB address and adjust */
	ld	b,(hl)	/* pointer for next one. */
	inc	hl
	push	hl	/* Save new DPB pointer address */
	ld	(ix+UD_DPB_ADDRESS),c	/* Store a pointer to the DPB */
	ld	(ix+UD_DPB_ADDRESS+1),b	/* in the unit descriptor. */

	ld	a,(bc)	/* Get physical unit number */
	inc	a	/* from DPB and store it in */
	ld	(ix+UD_PHYSICAL_UNIT),a	/* unit descriptor after */
	ld	l,a	/* adjusting it. */
	ld	h,0	/* HL := unit number (1...8) */

	inc	bc	/* Get media descriptor from */
	ld	a,(bc)	/* DPB and store it in the */
	ld	(ix+UD_MEDIA_DESC_BYTE),a	/* unit descriptor. */

	ld	bc,RM_UD	/* If physical unit is non-zero */
	jr	z,init_ramunit	/* (ie. not RAM disk) then */
	ld	bc,UNIT_TAB	/* find the correct entry in */
init_ramunit:
	add	hl,hl	/* UNIT_TAB depending on the */
	add	hl,bc	/* physical unit number. */
	ld	(hl),e	/* Store a pointer to the unit */
	inc	hl	/* descriptor in UNIT_TAB, or */
	ld	(hl),d	/* at RM_UD if it is the RAM */
/* disk unit. */

	pop	de	/* Restore next DPB addr pointer */
	pop	bc	/* Restore loop count & slot */
	pop	hl	/* Restore entry table offset */
	ld	(ix+UD_SLOT),c	/* Store slot number */

	ex	af,af
	ld	(ix+UD_RELATIVE_UNIT_NUMBER),a	/* Store relative unit number */
	inc	a	/* and increment for next time. */
	ld	(ix+UD_CURRENT_DIR_FIRST_CLUSTER+1),0xFF	/* set current dir -ve => root */
	ld	(ix+UD_CURRENT_DIR_FIRST_CLUSTER),0xFF

	ld	(ix+UD_RAM_SEGMENT),0xFF
	djnz	init_unit_loop	/* Loop for next unit */
	xor	a
	ret	/* Return with no error */

init_unit_fail:
	pop	hl	/* Return with error if not */
	ret	/* enough memory. */
__endasm;
