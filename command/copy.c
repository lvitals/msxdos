__asm
	.text
start_copy:
/* This file is included by all the major COMMAND.COM source files. */
/* It defines the MSX-DOS and BIOS entry points and workarea addresses used */
/* by the program, and the offsets of the control words kept in the mapper */
/* segment that holds the command history and the alias space. */

/* The DOS function and error codes are not defined here: they are */
/* defined in kernel/sdk.h. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* ------- MSX-DOS and BIOS entry points */

/* RDSLT = 0xC: in the headers */
/* CALSLT = 0x1C: in the headers */

/* ------- MSX-DOS kernel variables */

/* reports at the next entry to BASIC. */

/* ------- BIOS workarea variables */

/* LINL40 = 0xF3AE: in the headers */
/* LINLEN = 0xF3B0: in the headers */
/* CRTCNT = 0xF3B1: in the headers */
/* CSRY = 0xF3DC: in the headers */
/* CSRX = 0xF3DD: in the headers */
/* character set that INITXT/INIT32 copy to VRAM. */
/* text mode (SCREEN 0 or 1). */
/* history/alias mapper segment across re-loads. */
/* EXPTBL = 0xFCC1: in the headers */
/* EXTBIO = 0xFFCA: in the headers */

/* ------- Mapper segment control words */

/* COMMAND.COM keeps the command history, the alias list and the */
/* variable swap area in a RAM mapper segment, switched into page 2 while */
/* it is accessed. These are the offsets of the 16-bit control words kept */
/* at the bottom of that segment, so each one lives at offset+#8000 (see */
/* the accessor routines in editor.mac and the alias routines in io.mac). */

/* initialised: RTYCNT remembers the */
/* segment number across re-loads and */
/* is a repurposed BIOS byte, so its */
/* value is only trusted when the */
/* segment carries this mark. */

/* The COPY, CONCAT and TYPE commands and their shared file */
/* copying engine. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

IY_COPY:
	ld	de,CPYOPTS
	call	PARSE
	call	z,CHKPAR
	call	z,PRSDEST
	ret	nz
	ld	(iy+0x18),b
	ex	de,hl
	ld	(DESTADDR),hl
	ld	hl,OPTFLAG2
	bit	5,(hl)
	jr	nz,COP10
	set	6,(hl)
COP10:
	set	7,(hl)
	ld	a,(hl)
	ld	hl,OPTFLAG1
	ld	b,(hl)
	ld	(hl),a
	ld	l,e
	ld	h,d
	call	GETCH
	call	CHKOPT
	ret	nz
	call	GETCH
	ld	a,E_INP
	ret	nz
	ld	hl,OPTFLAG1
	ld	a,(hl)
	ld	(OPTFLAG4),a
	and	0xDF
	or	b
	ld	(hl),a
	xor	a
	ld	(de),a
	ld	(FIB3+0xE),a
	ld	(FIB2),a
	ld	(iy+0x15),0xFF
	ld	l,a
	ld	h,a
	ld	(CNTFILE),hl
	ld	(UNKNOWN2),hl
	call	FIRST
	ret	c
	res	0,(iy+0x6)
	call	CPYFORK
	ret	nz
	ld	c,_GETVFY
	call	BDOS
	ld	(iy+0x16),b
	ld	de,ABORT
	push	de
	ld	c,_DEFAB
	call	BDOS
	ret	nz
	ld	hl,OPTFLAG3
	ld	a,(hl)
	xor	0x1
	ld	(hl),a
	bit	3,(hl)
	jr	z,NCPYV
	ld	e,0xFF
	ld	c,_VERIFY
	call	BDOS
NCPYV:
	ld	de,WORKBUF	/* Start of buffer. */
	exx	/* Save current buffer address in DE'. */
OPCPY:
	ld	de,FIB1	/* Attempt to open source file. */
	ld	c,_OPEN
	ld	a,0x1	/* Not write. */
	call	BDOS
	jr	z,OPC10	/* Go if opened OK. */
	call	CPYWRT	/* Make sure all source files written. */
	exx	/* Save new start_copy of buffer. */
	ld	b,(iy+0x17)	/* If no error do a 'join' to */
	ld	c,_JOIN	/* close all open files. */
	call	z,BDOS
	call	z,CPYFORK	/* Then 'fork' again for next time. */
	ret	nz
	ld	de,FIB1	/* Attempt to open source again. */
	ld	c,_OPEN
	ld	a,0x1	/* Not write. */
	call	BDOS
	ret	nz	/* This time return errors. */
OPC10:
	ld	a,b	/* Get source file handle. */
	ld	(TYPHNDL),a	/* Save this source file handle. */
	exx	/* DE -> current buffer position. */
	ld	hl,(EXITADDR)	/* Make sure there is enough memory for */
	or	a	/* source file info. Also allow some */
	sbc	hl,de	/* extra for efficiency (see comments */
	ld	bc,0x800	/* at start_copy of COPY). */
	sbc	hl,bc
	jr	nc,MEMOK	/* Go if enough memory. */
	call	CPYWRT	/* Else write out source files read so */
	ret	nz	/* far. */
MEMOK:
	ld	hl,(UNKNOWN2)	/* Add info about new source file onto */
	ld	b,(iy+0x14)	/* Get source handle. */
CONTRD:
	ld	(UNKNOWN2),de
	ld	a,h
	or	l
	jr	z,NLF
	ld	(hl),e
	inc	hl
	ld	(hl),d
NLF:
	ex	de,hl	/* HL -> current buffer position. */
	ld	(hl),0x0	/* End of chain. */
	inc	hl
	ld	(hl),0x0
	inc	hl
	ld	de,FIB1+1	/* Remember source filename. */
NLF10:
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	or	a
	jr	nz,NLF10
	ld	(hl),b	/* Save file handle / FF => continue. */
	inc	hl
	ex	de,hl	/* DE -> buffer. */
	ld	hl,FIB1+0x11	/* Copy date from FIB. */
	ldi
	ldi
	ld	hl,FIB1+0xF	/* Copy time from FIB. */
	ldi
	ldi
	ld	hl,0x203	/* Round up to next sector boundary (& */
	add	hl,de	/* allow 4 bytes for start_copy & end ptr). */
	ld	l,0x0
	res	0,h
	ex	de,hl	/* HL -> buffer, DE -> data start. */
	ld	(hl),e	/* Save data start. */
	inc	hl
	ld	(hl),d
	inc	hl
	push	hl	/* Save ptr to end of data pointer. */
	call	READ	/* Read from file, DE updated. */
	pop	hl	/* Get old buffer address. */
	ret	nz	/* Ret if error from read. */
	call	c,SETEOF	/* Add ^Z on end if /A on destination. */
	ld	(hl),e	/* Save the end address of the data read */
	inc	hl	/* (Cy still not corrupted) */
	ld	(hl),d
	jr	c,NXTCPY	/* Read next file if buffer not full. */
	call	CPYWRT	/* Write out source files read. */
	ret	nz
	or	a	/* Read next source if unable to create */
	jr	nz,NXTCPY	/* last destination. */
	ld	b,0xFF	/* Read more from the start_copy of buffer. */
	jr	CONTRD

NXTCPY:
	exx
	call	NEXT
	jp	nc,OPCPY
	call	z,CPYWRT
	ret	nz
	bit	5,(iy+0xA)
	ret	z
	ld	a,0x2E
	call	DMESS
	ld	hl,(CNTFILE)
	push	hl
	ld	ix,XBUF1
	push	ix
	call	D16
	pop	de
	call	PRTSTR
	pop	hl
	dec	hl
	ld	a,h
	or	l
	ld	a,0x2F
	jr	z,CPSING
	ld	a,0x30
CPSING:
	jp	DMESSCR

CPYWRT:
	ld	hl,(UNKNOWN2)
	ld	a,h
	or	l
	jp	z,WRET
	ld	hl,WORKBUF
CW10:
	ld	c,(hl)	/* Get ptr to next source file. */
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	e,l	/* Save ptr to source filename in DE. */
	ld	d,h
FNDEND:
	ld	a,(hl)	/* Find end of name string. */
	inc	hl
	or	a
	jr	nz,FNDEND
	ld	a,(hl)	/* File handle = FF => continue write. */
	inc	a
	jp	z,CONTWRT
	exx	/* Save HL, DE and BC. */
	ld	b,(iy+0x15)	/* Close existing destination */
	ld	(iy+0x15),0xFF	/* handle to guarantee that */
	ld	c,_CLOSE	/* there's a spare handle. */
	call	BDOS	/* (error ignored) */
	ld	de,(DESTADDR)	/* DE -> destination filename. */
	bit	5,(iy+0x18)
	jr	nz,CRTDST	/* Just attempt a create if yes. */
	ld	hl,(CNTFILE)	/* First file been created ? */
	ld	a,h
	or	l
	jr	nz,DIRDEST	/* Go & create in directory if yes. */
	call	CPYCRT	/* Attempt to create dest (DE -> name). */
	cp	E_DIRX	/* Attempting to create in a directory ? */
	jr	nz,DONDEST	/* Go with error code if not. */
	ld	hl,FIB2	/* Save FIB for sub-directory for */
	ld	de,FIB3	/* creating dest files in it. */
	ld	bc,0x40
	ldir
	jr	INDIR	/* Create destination in directory. */

DIRDEST:
	ld	a,(FIB2+0xE)	/* OK if last dest was a device */
	and	0x80	/* or directory, else 'Cannot */
	jr	nz,CRTDST	/* overwrite previous dest.'. */
	ld	a,(FIB3+0xE)	/* Give error if first dest was */
	and	0x10	/* not a directory. */
	ld	a,E_OVDEST
	jr	z,BADEST	/* (same dest as first file). */
INDIR:
	ld	de,FIB3
CRTDST:
	call	CPYCRT
DONDEST:
	or	a	/* A=error from create attempt. */
	jr	z,DESTOK	/* Go if dest created OK. */
	push	af	/* Else open a file as a dummy dest to */
	call	nz,OPNUL	/* ensure there's always a dest open. */
	pop	af
	cp	E_FOPEN	/* If .FOPEN, then check for 'file */
	jr	nz,BADEST	/* cannot be copied onto itself'. */
	exx
	ld	a,(hl)	/* Get source handle. */
	exx
	ld	b,a
	ld	de,FIB2	/* See if source & attempted destination */
	ld	c,_HTEST	/* file are the same. */
	call	BDOS
	jr	nz,BADEST
	or	b
	ld	a,E_COPY	/* 'File cannot be copied onto itself' */
	jr	nz,BADEST	/* if they are. */
	ld	a,E_BADEST	/* Else 'Cannot create destination'. */
BADEST:
	exx
	push	bc	/* Save pointer to next source file. */
	ld	c,a	/* C=error code, DE -> source filename. */
	xor	a
	ld	(FIB2),a	/* No dest created (for abort routine). */
	push	de
	ld	de,FIB2+1	/* Print destination filename */
	call	DBADF	/* Print filename & error message. */
	pop	de
	pop	hl	/* HL -> next source file. */
	inc	a	/* A<>0 => couldn't create destination. */
	jr	WRNXT	/* Attempt to write next source file. */

DESTOK:
	exx	/* Print name of this source file if */
	push	de	/* ambiguous source specified. */
	exx
	pop	de
	bit	5,(iy+0xA)
	call	nz,DMSCR
	ld	hl,(CNTFILE)	/* Inc count of no. files copied. */
	inc	hl
	ld	(CNTFILE),hl
	ld	de,FIB2	/* Attempt to open new file. */
	ld	a,0x2	/* Not read. */
	ld	c,_OPEN
	call	BDOS
	ret	nz
	ld	(iy+0x15),b	/* Save destination file handle. */
	exx
CONTWRT:
	push	bc
	inc	hl	/* Skip source file handle. */
	ld	de,FILEDATE	/* Save date of source in SDATE. */
	ldi
	ldi
	ld	de,FILETIME	/* Save time of source in STIME. */
	ldi
	ldi
	ld	e,(hl)	/* Get start_copy address of data. */
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,(hl)	/* Get end address of data. */
	inc	hl
	ld	h,(hl)
	ld	l,a
	ex	de,hl	/* HL=start_copy, DE=end. */
	call	WRITE2	/* Attempt to write the data. */
	pop	hl	/* Get pointer to next source file. */
	ret	nz	/* Ret if error from write. */
WRNXT:
	ld	c,a	/* A<>0 => couldn't create destination. */
	ld	a,h
	or	l
	jp	nz,CW10	/* Go if more source files to do. */
	ld	(UNKNOWN2),hl
	ld	a,c	/* A<>0 => last dest not created. */
WRET:
	ld	de,WORKBUF	/* Else start_copy again at start_copy of buffer. */
	ret

/* This routine is used by COPY to do a  'fork'  before  opening  source */
/* files.  This  allows  it to later do a 'join' as a convenient way of closing */
/* all files, which needs to be done when it runs out of file handles to use. */
/* A destination file is always open to 'reserve' a  handle.  After  the */
/* fork  here  it  is  a  dummy destination open to the NUL device, but after a */
/* destination has been created for the first time this will be replaced by the */
/* previous destinatin file. */
/* On exit, AF is an error code. */
CPYFORK:
	ld	c,_FORK	/* Do a 'fork' so that all files can be */
	call	BDOS	/* closed by doing a 'join'. */
	ret	nz
	ld	a,b
	ld	(COPYID),a	/* Save returned id for doing a join. */
OPNUL:
	ld	de,NULDEV	/* Open a dummy handle to the NUL device */
	ld	c,_OPEN	/* to 'reserve' a handle for the */
	ld	a,0x3	/* destination file. */
	call	BDOS
	ret	nz
	ld	(iy+0x15),b	/* Save destination handle. */
	ret

SETEOF:
	bit	5,(iy+0x6)
	ret	z	/* /A on destination. */
	ld	a,0x1A
	ld	(de),a
	inc	de
	ret

/* This routine is called by the  COPY  command  to  simply  create  the */
/* destination file, and return with the error code. On entry, DE points to the */
/* filename or FIB. Before doing the 'find  new',  HL  is  pointed  to  a  null */
/* filename.  This  is  done  in case DE points to a FIB, in which case HL must */
/* point to a filename. A null filename is equivalent to *.*, which  means  use */
/* the 'template' filename in the new FIB. This needs to  be  copied  from  the */
/* source filename for both kinds of 'find new'. */
CPYCRT:
	exx
	push	de	/* Get pointer to source filename. */
	exx
	pop	bc
	ld	hl,FIB2+1	/* Copy source to here. */
CPYSRCE:
	ld	a,(bc)
	ld	(hl),a
	inc	hl
	inc	bc
	or	a
	jr	nz,CPYSRCE
	ld	hl,NULDEV+3	/* HL->null filename, in case DE->FIB. */
	ld	ix,FIB2	/* FIB for dest goes here. */
	ld	bc,_FNEW	/* Zero attributes. */
	jp	BDOS

NULDEV:
	.ascii	"NUL"	/* Name of NUL device for dummy dest. */
	.db	0

IY_TYPE:
	ld	de,TYPOPTS
	call	PARSE	/* Parse source filename. */
	call	z,CHKPAR	/* Check that something was parsed. */
	call	z,CHKEOL	/* Check for garbage on the end of line. */
	ret	nz
	ld	hl,OPTFLAG2	/* If /B not given, then default to /A. */
	bit	6,(hl)
	jr	nz,TYP20
	set	5,(hl)
TYP20:
	set	7,(hl)
	call	FIRST	/* Look for first file. */
	ret	c
	set	0,(iy+0x6)
TYP30:
	bit	5,(iy+0xA)
	jr	z,NAMBIG	/* ambiguous source filename. */
	ld	de,FIB1+1	/* Print source filename. */
	push	de
	call	DMSCR
	pop	de
UND:
	ld	a,(de)	/* Underline it with hyphens. */
	or	a
	jr	z,UNDD
	inc	de
	ld	a,45
	call	PRCHAR
	jr	UND

UNDD:
	call	LPRINT
NAMBIG:
	ld	de,FIB1	/* Attempt to open source file. */
	ld	bc,_OPEN
	ld	a,0x1	/* Not write. */
	call	BDOS
	ret	nz
	ld	(iy+0x14),b	/* Save source file handle. */
RDTYP:
	ld	de,WORKBUF	/* Start of buffer. */
	call	READ	/* Read from source file into buffer, */
	ret	nz	/* and print on screen. */
	jr	nc,RDTYP	/* Keep going if not end of file. */
	call	LPRINT	/* Else put a CR, LF on the end. */
	ld	c,_CLOSE	/* End of file reached, so close it & */
	ld	b,(iy+0x14)	/* look for next. */
	call	BDOS
	ret	nz	/* Return if error, else Z. */
	call	NEXT	/* Look for next source file. */
	jr	nc,TYP30	/* Open & read next if found. */
	ret	/* Ret with error code from NEXT. */

/* This is the CONCAT command routine. This takes  a  possibly  ambigous */
/* source  filespec  and  an unambiguous destination filename, and concatenates */
/* all the source files into  the  destination  files.  CONCAT  shares  several */
/* routines with copy, and behaves in a similar way for reading source files. */
IY_CONCAT:
	ld	de,VOPTS	/* DE -> table of valid / options. */
	call	PARSE	/* Parse source filename. */
	call	z,CHKPAR	/* Check that something was parsed. */
	call	z,PRSDEST	/* Parse destination filename. */
	ret	nz	/* Ret if error, else DE -> dest. */
	ld	a,b	/* Get parse flags for destination. */
	and	0x5	/* 'Missing parameter' if nothing */
	ld	a,E_NOPAR	/* parsed. */
	ret	z
	ex	de,hl	/* DE -> terminating character. */
	ld	(DESTADDR),hl	/* Save pointer to destination string. */
	ld	hl,OPTFLAG2	/* If /B not given at start_copy, then set /A */
	bit	6,(hl)
	jr	nz,CON40
	set	5,(hl)
CON40:
	set	7,(hl)
	ld	a,(hl)
	ld	hl,OPTFLAG1
	ld	b,(hl)	/* Save ATTRS & initialise it to parse */
	ld	(hl),a	/* destination options into it. */
	ld	l,e	/* Point HL to terminating character. */
	ld	h,d
	call	GETCH
	call	CHKOPT
	ret	nz
	call	GETCH	/* Skip separators & give error if not */
	ld	a,E_INP	/* end of line. */
	ret	nz
	ld	hl,OPTFLAG1
	ld	a,(hl)	/* Get destination / options. */
	ld	(OPTFLAG4),a	/* Save in DESTOPT. */
	and	0xBF	/* Mask out destination / B option. */
	or	b	/* Combine destination & source options. */
	ld	(hl),a	/* Restore original ATTRS. */
	xor	a	/* Ensure dest. is null-terminated. */
	ld	(de),a
	ld	(FIB2),a	/* No destination created yet. */
	ld	(iy+0x15),0xFF	/* No destination openned yet. */
	call	FIRST	/* Make sure at least one file exists ! */
	ret	c
	ld	c,_GETVFY	/* Save current verify state in case /V. */
	call	BDOS
	ld	(iy+0x16),b
	ld	de,(DESTADDR)	/* Attempt to create destination file. */
	ld	bc,_FNEW	/* Do a 'Find New' and 'Open' rather */
	ld	ix,FIB2	/* than a 'create' so that ABORT */
	call	BDOS	/* routine still works. */
	ret	nz
	ld	de,ABORT	/* Define abort routine to tidy up if an */
	push	de	/* abort occurs (eg. deletes dest if */
	ld	c,_DEFAB	/* it has not been closed yet). Also */
	call	BDOS	/* returns via here when command */
	ret	nz	/* finishes with or without error. */
	ld	de,FIB2	/* Attempt to open the new dest file. */
	ld	a,0x2	/* Not read. */
	ld	c,_OPEN
	call	BDOS
	ret	nz
	ld	(iy+0x15),b	/* Save handle of destination file. */
	bit	3,(iy+0x5)
	jr	z,NCATV
	ld	e,0xFF	/* FF => verify enabled. */
	ld	c,_VERIFY
	call	BDOS
NCATV:
	ld	de,WORKBUF
OPCAT:
	exx	/* Get another buffer full. */
	ld	de,FIB1	/* Check to see if the found source file */
	ld	b,(iy+0x15)	/* is in fact the destination file, */
	ld	c,_HTEST	/* and print the filename and a */
	call	BDOS	/* message if it is. */
	ret	nz
	or	b	/* Z => different files (OK). */
	ld	a,E_NOCAT
	jr	nz,NXTCAT	/* Go with NZ, A=error if the same file. */
	bit	5,(iy+0xA)
	ld	de,FIB1+1	/* ambiguous source specified. */
	call	nz,DMSCR
	ld	de,FIB1	/* Attempt to open source file. */
	ld	c,_OPEN
	ld	a,0x1	/* Not write. */
	call	BDOS
	ret	nz
	ld	(iy+0x14),b	/* Save source file handle. */
	exx	/* DE -> current buffer position. */
RDCAT:
	call	READ	/* Read from source file into buffer. */
	ret	nz
	jr	c,GOTEOF	/* Go if end of source file reached. */
	call	WRITE	/* Else write out entire buffer to dest. */
	ret	nz	/* DE -> back to buffer start. */
	jr	RDCAT	/* Continue reading. */

GOTEOF:
	exx	/* Save buffer ptr in DE'. */
	ld	c,_CLOSE	/* End of file reached, so close it & */
	ld	b,(iy+0x14)	/* look for next. */
	call	BDOS
	ret	nz	/* Return if error, else Z. */
NXTCAT:
	call	nz,DBADFIL	/* Print fn. & msg. if not from above. */
	call	NEXT	/* Look for next source file. */
	exx	/* DE -> current buffer position. */
	jr	nc,OPCAT	/* Open & read next if found. */
	call	z,WRITE	/* Write out remaining stuff in buffer. */
	ret	nz	/* Ret if error. */
	bit	6,(iy+0x6)
	ret	nz	/* on destination. */
	ld	hl,ENVDATA	/* Else write a ^Z on the end. */
	ld	(hl),0x1A
	ex	de,hl
	ld	hl,0x1
	ld	c,_WRITE
	ld	b,(iy+0x15)
	jp	BDOS

CPYOPTS:
	.db	84
	.db	0x1
VOPTS:
	.db	86
	.db	0x8
TYPOPTS:
	.db	65
	.db	0x20
	.db	66
	.db	0x40
	.db	72	/* /H: hidden and system files. */
	.db	0x6
	.db	80
	.db	0x0
	.db	0	/* the end of the table */

/* This routine is called from COPY, CONCAT and TYPE and reads */
/* data from the source file. */
/* After reading a buffer full, it performs any processing necessary  on */
/* the  file for ASCII copies (ie. truncating the file at the first ^Z) and for */
/* the TYPE command (ie.  converting  non-printable  characters  into  printing */
/* characters).   These checks should really be done by calling the CHKCHR BDOS */
/* function to allow for 16-bit characters, but this is far too slow (about 1/2 */
/* minute for 40K), so these  characters  are  searched  for  byte-by-byte.  In */
/* practise  this  will  not  matter  because  16-bit characters do not contain */
/* control characters. */
/* On entry, DE -> current buffer address. */
/* On exit, DE -> updated buffer address. */
/* AF = error code. */
/* AF = Z, NC => read OK, buffer full (not end of file). */
/* AF = Z, Cy => read OK, end of source file read (or ^Z in /A mode). */
/* The entry point is not at the top, but at READ. */
HLP10:
	ex	de,hl	/* HL -> next free byte in buffer. */
	ld	a,h	/* No bytes read = 0 (end of file) ? */
	or	l
	scf	/* Return C => end of file if yes. */
	ret	z	/* Z => no error. */
	push	ix	/* If fewer bytes were read than */
	pop	bc	/* requested, then read some more. */
	xor	a	/* Z => no error, NC. */
	sbc	hl,bc
	ret	z	/* Z => no error, NC => buffer full. */
READ:
	ld	hl,(EXITADDR)	/* Get top of memory, & allow an extra */
	dec	hl	/* byte for COPY /A to add ^Z on end. */
	xor	a	/* NC, no error. */
	sbc	hl,de	/* Calculate size left (ie. max. no. */
	ld	l,a	/* bytes to read) but truncate to a */
	res	0,h	/* multiple of the sector size for */
	ret	z	/* efficiency. Ret if buffer full. */
	bit	0,(iy+0x6)
	jr	z,NLIMIT
	ld	bc,0x1800	/* Limit to 6K if TYPE (this prevents it */
	sbc	hl,bc	/* from sitting there trying to read */
	add	hl,bc	/* Ks & Ks of stuff when only the */
	jr	c,NLIMIT	/* start_copy of the file is really wanted) */
	ld	h,b
NLIMIT:
	push	de	/* Save ptr to start_copy of buffer. */
	push	hl	/* Save no. bytes requested. */
	push	hl
	pop	ix	/* Save in IX too. */
	ld	c,_READ
	ld	b,(iy+0x14)
	call	BDOS
	pop	bc	/* Get no. bytes requested. */
	pop	de	/* Restore ptr. to start_copy of buffer. */
	jr	z,NRDER	/* Go if no error from read. */
	cp	E_EOF	/* Ignore end of file (no. bytes read=0 */
	ret	nz	/* in this case), but return others. */
NRDER:
	ex	de,hl	/* HL -> start_copy, DE = no. bytes read. */
	add	hl,de	/* HL = next free byte. */
	bit	0,(iy+0x6)
	jr	nz,CHKCHRS	/* Go if yes. */
	bit	5,(iy+0x3)
	jr	z,HLP10	/* Go if not. */
CHKCHRS:
	sbc	hl,de	/* Point HL back to start. */
	ld	c,e	/* BC=down counter for bytes in buffer. */
	ld	b,d
	ld	de,0x0	/* DE = no. bytes checked so far. */
	jr	CHK20

CHKN:
	inc	hl	/* Next character. */
	inc	de
	dec	bc	/* Decrement character count. */
CHK20:
	ld	a,b	/* All characters checked ? */
	or	c
	jr	z,HLP10	/* Go if yes. */
	ld	a,(hl)	/* Get character. */
	bit	5,(iy+0x3)
	jr	z,CHK30	/* Skip check if not. */
	ex	de,hl	/* DE -> next free byte in buffer. */
	sub	0x1A	/* End of file in ASCII mode ? */
	scf
	ret	z	/* Ret with Z => no error, C => EOF. */
	ex	de,hl	/* Restore pointers. */
	ld	a,(hl)	/* Get character again. */
CHK30:
	bit	0,(iy+0x6)
	jr	z,CHKN	/* printing characters. */
	bit	5,(iy+0x3)
	jr	z,PRCH
	cp	0x7F
	jr	z,PRCC
	cp	0x20	/* TYPE, so convert control characters */
	jr	nc,PRCH	/* into printing characters. */
	cp	0xD	/* Not CR or LF though ! */
	jr	z,PRCH
	cp	0xA
	jr	z,PRCH
	cp	0x9
	jr	z,PRCH
PRCC:
	xor	0x40
	push	af
	ld	a,94
	call	PRCHAR
	pop	af
PRCH:
	call	PRCHAR	/* Output directly if TYPE. */
	jr	CHKN	/* Check next character. */

WRITE:
	ld	hl,WORKBUF
WRITE2:
	push	hl
	ex	de,hl
	or	a
	sbc	hl,de
	ld	b,(iy+0x15)
	ld	c,_WRITE
	push	bc
	call	BDOS
	pop	bc
	jr	nz,WRERR
	bit	0,(iy+0x5)
	jr	z,NSURE
	ld	ix,(FILETIME)
	ld	hl,(FILEDATE)
	ld	a,0x1
	ld	c,_HFTIME
	push	bc
	call	BDOS
	pop	bc
NSURE:
	ld	c,_ENSURE	/* Ensure & flush buffers. */
	call	z,BDOS
WRERR:
	pop	de	/* Return DE -> start_copy of buffer. */
	ret	/* With error code. */

/* This routine is jumped to after  CONCAT  and  COPY  finish.  This  is */
/* either  because an abort error occured, or just because the command returned */
/* successfully or with an error. In both cases, the destination file handle is */
/* closed and then the destination file is deleted if A<>0. */
ABORT:
	ld	de,CLI_ABORT	/* Stop recursion if another abort. */
	push	de	/* Also return to here. */
	push	bc	/* Save secondary error in case abort. */
	push	af	/* Save error code from CONCAT or COPY. */
	ld	c,_DEFAB
	call	BDOS	/* (error ignored) */
	ld	e,(iy+0x16)	/* Restore the saved verify state. */
	ld	c,_VERIFY
	call	BDOS
	ld	b,(iy+0x15)	/* Close the destination file. */
	ld	c,_CLOSE
	call	BDOS	/* (error ignored) */
	pop	af	/* Get back error code. */
	push	af	/* Delete the possibly partial */
	ld	de,FIB2	/* destination file if error. */
	ld	c,_DELETE
	or	a
	jr	z,NODEL
	cp	E_ABORT
NODEL:
	call	nz,BDOS
	pop	af
	pop	bc	/* Get possible secondary error code. */
	ret	/* Return with command's error. */

/* This little routine is called from  COPY  and  CONCAT  to  parse  the */
/* destination filename. */
PRSDEST:
	ld	b,0x0	/* Not parsing a valume name. */
	ld	c,_PARSE
	ex	de,hl	/* DE -> start_copy of string. */
	push	de
	call	BDOS
	ex	de,hl	/* HL -> terminating character. */
	pop	de	/* DE -> start_copy of filename string. */
	ret	nz	/* Return if error. */
	push	hl
	call	GETCH
	pop	hl
	jr	z,TERMOK	/* End of line is OK. */
	cp	47	/* / is OK as path string terminator. */
	jr	z,TERMOK
	ld	a,E_IPATH	/* 'Invalid pathname' if terminator is */
	ret	/* not a separator. */

TERMOK:
	ld	a,b	/* Set ambiguous bit if null last item. */
	and	0x18
	jr	nz,TER10
	set	5,b
TER10:
	xor	a	/* Else no error. */
	ret
__endasm;
