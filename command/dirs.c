__asm
	.text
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

/* The ATDIR/ATTRIB, RMDIR/DEL, MVDIR/MOVE/RNDIR/REN commands. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* This module contains the command routines for the commands which deal */
/* with  sub-directories  on  the  disk, such as CHDIR, RMDIR, RNDIR, MVDIR and */
/* ATDIR. These routines have much in common with the 'file'  versions  of  the */
/* commands  such  as RENAME and ATTR, and so these commands are in this module */
/* too. */
/* The following entry points are for ATDIR and ATTRIB. */
/* ATTRIB with no + or - letter lists the files with their attributes */
/* (the filespec may then be left out, as in DIR), and /S takes in the */
/* subdirectories too (see ATTREE). The letters are R, H and A: a */
/* system IO.SYS or MSXDOS.SYS would not boot, so S is not set here. */
IY_ATDIR:
	scf	/* Cy => directories only, else files. */
IY_ATTRIB:
	ex	af,af
	ld	de,0x0	/* Initialise + and - letter flags */
	ld	(ATTRIB1),de	/* ('+' <- 0, '-' <- FF). */
	call	PARSAT	/* Parse R and H attributes. */
	ret	nz
	exx	/* Save text pointer. */
	ld	hl,ATTRIB1	/* Give error if both + and - letter */
	ld	a,(hl)	/* given. */
	ld	c,a
	inc	hl
	and	(hl)
	ld	a,E_IATTR
	ret	nz
	ld	a,c	/* No attributes to set or reset: */
	or	(hl)	/* ATTRIB lists them, ATDIR gives */
	jr	nz,AT05	/* an error. */
	ex	af,af
	ld	a,E_NOPAR
	ret	c
	ex	af,af
	xor	a
AT05:
	ld	(ATRLIST),a	/* 0 => list the attributes. */
	ld	a,(hl)	/* Convert '-' flags into mask. */
	cpl
	ld	(hl),a
	exx
	ex	af,af
	ld	de,SPHROPTS	/* DE -> table of valid / options. */
	call	PARSE
	ret	nz
	ld	a,(ATRLIST)	/* A filespec is needed unless */
	or	a	/* listing. */
	call	nz,CHKPAR
	call	z,CHKEOL
	ret	nz
	ld	hl,ATLOOP	/* /S: the subdirectories too. */
	ld	a,(OPTFLAG1)
	rrca
	jr	c,ATTREE
ATLOOP:	/* The files of one filespec. */
	call	FIRST
AT10:
	ret	c	/* Ret if done. */
	call	ATONE
	call	NEXT	/* Look for next file. */
	jr	AT10

/* ATONE: the file in FIB1, its attributes changed or shown. */
ATONE:
	ld	a,(ATRLIST)
	or	a
	jr	z,ATSHOW
	ld	a,(FIB1+0xE)	/* Get current attributes. */
	ld	hl,ATTRIB1
	or	(hl)	/* Set '+' attributes. */
	inc	hl
	and	(hl)	/* Clear '-' attributes. */
	ld	l,a	/* L=new attributes. */
	ld	de,FIB1
	ld	c,_ATTR
	ld	a,0x1	/* A=1 => set attributes. */
	call	BDOS	/* Attempt to change attributes. */
	jp	nz,DBADFIL	/* Print filename & error if error. */
	ret

/* ATSHOW: "RHSA  D:\PATH\NAME", each letter or a space. */
ATSHOW:
	ld	a,(FIB1+0xE)
	ld	c,a
	ld	a,82	/* R */
	bit	0,c
	call	SPACE_Q
	ld	a,72	/* H */
	bit	1,c
	call	SPACE_Q
	ld	a,83	/* S */
	bit	2,c
	call	SPACE_Q
	ld	a,65	/* A */
	bit	5,c
	call	SPACE_Q
	call	SPACE
	call	SPACE
	ld	a,(FIB1+0x19)	/* The drive of the file, */
	add	a,64
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	ld	a,92
	call	PRCHAR
	ld	de,XBUF1	/* its directory (the whole path of */
	ld	c,_WPATH	/* the search, from the root, less */
	call	BDOS	/* its last item), */
	ret	nz
	ld	(hl),a
	call	PRTSTR
	ld	de,FIB1+1	/* and its name. */
	call	PRTSTR
	jp	LPRINT

/* ATTREE: ATTRIB /S and DIR /S. Each item of the compound filespec is */
/* split into its directory (ATRPATH) and its last item (ATRPAT); the */
/* routine at HL (ATLOOP, or DIRONE) does the string ATRPATH+ATRPAT, as */
/* FIRST and NEXT take it, in the directory and then in each */
/* subdirectory below it in turn; it returns Z, or NZ with the error */
/* (.NOFILE is no error here). */
/* The subdirectories are walked without a stack of FIBs: ATRIDX holds */
/* for each level the index of the subdirectory being done, which is */
/* found again with a new search when going on with the next one. */
ATTREE:
	ld	(ATRCB),hl
	ld	hl,OPTFLAG2	/* All the options, for each search. */
	ld	a,(OPTFLAG1)
	or	(hl)
	ld	(hl),a
	ld	hl,0x0
	ld	(ATRFND),hl	/* No files found yet. */
	ld	hl,(SRCHADDR)
ATT10:
	call	CHKOPT	/* Skip the options before the item. */
	ret	nz
	push	hl	/* HL -> start of the item. */
	call	PARSE_ITEM	/* DE -> its end, HL -> after it. */
	pop	bc
	ret	nz
	push	hl
	ld	hl,(LASTITEM)	/* Its directory: up to the last */
	or	a	/* item. */
	sbc	hl,bc
	ld	a,h
	or	a
	jp	nz,ATTLONG
	ld	a,l
	cp	0x40
	jp	nc,ATTLONG
	push	de
	ld	e,c
	ld	d,b
	ld	b,h
	ld	c,l
	ld	hl,ATRPATH
	ex	de,hl
	call	ATCOPY
	pop	de
	ld	hl,(LASTITEM)	/* And the last item. */
	ex	de,hl
	or	a
	sbc	hl,de
	ld	a,h
	or	a
	jp	nz,ATTLONG
	ld	a,l
	cp	0xD
	jp	nc,ATTLONG
	ld	b,h
	ld	c,l
	ex	de,hl
	ld	de,ATRPAT
	call	ATCOPY
	xor	a
	ld	(ATRLVL),a
ATT20:
	call	ATFILES	/* The files of the directory. */
	jr	nz,ATTERR
	xor	a
	ld	(ATRDIR),a	/* The first subdirectory, */
	ld	(ATRDIR+1),a	/* index 0. */
ATT30:
	call	ATSUBDIR	/* The subdirectory ATRDIR. */
	jr	nz,ATTERR
	jr	c,ATT40	/* None: back up. */
	call	ATDOWN	/* ATRPATH += name\ (a path too long: */
	jr	c,ATT35	/* on to the next one; 63 characters */
		/* are 31 levels at most). */
	ld	hl,ATRLVL	/* Down into it, saving the index */
	inc	(hl)	/* of the level. */
	call	ATIDX
	ld	de,(ATRDIR)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	jr	ATT20
ATT35:
	ld	hl,(ATRDIR)
	inc	hl
	ld	(ATRDIR),hl
	jr	ATT30
ATT40:
	ld	a,(ATRLVL)	/* Up a level, on to the next */
	or	a	/* subdirectory there. */
	jr	z,ATT50
	call	ATUP
	ld	hl,ATRLVL
	ld	a,(hl)
	dec	(hl)
ATT45:
	call	ATIDXA	/* HL -> index of the level A. */
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	de
	ld	(ATRDIR),de
	jr	ATT30
ATT50:
	pop	hl	/* The next item, after a '+'. */
	ld	a,(hl)
	cp	43
	jr	nz,ATT60
	inc	hl
	call	GETCH
	jp	ATT10
ATT60:
	ld	hl,(ATRFND)	/* .NOFILE if nothing at all was */
	ld	a,h	/* found. */
	or	l
	ld	a,E_NOFIL
	ret	z
	xor	a
	ret

ATTLONG:
	ld	a,E_PLONG
ATTERR:
	pop	hl
	or	a
	ret

SPHROPTS:
	.db	83	/* /S: the subdirectories too. */
	.db	0x1
	.db	80
	.db	0x0
	.db	72	/* /H: hidden and system files. */
	.db	0x6
	.db	0

/* ATCOPY: BC bytes from HL to DE, and a null after them. */
ATCOPY:
	ld	a,b
	or	c
	jr	z,ATC10
	ldir
ATC10:
	xor	a
	ld	(de),a
	ret

/* ATIDX: HL -> the index of the level ATRLVL in ATRIDX (ATIDXA: of the */
/* level A). */
ATIDX:
	ld	a,(ATRLVL)
ATIDXA:
	add	a,a
	ld	e,a
	ld	d,0x0
	ld	hl,ATRIDX-2
	add	hl,de
	ret

/* ATFILES: the routine ATRCB over ATRPATH+ATRPAT (in XBUF2). Z if */
/* done (no file is no error here), else NZ and A = the error. */
ATFILES:
	ld	hl,ATRPATH
	ld	de,XBUF2
	call	ATCAT
	ld	hl,ATRPAT
	call	ATCAT
	ld	hl,XBUF2
	ld	(SRCHADDR),hl
	call	PARSE_ITEM	/* Its parse flags, for NEXT. */
	ret	nz
	ld	(iy+0xA),b
	ld	a,0xFF	/* One item. */
	ld	(UNKNOWN3),a
	ld	hl,(ATRCB)
	call	ATJP
	push	af
	ld	hl,(ATRFND)	/* Count the files found. */
	ld	de,(FILESFND)
	add	hl,de
	ld	(ATRFND),hl
	pop	af
	ret	z
	cp	E_NOFIL
	ret	z
	or	a
	ret

ATJP:
	jp	(hl)

/* ATCAT: the string at HL appended at DE (DE -> its null after). */
ATCAT:
	ld	a,(hl)
	ld	(de),a
	or	a
	ret	z
	inc	hl
	inc	de
	jr	ATCAT

/* ATSUBDIR: the subdirectory number ATRDIR of ATRPATH into FIB2 ("." */
/* and ".." left out, hidden ones only with /H). NC and Z if found, C */
/* and Z if there is no such one, NZ and A = the error. */
ATSUBDIR:
	ld	hl,(ATRDIR)
	push	hl
	ld	de,ATRPATH
	ld	ix,FIB2
	ld	a,(OPTFLAG2)	/* Hidden ones with /H. */
	and	0x6
	or	0x10
	ld	b,a
	ld	c,_FFIRST
ATS10:
	call	BDOS
	pop	hl
	jr	nz,ATS40
	ld	a,(FIB2+0xE)
	bit	4,a	/* Not a directory, */
	jr	z,ATS20
	ld	a,(FIB2+1)
	cp	46	/* or "." or "..": not counted. */
	jr	z,ATS20
	ld	a,h
	or	l
	ret	z	/* This one: NC, Z. */
	dec	hl
ATS20:
	push	hl
	ld	ix,FIB2
	ld	c,_FNEXT
	jr	ATS10
ATS40:
	cp	E_NOFIL	/* No more: C and Z. */
	scf
	ret	z
	or	a
	ccf
	ret

/* ATDOWN: the name in FIB2 and a \ added to ATRPATH; C if too long. */
ATDOWN:
	ld	hl,ATRPATH
	xor	a
	ld	bc,0x0
	cpir
	dec	hl	/* HL -> the null. */
	ld	a,c	/* -BC-1 = the length. */
	cpl
	ld	c,a
	ld	a,b
	cpl
	ld	b,a
	push	hl
	ld	hl,0x40-14
	or	a
	sbc	hl,bc
	pop	de
	ret	c
	ld	hl,FIB2+1
	call	ATCAT
	ld	a,92
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	ret

/* ATUP: the last directory (and its \) taken off ATRPATH. */
ATUP:
	ld	hl,ATRPATH
	xor	a
	ld	bc,0x0
	cpir
	dec	hl	/* HL -> the null, */
	dec	hl	/* HL -> the last \. */
ATU10:
	dec	hl
	ld	a,(hl)
	cp	92
	jr	z,ATU20
	cp	58
	jr	z,ATU20
	ld	de,ATRPATH
	or	a
	push	hl
	sbc	hl,de
	pop	hl
	jr	nz,ATU10
	dec	hl	/* At the start: all of it goes. */
ATU20:
	inc	hl
	ld	(hl),0x0
	ret

GETAT:
	call	GETCH
PARSAT:
	ld	bc,ATTRIB1	/* BC -> + letter flags. */
	ld	a,(hl)
	cp	43	/* '+' attribute ? */
	jr	z,GOTPL	/* Go if yes. */
	inc	bc	/* Point to - letter flags. */
	cp	45	/* '-' attribute ? */
	jr	nz,NMR10	/* Return no error if not. */
GOTPL:
	inc	hl
	ld	a,(hl)
	inc	hl
	call	UC
	cp	82
	jr	nz,GOT140
	ex	af,af
	push	af
	ex	af,af
	pop	af
	sbc	a,a
	and	E_IATTR
	ret	nz
	ld	a,(bc)
	set	0,a
	ld	(bc),a
	jr	GETAT

GOT140:
	cp	65
	jr	nz,NMR
	ex	af,af
	push	af
	ex	af,af
	pop	af
	sbc	a,a
	and	E_IATTR
	ret	nz
	ld	a,(bc)
	set	5,a
	ld	(bc),a
	jr	GETAT

NMR:
	cp	72	/* H ? */
	ld	a,E_IATTR	/* Invalid attribute letter if not. */
	ret	nz
	ld	a,(bc)
	set	1,a
	ld	(bc),a
	jr	GETAT	/* Check for next + or - letter. */

NMR10:
	xor	a
	ret

/* Below are the entry points for RMDIR and ERASE. */
/* If the search filename is totally ambiguous ie. *.*, then an 'Are you */
/* sure  ?'  prompt  is printed. This test is made by checking the last item of */
/* the whole path string for ????????.???, which is a lot easier  than  testing */
/* the user's string. */
IY_RMDIR:
	scf	/* Cy => directories only, else files. */
IY_ERASE:
	ld	de,SPHOPTS	/* DE -> table of valid / options. */
	call	PARSE	/* Parse filenames. */
	call	z,CHKPAR	/* Check something was parsed. */
	call	z,CHKEOL	/* Check for garbage. */
	call	z,FIRST	/* Find the first file to delete. */
	ld	de,ENVDATA	/* Get the whole path string for *.* */
	ld	c,_WPATH	/* testing. */
	call	z,BDOS
	ret	nz	/* Return if any errors from above. */
	bit	4,(iy+0x8)
	jr	nz,DELOOP	/* print a prompt if *.*. */
	call	AMBIG_Q	/* Check for total ambiguity. */
	ld	a,0x14
	call	z,YN	/* 'Are you sure ?' if *.*. */
	ld	a,0x0
	ret	z	/* Return with no error if not sure. */
DELOOP:
	ld	de,FIB1	/* DE -> FIB for found file. */
	ld	c,_DELETE
	call	BDOS	/* Attempt to delete file. */
	call	nz,DBADFIL	/* Print filename & error if failed. */
	call	NEXT	/* Look for next file. */
	jr	nc,DELOOP	/* Delete it if found. */
	ret	/* Else return. */

AMBIG_Q:
	ld	b,0x8	/* First check for 8 '?'s. */
	call	CHKAMB
	ret	nz	/* Return if filename not '????????'. */
	ld	a,(hl)
	cp	0x2E
	ret	nz	/* Return if not '.' after filename. */
	inc	hl
	ld	b,0x3	/* Check extension is ambiguous. */
CHKAMB:
	ld	a,(hl)	/* Get character from filename. */
	cp	0x3F	/* Check it's a '?'. */
	ret	nz	/* Return with NZ if it's not. */
	inc	hl	/* Else check next. */
	djnz	CHKAMB
	ret	/* Ret with Z if all '?'s. */

/* This subroutine is called to get a 'Y/N' response. */
/* On entry, A contains a message number to be printed first. */
/* On exit, Z is set if the response was not 'Y'. */
YN:
	ld	c,a	/* Save message number. */
DYN:
	call	DMESS	/* Print message first. */
	push	bc
	call	INCH	/* Get a character in L, print CRLF. */
	pop	bc
	ld	a,0x1
	call	CHKCHR	/* Check response for 'N'. */
	ret	c	/* Return with Z and C if 'N'. */
	ld	a,0x0
	call	CHKCHR	/* Check response for 'Y'. */
	sbc	a,a	/* Return with NZ and C if 'Y'. */
	ret	c
	ld	a,c	/* Get initial message again. */
	jr	DYN

CHKCHR:
	call	GETMSG
CHK:
	ld	a,(de)	/* Get character from string. */
	or	a
	ret	z	/* Ret with NC if end of string. */
	inc	de
	cp	l	/* Same as user's response ? */
	jr	nz,CHK	/* Check next character if not. */
	scf	/* Else return C and Z. */
	ret

/* When a command such as ERASE gets an error  from  the  function  call */
/* that  performs the function (eg. the DELETE function call) then this routine */
/* is called to print out the filename and the error. */
/* The entry point DBADF is called from COPY, in which  case  the  error */
/* code  is in C (normally in A) and the filename is pointed to by DE (normally */
/* in FIB). */
/* On entry, A contains the error code from the erroneous function call. */
DBADFIL:
	ld	c,a	/* Save the error code. */
	ld	de,FIB1+1	/* Print out the filename. */
DBADF:
	call	PRTSTR
	ld	a,0x15
	call	DMESS
	ld	b,c
	ld	c,0x66
	ld	de,ENVDATA
	call	BDOS
	call	PRTSTR
	jp	LPRINT

/* These are the move and rename command  routines.  The  parameters  to */
/* MOVE,  MVDIR, RENAME and RNDIR are all very similar, and so they all use the */
/* same routine. */
IY_MVDIR:
	scf	/* C => find directories, else files. */
IY_MOVE:
	inc	a	/* Z => move, else rename. */
	.db	0x6	/* Skip RNDIR entry point. */
IY_RNDIR:
	scf
IY_RENAME:
	push	af	/* Save RENAME/RNDIR/MOVE/MVDIR flags. */
	ld	de,SPHOPTS
	call	PARSE	/* Parse source filename. */
	call	z,CHKPAR	/* Check something was parsed. */
	ex	af,af
	pop	af
	ex	af,af
	ret	nz
	ex	af,af
	ld	a,_MOVE	/* Assume MOVE. */
	jr	z,MV10	/* Go if MOVE or MVDIR. */
	ld	a,_RENAME	/* Else RENAME or RNDIR. */
	ex	af,af
	or	(hl)	/* Else check that the second parameter */
	ld	a,E_NOPAR	/* to rename was given. */
	ret	z
	ex	af,af
MV10:
	ex	af,af
	call	PRS	/* Parse second item. */
	call	z,GCHKEOL	/* Check for garbage on end of line. */
	ret	nz
	ld	(hl),a	/* Terminate second parameter. */
	push	de	/* Save ptr to second item. */
	call	FIRST
	pop	hl
MV20:
	ret	c	/* Ret if all done. */
	push	hl	/* Save pointer to second parameter. */
	ld	de,FIB1
	ex	af,af
	ld	c,a	/* Get function code for MOVE/RENAME. */
	ex	af,af
	call	BDOS	/* Attempt to do the move/rename. */
	call	nz,DBADFIL	/* Print filename & error if any. */
	call	NEXT
	pop	hl
	jr	MV20
__endasm;
