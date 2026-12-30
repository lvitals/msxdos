__asm
	.text
start_misc:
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

/* Date, time and number formatting and conversion, command line */
/* parsing helpers, environment item access and ON/OFF parsing. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* Displays the date in the FIB date field pointed to by HL. The date is */
/* output in the format specified by the bottom 6 bits of DT-FORM. On entry, if */
/* C is FF then the century (19 or 20) is printed in from of the year (as  from */
/* the DATE command) else just the year is printed. */
DDATE:
	ld	a,(hl)	/* Get LSB. */
	and	0x1F	/* Bits 0-4 are the day. */
	ld	b,a
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	srl	h	/* H=year (bits 9 to 15). */
	rla
	rla
	rla
	rla
	and	0xF
	ld	l,a	/* L=month (bits 5-8). */
	ld	a,h	/* Get year. */
	cp	0x14	/* If C=FF, then print 19 or 20 as the */
	ld	a,0x14	/* century followed by the year, else */
	sbc	a,0x0	/* just print the year. */
	and	c	/* NZ => print century. */
	ld	c,a	/* In main loop, C printed if non-zero. */
	ld	a,(DATEFORM)	/* Get format variable. */
	add	a,a	/* Top two bits not used for date. */
	add	a,a
	jr	nz,DDA10	/* If zero, then default to UK format. */
/* ;   (should never occur). */
	ld	a,0x6C
DDA10:
	ld	d,0x3	/* Output 3 parts of the date. */
	ld	e,0x20	/* Print a leading space. */
DD20:
	rlca
	rlca
	push	af
	push	de
	and	0x3
	jr	z,DDM10
	sub	0x2
	ld	a,l
	jr	z,DDM10
	ld	a,b
	ccf
	jr	nc,DDM10
	ld	a,h
	add	a,0x50
	scf
DDM10:
	ld	(ix),e
	inc	ix
	push	af
	sbc	a,a
	and	c
	call	nz,PRFIG2
	pop	af
	cp	0x64
	jr	c,DD40
	sub	0x64
DD40:
	ld	d,0xFF
	call	PRFIG2
	pop	de
	pop	af
	ld	e,0x2D
	dec	d
	jr	nz,DD20
	ld	(ix),d
	ret

/* Displays the time in the FIB time field pointed to by HL  (MSB).  The */
/* time  is  displayed  in  12  or 24 hour format depending on the state of the */
/* variable TM_FORM (0 => 24 hour, else 12 hour). On exit, A=last character to */
/* print, which is either space, 'a' or 'p'. */
DTIME:
	call	PRSPC2	/* Print a space. */
	ld	b,0x0	/* Zero 24 hour flag. */
	ld	a,(hl)	/* Get hours (bits 11-15). */
	rra
	rra
	rra
	and	0x1F
	ld	d,a	/* Save hours. */
	ld	b,0x20	/* In case 24 hour. */
	ld	a,(TIMEFORM)
	or	a	/* 24 hour format ? */
	ld	a,d
	jr	z,DT10	/* Go if yes. */
	ld	b,0x61	/* In case am. */
	cp	0xC
	jr	c,DT5	/* Go if am. */
	sub	0xC	/* Else pm. */
	ld	b,0x70
DT5:
	or	a
	jr	nz,DT10
	ld	a,0xC
DT10:
	ld	d,48
	call	PRFIG2
	ld	(ix),58
	inc	ix
	ld	a,(hl)
	dec	hl
	rl	(hl)
	rla
	rl	(hl)
	rla
	rl	(hl)
	rla
	and	0x3F
	ld	d,0xFF
	call	PRFIG2
	ld	a,b
	ld	(ix),0x0
	ret

DDT:
	ld	e,48-1
DDT10:
	sub	0xA
	inc	e
	jr	nc,DDT10
	push	af
	ld	a,e
	cp	d
	call	SPACE_Q
	pop	af
	add	a,58
	jp	PRCHAR

PRFIG2:
	ld	e,48-1
PRF10:
	sub	0xA
	inc	e
	jr	nc,PRF10
	push	af
	ld	a,e
	cp	d
	call	PRDIG2
	pop	af
	add	a,58
	ld	(ix),a
	inc	ix
	ret

/* The same as PRLEN2, but the number at VALUEL is already in K. */
PRKB:
	ex	af,af
	ld	hl,VALUEL+3
	ld	d,0x7
	ld	e,0x8
	jr	DBYTES

PRLEN:
	xor	a
PRLEN2:
	ex	af,af
	ld	hl,VALUEL
	ld	d,0xB
	ld	e,0xC
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	or	(hl)
	jr	nz,DK
	ld	a,b
	and	0xFC
	jr	z,DBYTES
DK:
	ld	d,0x7	/* Print in Ks, not bytes. */
	ld	e,0x8
/* LD     DE,__K##*256+__KS##     ; L80 can't do this ! */
	ld	c,0xA	/* Shift 10 times to divide by 1024. */
DK10:
	push	hl	/* Save ptr to last digit. */
	ld	b,0x4	/* Shift 4 bytes. */
	or	a	/* Clear carry. */
DK20:
	rr	(hl)
	dec	hl
	djnz	DK20
	pop	hl	/* Restore ptr to last byte. */
	dec	c
	jr	nz,DK10	/* Shift again if necessary. */
DBYTES:	/* PRKB joins here. */
	ld	a,(hl)	/* See if singular message needed. */
	dec	hl
	or	(hl)
	dec	hl
	or	(hl)
	dec	hl
	ld	c,(hl)
	dec	c
	or	c	/* Z => singular, else plural. */
	ld	a,d
	jr	z,DPLUR
	ld	a,e
DPLUR:
	push	af
	ex	de,hl
	ex	af,af
	ld	ix,XBUF1
	push	ix
	call	D32
	pop	de
	call	PRTSTR
	pop	af
	jp	DMESS

/* Displays the 16-bit number in HL. */
D8:
	ld	l,a
	ld	h,0x0
D16:
	xor	a	/* No leading characters. */
	ld	(VALUEL),hl	/* Save number in buffer. */
	ld	h,a
	ld	l,a
	ld	(VALUEH),hl	/* Turn it into a 32 bit number. */
	ld	de,VALUEL
D32:
	exx
	push	bc	/* BC' is live in the callers (DIR */
	ld	c,a	/* keeps its /W and /2 layout */
	ld	e,0x0	/* state there). */
	ld	d,48	/* C'=lead char, applied only from the */
	exx	/* 10,000,000 entry on (see D32.10): */
/* the two larger entries never emit */
/* it, so the classic 8-position */
/* padded fields keep their width for */
/* values below 100,000,000. */
	ld	hl,P10TAB	/* Giant 32-bit power-of-ten table. */
D32_10:
	ld	a,(hl)	/* LSB from table. */
	cp	0x80	/* The 10,000,000 entry (the only one */
	jr	nz,D32_14	/* with LSB #80) ? */
	exx	/* Yes: start_misc emitting the lead char, */
	ld	a,e	/* unless a digit from the two larger */
	or	a	/* entries already switched the lead */
	jr	nz,D32_12	/* char to '0'. */
	ld	e,c
D32_12:
	exx
	ld	a,(hl)
D32_14:
	dec	a	/* Last entry ? */
	jr	nz,D32_20	/* Go if not. */
	exx	/* Else force leading char to '0'. */
	ld	e,d
	exx
D32_20:
	xor	a	/* Divide by subtraction, Cy clear. */
	ld	c,a	/* Subtraction count. */
D32_30:
	push	hl	/* Save table pointer. */
	push	de	/* Save number pointer. */
	ld	b,0x4	/* Iteration count. */
D32_40:
	ld	a,(de)
	sbc	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	djnz	D32_40
	pop	de
	pop	hl
	inc	c
	jr	nc,D32_30
	call	ADD32
	ld	a,c
	exx
	dec	a
	jr	z,DMI10
	add	a,d
	ld	e,d
	.db	0x2E
DMI10:
	or	e
	jr	z,DMI20
	ld	(ix),a
	inc	ix
DMI20:
	exx
	ld	a,(hl)
	inc	a
	jr	nz,D32_10
	ld	(ix),0x0
	exx
	pop	bc
	exx
	ret

P10TAB:
	.db	0x0, 0xCA, 0x9A, 0x3B	/* 1,000,000,000 */
	.db	0x0, 0xE1, 0xF5, 0x5	/* 100,000,000 */
	.db	0x80, 0x96, 0x98, 0x0	/* 10,000,000 */
	.db	0x40, 0x42, 0xF, 0x0	/* 1,000,000 */
	.db	0xA0, 0x86, 0x1, 0x0	/* 100,000 */
	.db	0x10, 0x27, 0x0, 0x0	/* 10,000 */
	.db	0xE8, 0x3, 0x0, 0x0	/* 1,000 */
	.db	0x64, 0x0, 0x0, 0x0	/* 100 */
	.db	0xA, 0x0, 0x0, 0x0	/* 10 */
	.db	0x1, 0x0, 0x0, 0x0	/* 1 */
	.db	0xFF	/* End of table. */

ADD32:
	push	de
	ld	b,0x4
	or	a	/* Clear cy for first iteration. */
AD10:
	ld	a,(de)	/* Add back last iteration. */
	adc	a,(hl)
	ld	(de),a
	inc	hl	/* Leave HL->next table entry. */
	inc	de
	djnz	AD10
	pop	de
	ret

/* This routine skips HL past separator characters, which  are  used  to */
/* separate  parameters  to  commands. This is a little more comlicated than it */
/* may  at  first  seem,  since  it  is  convenient if a parameter separator is */
/* defined as BLANKS or [BLANKS] CHAR [BLANKS], where BLANKS means one or  more */
/* spaces or tabs, CHAR means one of the valid sepearator characters "; , or =" */
/* and [..] means that the enclosed item is optional. Thus  all  the  following */
/* are  valid  ways  of specifying the first parameter as 'a' and the second as */
/* 'b':  "a b"   "a,b"   "a, b"   "a  ,b"   "a , b". */
/* DTSKIP is similar to SKIP, but skips passed separators that are valid */
/* separators for each number in a date or time string. */
/* On entry, HL points to the separator start. */
/* On exit,  HL points to the first invalid character or end of line. */
/* A contains the character at (HL). */
/* Cy set => HL -> invalid separator character. */
/* NC & Z  => HL -> end of line. */
/* NC & NZ => HL -> next character after separator. */
/* Only HL and AF are corrupted. */
GETCH:
	ld	a,(hl)	/* Skip HL past separator characters */
	call	SEP_Q	/* If not a separator character then */
	ret	nz	/* just return. */
	ld	a,(hl)	/* Get character. */
	call	BLANK_Q	/* First character a space or tab ? */
	jr	nz,SKP10	/* Deal with CHAR [BLANKS] if not. */
	call	STRIP	/* Else deal with BLANKS [CHAR [BLANKS]]. */
	call	SKP10
	or	a	/* Never an error if leading space. */
	ret	/* With NC, and Z if end of line. */

SKP10:
	or	a
	ret	z
	call	SEP_Q	/* Valid CHAR ? */
	scf
	ret	nz	/* Return with Cy if not. */
STP10:
	inc	hl	/* Else skip CHAR and trailing BLANKS. */
STRIP:
	ld	a,(hl)	/* Get character. */
	call	BLANK_Q	/* Space or tab ? */
	jr	c,STP10	/* Ignore if yes. */
	ret	/* Else return NC, and Z if end of line. */

SEP_Q:
	cp	44	/* Z if valid CHAR, else NZ. */
	ret	z	/* Z if comma. */
	cp	59
	ret	z	/* Z if semi-colon. */
	cp	61
	ret	z	/* Z if equals. */
	cp	32
	ret	z	/* Z if space. */
	cp	0x9
	ret	z	/* Z if tab. */
	or	a	/* Else Z if end of line, else NZ. */
	ret

BLANK_Q:
	cp	32	/* C if blank,Z if blank or end of line. */
	scf
	ret	z	/* C and Z if space. */
	cp	0x9
	scf
	ret	z	/* C and Z if tab. */
	or	a	/* Else NC, and Z if end of line. */
	ret

DTSKIP:
	ld	a,(hl)	/* As SKIP above. */
	call	BLANK_Q
	jr	nz,DTS10
	call	STRIP
	call	DTS10
	or	a
	ret

DTS10:
	or	a
	ret	z
	call	SEP_Q
	jr	z,STP10
	cp	58
	jr	z,STP10
	cp	44
	ret	c
	cp	47+1
	ccf
	ret	c
	jr	STP10

/* This routine is called at the start_misc of most functions, and  parses  a */
/* drive/path/filename on the command line by calling the BDOS parse function. */
/* The items parsed may be path strings separated by '+', and these will */
/* be  look to the outside world as though just one ambiguous filename had been */
/* parsed. / options are also parsed, and a bit is set in ATTRS (according to a */
/* table  whose  pointer is passed to the routine) for each option. An error is */
/* returned if a given option is not in the table. */
/* The bits are set in ATTRS (the search attributes used  by  FIRST  and */
/* NEXT) because the /H option sets the appropriate bit, and also the directory */
/* bit gets set for the directory only commands (eg. RNDIR, MVDIR). FIRST needs */
/* to  parse  each item again as it needs them, and since this calls PARSE_ITEM */
/* below, also accumulates / option flags in ATTRS.   Thus  when  it  is  first */
/* called, FIRST saves the value of ATTRS in SWITCHES, and then each time it is */
/* called, it initialises ATTRS before parsing the  item.  Before  parsing  the */
/* items,  PARSE  parses the initial / options and saves them in INIATR, and it */
/* is this value that FIRST uses to initialise ATTRS.  This  ensures  that  the */
/* initial  / options given apply over the whole command, but any given after a */
/* filename apply only to  that  filename.  Thus,  during  the  command,  ATTRS */
/* contains  the  flags  for  the  options to use on the current filename being */
/* searched, whilst SWITCHES contains other / options  for  the  whole  command */
/* which may appear anywhere on the command line. */
/* A  fiddle  is  done here to treat /P specially. Also /A is fiddled to */
/* reset the /B bit, and /B resets the /A bit (used in COPY and CONCAT). */
/* On entry, HL -> Start of the drive/path/filename string. */
/* DE -> Table of valid / switch options. */
/* Carry set for 'directory' commands (eg. RNDIR), else reset. */
/* On exit,   B =  Flags from Parse Path. */
/* AF =  Error code (may be internally generated or from BDOS). */
/* HL -> following parameter on command line. */
/* DE -> terminating character (may =HL). */
PARSE:
	ld	(OPTADDR),de	/* Save pointer to options table. */
	ex	de,hl	/* Save pointer to command line. */
	sbc	a,a	/* 0 => files, FF => directories. */
	and	0x10	/* Set ATDIR bit if directory command. */
	ld	(OPTFLAG1),a	/* ATTRS=0 if files command, else ATDIR. */
	ld	hl,DIRFLAG
	or	(hl)	/* Set ONLYD bit in FLAGS to find only */
	ld	(hl),a	/* directories if directory command. */
	ex	de,hl	/* HL -> command line. */
	ld	(SRCHADDR),hl	/* Save pointer to start. */
	call	CHKOPT	/* Skip initial options. */
	ret	nz
	dec	a
	ld	(UNKNOWN3),a	/* Number of '+'s parsed. */
	ld	a,(OPTFLAG1)	/* Save first / options given as default */
	ld	(OPTFLAG2),a	/* / switch settings. */
	call	PARSE_ITEM	/* Parse first item. */
	ret	nz	/* Return if error. */
	ld	(iy+0xA),b	/* Save parse flags for first filename. */
	ld	a,c	/* Get drive. */
	ld	(LOGDRV2),a	/* Save it for command to use. */
	xor	a	/* Skip next call & return. */
PRS10_misc:
	call	nz,PARSE_ITEM	/* Parse a filename etc. */
	ret	nz	/* Return if error. */
	ld	a,(hl)	/* Get terminating character. */
	or	a
	ret	z	/* Ret if end of string. */
	cp	43	/* '+' another filename ? */
	jr	nz,PIT20	/* Return with no error if not. */
	inc	hl	/* Point passed '+'. */
	call	GETCH	/* Ignore separator characters. */
	call	CHKOPT	/* Check for / options. */
	ret	nz	/* Return if error. */
	ld	a,(UNKNOWN3)	/* Increment count of number of items. */
	inc	a
	ld	(UNKNOWN3),a
	set	5,(iy+0xA)
	inc	a	/* NZ. */
	jr	PRS10_misc	/* Go with NZ to parse next item. */

PARSE_ITEM:
	ld	bc,_PARSE	/* Returns DE -> terminating char. */
	ex	de,hl	/* DE -> filename to be parsed. */
	call	BDOS	/* Parse filename. */
	ld	(LASTITEM),hl	/* Save pointer to start_misc of last item. */
	ld	l,e	/* HL, DE -> terminating character, B */
	ld	h,d	/* = parse flags. */
	ret	nz	/* Return if error. */
	ld	a,b	/* If last item was null, then set the */
	and	0x18	/* ambiguous flag. */
	jr	nz,PIT10
	set	5,b
PIT10:
	ld	a,(hl)	/* Return .IPATH if terminating char */
	call	SEP_Q	/* is not a separator, / or + (file- */
	jr	z,CHOPT	/* name probably has spurious chars */
/* ;   on the end). */
	cp	43
	jr	z,PIT20
	cp	47
	jr	z,GETOPT
	ld	a,E_IPATH
	ret

PIT20:
	xor	a
	ret

CHOPT:
	call	GETCH
CHKOPT:
	ld	a,(hl)	/* Start of / option switch ? */
	cp	47
	jr	nz,PIT20	/* Return with no error if not. */
GETOPT:
	inc	hl	/* Else point to character. */
	ld	a,(hl)	/* Get / character. */
	inc	hl
	exx
	push	hl	/* Save alternate registers. */
	push	bc
	call	UC	/* Save upper-cased user's option in C. */
	ld	c,a
	ld	hl,(OPTADDR)	/* Get pointer to options table. */
CHOP10:
	ld	a,(hl)	/* Get option from table. */
	or	a	/* End of table ? */
	jr	z,CHOP30	/* Go with A=0,Z if yes (return .IOPT). */
	inc	hl	/* Else HL -> next option in table. */
	inc	hl
	cp	c	/* Same as user's option character ? */
	jr	nz,CHOP10	/* Check next table entry if not. */
	dec	hl	/* HL -> bit to set for option in ATTRS. */
	cp	65	/* /A given ? */
	jr	nz,NOTA	/* Go if not. */
	res	6,(iy+0x3)
NOTA:
	cp	66	/* /B given ? */
	jr	nz,NOTB	/* Go if not. */
	res	5,(iy+0x3)
NOTB:
	sub	80	/* Set the /P PAUSE line count if /P, */
	or	(iy+0xE)	/* but only if already 0 (ie. the */
	call	z,SETP	/* first time it's parsed). */
	ld	a,(hl)	/* OR flags in ATTRS (0 if /P). */
	ld	hl,OPTFLAG1
	or	(hl)
	ld	(hl),a
	or	h	/* NZ => no error, check next option. */
CHOP30:
	pop	bc	/* Restore BC'. */
	pop	hl	/* Restore options table pointer. */
	exx
	jr	nz,CHOPT	/* Check for another option if no error. */
	or	E_IOPT	/* Else return 'invalid option'. */
	ret

/* This routine is called after PARSE if no error occured, and  returnes */
/* an  error  if garbage remains on the end of the command line. */
GCHKEOL:
	push	hl
	call	GETCH
	pop	hl
	ld	a,E_INP
	ret	nz
	xor	a
	ret

CHKEOL:
	ld	a,(hl)	/* Get next character on command line. */
	or	a
	ret	z	/* Return with no error if end of line. */
	ld	a,E_INP	/* Else return 'too many parameters'. */
	ret

CHKPAR:
	ld	a,b
	and	0x5
	sub	0x1
	sbc	a,a
	and	E_NOPAR
	ret

NCOPY:
	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	or	a
	ret	z
	jr	NCOPY

FIRST:
	ld	a,(OPTFLAG1)
	ld	(OPTFLAG3),a
	ld	hl,(SRCHADDR)
	ld	(SRCHADDR2),hl
FRST:
	ld	hl,NXT
	push	hl
	ld	hl,(SRCHADDR2)
FSTAGN:
	ld	a,(OPTFLAG2)	/* Initialise ATTRS. */
	ld	(OPTFLAG1),a
	call	CHKOPT	/* Skip passed options. */
	ret	nz
	push	hl	/* Save pointer to start_misc of filename. */
	call	PARSE_ITEM	/* Find end of item & get flags in B. */
	bit	1,(iy+0x8)
	jr	z,GOTFN	/* Go if not. */
	bit	3,b
	jr	nz,DGOTFN	/* given. */
	push	hl	/* Save ptr to start_misc of next item. */
	ld	hl,(LASTITEM)	/* Get ptr to start_misc of last item. */
	call	INSTAR	/* Insert a '*' before it. */
	pop	hl	/* Restore ptr to next item. */
	inc	hl	/* Now one byte further up. */
	inc	de
DGOTFN:
	ld	(ENVNAME+2),de	/* DIR, so save end of pathname. */
	bit	5,b
	jr	z,GOTFN	/* to prevent a double search. */
	bit	4,b
	jr	z,DFLTE	/* done after first search. */
GOTFN:
	ld	a,(hl)	/* Get start_misc of next item. */
	cp	43	/* Another item to do later ? */
	jr	nz,FST10	/* Go if not (last item). */
	inc	hl	/* Point passed '+'. */
	call	GETCH
	ld	(SRCHADDR2),hl	/* Save pointer to start_misc of next item. */
FST10:
	ld	hl,UNKNOWN3	/* Decrement files done count. */
	dec	(hl)
	ld	hl,0x0	/* Zero number of files found count. */
	ld	(FILESFND),hl
	ex	de,hl	/* HL -> terminating character. */
	pop	de	/* DE -> start. */
	push	de	/* Save again. */
	ld	c,(hl)	/* Save terminating character. */
	ld	(hl),0x0	/* Terminate filename with a null. */
	push	hl	/* Save ptr to terminating character. */
	push	bc	/* Save terminating character. */
	ld	ix,FIB1	/* Point IX to space for FIB. */
	call	IY_FIRST	/* Do a search for first. */
	pop	bc	/* Restore terminating character. */
	pop	hl
	ld	(hl),c
	pop	de	/* DE -> start_misc of filename */
	bit	4,(iy+0x8)
	jr	nz,ORET	/* 'directory only' command. */
	cp	E_NOFIL	/* If file not found, then check for */
	jr	z,FST20	/* DIR defaulting the extension. */
	or	a
	ret	nz	/* Else return if error. */
	bit	4,(ix+0xE)
	jr	z,FST20	/* Go if not. */
	bit	5,b
	jr	z,DFL10	/* Go if yes (use *.* in directory). */
FST20:
	bit	1,(iy+0x8)
	ret	z	/* Ret with error code if not. */
	bit	4,b
	ret	nz	/* Ret with error code if yes. */
	ld	hl,UNKNOWN3	/* Restore PLUSES before searching */
	inc	(hl)	/* again. */
	push	de	/* Pointer to start_misc of item. */
DFLTE:
	ld	hl,(ENVNAME+2)
	ld	c,46	/* and append extension of '.*'. */
	call	INSBYTE
	inc	hl
	call	INSTAR
	pop	hl	/* Get pointer to start_misc of item and */
	jp	FSTAGN	/* search for first again. */

DFL10:
	set	5,(iy+0xA)
	push	ix	/* Else search for *.* in the directory. */
	pop	de	/* OK to use the same FIB ! */
	ld	hl,CMDTEND	/* HL -> null => *.*. */
IY_FIRST:
	push	bc	/* Save flags in B. */
	ld	bc,0x1640
	call	BDOS
	pop	bc
ORET:
	or	a
	ret

INSTAR:
	ld	c,42	/* INSERT a '*' character. */
	set	5,b
	set	5,(iy+0xA)
INSBYTE:
	push	de	/* Save DE. */
	push	bc	/* Save B and character in C. */
	ld	bc,0x0	/* Count characters to end of line. */
INS10:
	ld	a,(hl)	/* Find end of string. */
	inc	hl
	inc	c
	or	a
	jr	nz,INS10
	ld	e,l
	ld	d,h
	dec	hl
	lddr	/* Copy line up one byte. */
	pop	bc	/* Restore B and character in C. */
	ex	de,hl
	ld	(hl),c	/* Put character in 'gap'. */
	pop	de	/* Restore DE. */
	ret

/* This  routine  is  called  after  FIRST to find the next file. If the */
/* current file being searched for is not found, then FIRST is called again  to */
/* look for the next filename given on the command line when they are separated */
/* by '+'. A count of the number of files successfully found (ie.  files  found */
/* with suitable attributes) is kept (FILES), and when no more files are found, */
/* .NOFILE is returned if FILES=0. Otherwise, A is returned as 0 since no error */
/* has occured, but the carry is set to force commands to return. */
/* On exit, NC => a file was found, else Z => no more files, NZ => error. */
/* BC is not corrupte. */
NEXT:
	ld	a,E_NOFIL
	bit	5,(iy+0xA)
	jr	z,NXT	/* search if not ambiguous. */
	ld	ix,FIB1	/* Point to FIB and do a find next. */
NXT10:
	push	bc
	ld	c,_FNEXT
	call	BDOS
	pop	bc
NXT:
	or	a	/* Set flags (NXT entered from FIRST). */
	call	z,TATRIB	/* Check attributes of found file if no */
	jr	c,NXT10	/* error, and search again if wrong. */
	ld	hl,(FILESFND)	/* Number of files successfully found. */
	jr	nz,NXT30	/* Go if error from search. */
	inc	hl	/* Else inc. number of files found, */
	ld	(FILESFND),hl	/* and return with no error & NC. */
	ret

NXT30:
	cp	E_NOFIL	/* Return error if not .NOFILE. */
	scf
	ret	nz
	ld	a,h	/* If no files have been matched (FILES */
	or	l	/* = 0), then return .NOFILE. */
	jr	z,NOFILE
	ld	a,(UNKNOWN3)	/* Get number of filenames left. */
	inc	a	/* P => more to do. */
	jp	p,FRST	/* Search for next filename if one left. */
	xor	a	/* Else no error. */
	scf	/* But Cy set => stop calling NEXT. */
	ret

NOFILE:
	ld	a,(DIRFLAG)	/* Return .NODIR if a directory command, */
	and	0x10	/* .NOFILE otherwise. */
	ld	a,E_NODIR
	scf
	ret	nz	/* With NZ and C. */
	sbc	a,a
	ld	a,E_NOFIL
	ret	/* With NZ and C. */

TATRIB:
	ld	a,(OPTFLAG1)
	cpl
	and	(ix+0xE)
	and	0x96
	scf
	ret	nz
	ld	a,(ix+0xE)
	cpl
	and	(iy+0x8)
	and	0x10
	ret	z
	scf
	ret

ECHO_Q:
	ld	hl,ECHO_S
ON_Q:
	push	bc
	ld	bc,ONWORD_S
	jr	ONOFF_Q

OFF_Q:
	push	bc
	ld	bc,OFFWORD_S
ONOFF_Q:
	push	de
	ld	de,XBUF2
	call	GENV3
	scf
	jr	nz,OFF
	ld	h,b
	ld	l,c
	dec	de
	ld	b,(hl)
	call	COMPARE
OFF:
	pop	de
	pop	bc
	ret

ONWORD_S:
	.db	2
	.ascii	"ON"
	.db	0
OFFWORD_S:
	.db	3
	.ascii	"OFF"
	.db	0

/* These routines do the  appropriate  find,  get  and  set  environment */
/* string calls. Where appropriate, BUFF2 is used for the name and BUFF is used */
/* for the value. On entry, the appropriate  registers  are  pointed  here.  On */
/* exit, they are as returned from the BDOS call. Where there is a second entry */
/* point (eg. GENV2), HL is already set up on entry. */
FENV:
	ld	hl,ENVNAME	/* Get name to here. */
	ld	b,0xFF	/* Length of buffer. */
	ld	c,_FENV
	jp	BDOS

GENV:
	ld	hl,ENVNAME
GENV2:
	ld	de,ENVDATA	/* Get value to here. */
GENV3:
	push	bc
	ld	b,0xFF	/* Length of buffer. */
	ld	c,_GENV
	push	hl
	call	BDOS
	pop	hl
	pop	bc
	ret	z
	push	af
	xor	a
	ld	(de),a	/* Null string if error. */
	pop	af
	ret

SENV:
	ld	hl,ENVNAME
SENV2:
	ld	de,ENVDATA	/* Value should be here. */
	ld	c,_SENV
	jp	BDOS

/* GET16 reads a 16 bit number from (HL), returning  it  in  DE  and  an */
/* error code in AF. GET8 is similar but returns an 8 bit number in E. */
/* CHKNO can be called after GET16 or GET8 if no error was  returned  to */
/* check that no garbage followed the number. */
GET8:
	call	GET16
	ret	nz
	inc	d	/* Make sure that number < 255. */
	dec	d
	ret	z	/* Return with no error if it is. */
	jr	GMI10	/* Else 'Invalid parameter'. */

GET16:
	call	GETDIG	/* Make sure at least 1 digit is given. */
	jr	c,BADNO	/* Error if not. */
	ld	de,0x0	/* Zero result so far. */
	ld	b,e	/* B stays as 0. */
G16:
	call	GETDIG	/* Get next digit. */
	ld	c,a	/* Save digit. */
	ccf
	sbc	a,a
	ret	z	/* Ret with no error if end of number. */
	inc	hl
	push	hl	/* Save pointer to number. */
	ld	l,e
	ld	h,d	/* HL = DE = result so far. */
	call	ADDDBL	/* Multiply by 10. */
	call	nc,ADDDBL
	pop	de
	jr	c,GMI10	/* Return .IPARM if more than 16 bits. */
	add	hl,bc
	ex	de,hl	/* DE = result so far, HL -> number. */
	jr	nc,G16
GMI10:
	ld	a,E_IPARM
	or	a
	ret	/* Return .IPARM and NZ. */

BADNO:
	ld	a,E_BADNO
	or	a
	ret	/* Return .BADNO and NZ. */

ADDDBL:
	add	hl,de
	ret	c
	add	hl,hl
	ret

CHKNO:
	ld	a,(hl)
	call	SEP_Q
	ld	a,E_BADNO	/* 'Invalid number' if number does not */
	ret	nz	/* end in a separator. */
	call	GETCH	/* Else skip separator. */
	xor	a	/* No error. */
	ret

/* This  routine is called from DATE and TIME to read a component number */
/* of a date/time string. One or two digits make up the read  number,  although */
/* leading zeros are accepted. The number is returned in A and the carry is set */
/* if an invalid number was read. */
GETNO:
	call	GETDIG	/* Check first character is a digit. */
	ld	e,a	/* E=digit value. */
	ret	c	/* Ret with error if 1st char <> digit. */
GN10:
	ld	a,(hl)	/* Skip leading zeros. */
	inc	hl
	cp	48
	jr	z,GN10
	dec	hl
	call	GETDIG	/* Get a digit. */
	jr	c,GN20	/* Go with E=0 if number was 0. */
	inc	hl	/* Else point to next digit. */
GNO:
	ld	e,a	/* Save first digit. */
	call	GETDIG	/* See if there's a second digit. */
	ld	d,a	/* Save it. */
GN20:
	ld	a,e	/* Return first char in A if one digit. */
	ccf
	ret	nc	/* Return with NC if one digit. */
	inc	hl	/* Point to next character. */
	add	a,a	/* Else multiply the first by 10. */
	add	a,a
	add	a,e
	add	a,a
	add	a,d	/* Add on second digit, leaves NC. */
	ret

GETDIG:
	ld	a,(hl)
	sub	48
	ret	c
	cp	0xA
	ccf
	ret

MKDIGIT:
	and	15
	add	a,48
	cp	57+1
	ret	c
	add	a,65-48-10
	ret

MKBYTE:
	push	af
	rra
	rra
	rra
	rra
	call	MKDIGIT
	ld	(hl),a
	inc	hl
	pop	af
	call	MKDIGIT
	ld	(hl),a
	inc	hl
	ret

/* This routine sets the variable TM_FORM according to the current  time */
/* format that should be used. This is called from DIR and from TIME. */
TFORM:
	ld	hl,TIME_S	/* Get format environment string. */
	call	GENV2
	ex	de,hl
	call	GETCH	/* Point passed separators. */
	ld	d,(hl)	/* Get characters. */
	inc	hl
	ld	e,(hl)
	ld	hl,0x3234	/* 24 hour specified ? */
	xor	a
	sbc	hl,de
	jr	z,TF10	/* Go if yes with A=0 => 24 hour. */
	dec	a	/* Else default to 12 hour format. */
TF10:
	ld	(TIMEFORM),a	/* Save format. */
	ret

DFORM:
	ld	hl,DATE_S
	call	GENV2
	ex	de,hl
	ld	b,0x0
	call	GETCH
DF10:
	ld	a,(hl)	/* Get character. */
	or	a
	jr	z,DF30	/* Go if end of format string. */
	call	UC	/* Else uppercase it. */
	ld	c,0x3	/* Initiaise bit field value. */
	cp	89
	jr	z,DF20	/* Go with bit field value = 3 if year. */
	dec	c
	cp	77
	jr	z,DF20	/* Go with bit field value = 2 if month. */
	cp	68
	jr	nz,DF30	/* End if invalid charcter in string. */
	dec	c
DF20:
	ld	e,a	/* Save character. */
	inc	hl	/* Skip next char if the same (may be in */
	ld	a,(hl)	/* the format DD-MM-YY or D-M-Y). */
	call	UC
	cp	e
	jr	nz,DF25	/* Go if not the same. */
	inc	hl
DF25:
	ld	a,b	/* Get current format value. */
	add	a,a	/* Make room for new. */
	add	a,a
	or	c	/* Add in new field. */
	ld	b,a
	call	DTSKIP	/* Skip passed valid date separators. */
	jr	DF10	/* Get next format character. */

DF30:
	ld	a,b	/* Get final format value. */
	or	a	/* Still 0 ? */
	jr	nz,DF40	/* Go if not, A=format value. */
	ld	a,(DATEFMT)	/* Else convert the COUNTRY variable */
	and	0x7	/* into an equivalent format. */
	cp	0x1
	ld	a,0x39
	jr	c,DF40	/* YY-MM-DD if COUNTRY = 0. */
	ld	a,0x27
	jr	z,DF40	/* MM-DD-YY if COUNTRY = 1. */
	ld	a,0x1B	/* DD-MM-YY if COUNTRY >= 2. */
DF40:
	ld	(DATEFORM),a
	ret
__endasm;
