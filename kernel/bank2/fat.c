#include "kernel.h"

__asm
	.globl	Q_FAT_LOOKUP, Q_RDFATENTRY, Q_CLU_TO_SEC, Q_FAT_ASET, Q_FAT__SET, Q_FNDFAT
	.globl	Q_IS_F32, Q_CLU_NEG, Q_DR_CLU
	.globl	Q_DIRTY_DISK, Q_FAT_INIT, Q_AL_CLUSTERS, Q_AL_MANY_32, Q_ZERO_CLUSTER, Q_FR_CHAIN, Q_ACLU_SET
	.text
Q_IS_F32:

/* Is the unit whose descriptor is at HL a FAT32 volume? */
/* Returns:     Z => yes.  Preserves all but AF */

	push	hl
	inc	hl	/* UD_FLAGS = 4 */
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	pop	hl
	and	UFM_F32
	cp	UFM_F32
	ret

Q_CLU_NEG:

/* Is the cluster in DE and CLU_HI negative: the end of a chain, or the root */
/* directory?  On FAT32 0FFFFh alone is the low word of a good cluster. */
/* Returns:     Z => yes.  Preserves all but AF */

	ld	a,d
	and	e
	inc	a
	ret	nz
	push	hl
	ld	hl,(CLU_HI)
	ld	a,h
	and	l
	inc	a
	pop	hl
	ret

Q_DR_CLU:

/* The first cluster of a directory entry.  Its high word is only looked at */
/* on FAT32: on FAT12 and FAT16 those bytes are reserved, and CLU_HI is 0. */

/* Entry:       HL = Address of unit descriptor */
/* DE = Address of directory entry */
/* Returns:     DE and CLU_HI = Cluster */
/* Corrupts:    AF,DE */

	push	hl
	call	Q_IS_F32
	ld	hl,DR_FIRST_CLUSTER
	add	hl,de	/* (keeps the Z flag) */
	ld	de,0
	jr	nz,dr_clu_lo
	push	hl
	ld	de,DR_CLUSTER_HI-DR_FIRST_CLUSTER
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	a,(hl)
	and	0xF	/* A cluster has 28 bits */
	ld	d,a
	pop	hl
dr_clu_lo:
	ld	(CLU_HI),de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	ret

Q_FAT_LOOKUP:

/* This routine is given a cluster number and looks up the FAT entry for this */
/* cluster  number.   Most  of the work is done by the routine "FIND_FAT_ENTRY" */
/* which reads FAT sectors from disk and  locates  the  entry  in  them.   This */
/* routine just extracts the value of the FAT entry and gets it into the bottom */
/* 12 bits of DE. If value of the entry is 0FF8h/0FFF8h or above, then it always */
/* returns  0FFFFh.  If there is an error from "FIND_FAT_ENTRY" then it will be */
/* reported to the user as a ".IFAT" disk error and if he says ignore then this */
/* routine returns 0FFFFh. */

/* Entry:       HL = Address of unit descriptor */
/* DE = FAT entry required (0...FF8h) */
/* In FAT16 units, DE = FAT entry required (0...FFF8h) :FAT16 */
/* Returns:     DE = Value of this FAT entry, 0FFFFh if 0FF8h or above */
/* In FAT16 units, DE = Value of this FAT entry, 0FFFFh if 0FFF8h or above :FAT16 */
/* In FAT32 units the high words of both are in CLU_HI */
/* (CLU_HI) = 0FFFFh when DE is 0FFFFh for the end of the chain, in all units */
/* Corrupts:    AF,DE */
/* Preserves:   BC,HL,IX,AF',BC',DE',HL' */

	call	FIND_FAT_ENTRY	/* Locate the FAT entry */
	jr	z,no_fat_error

retry_fat_err:
	ld	(iy+IY_DSK_RW),0	/* Set flag to indicate reading */
	ld	a,E_IFAT	/* If there is an error then */
	ld	de,0xFFFF	/* report it to user as an */
	push	bc
	ld	b,d
	call	Q_NC_DISK_ERR	/* ".IFAT" error and get reply. */
	pop	bc
	jr	z,retry_fat_err	/* No point retrying. */
	jr	return_0ffffh	/* Ignore - return 0FFFFh */

/* Convert pointer to FAT entry returned by FIND_FAT_ENTRY */
/* into the value of the FAT entry. */
/* Input:  HL = address of unit descriptor */
/* DE and F from FIND_FAT_ENTRY */
/* Output: DE = Value of FAT entry */
/* Cy = 1 if it's the last cluster of the file */

Q_RDFATENTRY:
no_fat_error:
	push	hl
	inc	hl	/* UD_FLAGS = 4 */
	inc	hl
	inc	hl
	inc	hl
	bit	UF_F16,(hl)	/* (keeps the carry) */
	jr	nz,rdfat_f16
	ld	a,(de)
	ld	l,a	/* A:L := 2 bytes from the FAT */
	inc	de
	ld	a,(de)
	ld	de,0xFF7
	jr	nc,even_fat_entry
	ld	h,a
	call	HL_MUL_16	/* If its an odd numbered entry */
	ld	l,h	/* then divide by a 16. */
even_fat_entry:
	and	0xF	/* Ensure that the top nybble */
lookup_fat16:
	ld	h,a	/* is zero. */

	ex	de,hl	/* If value of entry is above */
	or	a	/* 0FF7h/0FFF7h then set returned */
	sbc	hl,de	/* value to 0FFFFh. */
	pop	hl
	ret	nc

	ld	(TMP_FAT+4),de	/* Save real cluster number for F_GETCLUS */
return_0ffffh:
	ld	de,0xFFFF
	ld	(CLU_HI),de
	ret

rdfat_f16:
	bit	UF_F12,(hl)
	ld	a,(de)
	ld	l,a
	inc	de
	ld	a,(de)
	jr	nz,rdfat_f32
	cp	0xFF
	jr	z,rdfat_f16_ff
	ld	d,a	/* Below 0FF00h: no need to compare */
	ld	e,l
	pop	hl
	or	a
	ret
rdfat_f16_ff:
	ld	de,0xFFF7
	jr	lookup_fat16

/* FAT32: the entry has 4 bytes, of which the top 4 bits are not a part of */
/* the cluster number, and never crosses a sector. */

rdfat_f32:
	ld	h,a	/* HL := low word */
	inc	de
	ld	a,(de)
	push	af
	inc	de
	ld	a,(de)
	and	0xF
	ld	d,a
	pop	af
	ld	e,a	/* DE := high word */
	ld	(CLU_HI),de
	ld	(FAT_VAL_HI),de
	ld	(TMP_FAT+4),hl
	ex	de,hl
	ld	a,h
	cp	0xF
	jr	nz,rdfat_f32_ok
	ld	a,l
	and	d
	inc	a
	jr	nz,rdfat_f32_ok
	ld	a,e	/* 0FFFFFF8h or above: the end */
	cp	0xF8
	jr	c,rdfat_f32_ok
	pop	hl
	scf
	jr	return_0ffffh
rdfat_f32_ok:
	pop	hl
	or	a
	ret

Q_CLU_TO_SEC:

/* This  is  a  simple  routine  which converts a physical cluster number and */
/* relative sector number (sector within the  cluster)  into  a  sector  number */
/* using the parameters in a unit descriptor. */

/* Entry:      HL = Address of unit descriptor */
/* DE = Physical cluster number (high word in CLU_HI on FAT32) */
/* A = Relative sector number */
/* Returns:    DE = Sector number */
/* A = Sector number (bit16-23) */
/* (SEC_HI) = Sector number (bit24-31), 0 but on FAT32 */
/* Corrupts:   AF,DE */
/* Preserves:  BC,HL,IX,AF',BC',DE',HL' */

	push	hl	/* ix = unit descriptor */
	ex	(sp),ix
	push	bc	/* save user BC */

	ld	c,a
	ld	a,(ix+UD_FLAGS)
	and	UFM_F32
	cp	UFM_F32
	jr	z,clu_to_sec_32
	xor	a
	ld	(SEC_HI),a
	ld	a,c

	ld	b,(ix+UD_CLUSTER_SHIFT)	/* Get cluster shift from */
/* unit descriptor and add */
/* one to it for the loop below. */
	ex	de,hl
	dec	hl	/* HL = cluster number - 2 */
	dec	hl
	ld	c,0
	jr	sft_cshft_loop	/* Skip "ADD HL,HL" and "RL C" first time */
cshft_loop:
	add	hl,hl	/* Double the cluster number */
	rl	c
sft_cshft_loop:
	djnz	cshft_loop	/* UD_CLUSTER_SHIFT times. */

	add	a,l	/* Add on the relative sector */
	ld	l,a	/* number. */

	ld	e,(ix+UD_FIRST_DATA_SECTOR)
	ld	d,(ix+UD_FIRST_DATA_SECTOR+1)
	add	hl,de
	ld	a,c
/* assume B=0 (set "djnz") */
	adc	a,b
	ex	de,hl

clu_to_sec_ret:
	pop	bc	/* Restore registers and return */
	ex	(sp),ix
	pop	hl
	ret

clu_to_sec_32:
	ld	a,c
	ld	hl,(CLU_HI)
	ex	de,hl	/* DE:HL = cluster number - 2 */
	ld	bc,2
	or	a
	sbc	hl,bc
	jr	nc,cts32_start
	dec	de
cts32_start:
	ld	b,(ix+UD_CLUSTER_SHIFT)
	jr	cts32_shift
cts32_loop:
	add	hl,hl
	rl	e
	rl	d
cts32_shift:
	djnz	cts32_loop

	add	a,l	/* Add on the relative sector: the */
	ld	l,a	/* bits of it are all 0 there. */
	ld	c,(ix+UD_FIRST_DATA_SECTOR)
	ld	b,(ix+UD_FIRST_DATA_SECTOR+1)
	add	hl,bc
	ex	de,hl
	ld	c,(ix+UD32_DATA_HI)
	ld	b,(ix+UD32_DATA_HI+1)
	adc	hl,bc
	ld	a,h
	ld	(SEC_HI),a
	ld	a,l
	jr	clu_to_sec_ret

Q_FAT_ASET:

	call	CLEAN_DISK	/* Ensure that disk is clean */
/* if entered here. */
Q_FAT__SET:

/* This  routine  sets a particular FAT entry to a specified value.  It copes */
/* with FAT entries which cross segment boundaries in  a  similar  way  to  the */
/* "FAT_LOOKUP"  routine.   If it is entered at "FAT_ASET" the the "CLEAN_DISK" */
/* routine is called to ensure that all copies of the FAT are being used. */

/* If  the  entry  number  to  set   is   out   of   range   (determined   by */
/* "FIND_FAT_ENTRY") then a ".IFAT" error will be reported to the user allowing */
/* him to abort or ignore.  Retry is not useful for this error so  if  he  does */
/* retry it will just give the error again. */

/* Entry:      HL = Address of unit descriptor */
/* DE = FAT entry number to update */
/* BC = New FAT entry value (-ve => 0FFFh) */
/* On FAT32 the high word of DE is in CLU_HI and the one of BC in LNK_HI */
/* Returns:    None */
/* Corrupts:   AF,BC */
/* Preserves:  DE,HL,IX,AF',BC',DE',HL' */

	call	Q_IS_F32
	jr	z,FAT_SET_32
	push	de	/* Save FAT entry number */
	push	hl	/* ix = unit descriptor */
	ex	(sp),ix
	bit	UF_F16,(ix+UD_FLAGS)
	jr	nz,not_negative	/* is FAT16 */
	ld	a,b	/* If BC is greater than 0FFFh */
	cp	0x10	/* (for example -ve) then set */
	jr	c,not_negative	/* it to 0FFFh. */
	ld	bc,0xFFF
not_negative:
	call	FIND_FAT_ENTRY	/* Find the address of the FAT */
	jr	z,no_set_err	/* entry & skip if no error. */

retry_set_err:
	ld	(iy+IY_DSK_RW),0xFF	/* Set flag to indicate writing */
	ld	a,E_IFAT	/* If the FAT entry was invalid */
	ld	de,0xFFFF	/* then report a ".IFAT" error */
	ld	b,d
	call	Q_NC_DISK_ERR	/* and return without doing */
	jr	z,retry_set_err	/* anything more if the user */
	jr	pop_de_ret	/* selects IGNORE. */

no_set_err:
	push	hl
	jr	c,odd_fat_entry
	ld	a,c	/* If in is an even FAT entry */
	ld	(de),a	/* then insert new value into */
	inc	de	/* bits 0...11 of the word at */
	ld	a,b
	bit	UF_F16,(ix+UD_FLAGS)
	jr	nz,fat_set_fat16
	ld	a,(de)	/* (DE)(DE+1). */
	and	0xF0
	or	b
fat_set_fat16:
	ld	(de),a
	jr	done_fat_entry

odd_fat_entry:
	ld	h,b
	ld	l,c	/* If it is an odd FAT entry */
	call	HL_MUL_16	/* then insert the new value */
	ld	a,(de)	/* into bits 4...15 of the word */
	and	0xF	/* at (DE)(DE+1). */
	or	l
	ld	(de),a
	inc	de
	ld	a,h
	ld	(de),a

done_fat_entry:
	call	Q_DIRT_CACHE	/* Flag the buffer as dirty. */
	bit	FF_OVR,(iy+IY_FAT_FLAGS)	/* Finished unless this is an */
	jr	z,pop_hlde_ret	/* overflow FAT entry. */

/* FAT ENTRY OVERFLOWS SECTOR BOUNDARY */

	ld	bc,BD_DATA-BD_FLAGS	/* Put the high byte of the FAT */
	add	hl,bc	/* entry in the first byte of */
	ld	(hl),a	/* the sector. */

	dec	de	/* Get low byte of FAT entry */
	ld	a,(de)	/* ready for later. */

	ld	de,(FAT_OSECT)	/* Get first sector number which */
/* was saved by FIND_FAT_ENTRY */
	push	af	/* Save low byte of FAT entry */
	call	Q_BF_FAT_SECTOR	/* Get FAT sector into a buffer */

	call	Q_DIRT_CACHE	/* Flag buffer as dirty */
	ld	bc,BD_DATA+0x200-1-BD_FLAGS	/* Point to last byte of */
	add	hl,bc	/* data aread of buffer */
	pop	af	/* and store low byte of */
	ld	(hl),a	/* FAT entry there. */

pop_hlde_ret:
	pop	hl
pop_de_ret:
	pop	ix
	pop	de
	ret

/* FAT32: the top 4 bits of the entry are kept, and the number of free */
/* clusters, if it is known, is updated. */

FAT_SET_32:
	push	de
	push	hl
	ex	(sp),ix
	call	FIND_FAT_ENTRY
	jr	nz,retry_set_err
	push	hl
	ex	de,hl	/* HL -> entry */
	ld	a,(hl)
	inc	hl
	or	(hl)
	inc	hl
	or	(hl)
	inc	hl
	ld	d,a
	ld	a,(hl)
	and	0xF
	or	d
	ld	e,a	/* E := 0 if it was free */
	ld	a,(LNK_HI+1)
	xor	(hl)
	and	0xF
	xor	(hl)
	ld	(hl),a
	dec	hl
	ld	a,(LNK_HI)
	ld	(hl),a
	dec	hl
	ld	(hl),b
	dec	hl
	ld	(hl),c
	call	Q_DIRT_CACHE

	ld	hl,(LNK_HI)
	ld	a,h
	or	l
	or	b
	or	c
	jr	z,set32_free	/* It becomes free */
	ld	a,e
	or	a
	ld	de,-1
	jr	set32_count
set32_free:
	ld	a,e
	cp	1
	sbc	a,a	/* Z if it was in use */
	ld	de,1
set32_count:
	jr	nz,pop_hlde_ret	/* The number does not change */
	ld	l,(ix+UD32_FREE)
	ld	h,(ix+UD32_FREE+1)
	ld	c,(ix+UD32_FREE+2)
	ld	b,(ix+UD32_FREE+3)
	ld	a,h
	and	l
	and	b
	and	c
	inc	a
	jr	z,pop_hlde_ret	/* Not known */
	add	hl,de
	ld	(ix+UD32_FREE),l
	ld	(ix+UD32_FREE+1),h
	ld	h,b
	ld	l,c
	ld	a,d	/* DE sign extended */
	ld	e,a
	adc	hl,de
	ld	(ix+UD32_FREE+2),l
	ld	(ix+UD32_FREE+3),h
	jr	pop_hlde_ret

Q_FNDFAT:
FIND_FAT_ENTRY:

/* This  routine  is  given a FAT entry number which it checks for validity, */
/* and then gets the appropriate FAT sector into a buffer and returns a pointer */
/* to  the  first  byte  of  the  required  FAT  entry with a flag (C or NC) to */
/* indicate if it is an odd or an even entry.  There is a complication in  that */
/* it  is  possible  for the FAT entry to go across a sector boundary.  If this */
/* occurs then the "FF_OVR" flag is set, both sectors are read, and the 2 bytes */
/* of  the  FAT entry are stored in the variable "FAT_HACK" and a pointer to it */
/* returned. */

/* If the FAT entry number is not within the cluster range of the  disk  (as */
/* defined  by  UD_CLUSTER_COUNT in the unit descriptor) then it returns with the Z-flag */
/* clear to indicate the error.  In this case the address in DE is not valid. */

/* Entry:       HL = Address of unit descriptor */
/* DE = FAT entry number required */
/* Returns:     DE = Addresss of FAT entry */
/* Z clear (NZ) => Invalid FAT entry number (DE & cy undefined) */
/* set (Z)  => No error.  (DE any carry defined) */
/* Carry clear (NC) => even entry, use bits 0...11 of (DE),(DE+1) */
/* set (C)  => odd entry, use bits 4...15 of (DE),(DE+1) */
/* * In FAT16 unit, always Carry clear (NC) and use bits 0...15 of (DE),(DE+1) */
/* Corrupts:   AF,DE */
/* Preserves:  BC,HL,IX,AF',BC',DE',HL' */

	push	ix	/* Save caller's IX, BC & HL */
	push	bc
	push	hl
	push	hl	/* IX -> unit descriptor for */
	pop	ix	/* passing to BF_SECTOR */
	res	FF_OVR,(iy+IY_FAT_FLAGS)	/* Clear sector boundary flag */
	ld	a,(ix+UD_FLAGS)
	ld	c,a
	and	UFM_F32
	cp	UFM_F32
	jp	z,find_fat32

	ld	l,(ix+UD_CLUSTER_COUNT)	/* Get cluster number from */
	ld	h,(ix+UD_CLUSTER_COUNT+1)	/* unit descriptor and check */
	xor	a	/* range. (A=0 for below) */
	sbc	hl,de	/* If out of range then jump */
	jp	c,fat_error	/* to return an error (NZ) */

	ld	h,d
	ld	l,e
	add	hl,hl	/* FAT entry * 2 */
	bit	UF_F16,c	/* (C = UD_FLAGS) */
	jr	nz,find_fat16
	xor	a
	add	hl,de	/* (FAT entry * 2 + FAT entry) / 2 */
	srl	h
	rr	l
	push	af	/* Save odd/even flag (carry) */
	push	hl	/* Save byte number */
	ld	(TMP_FAT+2),hl	/* Save also for F_GETCLUS */

	ld	e,h	/* DE := byte/512 = relative */
	rra	/* cluster number within */
	rr	e	/* the FAT. */
	ld	d,0
	ld	l,(ix+UD_RESERVED_SECTORS)
	ld	h,(ix+UD_RESERVED_SECTORS+1)	/* Add on reserved sectors to get */
	add	hl,de	/* sector number required. */
	ld	(TMP_FAT),hl	/* Save FAT sector number, needed by F_GETCLUS */
	ex	de,hl
	call	Q_BF_FAT_SECTOR	/* Get FAT sector into buffer. */

	ld	bc,BD_DATA	/* Point at data area of buffer */
	add	hl,bc
	pop	bc
	ld	a,b	/* Get byte number and add it */
	and	0x1	/* on to get address of required */
	ld	b,a	/* entry in HL. */
	add	hl,bc

	add	a,c	/* If B+C>0FFh then must be the */
	jr	nc,no_fat_hack	/* last byte of sector so there */
/* is an overflow.  Jump if not. */

	ld	a,(hl)	/* Get first byte of FAT entry */
	set	FF_OVR,(iy+IY_FAT_FLAGS)	/* Flag that it is overflow entry */
	ld	(FAT_OSECT),de	/* Record sector number and 1st */
	ld	(FAT_HACK),a	/* byte of FAT entry. */

	inc	de	/* Get next physical sector */
	call	Q_BF_FAT_SECTOR	/* into a buffer. */

	ld	bc,BD_DATA	/* Get first byte of this sector */
	add	hl,bc	/* and store it at FAT_HACK+1 */
	ld	a,(hl)	/* for user to access (high byte */
	ld	(FAT_HACK+1),a	/* of FAT entry). */
	ld	hl,FAT_HACK	/* HL -> FAT entry at FAT_HACK */

no_fat_hack:
	ex	de,hl	/* DE -> FAT entry */
	pop	af	/* Get even/odd flag back into carry */

	sbc	a,a	/* This code preserves the carry flag */
	cp	a	/* and sets the Z-flag to indicate */
	rrca	/* no error. */

fat_error:
	pop	hl	/* HL := unit descriptor address */
	pop	bc	/* Restore caller's BC */
	pop	ix	/* Restore caller's IX */
	ret

/* The entry DE of the FAT of a FAT16 volume: HL = DE * 2.  It never crosses */
/* a sector, and the sector is just the high byte of the entry number. */

find_fat16:
	ld	(TMP_FAT+2),hl	/* Save for F_GETCLUS */
	ld	h,0
	ld	l,e
	add	hl,hl	/* Offset in the sector */
	push	hl
	ld	e,d
	ld	d,0
	ld	l,(ix+UD_RESERVED_SECTORS)
	ld	h,(ix+UD_RESERVED_SECTORS+1)
	add	hl,de
	ld	(TMP_FAT),hl
	ex	de,hl
	call	Q_BF_FAT_SECTOR
	pop	bc
	add	hl,bc
	ld	bc,BD_DATA
	add	hl,bc
	ex	de,hl	/* DE -> FAT entry */
	xor	a	/* No error: Z */
	jp	fat_error

/* The entry DE and CLU_HI of the FAT of a FAT32 volume */

find_fat32:
	ld	l,(ix+UD_CLUSTER_COUNT)
	ld	h,(ix+UD_CLUSTER_COUNT+1)
	or	a
	sbc	hl,de
	ld	l,(ix+UD32_COUNT_HI)
	ld	h,(ix+UD32_COUNT_HI+1)
	ld	bc,(CLU_HI)
	sbc	hl,bc
	ld	a,1	/* Out of range: NZ */
	jr	nc,find_f32_ok
	or	a
	jp	fat_error
find_f32_ok:

	ld	a,e	/* 128 entries in a sector */
	and	127
	push	af
	sla	e	/* C:DE := entry / 128 */
	rl	d
	rl	c
	rl	b
	ld	e,d
	ld	d,c
	ld	c,b
	ld	l,(ix+UD_RESERVED_SECTORS)
	ld	h,(ix+UD_RESERVED_SECTORS+1)
	add	hl,de
	ex	de,hl
	jr	nc,find_f32_active
	inc	c
find_f32_active:
	ld	a,(ix+UD_FIRST_ROOT_DIR_SECTOR)
	and	0xF	/* The active FAT, 0 if all are */
	jr	z,find_f32_sector
	ld	b,a
find_f32_loop:
	ld	a,(ix+UD32_SECTORS_PER_FAT)
	add	a,e
	ld	e,a
	ld	a,(ix+UD32_SECTORS_PER_FAT+1)
	adc	a,d
	ld	d,a
	ld	a,(ix+UD32_SECTORS_PER_FAT+2)
	adc	a,c
	ld	c,a
	djnz	find_f32_loop
find_f32_sector:
	ld	(TMP_FAT),de	/* Save FAT sector number for F_GETCLUS */
	ld	a,c
	ld	(FAT_SEC_HI),a
	call	Q_BF_FAT32
	ld	bc,BD_DATA
	add	hl,bc
	pop	af
	add	a,a
	ld	c,a
	ld	b,0
	sla	c
	rl	b
	ld	(TMP_FAT+2),bc	/* And the offset in it */
	add	hl,bc
	ex	de,hl	/* DE -> FAT entry */
	xor	a	/* No error, even entry */
	jp	fat_error	/* (the return) */

HL_MUL_16:

/* Little routine to multiply the value in HL by 16.  The bottom nybble of  L */
/* will  be zero and the overflow from H is returned in the bottom nybble of A, */
/* with the top nybble being zero */

	xor	a
	add	hl,hl
	rla
	add	hl,hl
	rla
	add	hl,hl
	rla
	add	hl,hl
	rla
	ret

CLEAN_DISK:

/* This routine is called only by "FAT_ASET".  If the  disk  is  clean  then */
/* nothing  is  done,  otherwise  the  disk is cleaned.  This cleaning involves */
/* copying the whole FAT into the last FAT copy to make it consistent and  then */
/* updating  the  dirty disk flag on the disk and also in the UPB.  Most of the */
/* work is done by code which is shared with "DIRTY_DISK" below. */

/* Entry:       HL = Address of unit descriptor */
/* Returns:     None */
/* Corrupts:    AF */
/* Preserves:   BC,DE,HL,IX,AF',BC',HL' */

	push	hl
	ex	(sp),ix
	bit	0,(ix+UD_DIRTY_DISK_FLAG)	/* Return without doing anything */
	jr	z,CL_DIRT_RET	/* if disk is already clean. */

	xor	a	/* Jump into "DIRTY_DISK" code */
	jr	CL_DIRT_DISK	/* below to update the FATs etc. */

Q_DIRTY_DISK:

/* This routine must be called by the "DELETE"  function  before  it  starts */
/* freeing  clusters on the disk.  If the disk does not have a valid volume-id, */
/* is already dirty or has only one FAT copy  then  it  does  nothing  at  all. */
/* Otherwise  it  flushes  and invalidates all FAT sector buffers and then sets */
/* the dirty disk flag in the boot sector.  The main loop  which  goes  through */
/* each FAT sector is shared by "CLEAN_DISK" above. */

/* Entry:      HL = Address of unit descriptor */
/* Returns:    None */
/* Corrupts:   AF */
/* Preserves:  BC,DE,HL,AF',BC',DE',HL' */

/* Assumes:     BD_PHYSICAL_UNIT_NUMBER=2 */

	push	hl
	ex	(sp),ix
	bit	UF_UNDL,(ix+UD_FLAGS)	/* Don't do anyting if disk does */
	jr	z,CL_DIRT_RET	/* not support un-deleting */
	bit	0,(ix+UD_DIRTY_DISK_FLAG)	/* Also do nothing if disk is */
	jr	nz,CL_DIRT_RET	/* already dirty. */

	ld	a,1	/* New value for dirty disk flag */

CL_DIRT_DISK:
	push	bc
	push	de
	ld	b,(ix+UD_NUMBER_OF_FATS)	/* If only one copy of the FAT */
	dec	b	/* then just clear the */
	jr	z,set_dirt_flag	/* dirty disk flag. */

	ld	e,(ix+UD_RESERVED_SECTORS)	/* DE := first FAT sector */
	ld	d,(ix+UD_RESERVED_SECTORS+1)
	ld	b,(ix+UD_SECTORS_PER_FAT)	/* B := number of sectors to do */

cl_dirt_loop:
	push	bc
	push	af	/* If dirtying disk then just */
	dec	a	/* get a buffer for the FAT */
	ld	b,0	/* sector without reading and */
	jr	nz,cleaning_disk	/* skip to flush & invalidate */
/* it. */
/* assume A=0 (set "dec a" and "jr nz") */
/* A := 0 (first FAT sector bit16-22) */
	call	Q_BF_SECTOR
	jr	fat_flush

cleaning_disk:
	call	Q_BF_FAT_SECTOR	/* If cleaning disk then read */
	call	Q_BF_FLUSH	/* the FAT sector in & flush it */
	push	hl	/* if it is already dirty. */
	call	Q_DIRT_CACHE	/* Now set the dirty flag and */
	set	6,(hl)	/* it again with the "last fat */
	pop	hl	/* only" flag set, to update */
/* the last FAT copy. */

fat_flush:
	call	Q_BF_SFL	/* Flush the buffer if necessary */
	inc	hl
	inc	hl	/* Mark the sector buffer as */
	ld	(hl),0	/* invalid. */

	pop	af	/* Recover clean/dirty flag */
	pop	bc
	inc	de	/* Bump sector number */
	djnz	cl_dirt_loop	/* Loop 'til done all FAT sectors */

	ld	b,a	/* B := required dirty disk flag */
set_dirt_flag:
	ld	a,b	/* If dirty disk flag is already */
	cp	(ix+UD_DIRTY_DISK_FLAG)	/* in the correct state then */
	jr	z,dirt_flag_ok	/* return. */

	push	bc	/* Save dirty disk flag value */
	xor	a	/* Get sector 0 (boot sector) */
	ld	d,a
	ld	e,a
	ld	b,1
	call	Q_BF_SECTOR	/* into a buffer. */
	call	Q_BF_START	/* Don't want to keep this buffer */
	call	Q_DIRT_CACHE	/* Mark buffer as dirty */
	ld	de,BD_DATA-BD_FLAGS
	add	hl,de
	call	DTY_ADD
	pop	bc
	ld	(hl),b	/* Record new dirty disk flag */
	ld	(ix+UD_DIRTY_DISK_FLAG),b	/* in boot sector and UPB. */

dirt_flag_ok:
	pop	de
	pop	bc
CL_DIRT_RET:
	ex	(sp),ix	/* Restore all the registers */
	pop	hl	/* and return. */
	ret

Q_FAT_INIT:

/* This routine initialises the FAT for a new disk.  It is used when setting */
/* up  a  new  RAM  disk  and also by FORMAT.  It must be passed the FATID byte */
/* which it will put in the first FAT entry. */

/* Entry:      A = FATID byte */
/* HL = Unit descriptor pointer */
/* Returns:   None */
/* Corrupts:  AF,BC,DE */

	ld	de,0	/* Set the first FAT entry */
	ld	c,a	/* to the FATID byte, with */
	ld	b,0xFF	/* the top nybble/byte set to */
	call	Q_FAT_ASET	/* 0Fh/0FFh. */

	inc	de	/* Set the second FAT entry */
	ld	bc,0xFFFF	/* to 0FFFh/0FFFFh. */
	call	Q_FAT_ASET

init_fat_loop:
	inc	de
	ld	bc,0	/* Now loop to set each FAT */
	call	Q_FAT_ASET	/* entry to zero until we */
	push	hl	/* reach the maximum cluster */
	ld	bc,UD_CLUSTER_COUNT	/* number as specified in the */
	add	hl,bc	/* unit decriptor. */
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	sbc	hl,de
	pop	hl
	jr	nz,init_fat_loop

	ret

Q_AL_CLUSTERS:

/* This routine is called to allocate a specified number of  clusters.   The */
/* allocated clusters will be chained together in the FAT, with a 0FFFh to mark */
/* the end of the chain.  The head  of  the  chain  of  allocated  clusters  is */
/* returned  in  BC.  If insufficient free clusters can be found then none will */
/* be  allocated  and a ".DKFUL" error will be returned.  If register A is zero */
/* on entry then the newly allocated cluster will be zeroed.   It  builds  the */
/* cluster chain in the FAT with the chain head stored at FAT_CHAIN. */

/* Entry:        A = Zero cluster flag  -  0 => don't zero is. */
/* BC = Number of clusters required (<>0) */
/* HL = Address of unit descriptor */
/* Returns:      A = Error code (with Z-flag set appropriately) */
/* BC = First cluster of chain, high word in LNK_HI (0 on FAT12 and FAT16) */
/* Corrupts:    AF,BC */

	ld	(AL_FLAGS),a	/* Record zero flag */
	call	Q_IS_F32
	jr	z,AL_CLUS_32
	push	de	/* Remember caller's DE */
	ld	de,0
	ld	(LNK_HI),de

	call	_AL_CLUS

	ld	de,(FAT_CHAIN)
	jr	z,alclus_end
	ld	de,1
alclus_end:
	call	Q_ACLU_SET
	or	a	/* Because ACLU_SET corrupts F */

	pop	de
	ret

/* The same on FAT32.  The search starts after the last allocated cluster (at */
/* first, the one of the FSInfo) and goes round to cluster 2.  A cluster is */
/* marked as the end of the chain as soon as it is found. */

AL_CLUS_32:
	ld	(AL_COUNT),bc
	ld	bc,0
	ld	(AL_COUNT+2),bc

/* The entry for any number of clusters, in AL_COUNT (32 bits), with the */
/* "zero" flag in AL_FLAGS */

Q_AL_MANY_32:
	push	de
	push	hl
	ex	(sp),ix	/* IX -> unit descriptor */
	ld	c,1	/* Get the FSInfo */
	call	FSINFO_32
	ld	de,0xFFFF	/* The chain is empty */
	ld	(FAT_CHAIN),de
	ld	(CHAIN_HI),de
	ld	l,(ix+UD32_FREE)	/* Disk full if there are less free ones */
	ld	h,(ix+UD32_FREE+1)	/* (not known is FFFFFFFFh) */
	ld	bc,(AL_COUNT)
	or	a
	sbc	hl,bc
	ld	l,(ix+UD32_FREE+2)
	ld	h,(ix+UD32_FREE+3)
	ld	bc,(AL_COUNT+2)
	sbc	hl,bc
	jp	c,al32_full
	ld	l,(ix+UD32_ALLOC_HI)
	ld	h,(ix+UD32_ALLOC_HI+1)
	ld	(CLU_HI),hl
	ld	e,(ix+UD_ALLOCATION_CLUSTER)
	ld	d,(ix+UD_ALLOCATION_CLUSTER+1)
	ld	a,h
	or	l
	or	d
	jr	nz,al32_wrap
	ld	a,e	/* 0 if it starts at cluster 2 already */
	dec	a
al32_wrap:
	ld	(AL_WRAP),a

al32_loop:
	inc	de	/* Next cluster */
	ld	a,d
	or	e
	jr	nz,al32_try
	ld	hl,(CLU_HI)
	inc	hl
	ld	(CLU_HI),hl
al32_try:
	ld	l,(ix+UD_CLUSTER_COUNT)
	ld	h,(ix+UD_CLUSTER_COUNT+1)
	or	a
	sbc	hl,de
	ld	l,(ix+UD32_COUNT_HI)
	ld	h,(ix+UD32_COUNT_HI+1)
	ld	bc,(CLU_HI)
	sbc	hl,bc
	jp	c,al32_end
	push	de
	push	bc
	push	ix
	pop	hl
	call	Q_FAT_LOOKUP
	ld	hl,(CLU_HI)
	ld	a,h
	or	l
	or	d
	or	e
	pop	bc
	ld	(CLU_HI),bc
	pop	de
	jp	nz,al32_loop

	push	ix	/* GOT A FREE CLUSTER */
	pop	hl
	push	bc
	ld	bc,0xFFFF
	ld	(LNK_HI),bc
	call	Q_FAT__SET
	pop	bc
	ld	hl,(CHAIN_HI)
	ld	a,h
	and	l
	ld	hl,(FAT_CHAIN)
	and	h
	and	l
	inc	a
	jr	nz,al32_link
	ld	(FAT_CHAIN),de	/* The first one */
	ld	(CHAIN_HI),bc
	jr	al32_linked
al32_link:
	push	de
	push	bc
	ld	(LNK_HI),bc
	ld	b,d
	ld	c,e
	ld	de,(AL_PREV_HI)
	ld	(CLU_HI),de
	ld	de,(AL_PREV)
	push	ix
	pop	hl
	call	Q_FAT__SET
	pop	bc
	pop	de
	ld	(CLU_HI),bc
al32_linked:
	ld	(AL_PREV),de
	ld	(AL_PREV_HI),bc
	push	ix
	pop	hl
	ld	a,(AL_FLAGS)
	or	a
	call	nz,ZERO_DATA_CLU

	ld	hl,(AL_COUNT)
	ld	a,h
	or	l
	dec	hl
	ld	(AL_COUNT),hl
	ld	bc,(AL_COUNT+2)
	jr	nz,al32_left
	dec	bc
	ld	(AL_COUNT+2),bc
al32_left:
	ld	a,h
	or	l
	or	b
	or	c
	jp	nz,al32_loop

	ld	bc,(CLU_HI)	/* All done: the search goes on from here */
	jr	al32_done	/* (A = 0) */

al32_end:
	ld	de,1	/* End of the disk: start again, once */
	ld	bc,0
	ld	(CLU_HI),bc
	ld	hl,AL_WRAP
	ld	a,(hl)
	ld	(hl),c
	or	a
	jp	nz,al32_loop
al32_full:
	push	ix	/* DISK FULL: free what was got */
	pop	hl
	ld	de,(CHAIN_HI)
	ld	(CLU_HI),de
	ld	de,(FAT_CHAIN)
	call	Q_CLU_NEG
	call	nz,FREE_CHAIN_32
	ld	a,E_DKFUL
	jr	al32_ret

al32_done:
	ld	(ix+UD_ALLOCATION_CLUSTER),e
	ld	(ix+UD_ALLOCATION_CLUSTER+1),d
	ld	(ix+UD32_ALLOC_HI),c
	ld	(ix+UD32_ALLOC_HI+1),b
al32_ret:
	push	af
	push	ix
	pop	hl
	ld	c,2	/* Update the FSInfo */
	call	FSINFO_32
	pop	af
	ld	bc,(CHAIN_HI)
	ld	(LNK_HI),bc
	ld	bc,(FAT_CHAIN)
	ex	(sp),ix
	pop	hl
	pop	de
	or	a
	ret

_AL_CLUS:
	push	bc	/* Initialise cluster chain to */
	ld	de,0xFFFF	/* empty. */
	ld	(FAT_CHAIN),de
	push	de	/* Previous cluster -ve => first */
	call	ACLU_GET	/* Skip to start search loop */
	jr	all_clu_loop_2	/* from the stored lower free cluster number. */

all_clu_loop:
	push	bc	/* Remember cluster count */
	push	de	/* Remember previous cluster */
all_clu_loop_2:
	inc	de	/* Try next cluster number */
	push	hl
	ld	bc,UD_CLUSTER_COUNT	/* Get total number of clusters */
	add	hl,bc	/* from unit descriptor and */
	ld	a,(hl)	/* compare this with the next */
	inc	hl	/* cluster which we are about */
	ld	h,(hl)	/* to try.  If they are the */
	ld	l,a	/* same then we have got to the */
	sbc	hl,de	/* end of the disk so jump to */
	pop	hl	/* free clusters and give a */
	jr	c,disk_full	/* disk full error. */
	push	de
	call	Q_FAT_LOOKUP	/* Loop at the FAT entry for */
	ld	a,d	/* this cluster and if it is */
	or	e	/* non-zero then loop back to */
	pop	de	/* try next cluster. */
	jr	nz,all_clu_loop_2

	ld	b,d	/* GOT A FREE CLUSTER. */
	ld	c,e	/* If this is first cluster */
	pop	de	/* (DE -ve) then store its */
	push	bc	/* number as start of chain, */
	ld	a,d	/* otherwise add the cluster to */
	and	e	/* the chain by setting previous */
	inc	a	/* cluster to the value of the */
	jr	nz,not_1st_clust
	ld	(FAT_CHAIN),bc
not_1st_clust:
	call	nz,Q_FAT__SET	/* new one. */
	pop	de

	ld	a,(AL_FLAGS)	/* Zero the newly allocated */
	or	a	/* cluster if the flag was */
	call	nz,Q_ZERO_CLUSTER	/* set to force this on entry. */

	pop	bc	/* Get cluster count back and */
	dec	bc	/* decrement it to account for */
	ld	a,b	/* one more cluster read. */
	or	c
	jr	nz,all_clu_loop	/* Loop if still need more. */

	ld	bc,0xFFFF	/* Set FAT entry for last cluster */
	call	Q_FAT__SET	/* to 0FFFh/0FFFFh to mark end of chain */
	call	CLEAN_DISK	/* Ensure that disk is clean. */

	ld	bc,(FAT_CHAIN)	/* Return cluster number of */
	xor	a	/* start of chain and a zero error code. */
	ret

disk_full:
	pop	de	/* Disk full.  Free all clusters */
	pop	de	/* on the chain unless there */
	ld	de,(FAT_CHAIN)	/* are none. */
	ld	a,d
	and	e
	inc	a
	call	nz,Q_FR_CHAIN
	ld	a,E_DKFUL	/* Return with an error code. */
	or	a
	ret

Q_ZERO_CLUSTER:

/* This  routine  zeroes  all  sectors  in  a  cluster.   It  is  called  by */
/* "AL_CLUSTERS"  if  it  was required to zero a newly allocated cluster and is */
/* used for new clusters in sub-directories and also for the "write  with  zero */
/* fill"  function.  It  does  the  sectors  in reverse order so that the first */
/* sector is left in a buffer at the end of the chain, since  in  the  case  of */
/* sub-directories  it  is  going  to  be updated.  If the cluster number it is */
/* passed is zero then it will zero the root  directory.   This  is  used  when */
/* setting up the RAM disk and in FORMAT. */

/* Entry:       DE = Cluster number, 0 => root directory. */
/* HL = Address of unit descriptor */
/* Returns:     None */
/* Corrupts:    AF,BC */

	ld	a,d
	or	e
	jr	nz,ZERO_DATA_CLU
	push	hl
	ex	(sp),ix	/* IX := unit descriptor */
	push	de

	push	hl
	ld	c,(ix+UD_FIRST_ROOT_DIR_SECTOR)	/* BC := first root dir sector */
	ld	b,(ix+UD_FIRST_ROOT_DIR_SECTOR+1)
	ld	e,(ix+UD_FIRST_DATA_SECTOR)	/* DE := first data sector */
	ld	d,(ix+UD_FIRST_DATA_SECTOR+1)
	ld	h,d
	ld	l,e	/* Number of root directory */
	sbc	hl,bc	/* sectors is the difference */
	ld	c,0	/* C := last root dir sector (bit16-22) */
	ld	b,l	/* B := sector count */
	dec	b
	dec	de
	pop	hl
	jr	now_zero_clu

/* The entry for a cluster which is not 0 (on FAT32 DE = 0 can be 10000h) */

ZERO_DATA_CLU:
	push	hl
	ex	(sp),ix
	push	de
	ld	a,(ix+UD_CLUSTER_MASK)	/* Get number of sectors per */
/* cluster - 1 from unit */
/* descriptor. */
	call	Q_CLU_TO_SEC	/* Find sector number of last */
/* sector in cluster. */
	ld	c,a	/* C := last root dir sector. (bit16-22) */
	ld	b,(ix+UD_CLUSTER_MASK)	/* B := sector count */

now_zero_clu:
	inc	b

init_dclu_loop:
	push	bc
	jr	nz,not_bf_start
	call	Q_BF_START	/* Put last sector on start of */
not_bf_start:
	ld	b,0	/* chain and get buffer for */
/* next one. */
	ld	a,c	/* A := last root dir sector (bit16-22) */
	call	Q_BF_SECTOR
	push	hl
	ld	bc,BD_DATA
	add	hl,bc
/* assume B=0 (BD_DATA < 256) */
	ld	c,b	/* Loop to write 512 zeroes into */
zero_dsec_loop:
	ld	(hl),c	/* the data area of buffer */
	inc	hl
	ld	(hl),c
	inc	hl
	djnz	zero_dsec_loop

	call	Q_DIRT_CACHE	/* Flag buffer as dirty */

	pop	hl	/* HL -> this buffer descriptor */
	pop	bc
	ld	a,d	/* Adjust sector number */
	or	e
	dec	de
	jr	nz,zero_no_borrow
	ld	a,c
	or	a
	dec	c
	jr	nz,zero_no_borrow
	ld	a,(SEC_HI)
	dec	a
	ld	(SEC_HI),a
zero_no_borrow:
	xor	a	/* Ensure Z-flag set for loop */
	djnz	init_dclu_loop	/* Loop 'til done all sectors */

	pop	de	/* Restore DE (cluster number) */
	ex	(sp),ix	/* Restore IX */
	pop	hl	/* Restore HL -> unit descriptor */
	ret

Q_FR_CHAIN:

/* This  routine frees all clusters in a chain, by setting the FAT entry for */
/* each one to zero.  The chain is terminated by a FAT entry which  is  -ve  or */
/* zero. */

/* Entry:       DE = First cluster number in chain */
/* HL = Address of unit descriptor */
/* Returns:     None */
/* Corrupts:    AF,BC,DE */

	call	Q_IS_F32
	jr	z,FR_CHAIN_32

/* We'll use FAT_CHAIN to temporarliy store the number of the */
/* lowest cluster number freed. */

	call	free_chain_lp

/* Update UD_ALLOCATION_CLUSTER to the number of the lowest cluster that has been */
/* freed -1, but only if the new value would be smaller than the */
/* current value. This is to ensure that UD_ALLOCATION_CLUSTER is always either 1 */
/* or the lower free cluster number available -1. */

	push	hl	/* Preserve address of unit descriptor */
	call	ACLU_GET	/* DE = current value of UD_ALLOCATION_CLUSTER */
	ld	hl,(FAT_CHAIN)	/* HL = Lowest cluster number freed (new value+1) */
	ex	de,hl	/* HL = current value, DE = new value+1 */
	dec	de	/* DE = new value */
	or	a
	sbc	hl,de	/* HL = current value - new value, Cy=1 if new > current */
	pop	hl	/* Restore address of unit descriptor */
	ret	c
	ld	de,(FAT_CHAIN)
	dec	de
	jp	Q_ACLU_SET

FR_CHAIN_32:
	ld	c,3	/* Get the FSInfo */
	call	FSINFO_32
	ld	a,0xFF	/* The FCB may be of this file */
	ld	(FCB_UNIT),a
	call	FREE_CHAIN_32
	ld	c,2	/* Update the FSInfo */
FSINFO_32:
	push	de
	push	ix
	ld	ix,FREE32	/* In bank 4 */
	call	Q_CALL4_PRESERVE_ALT
	pop	ix
	pop	de
	ret

FREE_CHAIN_32:
	push	de
	ld	bc,(CLU_HI)
	push	bc
	call	Q_FAT_LOOKUP
	ld	(AL_PREV),de
	ld	de,(CLU_HI)
	ld	(AL_PREV_HI),de
	pop	bc
	ld	(CLU_HI),bc
	pop	de
	ld	bc,0
	ld	(LNK_HI),bc
	call	Q_FAT__SET
	ld	de,(AL_PREV_HI)
	ld	(CLU_HI),de
	ld	a,d
	or	e
	ld	de,(AL_PREV)
	or	d
	or	e
	ret	z
	call	Q_CLU_NEG
	jr	nz,FREE_CHAIN_32
	ret

frchlp3:
	push	hl	/* Preserve address of unit descriptor */
	ld	hl,(FAT_CHAIN)
	or	a
	sbc	hl,de	/* HL = last cluster freed - cluster to free */
	pop	hl	/* Restore address of unit descriptor */
	jr	c,frchlp2	/* Cy = 1 means last cluster freed < cluster to free */
free_chain_lp:
	ld	(FAT_CHAIN),de
frchlp2:
	push	de	/* Save cluster number */
	call	Q_FAT_LOOKUP	/* Get the next cluster number in the chain */
	ex	de,hl	/* HL = next cluster number, DE = unit descriptor */
	ex	(sp),hl	/* HL = saved cluster number, (SP) = next cluster number */
	ex	de,hl	/* HL = unit descriptor, DE = saved cluster number */
	ld	bc,0	/* Set FAT entry for this cluster to 0 to free it */
	call	Q_FAT__SET
	pop	de	/* Get next cluster number */
	ld	a,d	/* back and return if it is */
	or	e	/* zero or -ve (end of chain). */
	ret	z
	ld	a,d
	and	e
	inc	a
	jr	nz,frchlp3	/* Loop if not end of chain. */
	ret

/* This routine returns the address of the dirty disk flag */
/* into a disk sector stored in memory. */
/* It assumes that the sector is either a stndard boot sector */
/* or a MSX-DOS 2.20 boot sector. */

/* Input:  HL = Base address of sector. */
/* Output: HL = Address of dirty disk flag. */
/* Z = 1 if standard sector, 0 if DOS 2.20 sector. */
/* Corrupts: AF */

DTY_ADD:
	push	bc
	ld	bc,UPB_EXTENDED_SIGNATURE
	add	hl,bc
	pop	bc
	ld	a,(hl)
	and	0x28	/* Check the presence of */
	cp	0x28	/* the EBS signature */
	ret	nz
	dec	hl
	ret

Q_ACLU_SET:

/* Sets the UD_ALLOCATION_CLUSTER field of a unit descriptor. */

/* Entry:   DE = Value to set */
/* HL = Address of unit descriptor */
/* Returns:     None */
/* Corrupts:    F */

	push	hl
	push	de
	ld	de,UD_ALLOCATION_CLUSTER
	add	hl,de
	pop	de
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	hl
	ret

/* Gets the UD_ALLOCATION_CLUSTER field of a unit descriptor. */

/* Entry:   HL = Address of unit descriptor */
/* Returns: DE = Value */
/* Corrupts:    F */

ACLU_GET:
	push	hl
	ld	de,UD_ALLOCATION_CLUSTER
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	pop	hl
	ret
__endasm;
