#include "kernel.h"

__asm
	.globl	Q_F_CPMVER, Q_F_DSKRST, Q_F_DTA, Q_F_SELDSK, Q_F_LOGIN, Q_F_CURDRV
	.globl	Q_F_ALLOC, Q_ALLF16, Q_F_VERIFY, Q_F_DPARM, Q_F_GDTA, Q_F_GVFY
	.globl	Q_F_FLUSH, Q_F_TE0, Q_F_TERM, Q_F_ERROR, Q_F_EXPLAIN, Q_F_BUFFER
	.globl	Q_F_ASSIGN, Q_F_DCHK, Q_F_DOSVER, Q_F_REDIR
	.text
Q_F_CPMVER:

/* This is the "get CP/M version number" KBDOS call.  It  simply  returns the */
/* version  number of CP/M which is being emulated.  This is always CP/M 2.2 in */
/* the current system. */

	ld	hl,0x22
	xor	a
	ret

Q_F_DSKRST:

/* This  is  the  CP/M  "disk  reset"  function.  It simply flushes all disk */
/* buffers (by calling the "flush" function below) and then resets the  current */
/* drive and DTA address to its default of A: and 80h. */

	ld	b,0xFF
	ld	d,0
	call	Q_F_FLUSH
	ld	a,1	/* H.F */
	ld	(CUR_DRV),a	/* H.F */
	ld	de,0x80

/* ---------------------------------------- */

Q_F_DTA:

/* This function simply sets the current disk transfer address from DE. */

	ld	(DTA_ADDR),de
	xor	a
	ld	h,a
	ld	l,a
	ret

Q_F_SELDSK:

/* This function selects the specified disk as the current  drive  and  also */
/* returns  the  number of drives.  If an invalid drive number is given then no */
/* error is returned.  This is necessary for MSX-DOS 1 compatability. */

/* Entry:     E = Logical drive number (FFh=default, 0=A:, etc) */
/* Returns:   A = Error code (0 or .IDRV) */
/* L = Number of physical drives in the system */

	inc	e	/* Adjust so 1=A: */
	ld	a,e	/* Get logical drive number and */
	ld	c,E_IDRV	/* check it is valid (assume */
	call	nz,Q_LG_TO_PHYS	/* invalid if E=0FFh on entry). */
	jr	z,dont_seldsk
	ld	a,(hl)	/* Also don't select the disk */
	inc	hl	/* if drive does not exist. */
	or	(hl)
	jr	z,dont_seldsk
	ld	a,e	/* If it is valid then store */
	ld	(CUR_DRV),a	/* it as current drive. */
	ld	c,0	/* Zero error code */
dont_seldsk:
	ld	hl,(D_NUMDRV)	/* Get number of drives and */
	ld	h,0	/* return it to user. */
	ld	a,c
	ret

Q_F_LOGIN:

/* This routine returns the "login vector" which is simply a word with a bit */
/* set  for  each  logical  drive  which is available.  The word is built up by */
/* trying each logical drive in turn, converting it to  a  physical  drive  and */
/* seeing if the unit descriptor for this drive exists.  The RAM disk will only */
/* be included if it is enabled. */

	ld	b,MAX_UNITS
	ld	hl,0	/* Initialise login vector */
login_loop:
	add	hl,hl
	push	hl
	ld	a,b	/* Look up next logical drive */
	call	Q_LG_TO_PHYS	/* to see if it has a unit */
	ld	a,(hl)	/* descriptor. */
	inc	hl
	or	(hl)
	pop	hl	/* If it does then set its bit */
	jr	z,not_login	/* in login vector else don't. */
	inc	hl
not_login:
	djnz	login_loop	/* Loop 'til done all drives */

	xor	a	/* Return with no error. */
	ret

Q_F_CURDRV:

/* This function simply returns the current drive. */

	ld	hl,(CUR_DRV)	/* Get current drive and */
	dec	l	/* adjust it so 0=A:. */
	xor	a
	ld	h,a
	ret

Q_F_ALLOC:

/* This is the MSX-DOS 1.0 compatible "get allocation information"  function */
/* routine.  The results returned are not exactly as expected from the function */
/* definition, the sector size is not returned.  It is  the  job  of  the  code */
/* which calls the KBDOS to sort out the results (the sector size is always 512 */
/* bytes). */

/* If the reduced allocation information mode is set for the drive, then */
/* cluster counting loop finishes as soon as the reduced cluster count is reached */
/* or when all the FAT is examined, whatever happens first. */

/* Entry:      E = drive number (0=>default) */
/* Returns:    A = Error code */
/* C = Sectors/cluster (0FFh if any error) */
/* DE = Total number of clusters */
/* HL = Number of free clusters */
/* IX = Pointer to MSX-DOS 1.0 compatible DPB */
/* IY = Pointer to first FAT sector in a page-3 buffer */

	ld	c,e	/* Validate the specified */
	ld	b,0	/* drive and return if */
	ld	ix,FIB_1	/* any error detected. */
	call	Q_VAL_FIB
	or	a
	ld	c,0xFF	/* Set C=FFh if error return */
	ret	nz

	push	hl	/* Get total number of */
	pop	ix	/* clusters from UPB and */
	ld	e,(ix+UD_CLUSTER_COUNT)	/* save it on the stack */
	ld	d,(ix+UD_CLUSTER_COUNT+1)	/* for loop testing. */
	ld	a,(ix+UD_FLAGS)	/* On FAT32, if it does not fit */
	and	UFM_F32	/* in 16 bits, 65534 clusters */
	cp	UFM_F32	/* are reported. */
	jr	nz,ALLOC_COUNT
	ld	a,(ix+UD32_COUNT_HI)
	or	(ix+UD32_COUNT_HI+1)
	jr	z,ALLOC_COUNT
	ld	de,0xFFFF
ALLOC_COUNT:
	push	de

	ld	a,(MFLAGS)
	and	4	/* ZALLOC */
	jr	z,NO_ZALLOC
	bit	UF_RALL,(ix+UD_FLAGS)
	jr	z,NO_ZALLOC

	ld	bc,0
	push	bc
	jr	ALLOC_COMMON
NO_ZALLOC:

	bit	UF_F16,(ix+UD_FLAGS)
	jr	z,ALLOC_FAT12

/* --- FAT16 specific code */

	ld	a,(ix+UD_FLAGS)
	and	UFM_F32
	cp	UFM_F32
	jr	z,ALLOC_FAT32
	call	ALLOC_FAT16
	dec	hl

ALLOC_FREE:
	bit	UF_RALL,(ix+UD_FLAGS)
	jr	z,ALLOC_NOR

	ld	c,(ix+UD_REDUCED_CLUSTER_COUNT)
	ld	b,(ix+UD_REDUCED_CLUSTER_COUNT+1)
	bit	7,h
	jr	nz,ALLOC_R

	ld	a,b
	cp	h
	jr	c,ALLOC_R
	ld	a,c
	cp	l
	jr	nc,ALLOC_NOR
ALLOC_R:
	ld	h,b
	ld	l,c
ALLOC_NOR:

	push	hl
	jr	ALLOC_COMMON

/* --- FAT32 specific code */

ALLOC_FAT32:
	push	ix
	push	ix
	pop	hl
	ld	ix,FREE32	/* In bank 4 */
	ld	c,0
	call	Q_CALL4_PRESERVE_ALT
	pop	ix
	ld	l,(ix+UD32_FREE)
	ld	h,(ix+UD32_FREE+1)
	ld	a,(ix+UD32_FREE+2)
	or	(ix+UD32_FREE+3)
	jr	nz,ALLOC_32MAX
	ld	a,h
	and	l
	inc	a
	jr	nz,ALLOC_FREE
ALLOC_32MAX:
	ld	hl,0xFFFE
	jr	ALLOC_FREE

/* --- FAT12 specific code */

ALLOC_FAT12:

	ld	de,2	/* Start at cluster 2 */
	ld	b,d	/* Free cluster count = 0 */
	ld	c,d
free_space_lp:
	push	de
	call	Q_FAT_LOOKUP	/* Get next FAT entry. */
	ld	a,d
	or	e	/* If entry is zero then bump */
	pop	de	/* the free cluster count. */
	jr	nz,not_free
	inc	bc
not_free:

/* if 0 */
/* inc	de			;DE := next cluster number */
/* endif */
	or	a
	ex	(sp),hl
	sbc	hl,de	/* Compare with total number of */
	add	hl,de	/* clusters from UPB. */
	ex	(sp),hl
/* if 1 */
	inc	de	/* DE := next cluster number */
/* endif */
	jr	nz,free_space_lp	/* Loop if not reached end of FAT */

	push	bc	/* Save number of free clusters */

/* --- Common code for FAT12 and FAT16 */

ALLOC_COMMON:
	ld	e,(ix+UD_RESERVED_SECTORS)
	ld	d,(ix+UD_RESERVED_SECTORS+1)	/* Get the first FAT sector */
	xor	a
	call	Q_BF_FAT_SECTOR	/* into a buffer. */
	ld	de,BD_DATA
	add	hl,de	/* Copy the whole of this */
	ld	de,(D_SECBUF)	/* sector into a buffer in */
	push	de	/* page-3 so that the user */
	ld	bc,0x200	/* can access it. */
	ldir

	pop	iy	/* IY -> FAT sector in buffer */
	pop	hl	/* HL := number of free clusters */
	pop	de
	dec	de	/* DE := total number of */
#ifdef VER880722
	dec	de	/* clusters on disk. */
#endif

	bit	UF_RALL,(ix+UD_FLAGS)
	jr	z,no_reduced_total
	ld	e,(ix+UD_REDUCED_CLUSTER_COUNT)
	ld	d,(ix+UD_REDUCED_CLUSTER_COUNT+1)	/* Return reduced total size if necessary */

no_reduced_total:
	ld	c,(ix+UD_DPB_ADDRESS)
	ld	b,(ix+UD_DPB_ADDRESS+1)	/* Get DPB address and save it */
	push	bc	/* on stack. */
	ld	c,(ix+UD_CLUSTER_MASK)
	inc	c	/* C := sectors/cluster */
	pop	ix	/* IX := DPB address */
	xor	a
	ret	/* Return with no error */

/* Routine to calculate free space on a FAT16 drive, */
/* it is used by _ALLOC and _DSPACE. */

/* In:  DE = Total clusters */
/* IX = Unit descriptor */
/* Out: HL = Free clusters */

ALLOC_FAT16:
Q_ALLF16:
	call	FAST_F16	/* In blocks of sectors, when it can */
	ret	nc
	ex	de,hl	/* HL = Total cluster count */
	inc	hl
	inc	hl

	ld	e,(ix+UD_RESERVED_SECTORS)
	ld	d,(ix+UD_RESERVED_SECTORS+1)	/* DE = First FAT sector */

	ld	b,h
	ld	c,l

	ld	hl,0	/* Free cluster count */

ALLOC_LOOP:
/* In: HL = Free cluster count */
/* DE = Current FAT sector */
/* BC = remaining total cluster count */

	push	bc

	push	hl

	xor	a
	call	Q_BF_FAT_SECTOR
	ld	bc,BD_DATA
	add	hl,bc	/* HL = Pointer to sector data */

	inc	de
	ld	b,d
	ld	c,e

	pop	de	/* Previous free cluster count */

	push	bc	/* Next FAT sector */

	ld	b,0
	call	FCIS	/* DE=Updated free cluster count */

	ex	de,hl
	pop	de	/* Next FAT sector */

	pop	bc	/* Remaining total cluster count */
	djnz	ALLOC_LOOP

/* Scan last FAT sector */

	ld	a,c
	or	a
	ret	z	/* jr	z,ALLOC_NOLAST	;Skip if (clusters mod 256) = 0 */

	push	bc	/* C=Remaining FAT entries */
	push	hl	/* HL=Free cluster count */
	xor	a
	call	Q_BF_FAT_SECTOR
	ld	bc,BD_DATA
	add	hl,bc	/* HL = Pointer to sector data */
	pop	de
	pop	bc
	ld	b,c
	call	FCIS
	ex	de,hl
ALLOC_NOLAST:

	ret

/* The free clusters of a FAT16 drive, with the FAT read in blocks of up */
/* to 32 sectors (16K) into a mapper segment borrowed for it: each read of */
/* the driver costs about the same for 1 sector as for 16, so this is many */
/* times faster than ALLOC_LOOP, which reads one sector at a time through */
/* the buffers. The dirty buffers of the drive are written first, so that */
/* the FAT on the disk is the current one. Nothing is kept: the next call */
/* reads the FAT again. When no segment is free, or a read fails, Cy: */
/* ALLOC_LOOP does it all (with its retries, its prompt and the other */
/* copy of the FAT). */

/* In:  DE = Total clusters */
/* IX = Unit descriptor */
/* Out: NC, HL = Free clusters; or Cy, with DE and IX kept */

FF_SECTORS = 32	/* Sectors read at a time: a segment */

FAST_F16:
	push	ix
	push	de
	push	ix
	pop	hl
	call	Q_FL_UD	/* The FAT on the disk up to date */
	ld	a,1	/* A system segment of the primary */
	ld	b,0	/* mapper. */
	call	Q_ALL_SEG
	pop	de
	pop	ix
	ret	c	/* None free: ALLOC_LOOP. */
	push	de	/* [total] */
	ld	c,a
	push	bc	/* [total][slot:segment] */
	ld	h,d
	ld	l,e
	inc	hl
	inc	hl
	ld	b,h	/* BC = FAT entries left */
	ld	c,l
	ld	e,(ix+UD_RESERVED_SECTORS)
	ld	d,(ix+UD_RESERVED_SECTORS+1)	/* DE = FAT sector */
	ld	hl,0
	push	hl	/* [..][free] */
FF_LOOP:
	ld	a,b
	or	c
	jr	z,FF_DONE
	ld	a,b	/* A := the sectors left, at most */
	cp	FF_SECTORS	/* FF_SECTORS. */
	ld	a,FF_SECTORS
	jr	nc,FF_READ
	ld	a,c
	or	a
	ld	a,b
	jr	z,FF_READ
	inc	a
FF_READ:
	push	bc	/* [..][free][left] */
	push	de	/* [..][sector] */
	push	af	/* [..][count] */
	ld	b,a
	ld	hl,8	/* C := the segment */
	add	hl,sp
	ld	c,(hl)
	push	ix
	pop	hl	/* HL := unit descriptor */
	push	ix
	ld	ix,0x8000	/* To the segment, in page 2 */
	xor	a
	ld	(DIO_EX_SECTOR),a
	ld	(DIO_SEC_HI),a
	ld	a,RD_CMD
	call	Q_RW_UNIT
	pop	ix
	or	a
	jr	nz,FF_ERR
	ld	hl,8
	add	hl,sp
	ld	a,(hl)
	call	PUT_P2	/* The sectors read in page 2 */
	pop	af	/* A := sectors read */
	pop	de
	pop	bc	/* BC := entries left */
	pop	hl	/* HL := free so far */
	push	af
	add	a,e	/* DE := the next FAT sector */
	ld	e,a
	jr	nc,FF_NEXT
	inc	d
FF_NEXT:
	pop	af
	push	de
	ex	de,hl	/* DE := free so far */
	ld	hl,0x8000
	call	FF_COUNT
	ld	a,(DATA_SEG)	/* The kernel data in page 2 again */
	call	PUT_P2
	pop	hl
	ex	de,hl	/* DE := FAT sector, HL := free */
	push	hl
	jr	FF_LOOP

FF_DONE:
	pop	hl	/* HL := free clusters */
	pop	bc
	ld	a,c
	push	hl
	call	Q_FRE_SEG
	pop	hl
	pop	de
	or	a	/* NC */
	ret

FF_ERR:
	pop	af
	pop	de
	pop	bc
	pop	hl
	pop	bc
	ld	a,c
	call	Q_FRE_SEG
	pop	de
	scf
	ret

/* Count the free entries of A sectors at HL into DE, BC entries left */
/* (fewer than 256 in the last one). */

FF_COUNT:
	push	af
	ld	a,b
	or	a
	jr	z,FFC_LAST
	dec	b	/* A whole sector: 256 entries, */
	push	bc	/* 4 at a time */
	ld	b,64
	call	FCIS4
	pop	bc
	pop	af
	dec	a
	jr	nz,FF_COUNT
	ret
FFC_LAST:
	ld	a,c
	or	a
	jr	z,FFC_END	/* Nothing left */
	ld	c,0
FFC_GO:
	push	bc
	ld	b,a
	call	FCIS
	pop	bc
	pop	af
	dec	a
	jr	nz,FF_COUNT
	ret
FFC_END:
	pop	af
	ret

/* As FCIS, for B * 4 entries at an even HL: the low byte of an entry */
/* never ends a page of 256, so INC L reaches the high one */

FCIS4:
	ld	a,(hl)
	inc	l
	or	(hl)
	inc	hl
	jr	nz,FCIS4_1
	inc	de
FCIS4_1:
	ld	a,(hl)
	inc	l
	or	(hl)
	inc	hl
	jr	nz,FCIS4_2
	inc	de
FCIS4_2:
	ld	a,(hl)
	inc	l
	or	(hl)
	inc	hl
	jr	nz,FCIS4_3
	inc	de
FCIS4_3:
	ld	a,(hl)
	inc	l
	or	(hl)
	inc	hl
	jr	nz,FCIS4_4
	inc	de
FCIS4_4:
	djnz	FCIS4
	ret

/* Calculate free entries in one FAT sector (for FAT16 only) */
/* In: DE = Previous count */
/* B  = Entries in sector (0=256) */
/* HL = Pointer to sector data */
/* Out: DE = DE + free clusters in sector */

FCIS:
	ld	a,(hl)
	inc	hl
	or	(hl)
	inc	hl
	jr	nz,FCISN
	inc	de
FCISN:
	djnz	FCIS
	ret

Q_F_VERIFY:

/* This function sets the verify after write  flag  according  to  the  flag */
/* passed  in  register  E.   Zero  indicates  disabled  and non-zero indicates */
/* enabled. */

	ld	a,e
	ld	(RAWFLG),a
	xor	a
	ld	h,a
	ld	l,a
	ret

Q_F_DPARM:

/* This  KBDOS  function  fills  in  a user parameter block with a series of */
/* parameters concerning the disk format in a specified drive.  The  parameters */
/* are  all decoded from the unit descriptor and are the same as the parameters */
/* in a boot sector but with some additional ones.  An error can result if  the */
/* drive given is illegal. */

/* Entry:        L = Drive number (0=default, 1=A:, etc) */
/* DE = Pointer to 32 byte buffer */
/* Returns:      A = Error code */
/* DE = Filled in with the relevant data. */

	ld	ix,FIB_1
	ld	b,0
	ld	c,l
	push	de	/* Validate the specified */
	call	Q_VAL_FIB	/* drive, using a build */
	pop	de	/* in FIB, and give up if */
	or	a	/* there was an error. */
	ret	nz

	push	hl	/* IX -> unit descriptor */
	pop	ix	/* for later and save user's */
	push	de	/* pointer for return. */

	ld	bc,UD_PHYSICAL_UNIT	/* Copy physical unit number */
	add	hl,bc	/* from unit descriptor */
	ldi	/* into the data block. */

	ld	bc,512
	ld	a,c	/* Set sector size to 512. */
	ld	(de),a
	inc	de
	ld	a,b
	ld	(de),a
	inc	de

	inc	hl
	ld	a,(hl)	/* Set sectors/cluster to */
	inc	hl	/* cluster mask + 1. */
	inc	a
	ld	(de),a
	inc	de

	inc	hl
	ldi	/* Copy number of reserved */
	ldi	/* sectors directly. */

	ldi	/* Copy number of FATs */

	ld	a,(hl)
	inc	hl
	push	hl	/* Calculate the number of */
	ld	l,(hl)	/* root directory entries */
	ld	h,0	/* by: */
	add	hl,hl	/* sectors*16 + odd */
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	a,l
	ld	(de),a
	inc	de	/* Store number of entries */
	ld	a,h	/* in the data block. */
	ld	(de),a
	inc	de
	pop	hl
	inc	hl

	inc	de
	inc	de
	push	de	/* Save pointer for media byte */
	inc	de	/* Copy sectors/FAT, root dir */
	ld	bc,1+2+2+2+1+4	/* sector, data sector, max */
	ldir	/* clusters, dirty flag and */
/* volume-id. */
	push	de	/* Adjust max clusters */
	ex	de,hl	/* which is actually a number of */
	ld	bc,-(2+1+4)	/* FAT entries. */
	add	hl,bc
	inc	(hl)
	jr	nz,dp_clu_noinc
	inc	hl
	inc	(hl)
dp_clu_noinc:
	ex	de,hl
	pop	de
	ld	b,32-24
	xor	a
dp_clear_loop:
	ld	(de),a	/* Clear the rest of the */
	inc	de	/* user's parameter block. */
	djnz	dp_clear_loop

	pop	de
	ldi	/* Copy media byte in. */

	ld	l,(ix+UD_CLUSTER_COUNT)	/* Get maximum cluster number */
	ld	h,(ix+UD_CLUSTER_COUNT+1)	/* and subtract 2 to get the */
	dec	hl	/* actual number of data clusters. */
	ld	b,(ix+UD_CLUSTER_SHIFT)
/* assume A=0 and Cy=0 (set "xor a") */
	.db	0x0E	/* Skip "ADD HL,HL" first time */
dp_shift_lp:
	add	hl,hl	/* Shift this according to the */
	adc	a,a	/* cluster shift to get */
dp_shift_st:
	djnz	dp_shift_lp	/* number of data sectors. */
	ld	c,(ix+UD_FIRST_DATA_SECTOR)
	ld	b,(ix+UD_FIRST_DATA_SECTOR+1)	/* Add on the first data sector */
	add	hl,bc	/* number to get the total */
	adc	a,0
	ex	de,hl	/* number of sectors and put */
	dec	hl	/* it in the user's data */
	dec	hl	/* block at the correct place. */
	or	a	/* ADE < 10000h ? */
	jr	z,f_dparm_fat12	/* yes */

f_dparm_fat16:
	ld	(hl),0	/* +10 */
	dec	hl
	ld	(hl),0	/* + 9 */
	jr	f_dparm_bigsec
f_dparm_fat12:
	ld	(hl),d	/* +10 */
	dec	hl
	ld	(hl),e	/* + 9 */

f_dparm_bigsec:
	ld	bc,18	/* + 9+18 = +27 */
	add	hl,bc
	ld	(hl),0	/* +27 : highest */
	dec	hl
	ld	(hl),a	/* +26 : high */
	dec	hl
	ld	(hl),d	/* +25 : middle */
	dec	hl
	ld	(hl),e	/* +24 : low */

	ld	a,(ix+UD_FLAGS)
	and	UFM_F32
	cp	UFM_F32
	jr	z,f_dparm_fat32
	pop	ix
	srl	a	/* UFM_F2 = 1, UFM_F6 = 2 */
f_dparm_fsystem:
	ld	(ix+28),a	/* +28: 0 for FAT12, 1 for FAT16, 2 for FAT32 */

	push	ix
	pop	de	/* Restore pointer and return */
	xor	a	/* with no error. */
	ret

/* The fields which are different on FAT32: there is no root directory with a */
/* place and a size, and what does not fit in 16 bits is FFFFh.  Only the */
/* total number of sectors has 32 bits. */

f_dparm_fat32:
	ld	l,(ix+UD_CLUSTER_COUNT)	/* DE:HL := clusters */
	ld	h,(ix+UD_CLUSTER_COUNT+1)
	ld	e,(ix+UD32_COUNT_HI)
	ld	d,(ix+UD32_COUNT_HI+1)
	ld	a,h
	or	l
	dec	hl
	jr	nz,dp32_shift
	dec	de
dp32_shift:
	ld	b,(ix+UD_CLUSTER_SHIFT)
	jr	dp32_start
dp32_loop:
	add	hl,hl	/* Data sectors */
	rl	e
	rl	d
dp32_start:
	djnz	dp32_loop
	ld	c,(ix+UD_FIRST_DATA_SECTOR)
	ld	b,(ix+UD_FIRST_DATA_SECTOR+1)
	add	hl,bc
	ex	de,hl
	ld	c,(ix+UD32_DATA_HI)
	ld	b,(ix+UD32_DATA_HI+1)
	adc	hl,bc	/* HL:DE := total number of sectors */
	ld	a,b
	or	c
	ld	b,a	/* B<>0: the data sector does not fit, */
	ld	a,(ix+UD32_COUNT_HI)
	or	(ix+UD32_COUNT_HI+1)
	ld	c,a	/* C<>0: nor the number of clusters */

	pop	ix	/* IX -> user's block */
	ld	(ix+24),e
	ld	(ix+25),d
	ld	(ix+26),l
	ld	(ix+27),h
	xor	a
	ld	(ix+9),a
	ld	(ix+10),a
	ld	(ix+13),a	/* First root directory sector */
	ld	(ix+14),a
	dec	a
	inc	b
	dec	b
	jr	z,dp32_data
	ld	(ix+15),a
	ld	(ix+16),a
dp32_data:
	inc	c
	dec	c
	jr	z,dp32_max
	ld	(ix+17),a
	ld	(ix+18),a
dp32_max:
	ld	a,2
	jr	f_dparm_fsystem

Q_F_GDTA:

/* This function simply returns the current disk transfer address in DE. */

	ld	de,(DTA_ADDR)
	xor	a
	ret

Q_F_GVFY:

/* This function simply returns 00h or 0FFh in register B to indicate whether */
/* verify after write is enabled or not. */

	ld	a,(RAWFLG)
	or	a
	jr	z,verify_off
	ld	a,0xFF
verify_off:
	ld	b,a
	xor	a
	ret

Q_F_FLUSH:

/* This function call flushes disk buffers for a specified drive or  for  all */
/* drives. It also optionally invalidates all buffers and unit descriptors. */

/* Entry:        B = drive number (0=default, 1=A:, FFh=all) */
/* D = 00h => flush only */
/* FFh => flush and invalidate */
/* Returns:      A = Error code */

	ld	a,b	/* If unit number is FFh then */
	cp	0xFF	/* must invalidate them all. */
	jr	z,flush_got_phys

	call	Q_LG_TO_PHYS	/* Convert the logical drive to */
	ld	b,a	/* a physical drive and give up */
	ld	a,c	/* with error code if it is */
	ret	z	/* illegal. */

flush_got_phys:
	ld	a,b	/* Flush all buffers for this */
	call	Q_FL_PHYS	/* unit (or all units) */
	ld	a,d
	or	a	/* Return with A=0 unless */
	ret	z	/* invalidating was requested. */

	ld	a,b
	call	Q_INV_PHYS	/* Invalidate all buffers and */
	call	Q_ZAP_ALL	/* zap the unit descriptors. */
	xor	a
	ret

Q_F_TE0:

/* This is the "terminate  program"  KBDOS  call.  It  simply  jumps  to  the */
/* "terminate with error code" routine, having loaded up a zero error code. */

	ld	b,0

/* ---------------------------------------- */

Q_F_TERM:

/* This is the "terminate with error code" function call.  It simply jumps to */
/* the abort vector with the specified error code in register A, and with  zero */
/* in register B (secondary error code). */

	ld	a,b
	ld	b,0
	call	Q_GO_ABORT
	jr	.

Q_F_ERROR:

/* This is about the simplest BDOS function of all.  It  simply  returns  the */
/* error  code  from the last function.  Its own error code is always zero. */

	ld	b,(iy+IY_LAST_ERR)
	xor	a
	ret

Q_F_EXPLAIN:

/* This  function  produces  explanation  strings  for  error  codes.    The */
/* messages are in a separate file in the ROM resident half of the code and are */
/* accessed  by  an  inter-slot  call to the routine ERR_MSG (pointed to by the */
/* $ERR_MSG variable in page-3).  If an error has no message then a message  of */
/* the form "System error 77" or "User error 23" is returned. */
/* System errors are defined as any code in the range 40h...FFh and user errors */
/* are 00h...3Fh. */

/* Entry:       B = Error code to be explained */
/* DE = Pointer to 64 byte buffer for message */
/* Returns:     A = 0 */
/* B = 0 if message available, unchanged if "Error nnn" message */
/* DE = Preserved, contains ASCIIZ message string */

	ld	a,b
	push	de	/* Save buffer pointer */
	push	iy
	ld	iy,(MASTER_SLOT-1)	/* Inter-slot call to page-1 */
	ld	ix,(D_ERR_MSG)	/* to get string for this */
	call	CALSLT	/* error code. */
	ei
	pop	iy
	ld	b,a	/* If default error message then */
	or	a	/* append number to the message */
	dec	hl	/* and return with B=error, */
	call	nz,add_err_number	/* else return with B=0. */
	xor	a
	ld	(hl),a	/* Terminate the string */
	pop	de	/* and always return with A=0. */
	ret

add_err_number:
	ld	c,-1	/* Recursive routine to append */
div_10_loop:
	inc	c	/* an error number to the */
	sub	10	/* default error string. */
	jr	nc,div_10_loop
	add	a,10+48	/* Convert remainder to digit */
	push	af
	ld	a,c
	or	a	/* If quotient from division */
	call	nz,add_err_number	/* is non-zero then insert */
	pop	af	/* it recursively. */
	ld	(hl),a	/* Put the digit into the */
	inc	hl	/* string and adjust pointer. */
	ret

Q_F_BUFFER:

/* This is the "allocate sector buffers" KBDOS function.  It  will  allocate */
/* or  free  sector  buffers  as  required to get the total number specified in */
/* register B on entry.  If register B  is  smaller  than  the  minimum  number */
/* allowed  then  it will not alter the current number but will just return how */
/* many there are.  If it runs out of memory in allocating buffers then it will */
/* not return an error. */

/* Entry:       B = Number of buffers required (0 => just return current) */
/* Returns:     A = 0 */
/* B = Current number of buffers */

	ld	a,b	/* Don't do anything if too */
	cp	MIN_SECTOR_BUFFERS	/* few buffers requested. */
	jr	c,buffers_done

alter_buf_loop:
	ld	a,b	/* See how many buffer we have */
	cp	(iy+IY_B_COUNT)	/* at the moment. */
	jr	z,buffers_done	/* Finished if correct number. */
	jr	nc,alloc_buffer	/* Jump if not got enough. */

	ld	hl,(B_CHAIN)	/* Too many so free one. */
	call	Q_BF_FLUSH	/* Flush the first buffer on */
	ld	e,(hl)	/* the chain. */
	inc	hl
	ld	d,(hl)	/* Get address of next buffer */
	dec	hl	/* and store it as the new */
	ld	(B_CHAIN),de	/* chain head. */
	call	Q_FR_P2
	ld	hl,0	/* Clear the buffer cache just */
	ld	(B_CACHE),hl	/* in case. */
	ld	hl,B_COUNT
	dec	(hl)	/* Count one less buffer and */
	jr	alter_buf_loop	/* loop to check again. */

alloc_buffer:
	ld	hl,BD_DESC_SIZE	/* Too few so allocate one more. */
	call	Q_ALL_P2	/* Allocate RAM for the buffer */
	jr	nz,buffers_done	/* and stop if out of memory. */
	ld	de,(B_CHAIN)
	ld	(B_CHAIN),hl	/* Link the new buffer onto */
	ld	(hl),e	/* the start of the chain. */
	inc	hl
	ld	(hl),d
	ld	hl,B_COUNT	/* Count one more buffer now. */
	inc	(hl)
	jr	alter_buf_loop

buffers_done:
	ld	b,(iy+IY_B_COUNT)	/* Get current number of buffers */
	xor	a	/* and return it to caller. */
	ret

Q_F_ASSIGN:

/* This function ASSIGNs a specified physical unit to  a  specified  logical */
/* unit.   If  the physical unit is zero then the logical unit is assigned back */
/* to itself and if the logical unit is zero then all units are  assigned  back */
/* to themselves.  If the physical unit is 0FFh then no assignments are changed */
/* but the current assignment for the physical drive is returned. */

/* Entry:    B = Logical drive  number (0 => all) */
/* D = Physical drive number (0 => reset, 0FFh => dont change) */
/* Returns:  A = Error code */
/* D = Physical drive number (unless B=0 on entry) */

	ld	hl,ASG_TAB	/* Point HL at start of ASG_TAB. */

	ld	a,b
	or	a	/* Jump if un-assigning all */
	jr	z,unassign_all	/* units. */

	cp	MAX_UNITS+1	/* Error if logical unit number */
	ld	a,E_IDRV	/* is invalid. */
	ret	nc

	ld	c,b
	ld	b,0	/* Point HL at ASG_TAB entry for */
	add	hl,bc	/* the specified logical unit. */
	ld	a,d
	inc	a	/* If physical unit = 0FFh then */
	jr	z,dont_assign	/* just return current setting. */
	dec	a	/* If physical unit = 000h then */
	jr	z,unassign_one	/* reset this setting. */
	cp	MAX_UNITS+1	/* Check physical unit number */
	ld	a,E_IDRV	/* and give error if invalid. */
	ret	nc

	ld	c,d	/* Set ASG_TAB entry to the */
unassign_one:
	ld	(hl),c	/* appropriate value. */
dont_assign:
	ld	d,(hl)	/* Get current setting */
	xor	a
	ret	/* Return with no error */

unassign_all:
	ld	(hl),a	/* Walk through UNIT_TAB setting */
	inc	hl	/* each entry to its own value. */
	inc	a
	cp	MAX_UNITS+1
	jr	nz,unassign_all
	xor	a
	ld	d,a
	ret

Q_F_DCHK:

/* This function gets or sets the value  of  "DSK_CHK"  which  controls  the */
/* amount of disk change checking which the system does. */

/* Entry:    A = 0 => get current value */
/* 1 => set new value */
/* B = value to set (only if A=1) */
/* Returns:  A = 0 (error code) */
/* B = current value, 00h or FFh. */

	or	a	/* Skip if just getting value */
	jr	z,dont_set_dchk

	ld	a,b
	or	a	/* If setting to non-zero value */
	jr	z,set_dchk_on	/* then make sure it is 0FFh */
	ld	a,0xFF	/* to keep things tidy. */
set_dchk_on:
	ld	(DSK_CHK),a	/* Set new value. */

dont_set_dchk:
	ld	bc,(DSK_CHK-1)	/* Get current value into B. */
	xor	a
	ret

Q_F_DOSVER:

/* This  function just returns the version number of the MSX-DOS  ROM.  The */
/* version number itself is defined in the VAR module. */

/* Entry:    Optionally, magic numbers: */
/* HL = 01234h */
/* DE = 0ABCDh */
/* B = 5Ah */
/* Returns:   A = 0 (error code) */
/* B = Major version number */
/* C = Minor version number (release number) */
/* DE = 0 */
/* HL = Address of version string in kernel ROM */

/* If magic numbers are present (otherwise, IX and IY preserved): */
/* IXh = 1 (msxdos identifier) */
/* IXl = msxdos major version number */
/* IYh = msxdos secondary version number */
/* IYl = msxdos revision number */

	ld	a,b
	cp	0x5A
	jr	nz,DOSVER2
	ld	a,h
	cp	0x12
	jr	nz,DOSVER2
	ld	a,l
	cp	0x34
	jr	nz,DOSVER2
	ld	a,d
	cp	0xAB
	jr	nz,DOSVER2
	ld	a,e
	cp	0xCD
	jr	nz,DOSVER2

	ld	ix,256 + MAIN_MSXDOS_VERSION
	ld	iy,256*SEC_MSXDOS_VERSION_HIGH + SEC_MSXDOS_VERSION_LOW
	ld	hl,DOSV0
DOSVER2:

	ld	b,MAIN_DOS_VERSION
	ld	c,SEC_DOS_VERSION_LOW+16*SEC_DOS_VERSION_HIGH
	xor	a
	ld	d,a
	ld	e,a
	ret

Q_F_REDIR:

/* This function gets or sets the value of the  redirection  flags.   These */
/* flags  determine  whether  the CP/M character I/O functions will go through */
/* file handles or not.  The effect of  changing  these  is  purely  temporary */
/* since  many  file  handle  operations  will  reset  them.  This function is */
/* provided for any programs which want to do character I/O that  must  go  to */
/* the screen, without having to do BIOS calls. */

/* Entry:    A = 0 => get current value */
/* 1 => set new value */
/* B = flags to set (only if A=1).  b0 set => input redirected */
/* b1 set => output redirected */
/* Returns:  A = 0 (error code) */
/* B = current value (before setting new value if A=1) */
/* b0 set => input redirected */
/* b1 set => output redirected */

	ld	c,(iy+IY_IO_RDR)	/* Get current redirection flags */
	or	a
	jr	z,dont_set_redir	/* If setting new value then */
	ld	(iy+IY_IO_RDR),b	/* store it. */
dont_set_redir:
	ld	b,c	/* Return old value in B */
	xor	a
	ret
__endasm;
