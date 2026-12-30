#include "kernel.h"

__asm
	.globl	Q_FREE32
	.globl	Q_F_LOCK, Q_F_FOUT, Q_F_RALLOC, Q_F_DSPACE, Q_F_GETCLUS, CLUSQ
	.globl	Q_F_RAMD, Q_ZAP_RAMD
	.text
/* RAMMOD */

Q_F_LOCK:

/* Locks/unlocks a drive, or gets current lock state */

/* Entry:    E = Physical drive number (0=A:) */
/* A = 0 => get current value */
/* 1 => set new value */
/* B = action (only if A=1) */
/* 0 = unlock */
/* FFh = lock */
/* Returns:  A = error code */
/* B = current lock status */

/* ld	c,a		;A for the routine is passed in C */

	ld	a,e
	cp	MAX_UNITS
	ld	a,E_IDRV
	ret	nc

	ld	hl,UNIT_TAB+2
	ld	d,0
	add	hl,de
	add	hl,de
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	or	h
	ld	a,E_IDRV	/* Return error if drive does not exist */
	ret	z

	push	hl
	pop	ix

	ld	a,c
	or	a
	jr	z,mnt_get

	ld	a,b
	or	a
	jr	z,do_ulock

/* --- Lock the drive */

do_lock:
	ld	a,(ix+UD_TIME)
	or	a
	jr	nz,do_mnt_upbok

	push	ix
	call	K_BUILD_UPB
	call	K_NEW_UPB
	pop	ix
	ld	(ix+UD_TIME),2

do_mnt_upbok:
	call	K_FL_UD
	call	K_INV_UD
	set	UF_LCK,(ix+UD_FLAGS)

	xor	a
	ld	b,0xFF
	ret

/* --- Unlock the drive */

do_ulock:
	ld	a,(ix+UD_TIME)
	or	a
	jr	z,do_umnt_upbok

	call	K_FL_UD
	call	K_INV_UD
	ld	(ix+UD_TIME),0

do_umnt_upbok:
	res	UF_LCK,(ix+UD_FLAGS)

	xor	a
	ld	b,a
	ret

/* --- Get lock status */

mnt_get:
	xor	a
	ld	b,a
	bit	UF_LCK,(ix+UD_FLAGS)
	ret	z
	ld	b,0xFF
	ret

Q_F_FOUT:

/* This function gets or sets the value of fast STROUT flag. */
/* When this flag is set, STROUT will copy the string to $SECBUF before printing it. */
/* This speeds up printing process, but limits string length to 512 bytes. */

/* Entry:    A = 0 => get current value */
/* 1 => set new value */
/* B = value to set (only if A=1) */
/* 0 = disable */
/* FFh = enable */
/* Returns:  A = 0 (error code) */
/* B = current value, 0 or 1. */

	ld	a,c
	or	a	/* Skip if just getting value */
	jr	z,fout_get

	ld	a,b
	and	1
	ld	b,a
	ld	a,(MFLAGS)
	and	0xFE
	or	b
	ld	(MFLAGS),a

fout_get:
	ld	bc,(MFLAGS-1)	/* Get current value into B. */
	xor	a
	ret

Q_F_RALLOC:

/* Gets or sets the reduced allocation information mode vector */

/* Entry:    A = 0 => get current value */
/* 1 => set new value */
/* HL = value to set (only if A=1) */
/* L:0 = state for A: */
/* L:1 = state for B:, etc */
/* Returns:  A = 0 (error code) */
/* HL = current value */
/* (bits for undefined drives are undefined) */

	ld	a,c	/* A for the routine is passed in C */
	or	a
	jr	z,redv_get

	ld	(iy+IY_RALL_VECT),l
#if MAX_UNITS > 8
	ld	(iy+IY_RALL_VECT+1),h
#endif

/* --- Now set the UF_RALL bit for each drive that exists */

	xor	a
readv_loop:
	push	af
	push	hl
	ld	e,a
	ld	d,0
	ld	hl,UNIT_TAB+2
	add	hl,de
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	a,d
	or	e
	jr	z,readv_skipdrive	/* Skip if undefined drive */

	push	de
	pop	ix
	ld	a,(ix+UD_TIME)
	or	a
	jr	z,readv_skipdrive	/* Skip if no UPB */
	bit	UF_F16,(ix+UD_FLAGS)
	jr	z,readv_skipdrive	/* Skip if FAT12 drive */

/* *** NOTE: M80 gives a R error on "if MAX_UNITS" lines */
/* and compiles always the else clause. */
/* Solve this if MAX_UNITS needs to grow over 8. */

	pop	hl	/* HL = Vector */
#if MAX_UNITS > 8
	srl	h
#endif
	rr	l	/* Cy = Value for current drive */
	jr	c,readv_set1

readv_set0:
	res	UF_RALL,(ix+UD_FLAGS)
	jr	readv_nextdrive

readv_set1:
	set	UF_RALL,(ix+UD_FLAGS)
	jr	readv_nextdrive

readv_skipdrive:
	pop	hl
	srl	l
readv_nextdrive:
	pop	af
	inc	a
	cp	MAX_UNITS
	jr	c,readv_loop

/* --- Get current vector value */

redv_get:
	ld	h,0
	ld	l,(iy+IY_RALL_VECT)
#if MAX_UNITS > 8
	ld	h,(iy+IY_RALL_VECT+1)
#endif

	xor	a
	ret

Q_F_DSPACE:

/* Gets the total or free disk space for a drive */

/* Entry:    E = drive number (0=default) */
/* A = type of information to obtain */
/* 0 => free space */
/* 1 => total space */
/* Returns:  A = error code */
/* HL:DE = space in KBytes */
/* BC = extra space in bytes */

	ld	a,c	/* A for the routine is passed in C */
	cp	2
	jr	c,dspace_okfn
	ld	a,E_ISBFN
	ret
dspace_okfn:

	ld	d,a
	push	de

	ld	c,e	/* Validate the specified */
	ld	b,0	/* drive and return if */
	ld	ix,FIB_1	/* any error detected. */
	call	K_VAL_FIB
	or	a
	pop	de
	ret	nz

	ld	a,d

	push	hl
	pop	ix
	ld	d,a
	ld	a,(ix+UD_FLAGS)
	and	UFM_F32
	cp	UFM_F32
	ld	a,d
	jr	z,dspace_f32

	ld	e,(ix+UD_CLUSTER_COUNT)
	ld	d,(ix+UD_CLUSTER_COUNT+1)
	dec	de	/* DE = Total cluster count */

	or	a
	jr	nz,dspace_tokbytes

/* --- Calculate free space */

	ld	a,(MFLAGS)
	and	4	/* ZALLOC */
	jr	z,DSP_NO_ZALLOC
	bit	UF_RALL,(ix+UD_FLAGS)
	jr	z,DSP_NO_ZALLOC

	ld	de,0
	jr	DSP_NEXT
DSP_NO_ZALLOC:

	bit	UF_F16,(ix+UD_FLAGS)
	jr	z,DSP_FAT12

	call	K_ALLF16
	ex	de,hl
	jr	DSP_NEXT

DSP_FAT12:
	inc	de	/* DE = Maximum cluster number */
	push	de
	ld	de,2	/* Start at cluster 2 */
	ld	b,d	/* Free cluster count = 0 */
	ld	c,d
dspace_free_lp:
	push	de
	call	K_FAT_LOOKUP	/* Get next FAT entry. */
	ld	a,d
	or	e	/* If entry is zero then bump */
	pop	de	/* the free cluster count. */
	jr	nz,dspace_nofree
	inc	bc
dspace_nofree:

	or	a
	ex	(sp),hl
	sbc	hl,de	/* Compare with total number of */
	add	hl,de	/* clusters from UPB. */
	ex	(sp),hl

	inc	de	/* DE := next cluster number */
	jr	nz,dspace_free_lp	/* Loop if not reached end of FAT */
	pop	de

	push	bc
	pop	de
DSP_NEXT:

/* --- Now we have a number of clusters in DE. */
/* Transform it to KBytes + extra space. */

dspace_tokbytes:
	ld	hl,0
dspace_tokb32:	/* (of 32 bits: HL:DE) */
	ld	a,(ix+UD_CLUSTER_MASK)	/* Cluster mask = sectors/cluster-1 */
	ld	bc,0
	or	a
	jr	nz,dspace_no1sec

/* One sector per cluster: */
/* divide cluster count by two, */
/* set remainder as extra space. */

	srl	h
	rr	l
	rr	d
	rr	e
	rl	b
	sla	b
	jr	dspace_end

/* More than one sector per cluster: */
/* Calculate size in KBytes. */

dspace_no1sec:
	rra	/* To get size in K, not in sectors */
dspace_c2k_loop:
	rra
	jr	nc,dspace_end
	sla	e
	rl	d
	rl	l
	rl	h
	jr	dspace_c2k_loop

dspace_end:
	xor	a
	ret

/* The clusters of a FAT32 volume: 32 bits */

dspace_f32:
	or	a
	jr	nz,dspace_f32_total
	ld	h,a	/* Free space */
	ld	l,a
	ld	d,a
	ld	e,a
	ld	a,(MFLAGS)
	and	4	/* ZALLOC */
	jr	z,dspace_f32_free
	bit	UF_RALL,(ix+UD_FLAGS)
	jr	nz,dspace_tokb32
dspace_f32_free:
	push	ix
	pop	hl
	ld	c,0
	call	Q_FREE32
	ld	e,(ix+UD32_FREE)
	ld	d,(ix+UD32_FREE+1)
	ld	l,(ix+UD32_FREE+2)
	ld	h,(ix+UD32_FREE+3)
	jr	dspace_tokb32
dspace_f32_total:
	ld	e,(ix+UD_CLUSTER_COUNT)
	ld	d,(ix+UD_CLUSTER_COUNT+1)
	ld	l,(ix+UD32_COUNT_HI)
	ld	h,(ix+UD32_COUNT_HI+1)
	ld	a,d
	or	e
	dec	de
	jr	nz,dspace_tokb32
	dec	hl
	jr	dspace_tokb32

Q_FREE32:

/* The number of free clusters of a FAT32 volume.  It is kept in the unit */
/* descriptor; the first time after a disk change it is taken from the FSInfo */
/* sector, if it has a value that can be true, or else the whole FAT is */
/* counted.  The cluster where the search for free ones starts is also taken */
/* from the FSInfo. */

/* Entry:     HL -> Unit descriptor (UD32_FREE is filled in) */
/* C = 0: get it */
/* 1: the same, but do not count: it stays FFFFFFFFh (not known) */
/* 2: write both in the FSInfo */
/* 3: as 1, before the chain from (CLU_HI):DE on is freed.  If there is */
/* little space left, the next search starts there.  If not, those */
/* clusters are left alone for as long as possible, for UNDEL. */
/* Preserves: HL,IX */

	ld	a,c
	cp	3
	jr	nz,FREE32_GO
	ld	c,1
	push	de
	call	FREE32_GO
	pop	de
	push	ix
	push	hl
	pop	ix
	ld	a,(ix+UD32_FREE+2)
	or	(ix+UD32_FREE+3)
	jr	nz,FREE32_KEEP	/* 65536 or more, or not known */
	ld	bc,(CLU_HI)
	ld	a,d
	or	e
	dec	de
	jr	nz,FREE32_HERE
	dec	bc
FREE32_HERE:
	ld	(ix+UD_ALLOCATION_CLUSTER),e
	ld	(ix+UD_ALLOCATION_CLUSTER+1),d
	ld	(ix+UD32_ALLOC_HI),c
	ld	(ix+UD32_ALLOC_HI+1),b
FREE32_KEEP:
	pop	ix
	ret

FREE32_GO:
	push	ix
	push	hl
	push	hl
	pop	ix
	push	bc
	ld	a,c
	cp	2
	jp	z,FREE32_WRITE
	ld	a,(ix+UD32_FREE)
	and	(ix+UD32_FREE+1)
	and	(ix+UD32_FREE+2)
	and	(ix+UD32_FREE+3)
	inc	a
	jp	nz,FREE32_POP	/* It is known */

	call	GET_FSINFO
	jr	nz,FREE32_NOT
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	push	hl
	ld	l,(ix+UD_CLUSTER_COUNT)	/* (this is the number of clusters + 1) */
	ld	h,(ix+UD_CLUSTER_COUNT+1)
	scf
	sbc	hl,de
	ld	l,(ix+UD32_COUNT_HI)
	ld	h,(ix+UD32_COUNT_HI+1)
	sbc	hl,bc
	pop	hl
	jr	c,FREE32_NOT	/* Not known, or wrong */
	push	de
	ld	e,(hl)	/* The last cluster allocated: if it is */
	inc	hl	/* not one, the search goes round */
	ld	d,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	a,d
	or	e
	dec	de
	jr	nz,FREE32_ALLOC
	dec	hl
FREE32_ALLOC:
	ld	(ix+UD_ALLOCATION_CLUSTER),e
	ld	(ix+UD_ALLOCATION_CLUSTER+1),d
	ld	(ix+UD32_ALLOC_HI),l
	ld	(ix+UD32_ALLOC_HI+1),h
	pop	de
	pop	hl	/* (C) */
	jp	FREE32_STORE

FREE32_NOT:
	pop	bc
	dec	c
	jp	z,FREE32_END

FREE32_COUNT:
	pop	hl
	push	hl
	ld	de,0
	ld	(F32_FREE),de
	ld	(F32_FREE+2),de
	ld	(CLU_HI),de
	call	K_FNDFAT	/* TMP_FAT, FAT_SEC_HI := first sector */
/* of the active FAT */
	ld	l,(ix+UD_CLUSTER_COUNT)	/* Entries: the maximum cluster + 1 */
	ld	h,(ix+UD_CLUSTER_COUNT+1)
	ld	e,(ix+UD32_COUNT_HI)
	ld	d,(ix+UD32_COUNT_HI+1)
	inc	hl
	ld	a,h
	or	l
	jr	nz,F32C_START
	inc	de
F32C_START:
	ld	(F32_LEFT),hl
	ld	(F32_LEFT+2),de
F32C_LOOP:
	ld	de,(F32_LEFT+2)
	ld	hl,(F32_LEFT)
	ld	b,128	/* B := entries to count in this sector */
	ld	a,d
	or	e
	jr	nz,F32C_READ
	ld	a,h
	or	a
	jr	nz,F32C_READ
	ld	a,l
	or	a
	jr	z,F32C_DONE
	jp	m,F32C_READ
	ld	b,a
F32C_READ:
	push	bc
	ld	de,(TMP_FAT)
	ld	a,(FAT_SEC_HI)
	ld	c,a
	call	K_BF_FAT32
	ld	de,BD_DATA
	add	hl,de
	pop	bc
	push	bc
	ld	e,0
F32C_ENTRY:
	ld	a,(hl)	/* An entry has 28 bits */
	inc	hl
	or	(hl)
	inc	hl
	or	(hl)
	inc	hl
	ld	c,a
	ld	a,(hl)
	inc	hl
	and	0xF
	or	c
	jr	nz,F32C_USED
	inc	e
F32C_USED:
	djnz	F32C_ENTRY
	pop	bc

	ld	hl,(F32_FREE)
	ld	d,0
	add	hl,de
	ld	(F32_FREE),hl
	jr	nc,F32C_LEFT
	ld	hl,(F32_FREE+2)
	inc	hl
	ld	(F32_FREE+2),hl
F32C_LEFT:
	ld	hl,(F32_LEFT)
	ld	e,b
	or	a
	sbc	hl,de
	ld	(F32_LEFT),hl
	jr	nc,F32C_NEXT
	ld	hl,(F32_LEFT+2)
	dec	hl
	ld	(F32_LEFT+2),hl
F32C_NEXT:
	ld	hl,(TMP_FAT)	/* Next sector */
	inc	hl
	ld	(TMP_FAT),hl
	ld	a,h
	or	l
	jr	nz,F32C_LOOP
	ld	hl,FAT_SEC_HI
	inc	(hl)
	jr	F32C_LOOP

F32C_DONE:
	ld	de,(F32_FREE)
	ld	bc,(F32_FREE+2)
FREE32_STORE:
	ld	(ix+UD32_FREE),e
	ld	(ix+UD32_FREE+1),d
	ld	(ix+UD32_FREE+2),c
	ld	(ix+UD32_FREE+3),b
FREE32_END:
	pop	hl
	pop	ix
	ret

FREE32_WRITE:
	call	GET_FSINFO
	jr	nz,FREE32_POP
	ex	de,hl
	push	ix
	pop	hl
	ld	bc,UD32_FREE
	add	hl,bc
	ld	c,4
	ldir
	ld	l,(ix+UD_ALLOCATION_CLUSTER)
	ld	h,(ix+UD_ALLOCATION_CLUSTER+1)
	ld	c,(ix+UD32_ALLOC_HI)
	ld	b,(ix+UD32_ALLOC_HI+1)
	inc	hl
	ld	a,h
	or	l
	jr	nz,FREE32_NEXT
	inc	bc
FREE32_NEXT:
	ex	de,hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),b
	call	K_DIRT_CACHE
FREE32_POP:
	pop	bc
	jr	FREE32_END

/* Get the FSInfo sector in a buffer */

/* Entry:     IX -> Unit descriptor */
/* Returns:   Z => HL -> number of free clusters in it, NZ => there is none */
/* Corrupts:  AF,BC,DE,HL */

GET_FSINFO:
	ld	e,(ix+UD32_FSINFO)
	ld	d,(ix+UD32_FSINFO+1)
	ld	a,d
	or	e
	jr	z,GET_FSI_NONE
	ld	l,(ix+UD_RESERVED_SECTORS)
	ld	h,(ix+UD_RESERVED_SECTORS+1)
	scf
	sbc	hl,de
	jr	c,GET_FSI_NONE	/* It would not be a reserved sector */
	xor	a
	ld	(SEC_HI),a
	ld	b,1
	call	K_BF_SECTOR
	ld	de,BD_DATA
	add	hl,de
	push	hl
	ld	de,FSI_SIG1
	ld	b,4
	call	K_CP_FLSTR
	pop	hl
	ret	nz
	ld	de,484
	add	hl,de
	ld	de,FSI_SIG2
	ld	b,4
	jp	K_CP_FLSTR	/* HL -> number of free clusters */
GET_FSI_NONE:
	or	0xFF
	ret

FSI_SIG1:
	.ascii	"RRaA"
FSI_SIG2:
	.ascii	"rrAa"

Q_F_GETCLUS:

/* Get information about a cluster on a FAT drive. */

/* Entry:    C (A) = drive number (0=default) */
/* DE = cluster number */
/* HL = address of a 16 byte buffer to get information */
/* Returns:  A = error code */
/* Information in (HL) as follows: */
/* +0 (2): Absolute FAT sector number that contains the entry for the cluster */
/* +2 (2): Offset in the FAT sector for the entry for the cluster (0-511) */
/* +4 (4): Absolute sector number in the device the cluster refers to */
/* +8 (2): Value of the FAT entry: */
/* 0: Unused cluster */
/* 0FF7h-0FFFh (FAT12) or FFF7h-FFFFh (FAT16): last cluster of the file */
/* Other: next cluster of the file */
/* +10 (1): Sectors per cluster of the drive */
/* +11 (1): Flags */
/* bit 0: set if the drive is FAT12 */
/* bit 1: set if the drive is FAT16 */
/* bit 2: set if it's an odd entry (always 0 on FAT16) */
/* bit 3: set if it's the last cluster of a file */
/* bit 4: set if it's an unused cluster */
/* bit 5: set if the drive is FAT32 (then bits 0 and 1 are clear) */
/* +12..+15: Unused, always zero */

/* On FAT32 a program has to say that it knows about the high words by */
/* setting bit 7 of the drive number; if not, the error is .NDOS.  Then: */
/* +12 (2): on entry, high word of the cluster number; on return, high word */
/* of the value of the FAT entry */
/* +14 (2): high word of the FAT sector number */

	push	hl
	push	de
	push	bc
	res	7,c
/* ld	c,a			;Validate the specified */
	ld	b,0	/* drive and return if */
	ld	ix,FIB_1	/* any error detected. */
	call	K_VAL_FIB
	or	a
	pop	bc
	pop	de
	pop	ix	/* IX=user buffer */
	ret	nz

/* Set the drive parameters in the result */

	push	ix
	push	hl	/* Unit descriptor */
	pop	ix

	ld	b,(ix+UD_CLUSTER_MASK)
	inc	b	/* Sectors per cluster */
	ld	a,(ix+UD_FLAGS)

	push	ix
	pop	hl
	pop	ix

	and	3	/* FAT12/16 flags */
	cp	3
	jr	z,FGC_FAT32
	ld	(ix+11),a
	or	a
	ld	a,E_NDOS
	ret	z	/* Drive is neither FAT12 nor FAT16 */
	ld	(ix+10),b

/* Cluster numbers 0 and 1 are invalid (an unsigned test: in FAT16 they */
/* can be 8000h or higher; FNDFAT checks the upper bound) */

	ld	a,d
	or	a
	jr	nz,FGC_CLUSOK
	ld	a,e
	cp	2
	ld	a,E_ICLUS
	ret	c
FGC_CLUSOK:

/* Get cluster info */

	push	de

	push	ix
	call	K_FNDFAT
	pop	ix
	jr	nz,FGC_BADCLUS

	jr	nc,FGC_ISEVEN
	set	2,(ix+11)	/* It's an odd entry */
FGC_ISEVEN:

	call	K_RDFATENTRY
	jr	nc,FGC_NOLAST
	set	3,(ix+11)
	ld	de,(TMP_FAT+4)
FGC_NOLAST:
	ld	(ix+8),e	/* FAT entry value */
	ld	(ix+9),d

	ld	a,d
	or	e
	jr	nz,FGC_ISUSED
	set	4,(ix+11)
FGC_ISUSED:

	pop	de

	xor	a
	call	K_CLU_TO_SEC
	ld	(ix+4),e	/* First absolute data sector number */
	ld	(ix+5),d
	ld	(ix+6),a
	ld	(ix+7),0

	ld	hl,(TMP_FAT)	/* FAT sector number */
	ld	(ix),l
	ld	(ix+1),h
	ld	hl,(TMP_FAT+2)	/* Offset of cluster entry in FAT */
	ld	a,h
	and	1	/* Convert to offset relative to the FAT sector */
	ld	(ix+2),l
	ld	(ix+3),a

	xor	a
	ld	(ix+12),a
	ld	(ix+13),a
	ld	(ix+14),a
	ld	(ix+15),a
	ret

FGC_BADCLUS:
	pop	de
	ld	a,E_ICLUS
	ret

/* FAT32: HL = Unit descriptor, B = sectors per cluster */

FGC_FAT32:
	bit	7,c
	ld	a,E_NDOS
	ret	z
	ld	(ix+10),b
	ld	(ix+11),0x20
	ld	c,(ix+12)
	ld	b,(ix+13)
	ld	(CLU_HI),bc
	ld	a,b	/* Clusters 0 and 1 are invalid */
	or	c
	or	d
	jr	nz,FGC32_OK
	ld	a,e
	cp	2
	ld	a,E_ICLUS
	ret	c
FGC32_OK:
	push	bc
	push	de
	push	ix
	call	K_FNDFAT
	pop	ix
	jr	nz,FGC32_BAD
	call	K_RDFATENTRY
	jr	nc,FGC32_NOLAST
	set	3,(ix+11)
FGC32_NOLAST:
	ld	de,(TMP_FAT+4)
	ld	bc,(FAT_VAL_HI)
	ld	(ix+8),e
	ld	(ix+9),d
	ld	(ix+12),c
	ld	(ix+13),b
	ld	a,b
	or	c
	or	d
	or	e
	jr	nz,FGC32_USED
	set	4,(ix+11)
FGC32_USED:
	pop	de
	pop	bc
	ld	(CLU_HI),bc
	xor	a
	call	K_CLU_TO_SEC
	ld	(ix+4),e
	ld	(ix+5),d
	ld	(ix+6),a
	ld	a,(SEC_HI)
	ld	(ix+7),a
	ld	hl,(TMP_FAT)
	ld	(ix),l
	ld	(ix+1),h
	ld	a,(FAT_SEC_HI)
	ld	(ix+14),a
	ld	(ix+15),0
	ld	hl,(TMP_FAT+2)
	ld	(ix+2),l
	ld	(ix+3),h
	xor	a
	ret

FGC32_BAD:
	pop	de
	pop	bc
	ld	a,E_ICLUS
	ret

/* Check if a cluster chain is consecutive */
/* (so the file is stored across consecutive sectors in the filesystem). */

/* Entry:    A  = drive number (0=default) */
/* DE = first cluster number (LNK_HI = high word) */
/* Returns:  A = error code (.ICLUS if not consecutive chain) */

CLUSQ:
	ld	c,a
	set	7,c	/* We know about FAT32 */
CLUSQLOOP:
	ld	hl,(LNK_HI)
	ld	(TEMP_FCB+12),hl
	ld	hl,TEMP_FCB
	push	bc
	push	de
	ld	a,c
	call	Q_F_GETCLUS
	pop	de
	pop	bc
	or	a
	ret	nz	/* Abort on any error. */

	ld	ix,TEMP_FCB
	bit	3,(ix+11)	/* End of chain? */
	ret	nz	/* Yes: end with no error. */

	inc	de	/* DE = Checked cluster number + 1 */
	ld	a,d
	or	e
	jr	nz,CLUSQ_NEXT
	ld	hl,(LNK_HI)
	inc	hl
	ld	(LNK_HI),hl
CLUSQ_NEXT:
	ld	l,(ix+8)
	ld	h,(ix+9)	/* HL = Next cluster number in the chain */
	or	a
	sbc	hl,de
	jr	nz,CLUSQ_BAD
	bit	5,(ix+11)	/* On FAT32, the high words too */
	jr	z,CLUSQLOOP
	push	de
	ld	l,(ix+12)
	ld	h,(ix+13)
	ld	de,(LNK_HI)
	sbc	hl,de	/* (carry is clear) */
	pop	de
	jr	z,CLUSQLOOP	/* Next cluster = checked + 1? Then continue... */

CLUSQ_BAD:
	ld	a,E_ICLUS
	ret	/* ...otherwise error. */

Q_F_RAMD:

/* This is the "create/destroy RAM disk" KBDOS function.  It is  passed  the */
/* number  of  segments to use for the RAM disk in register B.  If this is 0FFh */
/* then it will simply return the current RAM disk size.  If B=00h then the RAM */
/* disk  will  be destroyed, otherwise a new one will be created with a maximum */
/* size as specified in register B. */

/* This routine has the job of allocating  and  freeing  the  segments,  and */
/* setting  up  the RAM disk unit descriptor.  The setting up of the UPB in the */
/* boot sector is done by the RAM disk itself when "VAL_FIB" is called, and the */
/* initialising of the FATs and root directory is done by  the  "FAT_INIT"  and */
/* "ZERO_CLUSTER" routines which are called by this routine. */

/* Entry:      B =     00h => destroy RAMdisk */
/* 1...FEh => create RAMdisk with this maximum size */
/* FFh => return current RAMdisk size */
/* Returns:    A = Error code */
/* B = Current RAMdisk size, 0 => no RAMdisk */

RAMD_NUM = 72-65+1

	push	bc
	ld	b,RAMD_NUM	/* Un-assign the RAM disk's */
	ld	d,b	/* logical drive. */
	call	K_F_ASSIGN
	pop	bc

	inc	b	/* Skip if just asking how */
	jp	z,ramdisk_ret_ok	/* big the RAM disk is. */
	dec	b	/* Skip if killing an existing */
	jr	z,kill_ramdisk	/* RAM disk. */

	ld	hl,(UNIT_TAB+2*RAMD_NUM)	/* If unit descriptor for */
	ld	a,h	/* "H:" already exists */
	or	l	/* then give an error as */
	ld	c,E_RAMDX	/* we can't have two */
	jp	nz,ramdisk_ret_c	/* RAM disks. */

	call	Q_ZAP_RAMD	/* Zero the boot sector to give */
/* a nice clean starting point */

	ld	de,RD_LIST	/* Loop to allocate system */
	ld	hl,RD_COUNT	/* segments until we run out */
all_seg_loop:
	exx	/* or we have got the required */
	ld	a,1	/* number of segments. (B=30h */
	ld	b,48	/* => only use primary mapper */
	call	K_ALL_SEG	/* as "last resort". */
	jr	c,no_free_seg	/* Exit if no free segments */
	push	bc
	exx
	inc	(hl)	/* Bump segment count */
	ld	(de),a	/* Record segment number */
	inc	de
	pop	af
	ld	(de),a	/* Record slot number. */
	inc	de
	djnz	all_seg_loop
no_free_seg:

	ld	a,(RD_COUNT)	/* If we could not allocate */
	or	a	/* any segments at all then */
	ld	a,c	/* exit with an error. */
	ld	c,E_NORAM
	jr	z,ramdisk_ret_c

	ld	hl,(RM_UD)	/* Record the RAM disk's unit */
	ld	(UNIT_TAB+2*RAMD_NUM),hl	/* descriptor address. */

	ld	a,RAMD_NUM
	push	hl	/* Setup a few important fields */
	pop	ix	/* of the unit descriptor. */
	ld	(ix+UD_PHYSICAL_UNIT),a	/* Physical unit number */
	ld	(ix+UD_TIME),0	/* No current UPB */
	ld	(ix+UD_CURRENT_DIR_FIRST_CLUSTER+1),0xFF	/* Current directory is root */
	ld	(ix+UD_CURRENT_DIR_FIRST_CLUSTER),0xFF

	ld	c,a	/* Validate the RAM disk, this */
	ld	ix,FIB_1	/* will set up the UPB but */
	ld	b,0	/* won't initialise the root */
	call	K_VAL_FIB	/* directory or FAT's */

	ld	a,0xFF	/* Setup FAT's with a fixed */
	call	K_FAT_INIT	/* media byte value. */
	ld	de,0
	call	K_ZERO_CLUSTER	/* Setup root directory */
	call	K_FL_UD	/* Flush buffers to disk. */

	jr	ramdisk_ret_ok	/* Jump to return no error */

kill_ramdisk:
	ld	hl,(UNIT_TAB+2*RAMD_NUM)	/* Don't do anything if */
	ld	a,h	/* there is no RAM disk */
	or	l	/* to destroy. */
	jr	z,ramdisk_ret_ok

	ld	a,RAMD_NUM	/* Invalidate any buffers for */
	call	K_INV_PHYS	/* the RAM disk. */

	ld	hl,0	/* Remove the RAM disk from */
	ld	(UNIT_TAB+2*RAMD_NUM),hl	/* the unit descr. table. */

	xor	a	/* Set RAM disk segment count */
	ld	(RD_COUNT),a	/* to zero. */

	ld	hl,RD_LIST
kill_ramd_loop:
	ld	c,(hl)	/* Now loop through the */
	inc	hl	/* segment list, freeing */
	ld	b,(hl)	/* each segment in turn until */
	inc	hl	/* we reach slot number */
	ld	a,b	/* zero which indicates end of */
	or	a	/* the list. */
	jr	z,ramdisk_ret_ok
	push	hl
	ld	a,c
	call	K_FRE_SEG
	pop	hl
	jr	kill_ramd_loop

ramdisk_ret_ok:
	ld	c,0
ramdisk_ret_c:
	ld	a,(RD_COUNT)	/* Always return with RAM disk */
	ld	b,a	/* size in B and error code */
	ld	a,c	/* in A. */
	ret

Q_ZAP_RAMD:

	ld	hl,RD_BOOT	/* Simple routine to zero */
	ld	de,RD_END-RD_BOOT	/* the RAM disk boot sector. */
zap_boot_loop:
	ld	(hl),0
	inc	hl
	dec	de
	ld	a,d
	or	e
	jr	nz,zap_boot_loop
	ret
__endasm;
