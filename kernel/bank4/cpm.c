#include "kernel.h"

__asm
	.globl	Q_F_FOPEN, Q_F_FCLOSE, Q_F_SFIRST, Q_F_SNEXT, Q_F_RDSEQ, Q_F_WRSEQ
	.globl	Q_F_FMAKE, Q_F_FDEL, Q_F_FREN, Q_F_RDRND, Q_F_WRRND, Q_F_WRZER
	.globl	Q_F_FSIZE, Q_F_SETRND, Q_F_RDBLK, Q_F_WRBLK
	.text
/* RAMMOD		;Removed since now this code is ran from bank 4 of ROM */

/* This file contains the CP/M compatible disc functions, ie they work */
/* externally using FCBs rather than FIBs and FABs.  Internally, however, it */
/* is necessary for them to use FIBs and FABs and then call the main MSX-DOS */
/* routines.   They  therefore extract form the FCBs passed to them, all the */
/* information that is necessary to set up skeleton FIBs and  FABs.   Having */
/* done any operation, any results are placed back in the FCBs. */
/* The FCBs are not exactly the same as CP/Ms but they are compatible. */
/* The internal bytes in them, and the block bytes, are  used to  store  any */
/* internal information needed about cluster numbers, and various flag bits. */

/* EQUs for the new flag bits in CP/M FCBs. */

CP_EOF = 4
CP_DEV = 5
CP_RO = 6
CP_MOD = 7

Q_F_FOPEN:

/* This is the CP/M "open file" function.   It  does  its  own  internal */
/* search  for a file (using routine "S_F_F") and then does an "open file" call */
/* to MSX-DOS.  The user's CP/M FCB is then set up from the  opened  FAB.   The */
/* high  byte  of the extent field in the user's FCB is zeroed (along with byte */
/* S1) and the record count byte is set  up  appropriately  for  the  specified */
/* extent. */

/* Entry:        DE -> FCB. */

	ld	(iy+IY_SE_FLAGS),SEM_SR	/* OPEN searches, doesn't CREATE. */
	ld	a,ATM_HID	/* Find hidden files as well. */
	ld	c,1	/* Do append if necessary. */
OPEN_ENTRY:
	call	M_F_F	/* Locate the file and moan */
	jr	nz,RET_ERR	/* if couldn't find it. */

/* On returning, IX -> FIB. */
/* HL -> unit descriptor. */
/* DE -> directory entry. */

	xor	a	/* Access flags. */
	push	de	/* Directory entry address. */
	call	K_OPEN_FAB	/* The FIB will become a FAB. */

	pop	de	/* Directory entry address. */
	ld	hl,(FCB_ADR)	/* Reset the FCB with results. */
	push	hl
	ld	a,(APPEND_FLAG)	/* If this was an append, then */
	or	a	/* set up drive in the FCB, so */
	jr	z,NOT_APPEND	/* reads/writes will work. */
	ld	a,(FIB_1+FAB_DRIVE_NUMBER)	/* Drive in FAB. */
	ld	(hl),a
NOT_APPEND:
	call	SAVE_FNAME	/* Copy the filename across. */
	inc	hl	/* HL returned pointing to low */
	ld	a,(de)	/* byte of extent, whilst DE */
	ld	(hl),a	/* points to attr of dir entry. */
	inc	hl	/* Put attributes byte into s1, */
/* for MSX-DOS compatibility. */
	ld	(hl),0	/* Zero high byte of extent. */
	pop	ix	/* -> FCB. */
	call	SAVE_FAB	/* Update FCB from the FAB. */
	xor	a	/* As open, point to record zero. */
	call	SET_EXT_REC	/* Set up file pointer, simply in */
	call	SET_REC_COUNT	/* order to calculate extent no. */
	ld	a,(FIB_1+FAB_DRIVE_NUMBER)	/* Flush any dirty buffers for */
	call	K_FL_LOG	/* this drive.  [HF] */

RET_NO_ERR:
	xor	a	/* Successful. */
	ld	l,a
	ld	h,a
	ret	/* Finally finished. */

RET_ERR:
	ld	hl,0xFF	/* L=0FFh => error. */
	ret	/* With actual error in A. */

Q_F_FCLOSE:

/* The CLOSE FILE function basically calls ENSURE_FAB which will  update */
/* the  disc  if necessary.  It also calls "FL_LOG" to make sure that any dirty */
/* buffers are flushed to disk. */

	call	GET_FAB	/* Setup FAB from CP/M FCB. */

	jr	nz,RET_ERR

	ld	de,(FCB_ADR)
	call	GET_FNAME	/* Need filename field for close. */
	call	K_ENSURE_FAB	/* Update directory entry if */
	or	a	/* required. */
	jr	nz,RET_ERR
	ld	a,(ix+FAB_DRIVE_NUMBER)	/* Flush any dirty buffers for */
	call	K_FL_LOG	/* this drive. */
	jr	RET_NO_ERR

/* Here are the SEARCH FOR FIRST and  SEARCH  FOR  NEXT  functions.   In */
/* principle they are  very simple.   Search for first just calls "S_F_F" which */
/* actually looks for a file.   Having found a file the FAB is then copied into */
/* "SRCH_FIB" ready for a search for next call, and the located directory entry */
/* copied to the user's DMA address. */

/* SEARCH FOR NEXT simply copies the FIB at "FIB_1" back to the main FIB */
/* ("FIB_1") and then calls the routine "S_F_N".   When it has found a file */
/* it behaves exactly like search for first. */

/* There  is  a  complication in that the extent number and record count */
/* fields in the located directory entry must be set up according to the extent */
/* number in the original user's FCB.  This  extent  number  is  remembered  in */
/* "SFN_EX"  and  used after a file has been found.  If the requested extent is */
/* beyond the end of the file then this file is ignored and  another  match  is */
/* searched for. */

/* Entry:        DE -> FCB. */

Q_F_SFIRST:

	ld	hl,FCB_EXTENT_LOW
	add	hl,de	/* -> low extent byte. */
	ld	a,(hl)	/* Remember search extent for */
	ld	(SFN_EX),a	/* future search for next calls. */

	ld	(iy+IY_SE_FLAGS),SEM_SR	/* Search rather than create. */

	ld	a,(de)	/* If MSB of drive number is set */
	add	a,a	/* search for directory + normal */
	sbc	a,a	/* files.  [HF] */
	and	ATM_DIR
	ld	c,0	/* Don't follow append path. */

	call	S_F_F	/* Set up FIB, and find file. */
	jr	nz,RET_ERR	/* Error if not found. */

	jr	GOT_SEARCH

Q_F_SNEXT:

SNEXT2:
	ld	de,FIB_1	/* Get information about file */
	ld	hl,SRCH_FIB	/* to search for. */
	ld	bc,FIB_DESC_SIZE
	ld	a,(hl)	/* Check to see if a previous */
	cp	0xFF	/* S_F_F has really been done */
	ld	a,E_NOFIL	/* by seeing if the FCB that */
	jr	nz,RET_ERR	/* would have been stored is */
	ldir	/* legal. */

	call	S_F_N
	jr	nz,RET_ERR

GOT_SEARCH:
	push	de	/* Address of directory entry. */
	ld	hl,FIB_1	/* Copy search FIB into an */
	ld	de,SRCH_FIB	/* internal buffer search */
	ld	bc,FIB_DESC_SIZE	/* for next search for */
	ldir	/* next. */
	pop	de	/* Address of directory entry. */

	ld	hl,TEMP_FCB	/* Create a temporary version */
	ld	a,(FIB_1+FIB_DRIVE_NUMBER)	/* as DTA will be in another */
	ld	(hl),a	/* page, so copy later. */
	call	SAVE_FNAME	/* Save filename entry there. */

	ld	a,(SFN_EX)	/* Set extent byte in FCB. */
	ld	(hl),a	/* HL -> low byte of extent on */
	inc	hl	/* return from SAVE_FNAME. */

	ld	a,(de)	/* Make s1 byte = attributes, for */
	ld	(hl),a	/* MSX-DOS compatibility. */
	inc	hl
	inc	de	/* Increment directory pointer */
	inc	de	/* as well, for LDIR later. */

	ld	(hl),0	/* Zero high byte of extent */
	inc	hl	/* in CPM_FCB. */
	inc	de

	ex	de,hl
	ld	bc,33-(12+3)	/* Copy rest of directory entry */
	ldir	/* into the CP/M FCB. */

	ld	ix,TEMP_FCB	/* -> FCB. */
	xor	a	/* Set file pointer in FAB to the */
	call	SET_EXT_REC	/* start of extent, so we can */
	call	SET_REC_COUNT	/* set the record count in the */
	jr	c,SNEXT2	/* CP/M FCB and loop to search */
/* again if extent doesn't exist */

	ld	hl,TEMP_FCB	/* Copy the 33 byte unopened FCB */
	ld	de,(DTA_ADDR)	/* to the user's DMA address in */
	ld	bc,33	/* in the TPA. */
	ld	a,RFM_RD	/* Set read flag, clear paging */
	call	K_SEG_LDIR	/* mode flag & do the copy. */

	jp	RET_NO_ERR	/* Return with no error code. */

Q_F_RDSEQ:

/* The READ SEQUENTIAL function call is more complicated than you  might */
/* expect  because  of  the  file  buffering  which is done and because partial */
/* sectors have to be padded out with zeros. */

	call	GET_FAB	/* Set up FAB w/o filename. */

	jr	nz,RD_ERR

	ld	ix,(FCB_ADR)
	call	SET_RAND_REC	/* Set random record field of */
/* CP/M FCB & file pointer of */
/* FAB. */

	ld	a,(FIB_1+FAB_MODE)	/* If not a device, then we must */
	bit	MD_DEV,a	/* check our internal buffer */
	jr	z,CHK_BUF	/* first. */

	ld	bc,128	/* If it is a device, then we */
	ld	de,(DTA_ADDR)	/* must read directly, to avoid */
	ld	ix,FIB_1	/* identification problems. */
	xor	a	/* TPA Paging mode */
	call	K_RD_FAB
	jr	nz,RD_ERR
	ld	ix,(FCB_ADR)
	jr	DONE_RDSQ

CHK_BUF:
	call	BUFFER_SECTOR	/* If sector is in buffer then */
	jr	z,GOT_BUF_REC	/* jump with its address. */

	call	READ_BUFFER	/* Read a buffer full and moan */
	jr	nz,RD_ERR	/* if end of file. */

	ld	hl,CPM_BUFF	/* Point to first sector in buff */
GOT_BUF_REC:
	call	LDIR_FROM_BUFF	/* Copy 128 bytes from buffer */

DONE_RDSQ:
	call	INC_CURR_RECORD	/* Adjust record/extent numbers */
	call	SAVE_FAB	/* Copy stuff back to CP/M FCB */
	jp	RET_NO_ERR

RD_ERR:
	ld	hl,0001	/* Read error. */
	ret	/* With real error in A. */

Q_F_WRSEQ:

/* The WRITE sequential function is fairly simple.  It calls "PURGE"  to */
/* invalidate  any data in the file buffer if it corresponds to this file. */

	call	GET_FAB	/* Set up FAB w/o filename. */

	jr	nz,RD_ERR

	ld	ix,(FCB_ADR)
	call	SET_RAND_REC	/* Set file pointer in FAB and */
/* random rec. in CP/M FCB. */

	call	PURGE_BUF	/* Throw away buffered data */
/* if it is for this file. */

	ld	ix,FIB_1	/* -> FAB. */
	ld	bc,128	/* Write 128 bytes. */
	ld	de,(DTA_ADDR)
	xor	a	/* Set up TPA paging mode. */
	call	K_WR_FAB
	jr	nz,RD_ERR

	ld	ix,(FCB_ADR)
	call	INC_CURR_RECORD	/* Increment current record */
	call	SAVE_FAB	/* Save stuff back in CP/M FCB */

	ld	a,(ix+FCB_CURRENT_RECORD)	/* A := current record */
	ld	hl,(FCB_ADR)	/* HL -> record count */
	ld	bc,FCB_RECORD_COUNT
	add	hl,bc
	cp	(hl)	/* If current record is bigger */
	jr	c,REC_COUNT_OK	/* than record count then */
	ld	(hl),a	/* update record count byte. */
REC_COUNT_OK:
	jp	RET_NO_ERR	/* Successful */

Q_F_FMAKE:

/* This is the CREATE FILE function call.  If the extent number  in  the */
/* FCB  is  non-zero  then it first attempts to open that extent of an existing */
/* file by calling "F_FOPEN".  This is for compatibility with CP/M 1.4.  If the */
/* extent  is zero or if the file did not exist then a new file is created by a */
/* call to the find function with the search flags set accordingly.  This means */
/* that all this routine has to do in that case is to set up the  variable  and */
/* then jump to OPEN. */

/* Entry:     DE -> FCB. */

	ld	hl,FCB_EXTENT_LOW
	add	hl,de	/* -> low byte of extent. */
	ld	a,(hl)	/* If extent number is non-zero */
	or	a	/* then try to open an existing */
	jr	z,NEW_CREATE	/* file and return with no */
	call	Q_F_FOPEN	/* error if it was opened OK. */
	or	a
	jp	z,RET_NO_ERR

NEW_CREATE:
	ld	(iy+IY_SE_FLAGS),0	/* Extent is zero or file does */
	xor	a	/* not exist, so do create, by */
	ld	c,a	/* making the search flag zero */
	jp	OPEN_ENTRY	/* and then calling OPEN. */
/* A = file attributes. */

Q_F_FDEL:

/* The DELETE function is fairly straightforward.   It sets calls  S_F_F */
/* which  will  set  up  a FIB and find a matching file.   It will then try and */
/* delete this file.  Having done this, a call to S_F_N is  done  to  find  any */
/* more  matches,  and  they  are deleted also.   It does not attempt to delete */
/* read only, system, or hidden files. */
/* If any file was deleted succesfully, then this routine will not return */
/* with an error. */

/* Entry:   DE -> FCB. */

	ld	bc,0xFF	/* Store result on stack. */
	push	bc	/* Save on stack throughout. */
	ld	(iy+IY_BUF_UNIT),c	/* Flag no file deleted yet */
/* Invalidate buffer just in case */

	ld	(iy+IY_SE_FLAGS),SEM_SR	/* Search rather than create. */
	xor	a	/* Don't delete hidden files. */
	ld	c,a	/* Don't follow append path. */
	call	M_F_F	/* Get FIB at FIB_1, find first, */
	jr	START_DELETE	/* and process it. */

DELETE_LOOP_OK:
	pop	bc	/* Flag that a file has been */
	ld	c,0	/* deleted sucessfully. */
	push	bc

DELETE_LOOP:
	call	M_F_N	/* Find next file and stop */
START_DELETE:
	jr	nz,DELETE_ERR	/* if not found */
	bit	AT_RO,(ix+FIB_ATTRIBUTES)	/* Don't delete read only files. */
	jr	nz,DELETE_LOOP
	ld	a,1	/* Make disc dirty. */
	call	K_DEL_FIB	/* Actually do the delete.  The */
	or	a	/* registers will have come */
	jr	z,DELETE_LOOP_OK	/* back from the search function */
/* already set up for this. */
	jr	DELETE_ERR

Q_F_FREN:

/* The RENAME function is very similar to the DELETE function above. The */
/* main  loop  is  identical except for not checking for read only files. Every */
/* time that a file is found for renaming, a call to REN_FIB is done which will */
/* actually do the renaming.  No error will be returned as long as at least one */
/* file has been successfully renamed. */

/* Entry:        DE -> FCB. */

	ld	bc,0xFF	/* Flag no file renamed yet */
	push	bc	/* Stored on stack throughout. */
	push	de	/* FCB address. */

	ld	ix,FIB_1	/* In order to squash the file */
	ld	(ix+FIB_SEARCH_ATTRIBUTES),0	/* name, need to set up search */
	ld	hl,17	/* attributes => not volume. */
	add	hl,de	/* Point to renamed version. */
	ld	de,TEMP_FCB	/* Some spare memory where we */
	ex	de,hl	/* store the ASCIIZ version of */
	ld	a,(de)	/* the new filename. */
	call	K_SQ_NAME

	pop	de	/* -> FCB. */
	xor	a	/* Don't find hidden files. */
	ld	c,a	/* Don't follow append path. */
	call	M_F_F	/* Try to find first file */

	jr	START_RENAME	/* Jump to do first rename */

RENAME_LOOP_OK:
	pop	bc	/* Flag that a file has been */
	ld	c,0	/* renamed sucessfully. */
	push	bc
RENAME_LOOP:
	call	M_F_N	/* Find next file and stop */
START_RENAME:
	jr	nz,RENAME_ERR	/* if not found */

	ld	bc,TEMP_FCB	/* -> ASCIIZ new filename. */
	call	K_REN_FIB	/* Registers set up in search. */
	or	a
	jr	z,RENAME_LOOP_OK

DELETE_ERR:
RENAME_ERR:
	ld	b,a	/* Save any error code. */

	ld	a,(FIB_1+FAB_DRIVE_NUMBER)	/* Flush any dirty buffers for */
	call	K_FL_LOG	/* this drive.  [HF] */

	pop	hl	/* Return HL=FFh if no files */
	ld	a,l	/* deleted and HL=0 otherwise. */
	or	a	/* If the error in A was the */
	ret	z	/* expected file not found, then */
	ld	a,b	/* we must return A=0, otherwise */
	ret	/* return the real error code. */

/* This section does the random read, write and  write  with  zero  fill */
/* functions. */

/* Entry:        DE -> FCB. */

Q_F_RDRND:

	ld	a,RFM_RD	/* Signify doing a read function. */
	call	TRANSFER_RAND	/* Set up FAB and do read. */
	jr	nz,RAND_ERR

	ld	a,c	/* Number read. */
	neg
	and	0x7F	/* Test how much was read and */
	ld	c,a	/* if less than 128 bytes, pad */

	ld	a,0	/* PAD_SECTOR wants this.  [HF] */

	call	nz,PAD_SECTOR	/* it out in the user's TPA. */
	jr	RANDOM_RET

Q_F_WRRND:

	xor	a	/* Signify function "write" or */
	.db	0x21	/* "write with zero fill" and */
/* call routine to set up FAB */
/* and  do  the transfer from */
Q_F_WRZER:	/* TPA. */

	ld	a,RFM_ZF	/* Signify zero write. */
	call	TRANSFER_RAND
	jr	nz,RAND_ERR	/* Jump if error. */

RANDOM_RET:
	ld	ix,(FCB_ADR)
	call	SET_REC_COUNT	/* Set up record count byte. */
	call	SAVE_FAB	/* Save stuff back in CP/M FCB. */
	jp	RET_NO_ERR

RAND_ERR:
	ld	hl,0001	/* If error from read or write */
	ret	/* then return HL=0001h and */
/* error code in A. */

Q_F_FSIZE:

/* This function searches for the first match with the filename  in  the */
/* FCB,  as in OPEN, and then rounds the size of the file up to the nearest 128 */
/* bytes, and detremines the number of records.  The three byte  random  record */
/* field of the FCB is set to the number of records, so it is the number of the */
/* first record which doesn't exist.  The fourth  byte  of  the  random  record */
/* field is not altered. */

/* Entry:        DE -> FCB. */

	ld	(iy+IY_SE_FLAGS),SEM_SR	/* Search rather than create. */
	ld	a,ATM_HID	/* Find normal + hidden files. */
	ld	c,0	/* Don't follow append path. */
	call	S_F_F	/* Look for a matching file */
	jp	nz,RET_ERR	/* Error if no match */

	ld	c,(ix+FIB_FILE_SIZE)	/* Get file size into */
	ld	b,(ix+FIB_FILE_SIZE+1)	/* DE:BC */
	ld	e,(ix+FIB_FILE_SIZE+2)
	ld	d,(ix+FIB_FILE_SIZE+3)

	xor	a	/* Round file size up to nearest */
	ld	h,a	/* whole 128 byte sector to */
	sub	c	/* ensure that any partial */
	and	127	/* sector gets counted. */
	ld	l,a
	add	hl,bc	/* Correct low word of size */
	jr	nc,NO_SIZE_CARRY
	inc	de	/* Carry into high byte of size */
NO_SIZE_CARRY:

	add	hl,hl	/* Multiply file size by two to */
	ld	a,h	/* give total number of 128 byte */
	ex	de,hl	/* sectors in the top three */
	adc	hl,hl	/* bytes (HL:A) */

	ld	ix,(FCB_ADR)
	ld	(ix+FCB_RANDOM_RECORD),a	/* Record number of records in */
	ld	(ix+FCB_RANDOM_RECORD+1),l	/* the random record of FCB. */
	ld	(ix+FCB_RANDOM_RECORD+2),h

	jp	RET_NO_ERR

Q_F_SETRND:

/* This routine simply sets the random record field in the user's FCB to */
/* the  value  calculated  from the current record and extent numbers.  This is */
/* done by calling SET_RAND_REC, which will also set up  the  file  pointer  in */
/* FIB_1, although this will never actually be set up as a FIB or FAB. */

/* Entry:        DE -> FCB. */

	push	de	/* Put FCB address into IX. */
	pop	ix
	call	SET_RAND_REC	/* Set random record in CP/M FCB */
/* (Also sets file pointer in */
/* the FAB.) */
	jp	RET_NO_ERR

GET_FAB:

/* This routine is called immediately on entry to some functions which  are */
/* passed an FCB pointer in register DE.  It is passed the address of the FCB, */
/* in register DE, and will create a FAB at FIB_1 from it.  It does not create */
/* the filename part, as this needs to call quite a complicated routine and is */
/* not needed by all functions. */

/* Entry:     DE -> User's FCB anywhere in the TPA */
/* Returns:   IX -> FIB_1 */
/* (FCB_ADR) -> The FCB. */
/* Corrupts:  AF,BC,DE,HL,IX */

	ex	de,hl
	ld	(FCB_ADR),hl	/* Remember user's FCB address. */

	ld	ix,FIB_1	/* Where to create a FAB. */
	ld	(ix+FAB_ID_BYTE),0xFF
	ld	a,(hl)	/* Drive in CP/M FCB. */

	and	0xF	/* Ignore user code.  [HF] */

	ld	(ix+FAB_DRIVE_NUMBER),a
	ld	bc,FCB_S1	/* restore FAB_ATTRIBUTES and FAB_ACCESS_MODE */
	add	hl,bc
	ld	a,(hl)
	bit	AT_RES,a
/* assume B=0 (FCB_S1 < 256) */
	jr	z,NOT_MOD2
	ld	b,ACM_MOD
NOT_MOD2:
	ld	(ix+FAB_ACCESS_MODE),b
	ld	(ix+FAB_ATTRIBUTES),a
	and	ATM_DEV	/* restore FAB_MODE */
	jr	z,NOT_DEV2
	ld	a,MDM_DEV+MDM_CPM+MDM_ASC
NOT_DEV2:
	ld	(ix+FAB_MODE),a
	ld	de,FIB_1+FAB_FILE_SIZE	/* Copy size field. */
	ld	bc,FCB_FILE_SIZE-FCB_S1
	add	hl,bc	/* Point to the FCB size field. */
/* assume B=0 (FCB_FILE_SIZE-FCB_S1 < 256) */
	ld	c,4
	ldir
	ld	de,FIB_1+FAB_VOLUME_ID	/* Now the volume id. */
/* assume B=0 (set "ldir") */
	ld	c,4
	ldir
	ld	de,FIB_1+FAB_FIRST_DIR_CLUSTER	/* Now the cluster bytes. */
/* assume B=0 (set "ldir") */
	ld	c,8
	ldir

	call	GET_FAB_HI

	xor	a
	bit	MD_DEV,(ix+FAB_MODE)	/* If this seems to be device FCB */
	ret	z	/* error if device handler */
	ld	l,(ix+FAB_VOLUME_ID)	/* address does not match with */
	ld	h,(ix+FAB_VOLUME_ID+1)	/* itself extracted from */
	ld	e,(hl)	/* device descriptor address. */
	inc	hl
	ld	d,(hl)
	ld	l,(ix+FAB_VOLUME_ID+2)
	ld	h,(ix+FAB_VOLUME_ID+3)
	sbc	hl,de
	ret	z
	ld	a,E_IFCB

	ret

/* On FAT32 a cluster has two words, and there is no room in the FCB for all */
/* of them: */

/* bytes 24,25  first directory cluster, low word */
/* 26..29       first physical cluster */
/* 30,31        first directory cluster, high word */

/* The last accessed cluster is kept in the kernel only for the last FCB used */
/* (FCB_UNIT, FCB_FIRST, FCB_PHYS and FCB_LOG); for another one the search */
/* starts at the beginning of the file. */

/* Does the FAB at FIB_1 belong to a file of a FAT32 volume? */
/* Returns:   Z => yes, and C = physical unit */
/* Corrupts:  AF,BC,DE,HL */

FAB_IS_F32:
	ld	a,(FIB_1+FAB_MODE)
	and	MDM_DEV
	ret	nz
	ld	a,(FIB_1+FAB_DRIVE_NUMBER)
	call	K_LG_TO_PHYS
	ld	c,a
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	a,d
	or	e
	jr	z,FAB_NOT_F32
	ex	de,hl
	jp	K_IS_F32
FAB_NOT_F32:
	inc	a
	ret

/* GET_FAB: the high words of the FAB at FIB_1, whose low words are the ones */
/* of the FCB */

GET_FAB_HI:
	ld	hl,0xFFFF	/* FAT12 and FAT16: of the root */
	ld	(FIB_1+FAB_FIRST_DIR_HI),hl	/* directory, if it is it */
	inc	hl
	ld	(FIB_1+FAB_FIRST_PHYS_HI),hl
	call	FAB_IS_F32
	ret	nz

	ld	hl,(FIB_1+FAB_LAST_ACCESSED_LOGICAL_CLUSTER)
	ld	(FIB_1+FAB_FIRST_DIR_HI),hl
	ld	hl,(FIB_1+FAB_LAST_ACCESSED_PHYSICAL_CLUSTER)
	ld	(FIB_1+FAB_FIRST_PHYS_HI),hl
	ld	a,(FCB_UNIT)	/* Is it the last FCB used? */
	cp	c
	jr	nz,GET_FAB_FIRST
	ld	de,(FCB_FIRST+2)
	or	a
	sbc	hl,de
	jr	nz,GET_FAB_FIRST
	ld	hl,(FIB_1+FAB_FIRST_PHYSICAL_CLUSTER)
	ld	de,(FCB_FIRST)
	sbc	hl,de
	jr	nz,GET_FAB_FIRST
	ld	hl,(FCB_PHYS)
	ld	(FIB_1+FAB_LAST_ACCESSED_PHYSICAL_CLUSTER),hl
	ld	hl,(FCB_PHYS+2)
	ld	(FIB_1+FAB_LAST_PHYS_HI),hl
	ld	hl,(FCB_LOG)
	ld	de,(FCB_LOG+2)
	jr	GET_FAB_LOG
GET_FAB_FIRST:
	ld	hl,(FIB_1+FAB_FIRST_PHYSICAL_CLUSTER)
	ld	(FIB_1+FAB_LAST_ACCESSED_PHYSICAL_CLUSTER),hl
	ld	hl,(FIB_1+FAB_FIRST_PHYS_HI)
	ld	(FIB_1+FAB_LAST_PHYS_HI),hl
	ld	hl,0
	ld	d,h
	ld	e,l
GET_FAB_LOG:
	ld	(FIB_1+FAB_LAST_ACCESSED_LOGICAL_CLUSTER),hl
	ld	(FIB_1+FAB_LAST_LOG_HI),de
	ret

/* SAVE_FAB: the other way */

/* Entry:     IX -> FCB */

SAVE_FAB_HI:
	call	FAB_IS_F32
	ret	nz
	ld	a,c
	ld	(FCB_UNIT),a
	ld	hl,(FIB_1+FAB_FIRST_DIR_HI)
	ld	(ix+30),l
	ld	(ix+31),h
	ld	hl,(FIB_1+FAB_FIRST_PHYS_HI)
	ld	(ix+28),l
	ld	(ix+29),h
	ld	(FCB_FIRST+2),hl
	ld	hl,(FIB_1+FAB_FIRST_PHYSICAL_CLUSTER)
	ld	(FCB_FIRST),hl
	ld	hl,(FIB_1+FAB_LAST_ACCESSED_PHYSICAL_CLUSTER)
	ld	(FCB_PHYS),hl
	ld	hl,(FIB_1+FAB_LAST_PHYS_HI)
	ld	(FCB_PHYS+2),hl
	ld	hl,(FIB_1+FAB_LAST_ACCESSED_LOGICAL_CLUSTER)
	ld	(FCB_LOG),hl
	ld	hl,(FIB_1+FAB_LAST_LOG_HI)
	ld	(FCB_LOG+2),hl
	ret

GET_FNAME:

/* This routine is passed the pointer to the user's FCB, and will take */
/* the filename from it, and put it in the FIB/FAB at FIB_1, in ASCIIZ form. */

/* Entry:        DE -> FCB. */
/* Returns:      IX -> FIB_1. */
/* Corrupts:     AF,DE,HL,IX */

	ld	ix,FIB_1
	ld	hl,FIB_1+FIB_FILENAME	/* Where to store ASCIIZ version */
	inc	de	/* Point to filename field. */
	ld	a,(de)	/* Need to pass first ch. in A. */
	ld	(ix+FIB_SEARCH_ATTRIBUTES),ATM_HID	/* Type of name. */
	call	K_SQ_NAME	/* Go and squash the name. */
	ret

LDIR_FROM_BUFF:

/* This simple little routine does an LDIR operation of 128  bytes  from */
/* the file buffer to the user's DTA address in the TPA. */

/* Entry:    HL = Start address in buffer. */
/* Returns:  BC,DE,HL = Normal LDIR results */
/* Corrupts:  AF,BC,DE,HL */

	ld	de,(DTA_ADDR)	/* User's TPA address */
	ld	bc,128	/* Size of transfer */
	ld	a,RFM_RD	/* Set read flag, clear paging */
	call	K_SEG_LDIR	/* mode flag & do the copy. */
	ret

/* These routines do the same as S_F_F and S_F_N but return an error */
/* if the file found is mounted to a drive. */

M_F_N:
	call	S_F_N
	jr	M_F_CHK

M_F_F:
	call	S_F_F
M_F_CHK:
	ret	nz

	call	K_CHKMNT	/* Checks the file in the FIB filled by FOUND_FILE */
	ret

S_F_F:

/* These   routines  provide  search  for  first  and  search  for  next */
/* functions. They are passed the address of the FCB provided by the user,  and */
/* the  first  thing  to  be done is to prepare a FIB which may be passed to an */
/* internal MSX-DOS subroutine.  The routine will return a pointer  to  a  unit */
/* descriptor,  and  a set up FIB fot the entry that has been found.  If a file */
/* was not found the information may not be correct. */
/* (SE_FLAGS) should  be  set up before calling this routine to indicate */
/* whether FND_FIRST is supposed to do a search or a create. */
/* If this routine is called with the correct flags set, then it will do */
/* an  append  if  the  search  fails.  This basically means that if the search */
/* fails, it will look for an environment string called "APPEND",  and  if  one */
/* exists,  as  a  drive/directory name, it will retry the search using the new */
/* path. */

/* Entry:     A  =  search attributes (ie hidden files or not ??). */
/* C  =  1 => follow append path if error results. */
/* =  0 => give up if error results from search. */
/* DE -> User FCB. */
/* Returns:   A  =  0 and Z-flag set if file was found OK */
/* =  FFh and Z-flag clear if no file was found */
/* DE -> directory entry attributes (only if A=0). */
/* HL -> unit descriptor. */
/* IX -> FIB. */
/* Corrupts:  AF,BC,DE,HL,IX. */

	ld	(iy+IY_APPEND_FLAG),0	/* Firstly reset the append */
/* flag so that the drive */
/* in the FCB will not be */
/* changed. */
	ld	b,a	/* Save search attributes. */
	push	bc	/* Save append flag. */
	ld	(FCB_ADR),de	/* Save address of the FCB. */
	ld	ix,FIB_1	/* Address of an internal buffer */
	ld	(ix+FIB_SEARCH_ATTRIBUTES),a	/* suitable for an FIB. */
	push	af
	push	de	/* Save FCB address. */
	inc	de	/* Point to expanded filename. */
	ld	hl,SQN2_BUF	/* Where to put ASCIIZ string. */
	ld	a,(de)	/* Routine wants 1st char in A. */
	call	K_SQ_NAME	/* Convert to ASCIIZ format. */

	pop	de	/* Address of FCB. */
	pop	af	/* A = search attributes. */
	ld	b,a
	ld	a,(de)	/* Drive. */

	and	0xF	/* Ignore user code.  [HF] */

	ld	de,SQN2_BUF
APPEND_ENTRY:
	ld	c,PCM_DI	/* Access disc if needed. */
	call	K_PAR_PATH	/* Set up more of FIB. */
	jr	nz,S_F_F_ERR	/* Give up if error. */
	or	c	/* Or if any rubbish on the end. */
	ld	a,E_IPATH	/* On returning, */
	jr	nz,S_F_F_ERR	/* HL -> unit descriptor. */
	push	hl	/* Unit descriptor. */
	ld	hl,FNAME_BUF	/* Expanded filename. */
	ld	de,FIB_1+FIB_EXPANDED_SEARCH_PATTERN	/* Copy into FIB. */
	ld	bc,8+3
	push	de
	ldir
	pop	de	/* Need to point to it for search */
	pop	hl	/* -> unit descriptor. */
	call	K_FND_FIRST	/* Actually find the file. */
FOUND_FILE:
	or	a
	jr	nz,S_F_F_ERR	/* Give up if error found. */
	push	de	/* Address of directory entry. */
	push	hl	/* Address of unit descriptor. */
	call	K_FILL_FIB	/* Get some useful information */
	call	K_PUT_DVARS	/* into the FIB. */
	pop	hl	/* Address of unit descriptor. */
	pop	de	/* Address of directory entry. */
	pop	bc	/* Append flag is still there !! */
	xor	a	/* No error if we've got this */
	ret	/* far. */

S_F_F_ERR:
	pop	bc	/* Append flag. */
	bit	0,c
	jr	nz,TRY_APPEND
	ld	(iy+IY_APPEND_FLAG),0	/* Reset append flag as failed. */
/* A temporary address. */
	or	a	/* Signify error and return. */
	ret

TRY_APPEND:
	ld	(CPM_BUFF+300),a	/* Save error code. */
	push	bc	/* Save search attributes. */
	ld	hl,APPEND_STRING	/* "APPEND",0 */
	ld	de,CPM_BUFF	/* Where to store append path. */
	ld	b,0xFF	/* Maximum size allowed. */
	ld	(iy+IY_BUF_UNIT),b	/* Invalidate any info there. */
	ld	a,1	/* => copy to current paging. */
/* The following was PCALL GET_ENV (now cpm.c and env.c are in bank 4) */
	call	Q_GET_ENV	/* Find string. */

#if 0
/* This is to be used if cpm.c executes from RAM but env.c executes from ROM */
	push	iy
	ld	ix,Q_GET_ENV
	ld	(BK4_ADD),ix
	ld	ix,Q_CALL4
	ld	iy,(MASTER_SLOT-1)
	jp	CALSLT
	pop	iy
#endif

	or	a
	pop	bc	/* Restore search attributes. */
	ret	nz	/* Give up if error. */
	push	bc
	ld	c,PCM_ER
	ld	de,CPM_BUFF	/* Address of string. */
	ld	ix,FIB_1
	xor	a	/* Default drive if none there. */
	call	K_PAR_PATH
	pop	de	/* Search attributes. */
	ret	nz
	ld	a,b	/* Parse flags. */
	and	PFM_A+PFM_DR	/* If both clear => nothing to */
	jr	z,RESTORE_ERROR	/* do. */
	ld	(iy+IY_APPEND_FLAG),0xFF
	push	de	/* Search attributes. */
	ld	hl,(STR_PTR)	/* -> terminating character. */
	ld	a,b	/* If string looks like a */
	and	PFM_F+PFM_E	/* filename or extension then */
	jr	z,NO_BACK_SLASH	/* add a "\" on the end to */
	ld	(hl),92	/* make it look like a */
	inc	hl	/* directory. */
NO_BACK_SLASH:
	ld	de,SQN2_BUF	/* Now copy the ASCIIZ version */
COPY_FILENAME:
	ld	a,(de)	/* of the FCB filename onto */
	ld	(hl),a	/* the end of the string, to */
	inc	hl	/* form the correct path to try. */
	inc	de
	or	a	/* ASCIIZ terminated by a null. */
	jr	nz,COPY_FILENAME
	pop	bc	/* Restore search attributes to B */
	xor	a	/* Use default drive if necessary */
	ld	c,0	/* Now set up stack to look like */
	push	bc	/* no append is wanted. */
	ld	de,CPM_BUFF	/* Address of new path. */
	jp	APPEND_ENTRY

RESTORE_ERROR:
	ld	a,(CPM_BUFF+300)	/* Restore the original error */
	or	a	/* code and return NZ. */
	ret

S_F_N:

/* This is the internal search for next subroutine.  It is passed a FIB */
/* stored at FIB_1##, and it's job is to find the next occurence.  It returns */
/* the same results as the search for first subroutine. */

	ld	ix,FIB_1
	ld	(iy+IY_SE_FLAGS),SEM_SR	/* Flag not doing create. */
	call	K_O_FIB	/* Download directory variables */
	ret	nz	/* ready to continue search. */
	ld	de,FIB_1+FIB_EXPANDED_SEARCH_PATTERN	/* Expanded version of filename. */
	call	K_FND_NEXT
	ld	c,0	/* Make sure don't do funny */
	push	bc	/* things with append. */
	jp	FOUND_FILE

TRANSFER_RAND:

/* This routine is the heart of the read/write random  functions,  which */
/* all  call  it  to do the actual work.   Firstly it sets up the FAB from the */
/* user's FCB, and then purges the read buffer.   Having done this, it sets up */
/* the file pointer in the FAB, and does the relevant call to the main MSX-DOS */
/* code. */

/* Entry:        DE -> FCB. */
/* A  =  Function code to pass to RDWR_FAB. */
/* Returns:      A  =  Error code. */
/* BC =  Number of bytes read/written. */
/* DE =  Updated transfer address (DTA + BC). */
/* IX -> FAB. */
/* (FCB_ADR) -> FCB. */
/* Corrupts:     AF, BC, DE, HL, AF'. */

	ex	af,af	/* Save function code. */
	call	GET_FAB	/* Setup FAB from CP/M FCB. */

	ret	nz

	ld	ix,(FCB_ADR)	/* Need IX pointing to FCB, for */
	ld	a,(ix+FCB_RANDOM_RECORD)	/* routines called before the */
	ld	c,(ix+FCB_RANDOM_RECORD+1)	/* main MSX-DOS one. */
	ld	b,(ix+FCB_RANDOM_RECORD+2)	/* Set up the FAB file pointer */
	push	af	/* from random record number. */
	push	bc	/* And save on stack for use in */
	call	SET_RAND_PTR	/* calculating extent number. */
	call	PURGE_BUF	/* Throw away bufferred data */
/* if it is for this file. */

	pop	hl	/* Get random record number */
	pop	af	/* into HL:A. */
	add	a,a
	adc	hl,hl	/* Calculate extent number by */
	ld	(ix+FCB_EXTENT_LOW),l	/* multiplying top 17 bits */
/* by two (effectively divide */
	ld	(ix+FCB_EXTENT_HIGH),h	/* by 128). */
/* Record current extent. */
	srl	a	/* Record bottom 7 bits as the */
	ld	(ix+FCB_CURRENT_RECORD),a	/* current record number. */

	xor	a	/* User paging mode -> A'. */
	ex	af,af	/* Get function code back. */
	ld	bc,128	/* BC := amount to read/write. */
	ld	ix,FIB_1	/* IX -> Opened FAB. */
	ld	de,(DTA_ADDR)	/* Read/write to here. */
	call	K_RDWR_FAB	/* Do the operation. */

	ret

BUFFER_SECTOR:

/* This routine decides if a required logical sector is  in  the  buffer */
/* and  if so returns a pointer to it in HL with the Z-flag set.  If the sector */
/* is not in the buffer then it returns NZ. */

/* Entry:     IX -> FCB. */
/* Returns:   Z-flag - set (Z) => sector is in buffer,  HL -> sector. */
/* - clear (NZ) => sector not in buffer */
/* Corrupts:  AF,BC,DE,HL */

	call	CHK_FILE_BUF	/* Return NZ if buffer is not */
	ret	nz	/* for this file. */

	ld	bc,(BUF_REC+0-1)	/* Get buffer sector into DE:B */
	ld	de,(BUF_REC+1)
	ld	a,(ix+FCB_RANDOM_RECORD)	/* Get required logical sector */
	ld	l,(ix+FCB_RANDOM_RECORD+1)	/* into HL:A */
	ld	h,(ix+FCB_RANDOM_RECORD+2)

	sub	b
	sbc	hl,de
	ret	nz	/* Return if sector is way out */
	ld	b,a	/* of buffer. */
	ld	a,(BUF_COUNT)
	sub	1	/* Return NZ if buffer is empty */
	ret	c
	cp	b	/* Test if sector in buffer and */
	ret	c	/* return if not. */

	xor	a
	srl	b
	rra	/* Sector is in buffer so get */
	ld	c,a	/* a pointer to it. */
	ld	hl,CPM_BUFF
	add	hl,bc
XORET:
	xor	a
	ret

PURGE_BUF:
	call	CHK_FILE_BUF	/* Test if buffer is for this */
	ret	nz	/* file and return if not. */

	ld	(iy+IY_BUF_UNIT),0xFF	/* If buffer is for this file */
/* then kill it. */
	ret

CHK_FILE_BUF:
	ld	a,(BUF_UNIT)	/* Compare unit number in CP/M */
	cp	(ix+FCB_DRIVE_NUMBER)	/* FCB with the one for the */
/* buffer and return NZ if */
/* they are different. */
	ret	nz

	ld	l,(ix+FCB_FIRST_PHYSICAL_CLUSTER)	/* Compare first physical */
	ld	h,(ix+FCB_FIRST_PHYSICAL_CLUSTER+1)
	ld	de,(BUF_FPC)	/* clusters and return Z or NZ */
	sbc	hl,de	/* to show whether equal. */
	ret	nz
	ld	hl,(FIB_1+FAB_FIRST_PHYS_HI)	/* (set up by GET_FAB) */
	ld	de,(BUF_FPC_HI)
	sbc	hl,de
	ret

READ_BUFFER:

/* Reads a buffer full of data from the file position specified  by  the */
/* file pointer of the FAB and the random record field of the CP/M  FCB  (which */
/* must be equivalent).  The read will always try to stop on a 512  byte sector */
/* boundary  for  efficiency  reasons.   If  an error occurs or nothing is read */
/* then this returns A=01 and NZ to indicate end of file.  If something is read */
/* then the amount is rounded up to the nearest whole  sector  and  "BUF_COUNT" */
/* set up appropriately.  The  first  sector  in  the  buffer (which is the one */
/* required)  is  stored at "BUF_REC" for later testing.   Also the unit number */
/* and  first  physical cluster  from the CP/M FCB are stored in "BUF_UNIT" and */
/* "BUF_FPC" for later testing.   Any partial sector is padded out  with  zeros */
/* using the routine "PAD_SECTOR". */

/* Entry:     IX -> FCB. */
/* Returns:   A  =  00h if sucessful (anything was read OK) */
/* =  01h if nothing was read (end of file) */
/* Corrupts:  AF,BC,DE,HL */

	ld	(iy+IY_BUF_UNIT),0xFF	/* Invalidate the buffer in case */
/* of any error. */

	ld	a,(ix+FCB_RANDOM_RECORD)	/* Number of 128 byte records to */
	and	0x3	/* read is the size of the */
	ld	b,a	/* buffer, reduced by any odd */
	ld	a,SECT_BUFF	/* sectors at start.  This makes */
	sub	b	/* sure read ends on 512 byte */
/* boundary. */

	ld	b,a
	xor	a	/* BC := size of read required */
	srl	b	/* in bytes. */
	rr	a
	ld	c,a

	push	ix	/* Save address of FCB. */
	ld	ix,FIB_1	/* Read the required amount */
	ld	de,CPM_BUFF	/* of data into the buffer. */
	ld	a,0xFF	/* Read into buffer, not TPA. */
	call	K_RD_FAB
	pop	ix	/* -> FCB. */

	jr	z,BUF_READ_OK
	cp	E_EOF	/* Jump to error if any error */
	jr	nz,NONE_READ	/* except .EOF */
BUF_READ_OK:
	ld	a,b
	or	c	/* Error if no bytes at all */
	jr	z,NONE_READ	/* were read */

	ld	hl,127	/* Calculate number of sectors */
	add	hl,bc	/* read, rounding up to the */
	add	hl,hl	/* nearest one above. */
	ld	(iy+IY_BUF_COUNT),h	/* Record number of sectors read */

	xor	a
	ld	b,a
	sub	c	/* Look at amount read to see */
	and	0x7F	/* if there was a partial */
	ld	c,a	/* sector. */

	ld	a,0xFF	/* Pad buffer, not TPA. */

	call	nz,PAD_SECTOR	/* Pad out any partial sector */

	push	ix	/* -> FCB. */
	pop	hl
	ld	bc,FCB_RANDOM_RECORD
	add	hl,bc	/* Save random record number */
	ld	de,BUF_REC	/* in "BUF_REC" for later */
/* assume B=0 (FCB_RANDOM_RECORD < 256) */
	ld	c,3	/* testing in "BUFFER_SECTOR". */
	ldir

	ld	l,(ix+FCB_FIRST_PHYSICAL_CLUSTER)	/* Record unit number and first */
	ld	h,(ix+FCB_FIRST_PHYSICAL_CLUSTER+1)	/* checking for same file. */
	ld	(BUF_FPC),hl	/* physical cluster number for */
	ld	hl,(FIB_1+FAB_FIRST_PHYS_HI)
	ld	(BUF_FPC_HI),hl
	ld	a,(ix+FCB_DRIVE_NUMBER)
	ld	(BUF_UNIT),a

	xor	a	/* Return with zero error code */
	ret

NONE_READ:
	xor	a	/* Return A=01h and NZ to */
	ld	b,a	/* indicate end of file. */
	inc	a
	ret

/* This routine is used to pad out a partial record with zeros.  The  amount */
/* to  be  padded  (which  must  not  be zero) is passed in register BC and the */
/* address (as returned from read call) in register DE. */

/* Entry:        BC = Amount to pad. */
/* DE = Where to pad from. */
/* A = Paging mode,  RF_PAGE clear => user's DTA */
/* set => current segments */

PAD_SECTOR:
	push	af	/* Save paging mode */
	push	de
	and	RFM_PG
	call	MM_TPA_ADDR	/* Translate DTA address into */
	set	7,d	/* segment and page-2 address */
	call	PUT_P2	/* Page-in the required segment */

PAD_SEC_LOOP:
	xor	a
	ld	(de),a
	inc	de	/* Loop to pad out BC byte */
	dec	bc	/* with zeros. */
	ld	a,b
	or	c
	jr	z,PAD_SEC_RET
	bit	6,d
	jr	z,PAD_SEC_LOOP

	pop	af	/* If crossed segment boundary */
	and	0xC0	/* re-calculate the transfer */
	add	a,0x40	/* address on the next segment. */
	ld	d,a
	ld	e,0
	pop	af	/* Restore paging mode */
	jr	PAD_SECTOR

PAD_SEC_RET:
	pop	af	/* Clear stack */
	pop	af
	ld	a,(DATA_SEG)	/* Restore kernel data segment */
	jp	PUT_P2	/* and return. */

INC_CURR_RECORD:

/* This routine is called for sequential read and write to increment the */
/* current record number in the CP/M FCB.  If the  record  number  reaches  80h */
/* then  the  extent  number  is  also  incremented.   If  the extent has to be */
/* incremented then the record count  field  for  the  new  extent  is  set  up */
/* appropriately. */

/* Entry:     IX -> FCB. */
/* Returns:   None */
/* Corrupts:  AF,BC,DE,HL */

	inc	(ix+FCB_CURRENT_RECORD)	/* Increment current record and */
	ret	p	/* return if same extent */

	ld	(ix+FCB_CURRENT_RECORD),0	/* Record new record number */
/* start next extent. */
	inc	(ix+FCB_EXTENT_LOW)	/* If record goes to 80h then */
	jr	nz,no_carry_cur_ext	/* start next extent. */
	inc	(ix+FCB_EXTENT_HIGH)
no_carry_cur_ext:
/* ; */
/* ; */
/* Drop through to set up record count byte */
/* ; */
/* ; */

SET_REC_COUNT:

/* This  routine  sets up the record count byte of the CPM_FCB according */
/* to the file pointer and file size bytes of the FAB.  The file pointer is */
/* rounded down to  the  nearest extent and then subtracted from the file size, */
/* which is first rounded up to the nearest 128 byte sector.  This  gives the */
/* file size from this extent on.  If this is 16k or more then the record count */
/* is set to 80h since the extent must be complete.  If it is less than 16k */
/* then it is rounded up to the nearest whole record and divided by 128 to give */
/* the record count byte. */

/* Entry:     IX -> FCB. */
/* FAB   stored at FIB_1. */
/* Returns:   Carry flag - set (C) => extent was beyond end of file */
/* clear (NC) => extent was within file */
/* Corrupts:  AF,BC,DE,HL */

	ld	hl,(FIB_1+FAB_FILE_SIZE)
	xor	a	/* Get rounded file size into */
	ld	b,a	/* BCHL. */
	sub	l
	and	127
	ld	c,a
	add	hl,bc
	ld	bc,(FIB_1+FAB_FILE_SIZE+2)
	jr	nc,SRC10

	inc	bc
SRC10:
	ld	a,(FIB_1+FAB_FILE_POINTER+1)
	and	0xC0	/* Subtract file pointer rounded */
	ld	d,a	/* down to the nearest extent. */
	xor	a
	ld	e,a
	sbc	hl,de
	push	bc
	ex	(sp),hl
	ld	bc,(FIB_1+FAB_FILE_POINTER+2)
	sbc	hl,bc
	pop	hl
	ld	b,a	/* Record count is zero if */
	jr	c,PAST_EOF_EXT	/* extent is past EOF. */

	ld	b,0x80	/* Anticipate whole extent */
	jr	nz,FULL_EXTENT	/* If size left >= 16k then this */
	ld	a,h	/* is a full extent so jump */
	and	0xC0	/* accordingly. */
	jr	nz,FULL_EXTENT
	add	hl,hl	/* If size left < 16k the get */
	ld	b,h	/* number of 128 byte sectors */
/* into register B. */

PAST_EOF_EXT:
FULL_EXTENT:
	ld	(ix+FCB_RECORD_COUNT),b	/* Record the record count */
/* for this extent. */

	ret

/* This routine sets the random record field of the CP/M  FCB  according */
/* to the current record and extent fields and then sets up the file pointer in */
/* the FAB according to this record number.  If  called  at  "SET_EXT_REC" then */
/* the current record must already be in register A.  If called at SET_RAND_PTR */
/* then the random record number must already be in BC:A. */
/* It is alright to set up the random record part of  any  FCB  that  has */
/* been  passed  to  a  routine, since it will already have been copied to some */
/* internal memory, which is guarenteed to be long enough. */

/* Entry:        IX -> CP/M FCB. */
/* FAB   stored at FIB_1. */
/* Corrupts:     AF, BC, HL */

SET_RAND_REC:
	ld	a,(ix+FCB_CURRENT_RECORD)
SET_EXT_REC:
	ld	b,(ix+FCB_EXTENT_HIGH)	/* Get current extent and record */
	ld	c,(ix+FCB_EXTENT_LOW)	/* number into HL and A. */

	add	a,a	/* Convert extent and record */
	srl	b	/* into logical record by */
	rr	c	/* dividing EXTENT:(REC*2) */
	rra	/* by two. */

	ld	(ix+FCB_RANDOM_RECORD),a	/* Store logical record number */
	ld	(ix+FCB_RANDOM_RECORD+1),c	/* random record field of FCB. */
	ld	(ix+FCB_RANDOM_RECORD+2),b

SET_RAND_PTR:
	ld	hl,FIB_1+FAB_FILE_POINTER	/* Zero low byte of file ptr. */
	ld	(hl),0

	srl	b	/* Convert logical record to */
	rr	c	/* high 3 bytes of file */
	rra	/* pointer by dividing by 2. */
	rr	(hl)	/* Shift last bit into low byte */
	inc	hl	/* of file pointer. */
	ld	(hl),a
	inc	hl	/* Store the next three bytes */
	ld	(hl),c	/* of the file pointer. */
	inc	hl
	ld	(hl),b

	ret

SAVE_FAB:

/* This  routine  copies  certain fields from FIB_1, which will contain a */
/* FAB,  back  to the CP/M FCB.   The fields copied are the file size, volume id */
/* and cluster numbers.  The current record and extent and the random record are */
/* not altered by this routine but must be set  up  appropriately if required by */
/* the function. */
/* A number of flags are also copied from the FAB; these are stored in the */
/* FCB in the high four bits of cluster numbers, since cluster nos,  are only 12 */
/* bits long. */

/* Entry:     IX -> FCB */
/* FAB   stored at FIB_1. */
/* Returns:   None */
/* Corrupts:  AF,BC,DE,HL */

	push	ix	/* FCB address. */
	pop	hl
	ld	bc,FCB_FILE_SIZE
	add	hl,bc	/* Address in FCB to store size. */
	ex	de,hl
	ld	hl,FIB_1+FAB_FILE_SIZE	/* File size. */
/* assume B=0 (FCB_FILE_SIZE < 256) */
	ld	c,4	/* Size is 4 bytes long. */
	ldir
	ld	hl,FIB_1+FAB_VOLUME_ID	/* Volume id in FAB. */
/* assume B=0 (set "ldir") */
	ld	c,4	/* Again 4 bytes long. */
	ldir	/* Follows after size in FCB. */
	ld	hl,FIB_1+FAB_FIRST_DIR_CLUSTER	/* Start of 8 data bytes to copy. */
/* assume B=0 (set "ldir") */
	ld	c,8
	ldir	/* Again follows on directly. */
	call	SAVE_FAB_HI

	ld	a,(FIB_1+FAB_ACCESS_MODE)	/* FCB_S1(file attribute) <- all FAB_ATTRIBUTES bits and AC_MOD bit */
	bit	AC_MOD,a
	ld	a,(FIB_1+FAB_ATTRIBUTES)
	res	AT_RES,a
	jr	z,NOT_MOD
	set	AT_RES,a
NOT_MOD:
	ld	(ix+FCB_S1),a
	ret

SAVE_FNAME:

/* This routine is passed the address of a directory entry, and of an */
/* FCB.  It's job is to copy the filename out if the directory entry, including */
/* the 0E5h fiddle, into the filename field in the FCB. */

/* Entry:        DE -> directory entry. */
/* HL -> FCB. */
/* Returns:      DE -> byte after filename field in directory entry. */
/* HL -> byte after filename field in FCB. */
/* Corrupts:     AF, BC, DE, HL. */

	inc	hl	/* Where to put expanded filename */
	ld	a,(de)	/* First character of filename in */
	cp	5	/* directory entry, for 0E5h */
	jr	nz,NO_FID1	/* fiddle. */
	ld	a,0xE5
NO_FID1:
	ld	(hl),a	/* Shift filename back to user's */
	inc	hl	/* FCB, in case of ambiguities. */
	inc	de
	ld	bc,8-1+3	/* Do the rest by an LDIR. */
	ex	de,hl
	ldir
	ex	de,hl	/* Put pointers back in correct */
	ret	/* registers. */

Q_F_RDBLK:

/* Data  is  written  from  the DTA, to the position in the random record */
/* field.  The record size is determined by bytes 0Eh and 0Fh of the  FCB.   If */
/* the  record  size is <64 bytes, then all four bytes of the random record no. */
/* are used, otherwise only the first three are used. */
/* After  writing  the  data, the random record field is adjusted to the */
/* next record number in the file. The current record and extent fields are not */
/* used  or  altered.   The  file  size  is  updated  if necessary. */
/* In  the  read  function, if not all the records can be read, then the */
/* random record number will only be adjusted to the first record not read. */

/* Entry:        DE -> FCB. */
/* HL =  Number of records to read/write. */

	ld	a,RFM_RD	/* Signify read function. */
	jr	BLK_ENT

Q_F_WRBLK:

	xor	a	/* Signify write function. */

BLK_ENT:
	ex	af,af	/* Save function code. */
	ld	a,E_OV64K	/* Set up a default error for */
	ld	(TEMP_FCB+1),a	/* memory overflow errors. */
	push	hl	/* Save record count */

	call	GET_FAB	/* Setup FAB from the FCB. */

	jp	nz,MSX_FAIL	/* FCB seems wrong. */

	ld	ix,(FCB_ADR)	/* For my routines. */
	call	PURGE_BUF	/* Throw away bufferred data if */
/* it is for this file */

/* +++++++  Calculate file pointer for FAB  ++++++ */

	ld	c,(ix+FCB_RECORD_SIZE)	/* BC := Record size. */
	ld	b,(ix+FCB_RECORD_SIZE+1)
	ld	hl,63
	xor	a	/* Test whether record size */
	sbc	hl,bc	/* is 64 bytes or greater. */

	ld	e,(ix+FCB_RANDOM_RECORD+2)	/* Get top word of random record */
	ld	d,(ix+FCB_RANDOM_RECORD+3)	/* number into DE and zero top */
	jr	nc,FOUR_BYTE_REC	/* byte if record size is 64 */
	ld	d,a	/* bytes or greater. */
FOUR_BYTE_REC:
	call	MULTIPLY	/* Multiply top word of record */
	ld	a,h	/* number by record size and */
	or	l	/* moan if overflows 16 bits. */
	jp	nz,MSX_FAIL_1
	push	de	/* Save partial result. */

	ld	e,(ix+FCB_RANDOM_RECORD)	/* Multiply low word of record */
	ld	d,(ix+FCB_RANDOM_RECORD+1)	/* number by record size and */
	call	MULTIPLY	/* add the partial result */
	pop	bc	/* from above to top word. */
	add	hl,bc
	jp	c,MSX_FAIL_1	/* Moan if overflows 32 bits. */

	ld	(FIB_1+FAB_FILE_POINTER),de	/* Save final file ptr in FAB. */
	ld	(FIB_1+FAB_FILE_POINTER+2),hl

/* +++++++  Calculate transfer size & call MSX-DOS 2 ++++++ */

	pop	de	/* Multiply record size by number */
	push	de	/* of records to transfer to */
	ld	c,(ix+FCB_RECORD_SIZE)	/* get required transfer size */
	ld	b,(ix+FCB_RECORD_SIZE+1)
	call	MULTIPLY
	ld	a,h	/* Complain if the transfer size */
	or	l	/* is greater than 64k. */
MSX_FAIL_1_NZ:
	jr	nz,MSX_FAIL_1

	ld	c,e	/* BC := transfer size */
	ld	b,d
	push	bc	/* Save whole transfer size */
	ex	af,af	/* A := function code */
	push	af	/* Save as read/write flag */
	ld	ix,FIB_1
	ld	de,(DTA_ADDR)

	bit	RF_READ,a	/* If it is a write block */
	jr	nz,NOT_ZERO_WRITE	/* function and if byte count */
	ld	a,b	/* is zero then set the RF_SIZE */
	or	c	/* flag to force the file size */
	ld	a,0	/* to be changed. */
	jr	nz,NOT_ZERO_WRITE
	set	RF_SIZE,a
NOT_ZERO_WRITE:
	call	K_RDWR_FAB	/* Transfer the data. */
	ld	(TEMP_FCB+1),a	/* Save error code. */
	ld	ix,(FCB_ADR)	/* My routines from now on !! */

/* +++++++  Work out record count & zero fill partial record  ++++++ */

	pop	af	/* Get read/write flag back */
	ex	af,af	/* into A' */
	xor	a
	pop	hl	/* Test whether whole transfer */
	sbc	hl,bc	/* was done and if so then skip */
	jr	z,MSX_WHOLE	/* calculation, with A=0. */

	ld	(TEMP_FCB+2),de	/* -> Next free DTA. */
	ld	e,(ix+FCB_RECORD_SIZE)	/* Divide amount transferred (BC) */
	ld	d,(ix+FCB_RECORD_SIZE+1)	/* by record size (DE). */
	call	DIVIDE
	ld	a,h
	or	l
	push	bc	/* If remainder is zero then no */
	jr	z,MSX_NO_PARTIAL	/* partial record so skip. */
	pop	bc
	inc	bc	/* Bump record count to include */
	push	bc	/* the partial record; */
	ex	de,hl
	sbc	hl,de	/* Calculate amount left in the */
	ld	b,h	/* partial record and put it */
	ld	c,l	/* into BC ready for zero fill. */
	ld	de,(TEMP_FCB+2)	/* Address to pad from. */
	ex	af,af
	bit	RF_READ,a	/* Zero fill the partial record */
	call	nz,PAD_SECTOR	/* if it was a read function. */

MSX_NO_PARTIAL:
	pop	bc	/* If requested records are */
	pop	hl	/* transferred it is treated as */
	push	bc	/* whole transfer even if the */
	xor	a	/* last record is partial. */
	sbc	hl,bc	/* (MS-DOS returns 3 in this */
	jr	z,MSX_WHOLE	/* case.) */
	inc	a	/* Set A=1 to indicate error */
MSX_WHOLE:

/* +++++++  Update user's FCB and return  ++++++ */

	ex	af,af	/* Save return code in A' */
	call	SAVE_FAB	/* Update CP/M FCB from FAB. */

	pop	de	/* DE := records transferred */
	ld	l,(ix+FCB_RANDOM_RECORD)
	ld	h,(ix+FCB_RANDOM_RECORD+1)
	add	hl,de	/* Add this to random record */
	ld	(ix+FCB_RANDOM_RECORD),l	/* number in CP/M FCB. */
	ld	(ix+FCB_RANDOM_RECORD+1),h
	jr	nc,NO_RR_CARRY
	inc	(ix+FCB_RANDOM_RECORD+2)	/* Increment high word if any */
	jr	nz,NO_RR_CARRY	/* overflow from low word. */
	inc	(ix+FCB_RANDOM_RECORD+3)
NO_RR_CARRY:
	ex	af,af	/* A := 0/1 return code */
	jr	MSX_EXIT_OK	/* DE := records transferred */

MSX_FAIL:
	ld	(TEMP_FCB+1),a
MSX_FAIL_1:
	pop	hl	/* Error in MSX function so */
	xor	a	/* clean stack and set records */
	ld	d,a	/* transferred (HL) to zero. */
	ld	e,a
	inc	a	/* A=1 (error return) */

MSX_EXIT_OK:
	ld	l,a	/* Return A in HL for Bruce. */
	ld	h,0
	or	a	/* If A=1 then we need to put */
	ret	z	/* the error number in A. */
	ld	a,(TEMP_FCB+1)
	ret

DIVIDE:

/* Entry:     BC = Dividend  (unsigned) */
/* DE = Divisor   (unsigned, must be non-zero) */
/* Returns:   BC = Quotient */
/* HL = Remainder */
/* Corrupts:  AF,BC,HL */

	xor	a	/* Ensure carry clear */
	ld	h,a	/* Start remainder at zero */
	ld	l,a
	ld	a,16	/* Loop count */

divide_loop_1:
	ccf	/* Shift next bit into result */
divide_loop_2:
	rl	c	/* and also shift next bit */
	rl	b	/* of dividend out. */
	dec	a
	ret	m	/* Return when divide finished */

	adc	hl,hl	/* Double previous remainder */
	sbc	hl,de	/* If remainder + next bit of */
	jr	nc,divide_loop_1	/* dividend is > divisor then */
	add	hl,de	/* jump to shift a "one" in */
	or	a	/* otherwise jump to shift */
	jr	divide_loop_2	/* a "zero" in. */

MULTIPLY:

/* Entry:        DE = Multiplicand */
/* BC = Multiplier (usually block size, preserved) */
/* Returns:   HL:DE = Result */
/* Corrupts:  AF,DE,HL */

	push	bc	/* Must preserve BC */
	ld	a,b	/* Get multiplier into A:C */
	ld	hl,0	/* Initialise result */
	ld	b,16	/* Loop conut */

multiply_loop:
	add	hl,hl	/* Multiply partial result by */
	rl	c	/* two and shift out next */
	rla	/* bit of multiplier */
	jr	nc,mult_no_add	/* Skip if multiplier bit is zero */

	add	hl,de	/* If multiplier bit is set then */
	jr	nc,mult_no_add	/* add the multiplicand onto */
	inc	c	/* partial result, with any */
	jr	nz,mult_no_add	/* necessary carry to 32 bits. */
	inc	a

mult_no_add:
	djnz	multiply_loop	/* Loop 'til done 16 bits */

	ex	de,hl	/* DE := low word of result */
	ld	l,c
	ld	h,a	/* HL := high word of result */
	pop	bc
	ret
__endasm;

static const char APPEND_STRING[] =
	"APPEND";
