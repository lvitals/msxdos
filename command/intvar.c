__asm
	.text
start_intvar:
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

/* Implementations of the internal variables (%_VAR%) and of the */
/* variable functions (%@FUN[parameters]%), both new in COMMAND2.COM 2.40. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* Handler conventions (see the dispatcher at RPC60/RPC100 in */
/* cli.mac): an IV_* routine implements the internal variable %_NAME% and is */
/* called with no arguments; an FN_* routine implements the variable */
/* function %@NAME[args]% and is called with HL -> the ASCIIZ argument text */
/* from between the brackets (nested %..% constructs already expanded). Both */
/* return DE -> the ASCIIZ result, usually built in ENVNAME or XBUF1; on an */
/* error DE is returned pointing to the empty string at CMDTEND (see FND90) */
/* so the construct expands to nothing. IX is preserved by the dispatcher; */
/* IY must be kept pointing at REDIRST. */

/* %_DIRBUFFER%: the directory currently stored in the directory */
/* buffer, which the CD - and CDD - commands return to. Case as per the */
/* LOWER environment item. */
IV_DIRBUFFER:
	ld	de,DIRBUF
	jr	CHKLOW

/* %_BOOT%: the boot drive letter, without a colon. Case as per the */
/* LOWER environment item. */
/* IVB10 is a common tail: it builds a one letter ASCIIZ string at */
/* ENVNAME from the 1-based drive number in A and falls into CHKLOW. */
IV_BOOT:
	ld	a,(BOOTDRV)
IVB10:
	ld	hl,ENVNAME+1
	ld	(hl),0x0
	dec	hl
	add	a,64	/* 1 => "A" etc. */
	ld	(hl),a
	ex	de,hl	/* DE -> the string. */

/* Applies the LOWER environment item to a result string: when LOWER */
/* is set to ON, the ASCIIZ string at (DE) is lower-cased in place. Also */
/* used by the TAB filename completion in editor.mac; FN_LOWER enters the */
/* loop at CHK10 to lower-case unconditionally (string pointer pushed). */
/* On entry, DE points to the ASCIIZ string. */
/* On exit,  DE is preserved; AF and HL are corrupted. */
CHKLOW:
	push	de
	ld	hl,LOWER_S
	call	ON_Q
	pop	de
	ret	c	/* Return unchanged if LOWER not ON. */
	push	de
CHK10:
	ld	a,(de)
	call	MKLOWER
	ld	(de),a
	inc	de
	or	a
	jr	nz,CHK10
	pop	de
	ret

/* %_DISK%: the current drive letter, without a colon. Case as per */
/* the LOWER environment item. */
IV_DISK:
	ld	a,(CURDRIVE)
	jr	IVB10

/* %_COLUMN%: the current cursor column, from the BIOS variable CSRX */
/* (1 = leftmost). */
/* IVC10 is a common tail: it returns the 8-bit value in A as a */
/* decimal ASCIIZ string at ENVNAME. */
IV_COLUMN:
	ld	a,(CSRX)
IVC10:
	ld	ix,ENVNAME
	push	ix
	call	D8
	pop	de
	ret

/* %_COLUMNS%: the screen width in columns, from the BIOS variable */
/* LINLEN. */
IV_COLUMNS:
	ld	a,(LINLEN)
	jr	IVC10

/* %_BG%: the current screen background colour number. */
IV_BG:
	ld	a,(BAKCLR)
	jr	IVC10

/* %_FG%: the current screen foreground colour number. */
IV_FG:
	ld	a,(FORCLR)
	jr	IVC10

/* %_ROW%: the current cursor row, from the BIOS variable CSRY */
/* (1 = top). */
IV_ROW:
	ld	a,(CSRY)
	jr	IVC10

/* %_ROWS%: the number of screen rows, from the BIOS variable CRTCNT. */
IV_ROWS:
	ld	a,(CRTCNT)
	jr	IVC10

/* %_ERROR%: the error code left by the previous command (0 = no */
/* error). */
IV_ERROR:
	ld	a,(ABORTERR)
	jr	IVC10

/* %_DRIVEMAP%: the available drives as eight "0"/"1" digits, from */
/* the _LOGIN login vector; drive H: is the leftmost digit, drive A: the */
/* rightmost one. */
IV_DRIVEMAP:
	ld	c,_LOGIN
	call	BDOS	/* L = login vector, b0 = A: etc. */
	ld	c,l
	jp	FNP10	/* Render C as binary digits. */

/* %_SHELL%: the shell nesting level, "0" for the original COMMAND. */
/* Whenever a transient command is run, the region EXITADDR to BUFFER1-1 is */
/* saved in the mapper segment below the save pointer kept at VAREND (see */
/* cli.mac); the level is recovered by dividing the amount of space in use */
/* by the size of one saved image. */
IV_SHELL:
	ld	a,(SHRAMFL)	/* Without the mapper segment no */
	or	a	/* saved images can be counted: */
	jr	z,IVSH0	/* report level 0. */
	xor	a
	jr	IVC10
IVSH0:
	call	SETPG2	/* Map the mapper segment at page 2. */
	ld	hl,0x3FFF
	ld	de,(VAREND+0x8000)	/* Saved state stack pointer. */
	res	7,d	/* Strip the page 2 address bit. */
	or	a
	sbc	hl,de	/* HL = bytes of saved state in use. */
	call	RSTPG2
	ld	de,BUFFER1-EXITADDR	/* Size of one saved image. */
	xor	a
IVS10:
	inc	a
	sbc	hl,de
	jr	nc,IVS10
	dec	a	/* A = number of saved images. */
	jr	IVC10

/* %_CPU%: the CPU type, "Z80" or "R800". On a Turbo-R the current */
/* mode is obtained from the BIOS GETCPU routine, on other machines it is */
/* always the Z80. */
IV_CPU:
	ld	a,(MSXVER)
	ld	de,Z80_S
	cp	3	/* Turbo-R ? */
	ret	c	/* "Z80" if not. */
	ld	ix,0x183	/* GETCPU. */
	call	CALLSLOT	/* E = CPU mode. */
	ld	a,e
	ld	de,Z80_S
	or	a	/* 0 => Z80 mode. */
	ret	z
	ld	de,R800_S
	ret

Z80_S:
	.ascii	"Z80"
	.db	0
R800_S:
	.ascii	"R800"
	.db	0

/* %_MSXVER%: the machine type as a string, from the MSX version byte */
/* (0 = MSX, 1 = MSX2, 2 = MSX2+, anything else = Turbo-R). The first */
/* generation MSX value is reported since 2.44. */
IV_MSXVER:
	ld	a,(MSXVER)
	ld	de,MSX1_S
	or	a
	ret	z
	ld	de,MSX2_S
	dec	a
	ret	z
	ld	de,MSX2P_S
	dec	a
	ret	z
	ld	de,TURBOR_S
	ret

MSX1_S:
	.ascii	"MSX"
	.db	0
MSX2_S:
	.ascii	"MSX-2"
	.db	0
MSX2P_S:
	.ascii	"MSX-2+"
	.db	0
TURBOR_S:
	.ascii	"Turbo-R"
	.db	0

/* %_CWD% and %_CWDS%: the current directory as "D:\PATH", %_CWDS% */
/* with a trailing backslash. Built at ENVNAME: "D:\" from the current */
/* drive, then the path from a guarded _GETCD call (a disk error truncates */
/* the value). For %_CWDS% the result is parsed to locate its end and a "\" */
/* is appended unless already there (root directory). Case as per the LOWER */
/* environment item. */
IV_CWDS:
	scf	/* Cy => append a trailing "\". */
IV_CWD:
	ex	af,af	/* Save it. */
	call	SETABT
	ld	hl,ENVNAME
	ld	a,(CURDRIVE)
	ld	b,a	/* B = drive for _GETCD. */
	add	a,64	/* 1 => "A" etc. */
	ld	(hl),a
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),92
	inc	hl
	ld	(hl),0x0
	ex	de,hl	/* Path goes after the "D:\". */
	ld	c,_GETCD
	call	BDOS
	or	a
	ld	de,ENVNAME
	push	de
	jr	nz,IVC20	/* Error => truncate the value. */
	ex	af,af
	jr	nc,IVC30	/* Plain %_CWD% is complete now. */
	ld	bc,_PARSE
	call	BDOS	/* DE -> end of the string. */
	dec	de
	ld	a,(de)
	cp	92	/* Root directory ? */
	inc	de
	jr	z,IVC30
	ld	a,92
	ld	(de),a
IVC20:
	xor	a
	inc	de
	ld	(de),a
IVC30:
	call	RSTABT
	pop	de
	jp	CHKLOW

/* %_CWP% and %_CWPS%: as %_CWD%/%_CWDS% but without the leading */
/* "D:", i.e. "\PATH": the first two characters of the %_CWD% result are */
/* skipped (unless it was truncated by an error). */
IV_CWPS:
	scf
IV_CWP:
	call	IV_CWD
	inc	de
	ld	a,(de)
	or	a
	ret	z	/* Truncated by an error. */
	inc	de
	ret

/* %_DATE% and %_DATEF%: the current date, in the format set by the */
/* DATE environment item (DFORM); %_DATEF% with a four digit year. The */
/* _GDATE result is packed into a directory format date word at ENVNAME+0/1 */
/* and rendered by DDATE from ENVNAME+2 on; DE returns ENVNAME+3, past the */
/* leading space that DDATE emits. */
IV_DATEF:
	scf	/* Cy => print the century. */
IV_DATE:
	ex	af,af	/* Save it. */
	call	DFORM	/* Set DATEFORM from the environment. */
	ld	c,_GDATE
	call	BDOS	/* HL = year, D = month, E = day. */
	ld	bc,0xF844
	add	hl,bc	/* L = year - 1980. */
	ld	a,d	/* Pack year/month/day into a */
	add	a,a	/* directory format date word: */
	add	a,a	/* b0-4 day, b5-8 month, */
	add	a,a	/* b9-15 year-1980. */
	add	a,a
	add	a,a
	rl	l
	or	e
	ld	d,l
	ld	hl,ENVNAME+1
	ld	(hl),d	/* MSB. */
	dec	hl
	ld	(hl),a	/* LSB. */
	ex	af,af
	sbc	a,a
	ld	c,a	/* C = FF => DDATE prints century. */
	ld	ix,ENVNAME+2	/* Text goes here. */
	push	ix
	call	DDATE
	pop	de
	inc	de	/* Skip the leading space. */
	ret

/* %_DOSVER%: the COMMAND.COM version, as a fixed string. */
IV_DOSVER:
	ld	de,DOSVER_S
	ret

DOSVER_S:
	.ascii	"3.0"
	.db	0

/* %_DOW%: the current day of the week as a full English name: _GDATE */
/* returns the day of the week in A (0 = Sunday); messages #17-#1D are the */
/* stems "Sun" to "Satur", to which message #1E ("day") is appended. */
IV_DOW:
	ld	c,_GDATE
	call	BDOS	/* A = day of week, 0 = Sunday. */
	add	a,0x17	/* Messages #17-#1D = "Sun".."Satur". */
	call	GETMSG
	ex	de,hl
	ld	de,ENVNAME
	call	NCOPY
	dec	de	/* Back onto the null. */
	push	de
	ld	a,0x1E	/* Message #1E = "day". */
	call	GETMSG
	ex	de,hl
	pop	de
	call	NCOPY	/* Append it. */
	ld	de,ENVNAME
	ret

/* %_TIME%: the current time as "HH:MM:SS", in 12 or 24 hour format */
/* as per the TIME environment item (TFORM); in 12 hour format an "a" or "p" */
/* is appended. Hours and minutes are packed into a directory format time */
/* word at ENVNAME+0/1 and rendered by DTIME, then the seconds from _GTIME */
/* are appended by hand. DE returns ENVNAME+3, past DTIME's leading space. */
IV_TIME:
	call	TFORM	/* Set TIMEFORM from the environment. */
	ld	c,_GTIME
	call	BDOS	/* H = hours, L = mins, D = secs. */
	push	de	/* Save seconds. */
	ld	a,l	/* Pack hours/minutes into a */
	add	a,a	/* directory format time word: */
	add	a,a	/* b5-10 minutes, b11-15 hours. */
	ld	b,0x3
IVT10:
	add	a,a
	rl	h
	djnz	IVT10
	ld	c,h
	ld	hl,ENVNAME
	ld	(hl),a	/* LSB. */
	inc	hl
	ld	(hl),c	/* MSB. */
	ld	ix,ENVNAME+2	/* Text goes here. */
	call	DTIME
	pop	bc	/* B = seconds. */
	push	af	/* Save trailing "a"/"p"/space. */
	ld	(ix),58
	inc	ix
	ld	a,b
	ld	d,0xFF	/* Always two digits. */
	call	PRFIG2
	pop	af
	cp	32
	jr	z,IVT20	/* No am/pm indicator. */
	ld	(ix),a
	inc	ix
IVT20:
	ld	(ix),0x0
	ld	de,ENVNAME+3
	ret

/* SETABT and RSTABT bracket a "guarded" BDOS call. SETABT installs */
/* DSKERR as the disk error handler and ABRT as the abort routine (both in */
/* cli.mac), so that a disk error or abort condition during the call makes */
/* it return to its caller with A = #FF instead of aborting COMMAND. Both */
/* routines preserve all the main registers. */
SETABT:
	push	bc
	push	de
	push	hl
	push	af
	ld	de,DSKERR
	ld	c,_DEFER
	call	BDOS
	ld	de,ABRT
	ld	c,_DEFAB
	call	BDOS
	pop	af
	pop	hl
	pop	de
	pop	bc
	ret

/* Restores the default disk error handling and the normal CLI_ABORT */
/* abort routine; see SETABT above. */
RSTABT:
	push	bc
	push	de
	push	hl
	push	af
	ld	de,0x0
	ld	c,_DEFER
	call	BDOS
	ld	de,CLI_ABORT
	ld	c,_DEFAB
	call	BDOS
	pop	af
	pop	hl
	pop	de
	pop	bc
	ret

/* %_FNEXT%: the name of the next file matching the search started by */
/* %@FFIRST[filespec]%, continued with _FNEXT on the same FIB (FIB3). The */
/* file's size and count are added to the @FILETOTAL and %_FILECOUNT% */
/* accumulators. A null string is returned when no more files match. */
IV_FNEXT:
	call	SETABT
	ld	ix,FIB3	/* The FIB set up by @FFIRST. */
	ld	c,_FNEXT
	call	BDOS
	call	RSTABT
	or	a
	jp	nz,FND90	/* No more files => null string. */
	ld	hl,FIB3+0x15	/* Add the 32-bit file size to */
	ld	de,FILETOT1	/* the running total. */
	call	ADD32
	ld	hl,(FILECNT)
	inc	hl
	ld	(FILECNT),hl
	ld	de,FIB3+1	/* Return the ASCIIZ filename. */
	ret

/* %_FILECOUNT%: the number of files found so far by the */
/* @FFIRST/_FNEXT walk, in decimal. */
IV_FILECOUNT:
	ld	hl,(FILECNT)
	ld	ix,ENVNAME
	push	ix
	call	D16
	pop	de
	ret

/* %@ALIAS[name]%: the value of the given alias, or a null string if */
/* it is not defined; GETALIAS (io.mac) copies it to ENVNAME. */
FN_ALIAS:
	ld	de,ENVNAME
	call	GETALIAS
	ret

/* %@ASCII[c]%: the ASCII value of the first argument character, in */
/* decimal. */
FN_ASCII:
	ld	a,(hl)
	ld	ix,ENVNAME
	push	ix
	call	D8
	pop	de
	ret

/* %@ATTRIB[filespec,attribs]%: "1" if the file's attribute byte is */
/* exactly equal to the given combination (both set and reset bits must */
/* match), else "0". The letters R, H, S, D and A are OR-ed together via */
/* ATTRTAB, "N" (normal) resets the combination to no bits at all, and */
/* unknown letters are ignored. An inaccessible file never matches. */
FN_ATTRIB:
	ex	de,hl
	push	de
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* HL -> filespec terminator. */
	xor	a
	ld	(hl),a	/* Cut the filespec there. */
	ld	(ATTRIB1),a	/* No attribute bits yet. */
FNA10:
	inc	hl
	call	GETCH	/* Next attribute letter. */
	jr	z,FNA40	/* End of the argument. */
	call	UC
	cp	78
	ld	b,a
	ld	a,0x0
	jr	z,FNA30	/* "N" => reset to no bits. */
	ld	de,ATTRTAB
FNA20:
	ld	a,(de)
	or	a
	jr	z,FNA10	/* Unknown letter, ignore it. */
	cp	b
	inc	de
	ld	a,(de)
	inc	de
	jr	nz,FNA20
	ld	b,a	/* B = the attribute bit. */
	ld	a,(ATTRIB1)
	or	b
FNA30:
	ld	(ATTRIB1),a
	jr	FNA10

FNA40:
	call	SETABT
	pop	de
	ld	c,_ATTR
	xor	a	/* Get attributes; L = result. */
	call	BDOS
	or	a
	jr	z,FNA50
	ld	l,0xFF	/* Error => match nothing. */
FNA50:
	call	RSTABT
	ld	de,ENVNAME+1
	ld	(de),a	/* Terminator (A = 0 if no error). */
	dec	de
	ld	a,48
	ld	(de),a
	ld	a,(ATTRIB1)
	cp	l	/* Exact match of all bits ? */
	ret	nz
	ld	a,49
	ld	(de),a
	ret

/* Attribute letter/attribute bit pairs for @ATTRIB, ended by an */
/* explicit zero byte: the FNA20 scan then ignores an unknown attribute */
/* letter instead of matching it against the code bytes that follow. */
ATTRTAB:
	.db	82, 0x1
	.db	72, 0x2
	.db	83, 0x4
	.db	68, 0x10
	.db	65, 0x20
	.db	0x0

/* %@CHAR[n]%: a one character string containing the character with */
/* ASCII value n. A null string if n is not a valid number below 256. */
FN_CHAR:
	call	GET8
	jp	nz,FND90
	ld	hl,ENVNAME+1
	ld	(hl),0x0
	dec	hl
	ld	(hl),e
	ex	de,hl
	ret

/* %@STRING[n,string]%: a string made of n copies of the first */
/* character of string, with n between 1 and 122 (so that the result fits */
/* in the expansion buffers). A null string if n is out of range, no comma */
/* follows it, or string is empty. New in 2.44. */
FN_STRING:
	call	GET8	/* E = repeat count. */
	jp	nz,FND90
	ld	a,(hl)
	cp	44	/* A comma must follow the count. */
	jp	nz,FND90
	inc	hl
	ld	a,e
	dec	a	/* Reject 0 and anything above 122. */
	cp	122
	jp	nc,FND90
	push	de
	call	PRSSTR	/* Copy the string argument to XBUF1 */
	pop	bc	/* (unquoting it), C = repeat count. */
	ld	a,(XBUF1)
	or	a
	jp	z,FND90	/* Null result if string is empty. */
	ld	b,c
	ld	hl,ENVNAME
	push	hl
FNS10:
	ld	(hl),a	/* Store n copies of the first character */
	inc	hl	/* of the string, plus the terminator. */
	djnz	FNS10
	ld	(hl),0x0
	pop	de
	ret

/* %@HEX[n]%: the value of n as four hexadecimal digits (two per */
/* byte, via MKBYTE). A null string if n is not a valid 16-bit number. */
FN_HEX:
	call	GET16
	jp	nz,FND90
	ld	hl,ENVNAME
	push	hl
	ld	a,d
	call	MKBYTE
	ld	a,e
	call	MKBYTE
	ld	(hl),0x0
	pop	de
	ret

/* FND50-FND80 are shared by the disk and file size functions: the */
/* 32-bit byte count in HL:DE is divided by 1024 once for "K" or twice for */
/* "M" (unit letter in AF') and rendered in decimal at ENVNAME. */
FND50:
	ld	(VALUEL),de	/* Store the 32-bit byte count. */
	ld	(VALUEH),hl
	ex	af,af	/* Get the unit letter. */
	cp	66
	jr	z,FND80	/* Bytes. */
	ld	b,10
FND60:
	srl	h	/* Divide by 1024 => kilobytes. */
	rr	l
	rr	d
	rr	e
	djnz	FND60
	ld	(VALUEL),de
	ld	(VALUEH),hl
	cp	75
	jr	z,FND80	/* Kilobytes. */
	ld	b,10
FND70:
	srl	h	/* Divide by 1024 => megabytes. */
	rr	l
	rr	d
	rr	e
	djnz	FND70
	ld	(VALUEL),de
	ld	(VALUEH),hl
FND80:
	ld	de,VALUEL
	xor	a	/* No leading characters. */
	ld	ix,ENVNAME	/* Render in decimal here. */
	push	ix
	call	D32
	pop	de
	xor	a
	ret

/* Shared error exit: return a null string (CMDTEND is a zero byte, */
/* see tables.mac). */
FND90:
	ld	de,CMDTEND
	ret

/* %@FILETOTAL[b|k|m]%: the accumulated size of the files returned by */
/* the @FFIRST/_FNEXT walk, scaled by the unit letter. */
FN_FILETOTAL:
	ld	a,(hl)
	call	MKUPPER
	ex	af,af	/* Unit letter for FND50. */
	ld	de,(FILETOT1)
	ld	hl,(FILETOT2)
	jr	FND50

/* Parses the "d:,b|k|m" argument of the @DISK* functions. */
/* On entry, HL points to the argument; the drive letter may be "@" for the */
/* current drive and must be followed by ":". */
/* On exit,  Cy set => bad argument. Otherwise E = drive (0 = current, */
/* 1 = A:, the _DSPACE convention) and AF' holds the */
/* upper-cased unit letter. */
GSPARSE:
	ld	a,(hl)
	call	UC
	sub	64	/* "@" => 0 = current drive. */
	ret	c
	cp	9	/* Only drives up to H: are valid. */
	ccf
	ret	c
	ld	e,a	/* E = drive for _DSPACE. */
	inc	hl
	ld	a,(hl)
	cp	58
	scf
	ret	nz	/* The colon is mandatory. */
	inc	hl
	call	GETCH	/* Skip the separator. */
	scf
	ret	z	/* Unit letter is missing. */
	call	UC
	cp	66
	jr	z,GSP10
	cp	75
	jr	z,GSP10
	cp	77
	scf
	ret	nz	/* Not a valid unit letter. */
GSP10:
	ex	af,af	/* Save the unit letter. */
	or	a	/* NC => parsed successfully. */
	ret

/* Gets the free (A = 0) or total (A = 1) space on drive E with a */
/* guarded _DSPACE call, which reports a 32-bit kilobyte count in HL:DE */
/* plus up to 512 extra bytes in BC when the allocation unit is not a */
/* whole number of kilobytes. IY is reloaded with REDIRST. */
/* On exit,  Cy set => bad drive. Otherwise HL:DE = the space as a 32-bit */
/* byte count. */
GSCALL:
	call	SETABT
	ld	c,_DSPACE
	call	BDOS
	call	RSTABT
	ld	iy,REDIRST
	or	a
	scf
	ret	nz	/* Error => Cy. */
	ld	a,0xA	/* HL:DE = KB * 1024 + the extra */
GSC10:
	sla	e	/* bytes in BC = the byte count. */
	rl	d
	adc	hl,hl
	dec	a
	jr	nz,GSC10
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ret	nc
	inc	hl
	or	a	/* NC (A is 0 here). */
	ret

/* %@DISKTOTAL[d:,b|k|m]%: the total size of a drive. The total */
/* reported by _DSPACE is always real: never affected by the reduced/zero */
/* allocation information mode, and correct beyond 32MB on FAT16. */
FN_DISKTOTAL:
	call	GSPARSE
	jp	c,FND90	/* Bad argument => null string. */
	ld	a,0x1
	call	GSCALL
	jp	c,FND90
	jp	FND50

/* %@DISKFREE[d:,b|k|m]%: the free space on a drive ("@:" = current */
/* drive) in bytes, kilobytes or megabytes. Under the zero allocation */
/* information mode this is 0, as reported by the kernel. */
FN_DISKFREE:
	call	GSPARSE
	jp	c,FND90
	xor	a
	call	GSCALL
	jp	c,FND90
	jp	FND50

/* %@DISKUSED[d:,b|k|m]%: the space in use on a drive: total minus */
/* free bytes. */
FN_DISKUSED:
	call	GSPARSE
	jp	c,FND90
	push	de	/* Save the drive number. */
	ld	a,0x1
	call	GSCALL	/* HL:DE = total bytes. */
	pop	bc	/* C = drive number. */
	jp	c,FND90
	push	hl
	push	de	/* Stack: the total byte count. */
	ld	e,c
	xor	a
	call	GSCALL	/* HL:DE = free bytes. */
	pop	bc	/* BC = total low word. */
	jr	nc,FNDU10
	pop	hl	/* Bad drive now (?): clean up the */
	jp	FND90	/* stack and return a null string. */
FNDU10:
	ld	a,c	/* Used = total - free: first the */
	sub	e	/* low word into DE, keeping the */
	ld	e,a	/* borrow... */
	ld	a,b
	sbc	a,d
	ld	d,a
	ex	(sp),hl	/* HL = total high; stack: free high. */
	pop	bc	/* BC = free high word. */
	sbc	hl,bc	/* ...then the high word. */
	jp	FND50

/* %@FILEDATE[filespec]% and %@FILETIME[filespec]%: the date or time */
/* of last modification of a file (one shared body; Cy in AF' selects the */
/* date). The guarded _FTIME call returns DE = time and HL = date in */
/* directory format; the selected word is stored at ENVNAME+0/1 and rendered */
/* from ENVNAME+2 on by DTIME (seconds appended by hand, "a"/"p" in 12 hour */
/* format) or by DDATE (two digit year, format as per the DATE environment */
/* item). A null string is returned when the filespec is followed by garbage */
/* or the file is not accessible. */
FN_FILEDATE:
	scf	/* Cy => return the date. */
FN_FILETIME:
	ex	af,af	/* Save it. */
	ex	de,hl
	push	de
	call	DFORM	/* Set the date and time formats */
	call	TFORM	/* from the environment. */
	pop	de
	push	de
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* HL -> filespec terminator. */
	pop	de
	push	hl
	call	GETCH
	pop	hl
	jp	nz,FND90	/* Garbage after the filespec. */
	ld	(hl),a	/* Terminate the filespec. */
	call	SETABT
	ld	c,_FTIME
	call	BDOS	/* DE = time, HL = date. */
	call	RSTABT
	or	a
	jp	nz,FND90
	ex	af,af
	jr	nc,FNF10
	ex	de,hl	/* Date wanted => DE = date. */
FNF10:
	ex	af,af
	ld	hl,ENVNAME
	ld	(hl),e	/* Store the word for DTIME/DDATE. */
	inc	hl
	ld	(hl),d
	ld	ix,ENVNAME+2	/* Text goes here. */
	ex	af,af
	jr	c,FNF40
	push	de
	call	DTIME
	pop	bc
	push	af	/* Save trailing "a"/"p"/space. */
	ld	(ix),58
	inc	ix
	ld	a,c
	and	31	/* b0-4 of the word = seconds/2, */
	add	a,a	/* so times two. */
	ld	d,0xFF	/* Always two digits. */
	call	PRFIG2
	pop	af
	cp	32
	jr	z,FNF20	/* No am/pm indicator. */
	ld	(ix),a
	inc	ix
FNF20:
	ld	(ix),0x0
FNF30:
	ld	de,ENVNAME+3	/* Past DTIME/DDATE's lead space. */
	ret

FNF40:
	dec	hl	/* HL -> the date word (LSB). */
	ld	c,0x0	/* Two digit year. */
	call	DDATE
	jr	FNF30

/* %@FILESIZE[filespec,b|k|m]%: the size of a file, scaled by the */
/* unit letter. The filespec must not be ambiguous nor "." or ".."; the file */
/* is located with a guarded _FFIRST (attributes #16, so hidden and system */
/* files and directories are found too) and its 32-bit size is taken from */
/* the FIB. A null string is returned on any error. */
FN_FILESIZE:
	ex	de,hl
	push	de
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* HL -> filespec terminator. */
	xor	a
	ld	(hl),a	/* Cut the filespec there. */
	pop	de
	ld	a,b
	and	96	/* Reject ambiguous, "." and "..". */
	jp	nz,FND90
	inc	hl
	call	GETCH
	jp	z,FND90	/* Unit letter is missing. */
	call	UC
	cp	66
	jr	z,FNF50
	cp	75
	jr	z,FNF50
	cp	77
	jp	nz,FND90	/* Not a valid unit letter. */
FNF50:
	ex	af,af	/* Unit letter for FND50. */
	call	SETABT
	ld	c,_FFIRST
	ld	b,0x16	/* Include hidden/system/dirs. */
	ld	ix,FIB1
	call	BDOS
	call	RSTABT
	or	a
	jr	z,FNF60
	jp	FND90	/* Not found => null string. */

FNF60:
	ld	hl,FIB1+0x15	/* 32-bit file size from the FIB. */
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	jp	FND50	/* Scale and render it. */

/* %@FILEATTR[filespec]%: the attributes of a file or directory as */
/* letters from ATTRLST$, scanning the guarded _ATTR result from bit 7 */
/* down; only the letters of set bits appear, so the order is A D V S H R. */
/* A null string is returned on error or if garbage follows the filespec. */
FN_FILEATTR:
	ex	de,hl
	push	de
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* HL -> filespec terminator. */
	pop	de
	push	hl
	call	GETCH
	pop	hl
	jp	nz,FND90	/* Garbage after the filespec. */
	ld	(hl),a	/* Terminate the filespec. */
	call	SETABT
	ld	c,_ATTR
	call	BDOS	/* A = 0: get; L = attributes. */
	call	RSTABT
	or	a
	jp	nz,FND90
	ld	a,l
	ld	de,ENVNAME
	push	de
	ld	hl,ATTRLST_S
	ld	b,0x8	/* 8 attribute bits. */
FNF70:
	rla	/* Attribute bit set ? */
	jr	nc,FNF80
	push	af
	ld	a,(hl)	/* Yes, emit its letter. */
	ld	(de),a
	pop	af
	inc	de
FNF80:
	inc	hl
	djnz	FNF70
	xor	a
	ld	(de),a
	pop	de
	ret

/* Attribute letters for @FILEATTR, bit 7 first; bits 7 and 6 are */
/* not used. */
ATTRLST_S:
	.ascii	"--ADVSHR"

/* %@LABEL[d:]%: the volume label of the drive (the current drive if */
/* omitted), found with a guarded volume name _FFIRST. A null string is */
/* returned for an invalid drive, when there is no label, or on a disk */
/* error (#FF from the guarded call). */
FN_LABEL:
	ex	de,hl
	call	SETABT
	ld	bc,0x840	/* _FFIRST, volume name bit set. */
	ld	ix,FIB1
	call	BDOS
	call	RSTABT
	cp	E_IDRV
	jp	z,FND90
	cp	E_NOFIL
	jp	z,FND90
	cp	0xFF
	jp	z,FND90
	ld	de,FIB1+1	/* Return the label from the FIB. */
	ret

/* %@READY[d:]%: "1" if the drive is ready, "0" if not. Probed with a */
/* guarded volume name _FFIRST: success or "no files" mean the disk could */
/* be read, #FF (disk error) means not ready, and any other error (e.g. an */
/* invalid drive) yields a null string. */
FN_READY:
	push	hl
	call	PARSDR
	pop	de
	ld	b,0x0	/* Default: return a null string. */
	jr	nz,FNR10	/* Not a valid drive letter. */
	call	SETABT
	ld	bc,0x840	/* _FFIRST, volume name bit set. */
	ld	ix,FIB1
	call	BDOS
	call	RSTABT
	ld	b,49
	or	a
	jr	z,FNR10	/* Found a label => ready. */
	cp	E_NOFIL
	jr	z,FNR10	/* No label but readable => ready. */
	ld	b,48
	cp	0xFF
	jr	z,FNR10	/* Disk error => not ready. */
	ld	b,0x0
FNR10:
	ld	hl,ENVNAME
	push	hl
	ld	(hl),b
	inc	hl
	ld	(hl),0x0
	pop	de
	ret

/* %@EXT[filespec]%: the filename extension, without the dot. The */
/* last item of the filespec is expanded by _PFILE into the 11 byte */
/* blank-padded upper case form at ENVNAME; DE returns the 3 extension */
/* characters, null-terminated by _PFILE's A = 0 result. */
FN_EXT:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* DE -> last item of the filespec. */
	ld	hl,ENVNAME
	ld	c,_PFILE
	call	BDOS	/* Expand it at ENVNAME. */
	ld	(ENVNAME+11),a	/* A = 0: terminator. */
	ld	de,ENVNAME+8	/* The 3 extension characters. */
	ret

/* %@LEN[string]%: the length of the argument string, in decimal. */
FN_LEN:
	ld	b,0xFF
FNL10:
	ld	a,(hl)
	inc	b
	inc	hl
	or	a
	jr	nz,FNL10
	ld	a,b	/* B = length. */
	jp	IVC10

/* %@INSTR[n,string1,string2]%: the position of string2 inside */
/* string1, 1-based, "0" if it is not found; the search starts at position */
/* n (n and its comma may be omitted). String1 may be quoted to protect */
/* commas and is copied to XBUF1 by PRSSTR; the comparison (CHKEQ, cmd.mac) */
/* is case sensitive. A null string results if string2 is missing or n lies */
/* beyond the end of string1. */
FN_INSTR:
	ld	e,0x0
	call	GETDIG
	jr	c,FNI10	/* No digit => n omitted. */
	call	GET8	/* E = n. */
	jp	nz,FND90
FNI10:
	push	de
	call	GETCH
	call	PRSSTR	/* String1 to XBUF1. */
	pop	de
	jp	z,FND90	/* No comma => string2 missing. */
	call	STRIP	/* HL -> string2. */
	push	hl
	ld	b,e	/* B = start_intvar position. */
	ld	e,0x0	/* E = position counter. */
	ld	hl,XBUF1-1
	dec	b
	inc	b
	jr	z,FNI30	/* n = 0 => start_intvar at position 1. */
FNI20:
	inc	hl	/* Advance to position n; */
	inc	e
	ld	a,(hl)
	or	a
	jr	z,FNI60	/* past the end => null string. */
	djnz	FNI20
	dec	hl
	dec	e
FNI30:
	ld	b,h
	ld	c,l
	pop	hl	/* HL -> string2. */
FNI40:
	inc	bc	/* Try a match at each position. */
	inc	e
	ld	a,(bc)
	or	a
	jr	z,FNI50	/* End of string1 => not found. */
	push	bc
	push	hl
	call	CHKEQ	/* String2 matches here ? */
	pop	hl
	pop	bc
	jr	nz,FNI40
	ld	a,e	/* Found: the 1-based position. */
	jp	IVC10

FNI50:
	xor	a	/* Not found => "0". */
	jp	IVC10

FNI60:
	pop	hl
	jp	FND90

/* Parses one string argument for the functions that take a */
/* "string," parameter: copies characters from (HL) up to a comma or the */
/* end of the line into XBUF1 as an ASCIIZ string. Quote characters (" or */
/* ') make enclosed commas literal (RDCHAR in cli.mac keeps the quoting */
/* state in C). */
/* On exit,  Z => no comma was found (this was the last argument); */
/* NZ => a comma was found and HL points just past it. */
PRSSTR:
	ex	de,hl
	ld	hl,XBUF1
	ld	c,0x0	/* No quote pending. */
PRS20_intvar:
	call	RDCHAR
	jr	c,PRS30
	cp	44	/* Unquoted comma ends the argument. */
	jr	z,PRS50
	or	a
PRS30:
	jr	nc,PRS40
	cp	c	/* Skip the opening quote itself. */
	jr	z,PRS20_intvar
PRS40:
	ld	(hl),a
	inc	hl
	or	a
	ret	z	/* End of line => Z. */
	jr	PRS20_intvar

PRS50:
	xor	a	/* Comma found: terminate the copy, */
	ld	(hl),a
	ex	de,hl	/* HL -> after the comma, */
	inc	a	/* return NZ. */
	ret

/* %@LOWER[string]%: the argument string lower-cased in place, via */
/* the CHKLOW loop. */
FN_LOWER:
	ex	de,hl
	push	de
	jp	CHK10

/* %@UPPER[string]%: the argument string upper-cased in place. */
FN_UPPER:
	ex	de,hl
	push	de
FNU10:
	ld	a,(de)
	call	MKUPPER
	ld	(de),a
	inc	de
	or	a
	jr	nz,FNU10
	pop	de
	ret

/* %@NAME[filespec]%: the base name of the file, without path or */
/* extension, as the 8 character blank-padded upper case field produced by */
/* _PFILE at ENVNAME. */
FN_NAME:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* DE -> last item of the filespec. */
	ld	hl,ENVNAME
	ld	c,_PFILE
	call	BDOS	/* Expand it at ENVNAME. */
	ld	(ENVNAME+8),a	/* A = 0: terminator. */
	ld	de,ENVNAME
	ret

/* %@FILE[filespec]%: the filename and extension part of the */
/* filespec: _PARSE returns the start_intvar of the last item in HL, which is */
/* returned as is. */
FN_FILE:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ex	de,hl	/* DE -> last item of the filespec. */
	ret

/* %@PATH[filespec]%: the path part of the filespec, including the */
/* drive letter and the trailing backslash: the argument is truncated in */
/* place at the start_intvar of the last item found by _PARSE. */
FN_PATH:
	ex	de,hl
	push	de
	ld	bc,_PARSE
	call	BDOS
	ld	(hl),0x0	/* Cut at the last item. */
	pop	de
	ret

/* %@MID[string,start_intvar,length]%: the substring of "length" characters */
/* from the 1-based position "start_intvar". The string (which may be quoted to */
/* protect commas) is copied to XBUF1 by PRSSTR; when the length is omitted */
/* the rest of the string is returned. A start_intvar position past the end of the */
/* string, or a missing or invalid number, yields a null string. */
FN_MID:
	call	PRSSTR	/* String to XBUF1. */
	call	nz,GETCH
	jp	z,FND90	/* Start position is missing. */
	call	GET8	/* E = start. */
	jp	nz,FND90
	ld	a,e
	push	af
	call	GETCH
	ld	e,a
	jr	z,FNM10	/* Length omitted => E = 0, which */
	call	GET8	/* takes the rest of the string. */
FNM10:
	pop	bc	/* B = start. */
	ld	hl,XBUF1-1
FNM20:
	inc	hl	/* Advance to the start_intvar position; */
	ld	a,(hl)
	or	a
	jp	z,FND90	/* past the end => null string. */
	djnz	FNM20
	push	hl
	ld	b,e	/* B = length. */
FNM30:
	inc	hl	/* Advance to the substring end */
	ld	a,(hl)	/* or the end of the string. */
	or	a
	jr	z,FNM40
	djnz	FNM30
FNM40:
	ld	(hl),0x0	/* Cut the substring there. */
	pop	de
	ret

/* %@LEFT[string,n]%: the first n characters of the string. A */
/* negative n (leading "-") is relative to the end: length-n characters are */
/* kept, none if n exceeds the length. Ends by re-using the @MID truncation */
/* loop. */
FN_LEFT:
	call	PRSSTR	/* String to XBUF1. */
	call	nz,GETCH
	jp	z,FND90	/* n is missing. */
	ld	a,(hl)
	cp	45	/* Negative count ? */
	jr	nz,FNL30
	inc	hl
	push	hl
	ld	hl,XBUF1
	ld	b,0xFF	/* Compute the string length in B. */
FNL20:
	ld	a,(hl)
	inc	b
	inc	hl
	or	a
	jr	nz,FNL20
	pop	hl
	push	bc
	call	GET8	/* E = n. */
	pop	bc
	jp	nz,FND90
	ld	a,b
	sub	e	/* Keep length-n characters, */
	ld	e,a
	jr	nc,FNL40
	ld	e,0x0	/* none if n > length. */
	jr	FNL40

FNL30:
	call	GET8	/* E = n. */
	jp	nz,FND90
FNL40:
	ld	hl,XBUF1
	push	hl
	ld	b,e
	ld	a,e	/* n = 0 keeps no characters: cut at */
	or	a	/* the very start_intvar (FNM30's DJNZ */
	jp	z,FNM40	/* would take B=0 as 256 and keep */
	jp	FNM30	/* the whole string). Cut after E */
/* characters otherwise. */

/* %@RIGHT[string,n]%: the last n characters of the string; the */
/* whole string when n is larger than its length. */
FN_RIGHT:
	call	PRSSTR	/* String to XBUF1. */
	call	nz,GETCH
	jp	z,FND90	/* n is missing. */
	call	GET8	/* E = n. */
	jp	nz,FND90
	ld	hl,XBUF1
	ld	d,0xFF	/* Compute the string length in D. */
FNR20:
	ld	a,(hl)
	inc	hl
	inc	d
	or	a
	jr	nz,FNR20
	ld	a,d
	sub	e
	ld	b,a	/* B = characters to skip. */
	ld	hl,XBUF1
	jr	nc,FNR40
FNR30:
	ex	de,hl	/* DE -> the resulting string. */
	ret

FNR40:
	inc	b
	dec	b	/* Nothing to skip ? */
	jr	z,FNR30
FNR50:
	inc	hl	/* Skip B characters. */
	ld	a,(hl)
	or	a
	jr	z,FNR30
	djnz	FNR50
	jr	FNR30

/* %@PARSE[filespec]%: the _PARSE flag byte of the filespec as eight */
/* "0"/"1" digits, bit 7 leftmost (see the bit list in HELP ENV). */
/* FNP10 renders the byte in C as binary digits at XBUF1 and is */
/* shared with %_DRIVEMAP%. */
FN_PARSE:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ld	c,b	/* C = parse flags. */
FNP10:
	ld	hl,XBUF1
	push	hl
	ld	b,0x8
	xor	a
FNP20:
	sla	c	/* Next bit to Cy, */
	adc	a,48	/* "0" or "1". */
	ld	(hl),a
	inc	hl
	xor	a
	djnz	FNP20
	ld	(hl),0x0
	pop	de
	ret

/* %@NEWFILE[filename1,filename2]%: filename2 with each "?" (or "*" */
/* expanded to "?"s) replaced by the corresponding character of filename1, */
/* returned as an upper case "NAME.EXT" string. Both names are expanded */
/* into 11 byte form by _PFILE at XBUF1 and XBUF1+11, merged in place, and */
/* the text is rebuilt at XBUF1+22 skipping the padding blanks. (This */
/* function is documented as @NEWNAME in the version 2.44 help.) */
FN_NEWFILE:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ld	a,(de)
	call	SEP_Q
	jp	nz,FND90	/* A "," must follow filename1. */
	ex	de,hl
	ld	(hl),0x0	/* Cut filename1 there. */
	inc	hl
	push	hl
	ld	hl,XBUF1
	ld	c,_PFILE
	call	BDOS	/* Expand filename1 at XBUF1. */
	pop	hl
	call	GETCH
	jp	z,FND90	/* Filename2 is missing. */
	ex	de,hl
	ld	hl,XBUF1+11
	ld	c,_PFILE
	call	BDOS	/* Expand filename2 at XBUF1+11. */
	ld	de,XBUF1
	ld	b,11
FNN10:
	ld	a,(de)
	ld	c,a
	ld	a,(hl)
	cp	63	/* Wildcard => take filename1's */
	jr	nz,FNN20	/* character. */
	ld	(hl),c
FNN20:
	inc	hl
	inc	de
	djnz	FNN10
	push	hl	/* HL = XBUF1+22: text goes here, */
	ld	b,8	/* DE = the merged name. */
FNN30:
	ld	a,(de)
	cp	32	/* Skip padding blanks. */
	jr	z,FNN40
	ld	(hl),a
	inc	hl
FNN40:
	inc	de
	djnz	FNN30
	ld	a,(de)
	cp	32	/* Any extension ? */
	jr	z,FNN60
	ld	(hl),46
	inc	hl
	ld	b,3
FNN50:
	ld	a,(de)
	cp	32	/* Skip padding blanks. */
	jr	z,FNN60
	ld	(hl),a
	inc	hl
	inc	de
	djnz	FNN50
FNN60:
	ld	(hl),0x0
	pop	de	/* DE -> the "NAME.EXT" string. */
	ret

/* %@FFIRST[filespec]%: the name of the first file matching the */
/* filespec, found with a guarded _FFIRST on FIB3 (attributes #16: hidden */
/* and system files and directories are found too). The @FILETOTAL and */
/* %_FILECOUNT% accumulators are reset and then updated with this first */
/* match; %_FNEXT% continues the walk on the same FIB. A null string is */
/* returned when nothing matches. */
FN_FFIRST:
	call	SETABT
	ex	de,hl
	ld	hl,0x0
	ld	(FILETOT1),hl	/* Reset the @FILETOTAL and */
	ld	(FILETOT2),hl	/* %_FILECOUNT% accumulators. */
	ld	(FILECNT),hl
	ld	c,_FFIRST
	ld	b,0x16	/* Include hidden/system/dirs. */
	ld	ix,FIB3
	call	BDOS
	call	RSTABT
	or	a
	jp	nz,FND90	/* Nothing found => null string. */
	ld	hl,FIB3+0x15	/* Add the 32-bit file size to */
	ld	de,FILETOT1	/* the running total. */
	call	ADD32
	ld	hl,(FILECNT)
	inc	hl
	ld	(FILECNT),hl
	ld	de,FIB3+1	/* Return the ASCIIZ filename. */
	ret

/* %@FULL[filespec]%: the full pathname of the file: the drive */
/* letter from the FIB filled in by a guarded _FFIRST (on FIB3, so a */
/* pending %_FNEXT% walk is disturbed), then ":\" and the whole path from */
/* _WPATH. A null string is returned when the file does not exist. */
FN_FULL:
	call	SETABT
	ex	de,hl
	ld	c,_FFIRST
	ld	b,0x16	/* Include hidden/system/dirs. */
	ld	ix,FIB3
	call	BDOS
	call	RSTABT
	or	a
	jp	nz,FND90	/* Not found => null string. */
	ld	hl,ENVNAME
	push	hl
	ld	a,(FIB3+0x19)	/* Logical drive of the file. */
	add	a,64	/* 1 => "A" etc. */
	ld	(hl),a
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),92
	inc	hl
	ex	de,hl
	ld	c,_WPATH
	call	BDOS	/* Append the whole path string. */
	pop	de
	ret

/* %@DRIVE[filespec]%: the drive letter of the filespec, with a */
/* colon; _PARSE returns the current drive when the filespec has none. */
FN_DRIVE:
	ex	de,hl
	ld	bc,_PARSE
	call	BDOS
	ld	hl,ENVNAME
	push	hl
	ld	a,c	/* C = logical drive, 1 = A:. */
	add	a,64
	ld	(hl),a
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),0x0
	pop	de
	ret
__endasm;
