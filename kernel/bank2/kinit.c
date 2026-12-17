#include "kernel.h"

__asm
	.globl	Q_GE_RESTORE, Q_ALL_P2, Q_FR_P2, f_invalid
	.text
/* This module must be the first module of the kernel, so that it starts  at */
/* address  0000h.   It  starts  of  with  a  series  of jumps to slot handling */
/* routines.  These routines  are  functionally  identical  to  the  equivalent */
/* routines in the BIOS ROM, and are located in page-3 system RAM. */

rom_st:

/* 0000h used to have a "jp KINIT" (entry from DOSINIT), KINIT is in */
/* bank 1 now. */

	.ds	0x5-(.-rom_st)	/* Fixed BDOS entry point, at 0005h */
	jp	L_KBDOS	/* just for the sake of it. */

	.ds	0xC-(.-rom_st)	/* Read a byte from a slot */
	jp	D_RDSLT

	.ds	0x14-(.-rom_st)	/* Write a byte to a slot */
	jp	D_WRSLT

	.ds	0x1C-(.-rom_st)	/* Inter-slot call (address in IYh:IX) */
	jp	D_CALSLT

	.ds	0x24-(.-rom_st)	/* Enable slot permanently */
	jp	D_ENASLT

	.ds	0x28-(.-rom_st)	/* Breakpoint for MZED */
	jp	0xC206

	.ds	0x30-(.-rom_st)	/* Inter-slot call (address in code) */
	jp	D_CALLF

	.ds	0x38-(.-rom_st)	/* Interrupt entry point */
	jp	D_IRQ

/* -------------------------------- */

/* Following  is  the  secondary  slot switching routine which is the same as */
/* that contained in the MSX-DOS page-0 TPA segment, at the same addresses. The */
/* entry  points  for  these  routines  are defined in the "DATA" module to get */
/* around relocation problems. */

SLOT_REG = 0xA8

/* SSLOT:: */
	out	(SLOT_REG),a
	ld	a,(0xFFFF)	/* Get current secondary slot */
	cpl	/* register. */
	ld	l,a	/* Save it in L for return */
	and	h	/* Mask out old value */
	or	d	/* Insert new value */
	jr	wr_secondary
/* SSLOTL:: */
	out	(SLOT_REG),a
	ld	a,l	/* Get secondary slot regsiter */
	jr	wr_secondary	/* setting from L. */
/* SSLOTE:: */
	out	(SLOT_REG),a
	ld	a,e	/* Get value from E. */

wr_secondary:
	ld	(0xFFFF),a	/* Write out new value */
	ld	a,b
	out	(SLOT_REG),a	/* Restore original primary */
	ret	/* slot select register. */

/* -------------------------------- */

	.ds	0x5C-(.-rom_st)

	jp	Q_ALL_SEG	/* Entry jumps to the mapper */
	jp	Q_FRE_SEG	/* allocation routines. */

/* -------------------------------- */

/* Second half of GO_EXIT (err.c), placed here to use the free space */
/* before the BIOS entries: GO_EXIT makes the exit routine return here, */
/* with the bank to restore in the stack (FFh = kernel ROM was not in page 1). */

Q_GE_RESTORE:
	ex	(sp),hl	/* L := bank to restore */
	push	af
	ld	a,l
	inc	a
	jr	z,ge_restore_end	/* Kernel ROM wasn't in page 1 */
	push	bc
	push	de
	ld	a,(MASTER_SLOT)	/* Put the kernel ROM in page 1 */
	ld	h,0x40	/* again (preserves HL) */
	call	D_ENASLT
	ld	a,l	/* Select the bank it had */
	call	CHGBNK
	ei
	pop	de
	pop	bc
ge_restore_end:
	pop	af
	pop	hl
	ret

/* -------------------------------- */

	.ds	0x80-(.-rom_st)	/* Pad up to 80h for BIOS entry */

	jp	Q_KCONIN	/* Entry jumps to the kernel */
	jp	Q_KCONOUT	/* BIOS routines. */
	jp	Q_KCONST
	jp	Q_KLST
	jp	Q_KLSTST
	jp	Q_KPUNCH
	jp	Q_KREADER

Q_ALL_P2:

/* This routine attempts to allocate a block of page-2 RAM  of  a  specified */
/* size  and returns a pointer to it.  If insufficient memory is available then */
/* it returns with an error.  If successful then  the  allocated  RAM  will  be */
/* zeroed  before  returning.   It  first looks down the free chain for a large */
/* enough block, using a first fit algorithm, and if that fails, tries to  move */
/* "RAM_PTR" down to use more of the segment. */

/* Entry:      HL = Size of RAM required (must not be zero). */
/* Returns:     A = 0 (and Z-flag set) => success, HL = address of RAM */
/* A <>0 (and Z-flag clear) => error,  A = error code. */
/* Corrupts:   AF,HL */

	push	de
	push	bc
	inc	hl	/* Round the request up to */
	res	0,l	/* an even number of bytes */
	ld	b,h	/* and put the value in BC. */
	ld	c,l

	ld	hl,(RAM_PTR)	/* Point to start of chain */
fr_chain_loop:
	ld	e,(hl)
	inc	hl	/* DE := size of this block */
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	e	/* Exit loop if size=0 which */
	jr	z,fr_chain_end	/* indicates end of chain. */
	bit	0,e
	jr	nz,fr_chain_next	/* Loop if block is allocated */
	ex	de,hl	/* If block is free then see if */
	sbc	hl,bc	/* it is big enough and if not */
	jr	nc,fr_chain_fit	/* then loop to try next one */

	add	hl,bc	/* Gt this block size back */
	ex	de,hl	/* into DE. */
fr_chain_next:
	res	0,e
	add	hl,de	/* HL -> next block and loop */
	jr	fr_chain_loop	/* to try this one. */

fr_chain_fit:
	ex	de,hl
	dec	hl
	dec	hl
	jr	z,init_new_block	/* Skip if fit is exact */
	dec	de
	dec	de	/* Subtract 2 from extra size */
	ld	a,d	/* to account for new size */
	or	e	/* entry and skip if it is zero */
	jr	z,near_exact_fit	/* (zero block not allowed) */

	ld	(hl),e	/* Store the extra size as the */
	inc	hl	/* size of the remaining */
	ld	(hl),d	/* free block block. */
	inc	hl	/* HL -> start of new block */
	add	hl,de
	jr	init_new_block	/* Jump to zero the block. */

near_exact_fit:
	inc	bc	/* If only 2 extra bytes then */
	inc	bc	/* increase the block size */
	jr	init_new_block	/* to include them. */

fr_chain_end:
	ld	a,E_NORAM	/* Anticipate error code */
	inc	bc	/* Allow space for the block */
	inc	bc	/* size to be stored. */

	ld	hl,(RAM_PTR)	/* Get current RAM limit */
	or	a	/* Work out what new limit */
	sbc	hl,bc	/* would be after allocation. */
	jr	c,not_enuf_ram	/* Moan if below zero. */
	jp	p,not_enuf_ram	/* Also moan if below 8000h. */

	ld	(RAM_PTR),hl	/* OK so record new limit */
	dec	bc
	dec	bc	/* Adjust block size back */

init_new_block:
	ld	(hl),c	/* Store the block size in the */
	set	0,(hl)	/* first word of the newly */
	inc	hl	/* allocated block, and set */
	ld	(hl),b	/* the bottom bit to mark it */
	inc	hl	/* as allocated. */

	push	hl
zero_ram_loop:
	ld	(hl),0	/* Zero the allocated RAM. */
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,zero_ram_loop	/* Loop will exit with A=0 */
	pop	hl	/* which becomes return code. */

not_enuf_ram:
	pop	bc
	pop	de
	or	a	/* Set success/fail flag */
	ret

Q_FR_P2:

/* This routine frees up a block of RAM in page-2.  It does no checking  for */
/* valid  memory  block  addresses, but it does check for amalgamating adjacent */
/* free blocks and for raising "RAM_PTR" whenever possible.  Note that the last */
/* block in the chain must NEVER bee freed or this routine will not work.  This */
/* should not matter as the last block is always the fixed RAM area anyway. */

/* Entry:     HL = Address of block to free */
/* Returns:   None */
/* Corrupts:  AF,HL */

	dec	hl	/* Mark the memory block as */
	dec	hl	/* free now. */
	res	0,(hl)

	push	de
	push	bc
	ld	hl,(RAM_PTR)	/* Start at beginning of */
ram_ptr_loop:
	ld	c,(hl)	/* memory block chain and */
	bit	0,c	/* walk through it util we */
	jr	nz,first_alloc_blk	/* find the first block which */
	inc	hl	/* is allocated. */
	ld	b,(hl)
	inc	hl
	add	hl,bc
	jr	ram_ptr_loop

first_alloc_blk:
	ld	(RAM_PTR),hl	/* Record new start address */

chk_blk_loop:
	ld	e,(hl)
	inc	hl	/* Get size of next block in */
	ld	d,(hl)	/* the chain. */
	inc	hl
	ld	a,d
	or	e	/* Exit if end of chain. */
	jr	z,free_p2_ret
	bit	0,e	/* Don't try to join together */
	jr	nz,chk_next_blk	/* if block is allocated. */

join_blk_loop:
	push	hl	/* Record start address of block */
	add	hl,de
	ld	c,(hl)	/* Point to next block and get */
	inc	hl	/* its size into BC. */
	ld	b,(hl)
	pop	hl	/* Restore main block pointer */
	bit	0,c
	jr	nz,not_free_blk	/* Jump if new block is not free */
	inc	bc	/* New block is free so add its */
	inc	bc	/* size onto the size of the */
	ex	de,hl	/* main block in DE, and add */
	add	hl,bc	/* 2 extra bytes for size word. */
	ex	de,hl
	jr	join_blk_loop	/* Loop for next block. */

not_free_blk:
	dec	hl	/* Record new size of the main */
	ld	(hl),d	/* block at its start. */
	dec	hl
	ld	(hl),e
	inc	hl
	inc	hl

chk_next_blk:
	res	0,e	/* Add size of this block to */
	add	hl,de	/* get pointer to next one */
	jr	chk_blk_loop	/* and loop back. */

free_p2_ret:
	pop	bc
	pop	de
	ret

L_KBDOS:

/* This is the main KBDOS function entry code. It is never called directly by */
/* the  user  and so it is rather fussy about the environment when it is called */
/* because it is designed to be as  quick  as  possible.   All  FCBs,  pathname */
/* strings  and so on must be paged in when it is called, which generally means */
/* copying them to page-3 RAM.  The  slot  selection  and  paging  must  be  as */
/* follows when it is entered: */

/* Page-0 - RAM slot - Kernel code segment (this code) */
/* Page-1 - Don't care */
/* Page-2 - RAM slot - Kernel data segment */
/* Page-3 - RAM slot - system page-3 segment */

/* All BDOS functions implemented here return an error code in register A. */
/* The CP/M compatible functions return their result in HL, with regsiter B */
/* undefined.  It is the job of MSX-DOS.SYS which calls this routine, to */
/* detect the CP/M compatible functions and set A=L and B=H. */

/* Entry:    A,BC,DE,HL,IX = Parameters for function */
/* Returns:  A,BC,DE,HL,IX = Results from function */
/* Corrupts: AF,BC,DE,HL,IX,IY,AF',BC',DE',HL' */

	ei
	call	H_BDOS	/* Call a hook just for fun */

	call	KBDOS_CALL	/* Call BDOS function dispatcher */

	ld	(LAST_ERR),a	/* Record the error code. */
	ret

KBDOS_CALL:
	push	hl	/* Remember HL in case it is */
	push	bc	/* required, and save BC */
	ex	af,af

	ld	a,c
	cp	_DOSVER	/* Treat DOSVER as a special case (must preserve IY or not depending on input) */
	jr	z,KBDOS_DOSVER
	cp	num_kbdos_fns	/* If function code is too big */
	jr	c,kbdos_fn_ok	/* then turn it into an illegal */
	ld	c,0x1C	/* function number. */
kbdos_fn_ok:
	ex	af,af

	ld	b,0	/* BC := function code */
	ld	hl,kbdos_table
	add	hl,bc
	add	hl,bc	/* Index into function address */
	ld	c,(hl)	/* table and get address into */
	inc	hl	/* HL. */
	ld	h,(hl)
	ld	l,c

/* Now check if the function adrress is in the range 0000-3FFF. */
/* If so, the function is in the RAM segment, so do a direct call. */
/* Otherwise, the funcion is in bank 4 of kernel ROM, so do an interslot call. */

/* Note that the value of A for the function is passed in C. */

	ex	af,af
	ld	a,h
	and	0xC0
	jr	z,no_bank1

	ex	af,af
	ld	(BK4_ADD),hl

	pop	bc	/* Restore original BC and HL */
	pop	hl
	ld	c,a
	ld	ix,C4PBK
	ld	iy,(MASTER_SLOT-1)
	jp	CALSLT

no_bank1:
	ex	af,af
	ld	iy,RAM_BASE	/* Setup RAM addressability */
	pop	bc

	ex	(sp),hl	/* Call the BDOS function with */
	ret	/* HL intact. */

KBDOS_DOSVER:
	ex	af,af
	pop	bc
	pop	hl
	jp	Q_F_DOSVER

/* ---------------------------------------- */

/* Unimplemented function calls come here. */

f_invalid:
	ld	a,E_IBDOS	/* Illegal functions return */
	ld	hl,0	/* error and HL=0 for CP/M */
	ret	/* return. */

/* ---------------------------------------- */

/* Note that routines without "-OFFSET" are executed in bank 4 in kernel ROM */

kbdos_table:
	.dw	Q_F_TE0	/* Terminate program */
	.dw	Q_F_CNIN	/* Console input */
	.dw	Q_F_CNOUT	/* Console output */
	.dw	Q_F_AXIN	/* Auxilliary input */
	.dw	Q_F_AXOUT	/* Auxilliary output */
	.dw	Q_F_LSTOUT	/* List output */
	.dw	Q_F_DIO	/* Direct console I/O */
	.dw	Q_F_DIN	/* Direct console input, no echo */
	.dw	Q_F_INNOE	/* Console input, no echo */
	.dw	Q_F_STROUT	/* String output */
	.dw	F_BFIN+0x8000	/* Buffered line input (bank 6) */
	.dw	Q_F_CNST	/* Console status */

	.dw	Q_F_CPMVER	/* Return CP/M version number */
	.dw	Q_F_DSKRST	/* Disk reset */
	.dw	Q_F_SELDSK	/* Select disk */

	.dw	F_FOPEN	/* Open file (FCB) */
	.dw	F_FCLOSE	/* Close file (FCB) */
	.dw	F_SFIRST	/* Search for first (FCB) */
	.dw	F_SNEXT	/* Search for next (FCB) */
	.dw	F_FDEL	/* Delete file (FCB) */
	.dw	F_RDSEQ	/* Read sequential (FCB) */
	.dw	F_WRSEQ	/* Write sequential (FCB) */
	.dw	F_FMAKE	/* Create file (FCB) */
	.dw	F_FREN	/* Rename file (FCB) */

	.dw	Q_F_LOGIN	/* Get login vector */
	.dw	Q_F_CURDRV	/* Get current drive */
	.dw	Q_F_DTA	/* Set disk transfer address */
	.dw	Q_F_ALLOC	/* Get allocation information */

	.dw	f_invalid	/* Function 1Ch */
	.dw	f_invalid	/* Function 1Dh */
	.dw	f_invalid	/* Function 1Eh */
	.dw	f_invalid	/* Function 1Fh */
	.dw	f_invalid	/* Function 20h */

	.dw	F_RDRND	/* Read random (FCB) */
	.dw	F_WRRND	/* Write random (FCB) */
	.dw	F_FSIZE	/* Get file size (FCB) */
	.dw	F_SETRND	/* Set random record (FCB) */
	.dw	f_invalid	/* Function 25h */
	.dw	F_WRBLK	/* Write random block (FCB) */
	.dw	F_RDBLK	/* Read random block (FCB) */
	.dw	F_WRZER	/* Write random with zero fill (FCB) */
	.dw	f_invalid	/* Function 29h */

	.dw	F_GDATE	/* Get date */
	.dw	F_SDATE	/* Set date */
	.dw	F_GTIME	/* Get time */
	.dw	F_STIME	/* Set time */
	.dw	Q_F_VERIFY	/* Set/reset verify flag */

	.dw	Q_F_RDABS	/* Absolute sector read */
	.dw	Q_F_WRABS	/* Absolute sector write */
	.dw	Q_F_DPARM	/* Get disk parameters */

	.dw	f_invalid	/* Function 32h */
	.dw	f_invalid	/* Function 33h */
	.dw	f_invalid	/* Function 34h */
	.dw	f_invalid	/* Function 35h */
	.dw	f_invalid	/* Function 36h */
	.dw	f_invalid	/* Function 37h */
	.dw	f_invalid	/* Function 38h */
	.dw	f_invalid	/* Function 39h */
	.dw	f_invalid	/* Function 3Ah */
	.dw	f_invalid	/* Function 3Bh */
	.dw	f_invalid	/* Function 3Ch */
	.dw	f_invalid	/* Function 3Dh */
	.dw	f_invalid	/* Function 3Eh */
	.dw	f_invalid	/* Function 3Fh */

	.dw	Q_F_FFIRST	/* Find first entry */
	.dw	Q_F_FNXT	/* Find next entry */
	.dw	Q_F_FNEW	/* Find new entry */

	.dw	Q_F_OPEN	/* Open file handle */
	.dw	Q_F_CREATE	/* Create file and open handle */
	.dw	Q_F_CLOSE	/* Close file handle */
	.dw	Q_F_ENSURE	/* Ensure file handle */
	.dw	Q_F_DUP	/* Duplicate file handle */
	.dw	Q_F_READ	/* Read from file handle */
	.dw	Q_F_WRITE	/* Write to file handle */
	.dw	Q_F_SEEK	/* Seek (position file pointer) */
	.dw	Q_F_IOCTL	/* I/O control for devices */
	.dw	Q_F_HTEST	/* Test file handle */

	.dw	Q_F_DELETE	/* Delete file or subdirectory */
	.dw	Q_F_RENAME	/* Rename file or subdirectory */
	.dw	Q_F_MOVE	/* Move file or subdirectory */
	.dw	Q_F_ATTR	/* Change file or subdirectory attributes */
	.dw	Q_F_FTIME	/* Get/set file date and time */

	.dw	Q_F_HDELET	/* Delete file handle */
	.dw	Q_F_HRENAM	/* Rename file handle */
	.dw	Q_F_HMOVE	/* Move file handle */
	.dw	Q_F_HATTR	/* Change file handle attributes */
	.dw	Q_F_HFTIME	/* Get/set file handle date and time */

	.dw	Q_F_GDTA	/* Get disk transfer address */
	.dw	Q_F_GVFY	/* Get verify flag setting */
	.dw	Q_F_GCD	/* Get current directory */
	.dw	Q_F_CHDIR	/* Change directory */
	.dw	Q_F_PARSE	/* Parse pathname */
	.dw	Q_F_PFILE	/* Parse filename */
	.dw	Q_F_CHKCHR	/* Check character */
	.dw	Q_F_WPATH	/* Get whole path string */
	.dw	Q_F_FLUSH	/* Flush disk buffers */

	.dw	Q_F_FORK	/* Fork a child process */
	.dw	Q_F_JOIN	/* Rejoin parent process */
	.dw	Q_F_TERM	/* Terminate with error code */
	.dw	f_invalid	/* 61h (define abort routine) */
	.dw	f_invalid	/* 62h (define error routine) */
	.dw	Q_F_ERROR	/* Get previous error code */
	.dw	Q_F_EXPLAIN	/* Explain error code */

	.dw	F_FMT+0x8000	/* Format a disk (bank 6) */
	.dw	F_RAMD	/* Create or destroy RAMdisk */
	.dw	Q_F_BUFFER	/* Allocate sector buffers */
	.dw	Q_F_ASSIGN	/* Logical drive assignment */

	.dw	F_GENV	/* Get environment item */
	.dw	F_SENV	/* Set environment item */
	.dw	F_FENV	/* Find environment item */

	.dw	Q_F_DCHK	/* Get/set disk check status */
	.dw	Q_F_DOSVER	/* Get MSX-DOS version number */
	.dw	Q_F_REDIR	/* Get/set redirection state */

	.dw	F_FOUT	/* Get/set fast STROUT flag */
	.dw	Q_F_ZSTROUT	/* Zero-terminated string output */

	.dw	Q_F_RDDRV	/* Absolute drive sector read */
	.dw	Q_F_WRDRV	/* Absolute drive sector write */

	.dw	F_RALLOC	/* Get/set reduced allocation information mode vector */
	.dw	F_DSPACE	/* Get disk space information */

	.dw	F_LOCK	/* Lock/unlock drive */

	.dw	F_GDRVR	/* Get information about device driver */
	.dw	F_GDLI	/* Get information about drive letter */
	.dw	F_GPART	/* Get information about disk partition */
	.dw	F_CDRVR	/* Execute a routine in a disk driver */
	.dw	F_MAPDRV	/* Map a drive letter to a drive or device/partition */

	.dw	F_Z80MODE	/* Enable or disable the Z80 access mode for a driver */
	.dw	F_GETCLUS	/* Get information about a cluster in a FAT drive */

	.dw	F_DRVRO	/* Operate on a RAM-loaded driver */

	.dw	F_PSOPS+0x8000	/* Persistent storage operations (bit 15 = bank 6) */

num_kbdos_fns = (.-kbdos_table)/2
__endasm;
