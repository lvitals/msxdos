__asm
	.text
start_io:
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

/* Console and printer output, alias storage management, mapper */
/* segment access and keyboard input. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

DMESSCR:
	call	GETMSG	/* Print message no. A, then a CR/LF. */
DMSCR:
	call	PRTSTR	/* Print string at (DE), then a CR/LF. */

/* Console output with column and page counting (2.31's CRLF and */
/* OUCH). LPRINT prints a CR/LF pair; PRCHAR outputs the character in A, */
/* keeping the cursor column in COLCNT (CR resets it, TAB advances to the */
/* next multiple of 8, and reaching the screen width COLMAX wraps it to */
/* 0). On every line feed, and whenever a TAB or an ordinary character */
/* runs into the right margin, CHKPAUSE counts the line off ROWMAX and, */
/* once a whole screenful has been printed, prompts 'Press any key to */
/* continue' and starts a new count. With ROWMAX = 0 (no /P paging, the */
/* default) characters are simply output. Preserves all registers except */
/* AF; returns A = 0. */

LPRINT:
	ld	a,0xD
	call	PRCHAR
	ld	a,0xA	/* LF falls through into PRCHAR. */
PRCHAR:
	push	hl
	push	de
	push	bc
	ld	e,a
	ld	a,(ROWMAX)	/* Paging off (ROWMAX=0) ? */
	and	a
	jr	z,NPA10	/* Then just output the character. */
	ld	a,e
	cp	0xD	/* carriage return? */
	jr	nz,OUCHNCR
	xor	a	/* Back to column 0, no line counted. */
	ld	(COLCNT),a
	jr	NPA10

OUCHNCR:
	cp	0xA	/* line feed? */
	jr	z,OUCHPAU	/* yes */
	cp	0x9	/* tab? */
	jr	nz,OUCHK2	/* no */
	ld	a,(COLMAX)
	ld	d,a
	ld	a,(COLCNT)
	or	0x7	/* Advance the column to the next */
	inc	a	/* multiple of 8. */
	ld	(COLCNT),a
	cp	d	/* Still within the screen width ? */
	jr	c,NPA10	/* Then no line is counted. */
	ld	a,(COLCNT)
OUCHSUB:
	sub	d	/* Wrapped: reduce the column modulo */
	jr	nc,OUCHSUB	/* the width, and count a line. */
	add	a,d
	ld	(COLCNT),a
	jr	OUCHPAU

OUCHK2:
	ld	a,(COLCNT)	/* Ordinary character: advance the */
	inc	a	/* column. */
	ld	(COLCNT),a
	ld	d,a
	ld	a,(COLMAX)	/* Reached the right margin ? */
	cp	d
	jr	nz,NPA10
	xor	a	/* Then wrap to column 0 and count a */
	ld	(COLCNT),a	/* line. */
OUCHPAU:
	call	CONOUT
	call	CHKPAUSE	/* Count the line, pause if screenful. */
NPAUS:
	xor	a	/* No error. */
	pop	bc	/* Restore registers. */
	pop	de
	pop	hl
	ret

NPA10:
	call	CONOUT	/* Output with no line accounting. */
	jr	NPAUS

CHKPAUSE:
	ld	a,(ROWMAX)	/* Count this line off the screenful. */
	dec	a
	ld	(ROWMAX),a
	ret	nz
	call	PAUSE	/* 'Press any key to continue', then */
	call	SETP	/* reset the /P line count. */
	ret

CONOUT:
	ld	c,_CONOUT	/* Output the character in E. */
	jp	BDOS

SPACE_Q:
	jp	nz,PRCHAR	/* Print the character in A, or a */
SPACE:
	ld	a,32	/* space if Z / always. */
	jp	PRCHAR

/* Buffer-writing counterpart of SPACE?: store the character in A */
/* (or a space, if Z) at (IX) and advance IX. The number/date/time */
/* renderers use this to build their text in a buffer instead of */
/* printing it directly. */

PRDIG2:
	jr	z,PRSPC2
PRD10_io:
	ld	(ix),a
	inc	ix
	ret
PRSPC2:
	ld	a,32
	jr	PRD10_io

/* (Re-)initialise the paging from the screen size, obtained with */
/* the screen size IOCTL on the standard output: COLMAX = width, ROWMAX = */
/* height-1 = lines to print before the next 'Press any key' pause. */
/* Called when a /P option is given, and after every pause. */

SETP:
	push	hl
	push	de
	push	bc
	ld	bc,0x14B	/* Get the output height. */
	ld	a,0x4	/* (0 => 'infinite'). */
	call	BDOS
	jr	nz,SETP20	/* Ignore it if error (shouldn't occur): */
	ld	a,e	/* COLMAX/ROWMAX keep their values. */
	ld	(COLMAX),a	/* Save width. */
	ld	a,d	/* Get height: 0 ('infinite') gives */
	or	a	/* ROWMAX = 0 = paging off, else */
	jr	z,SETP10	/* height-1 = lines to print before */
	dec	a	/* the next pause. */
SETP10:
	ld	(ROWMAX),a	/* Save height in /P line count. */
SETP20:
	pop	bc
	pop	de
	pop	hl
	ret

DMESS:
	call	GETMSG
PRTSTR:
	ld	a,(ROWMAX)	/* With no /P paging active, the */
	or	a	/* whole string can go out in a */
	jr	nz,PRTS20	/* single _ZSTROUT call (much */
	push	bc	/* faster than per-character */
	push	hl	/* _CONOUT calls). */
	ex	de,hl	/* HL = start_io of the string. */
	push	hl
	ld	bc,0x200	/* A string of 512+ characters */
	xor	a	/* would be truncated under the */
	cpir	/* fast STROUT mode, so measure */
	pop	de	/* it first. DE = start_io again. */
	jr	nz,PRTS10	/* No terminator seen => long. */
	dec	hl	/* HL = the terminator. */
	push	hl
	ld	c,_ZSTROUT
	call	BDOS
	xor	a	/* A = 0 and Z set, as the */
	pop	de	/* per-character path returns; */
	pop	hl	/* DE is left at the terminator */
	pop	bc	/* for the same reason. */
	ret

PRTS10:
	pop	hl	/* Long string: print it with the */
	pop	bc	/* per-character path. */
PRTS20:
	ld	a,(de)
	or	a
	ret	z	/* Return if done. */
	inc	de
	call	PRCHAR	/* Else output the character. */
	jr	PRTS20

GETMSG:
	ld	b,a
	ld	de,MESSAGES
	ld	a,(LANG)	/* Use the Japanese messages while the */
	or	a	/* Kanji mode is active (see SETLANG). */
	jr	z,MSG05
	ld	de,JMESSAGES
MSG05:
	inc	b
MSG10:
	dec	b
	ret	z	/* Return with DE -> message if found. */
MSG20:
	ld	a,(de)
	inc	de
	or	a
	jr	nz,MSG20
	jr	MSG10

/* Refresh the message language: LANG is set nonzero, making GETMSG */
/* use the Japanese messages, when the Kanji driver reports an active */
/* Kanji mode and the ERRLANG environment item is not "EN". The kernel */
/* checks that item on every SET and keeps the result in bit 3 of its */
/* MFLAGS variable; the kernel error messages and MSXDOS.SYS apply the */
/* same logic to their own messages. */
/* Called from the command loop, so a Kanji mode change (by the */
/* external KMODE command or any program) or a SET ERRLANG=EN is picked up */
/* at the next command. The startup and re-load messages are always */
/* English: LANG is cleared at START and only refreshed from the command */
/* loop, so the message copies made there for the resident re-load code */
/* (STRCODES) keep the default language, as in 2.31. */
/* Every register, including the alternate set and IX/IY, is */
/* preserved; the extended BIOS is called on the page-3 stack, like */
/* SETMAPPER does (2.31's SETLANG worked the same way). */

MFLAGS = 0xF2EF	/* The kernel's miscellaneous flags variable */
/* (see kernel/data.mac); bit 3 is kept set */
/* while the ERRLANG environment item is "EN". */
SETLANG:
	push	af	/* Save every register, including the */
	push	bc	/* alternate set and IX/IY. */
	push	de
	push	hl
	exx
	ex	af,af
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	ex	af,af
	exx
	xor	a	/* A = 0 is also the value returned by the */
	ld	h,a	/* call below when no Kanji driver */
	ld	l,a	/* answers it. */
	add	hl,sp	/* Switch to the page-3 stack at */
	ld	sp,0xF51F	/* #F51F, saving the current SP */
	push	hl	/* on it. */
	ld	de,0x1100	/* Extended BIOS, device #11 (Kanji */
	call	EXTBIO	/* driver), function 0: A = the */
	or	a	/* current Kanji mode (0 => ANK). */
	jr	z,SLANG10
	ld	a,(MFLAGS)	/* Kanji mode active: use the Japanese */
	and	8	/* messages, unless ERRLANG=EN is */
	ld	a,0x0	/* set in the environment. */
	jr	nz,SLANG10
	inc	a
SLANG10:
	ld	(LANG),a
	pop	hl	/* Normal stack back. */
	ld	sp,hl
	exx
	ex	af,af
	pop	iy
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	ex	af,af
	exx
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret

/* The yen sign to backslash redefinition (new in 3.0). Japanese and */
/* Korean character sets have the yen (won) sign as character 92, so the */
/* directory separator shows up as such; while YENFLAG is set (by the */
/* YENSLASH command, cmd.mac) the character is redefined as a backslash in */
/* the VRAM pattern generator table. As the BIOS reloads the ROM character */
/* set on every text screen initialisation (MODE, the Kanji driver, any */
/* transient program), the command loop calls SETYEN before every prompt. */
/* The YENSLASH environment item only makes the state survive a */
/* reload of the interpreter: GETYEN loads the flag from it at startup and */
/* nowhere else (SET has no effect until then; the command's /T option */
/* leaves the item alone). YENFLAG lives before BUFFER1, among the */
/* variables preserved across transient programs. */
/* Nothing is done unless the VDP is in a text mode with a pattern */
/* table (TEXT1, TEXT2, GRAPHIC1) according to the register shadows */
/* RG0SAV/RG1SAV. SCRMOD is no use: the Kanji driver keeps it at 0 while */
/* it draws the characters itself on a bitmap screen, even in its ANK */
/* mode (KMODE 0), once CALL KANJI has installed it. */

/* GETYEN: load YENFLAG from the environment item, checked with ON? */
/* (which leaves its value in XBUF2). Called once, at startup; corrupts */
/* AF and HL. */
GETYEN:
	ld	hl,YENSL_S
	call	ON_Q	/* NC => YENSLASH is "ON". */
	ccf
	sbc	a,a	/* FF => ON, 0 => OFF. */
	ld	(YENFLAG),a
	ret

/* GETBUFI: load BUFINSF from the BUFINSERT environment item, checked */
/* with ON? (which leaves its value in XBUF2): nonzero => the command line */
/* editor starts each line in insert mode (see EDLINE in editor.mac), as */
/* the kernel line editor does for the same item. Called at startup and */
/* after every successful SET (the only way to change the item from the */
/* interpreter), so the editor never reads the environment, nor the */
/* kernel's own copy of the state, on every line. BUFINSF lives among the */
/* variables preserved across transient programs, like YENFLAG. Corrupts */
/* AF and HL; returns A=0 (Z) so that SET can end with it. */
GETBUFI:
	ld	hl,BUFINS_S
	call	ON_Q	/* NC => BUFINSERT is "ON". */
	ccf
	sbc	a,a	/* FF => ON, 0 => OFF. */
	ld	(BUFINSF),a
	xor	a
	ret

/* SETYEN: called before every prompt; the main register set is */
/* corrupted, the alternate set and IX are preserved and IY is restored */
/* to REDIRST, as CALLSLOT does. */
SETYEN:
	ld	a,(YENFLAG)	/* A nonzero => the backslash. */
	or	a
	ret	z
/* fall through into YENPAT */

/* Write the pattern of character 92 to VRAM: the backslash when A */
/* is nonzero, else the ROM glyph, read from the character set at CGPNT */
/* as INITXT does (so a custom set installed there is honoured). Text */
/* modes only (see above). The pattern is staged in XBUF2: page 0, where */
/* the program may live, is switched out during the BIOS call. Both BIOS */
/* calls run on the page-3 stack (RDSLT may switch page 1, where the */
/* normal stack lives) with the alternate register set saved: CALSLT */
/* corrupts it when the main ROM is in an expanded slot (turbo R), and */
/* the command loop keeps its line pointer in HL'. */

YENPAT:
	ld	c,a	/* Keep the selector. */
	ld	a,(RG1SAV)	/* B = the M1 (b4) and M2 (b3) mode */
	and	24	/* bits of VDP register 1. */
	ld	b,a
	ld	a,(RG0SAV)	/* A = the M3 (b1), M4 (b2) and M5 */
	and	14	/* (b3) mode bits of register 0. */
	jr	z,YPT02	/* M3 = M4 = M5 = 0: TEXT1, GRAPHIC1 */
/* or MULTICOLOR, sorted out below. */
	cp	4	/* M4 alone with M1 is TEXT2 (without */
	ret	nz	/* M1 it is GRAPHIC3); anything else */
	ld	a,b	/* is a graphic mode: nothing to do. */
	cp	16
	ret	nz
	jr	YPT04

YPT02:
	ld	a,b	/* M2 set (MULTICOLOR): nothing to do. */
	and	8
	ret	nz
YPT04:
	exx	/* Save the alternate register set */
	ex	af,af	/* (see above). */
	push	af
	push	bc
	push	de
	push	hl
	ex	af,af
	exx
	ld	de,XBUF2	/* The pattern goes here. */
	ld	a,c
	or	a
	jr	z,YPT10
	ld	hl,BSLASH	/* The backslash: copy it. */
	ld	bc,8
	ldir
	jr	YPT30

YPT10:
	ld	hl,(CGPNT+1)	/* The ROM glyph: read it from the */
	ld	bc,92*8	/* character set at CGPNT (slot in A, */
	add	hl,bc	/* address in HL), 8 bytes from the */
	ld	a,(CGPNT)	/* entry of character 92. */
	ld	c,a
	ld	b,8
	ld	(XBUF2+8),sp	/* Page-3 stack for RDSLT (see above). */
	ld	sp,0xF51F
YPT20:
	push	bc
	push	de
	push	hl
	ld	a,c
	call	RDSLT
	pop	hl
	pop	de
	pop	bc
	ld	(de),a
	inc	hl
	inc	de
	djnz	YPT20
	ei	/* RDSLT returns with interrupts disabled. */
	ld	sp,(XBUF2+8)	/* Normal stack back. */

YPT30:
	ld	hl,(CGPBAS)	/* VRAM address of the pattern: the */
	ld	de,92*8	/* pattern generator table of the */
	add	hl,de	/* current mode plus the entry of */
	ex	de,hl	/* character 92. */
	ld	hl,XBUF2	/* Copy the 8 bytes to VRAM with the */
	ld	bc,8	/* LDIRVM BIOS routine, called on */
	ld	ix,LDIRVM	/* the page-3 stack like CALLSLOT */
	ld	iy,(EXPTBL-1)	/* does (CALLSLOT itself needs HL, */
	ld	(XBUF2+8),sp	/* so it can not be used here). */
	ld	sp,0xF51F
	call	CALSLT
	ld	sp,(XBUF2+8)
	ld	iy,REDIRST	/* CALSLT corrupts IY. */
	exx	/* Alternate register set back. */
	ex	af,af
	pop	hl
	pop	de
	pop	bc
	pop	af
	ex	af,af
	exx
	ret

/* The backslash, in the style of the MSX character set (the mirror */
/* image of its slash; text modes display the leftmost six pixels only). */
BSLASH:
	.db	0
	.db	0
	.db	128
	.db	64
	.db	32
	.db	16
	.db	8
	.db	0

/* Alias storage (new in 2.40). The alias list lives in COMMAND's */
/* private 16K mapper segment, together with the command history buffer */
/* and the variable swap area (see command.inc for the segment's header */
/* words). Each alias is a record: a length word (the total record */
/* length, counting the word itself), the name (ASCIIZ) and the value */
/* (ASCIIZ); a record of length 0 terminates the list. The area starts */
/* at the offset held in the ALIADDR header word and may grow up to the */
/* one in ALIEND (the HISTORY command moves these boundaries when the */
/* history buffer is resized). */
/* The three routines below switch the segment into page 2 with */
/* SETPG2 while they work (the SET 7,H turns a segment offset into a */
/* page-2 address) and restore the previous segment before returning. */

/* Find an alias by position, for enumerating the list (the ALIAS */
/* command with no arguments). */

/* On entry, BC = index of the alias wanted (0 = first), or, with bit 7 */
/* of B set, the page-2 address of a record as returned in */
/* BC by a previous call (which makes walking the whole */
/* list linear instead of quadratic). */
/* HL -> buffer for the name, DE -> buffer for the value. */
/* On exit,  the name and value are copied to (HL) and (DE) as ASCIIZ */
/* strings and BC = address of the next record, ready for */
/* the next call. If there is no such alias, null strings */
/* are returned and BC = 0. */
/* HL and DE are preserved. */

FNDALIAS:
	ld	a,(SHRAMFL)	/* No segment (SHELLRAM OFF): the list */
	or	a	/* is empty - return null name */
	jr	z,FND100_io	/* and value strings and BC = 0, */
	xor	a	/* as FND120 would. */
	ld	(de),a
	ld	(hl),a
	ld	b,a
	ld	c,a
	ret

FND100_io:
	push	de	/* Save the two buffer pointers. */
	push	hl
	call	SETPG2	/* Alias segment into page 2. */
	call	GETALIADDR	/* HL = alias area offset, made into */
	set	7,h	/* a page-2 address. */
	bit	7,b	/* BC a record address from a */
	jr	z,FND110	/* previous call ? */
	ld	h,b	/* Then go straight to it. */
	ld	l,c
	jr	FND130

FND110:
	ld	a,b	/* Skipped BC records yet ? */
	or	c
	jr	z,FND130	/* Yes: this is the record wanted. */
	ld	e,(hl)	/* DE = record length. */
	inc	hl
	ld	d,(hl)
	dec	hl
	add	hl,de	/* Advance to the next record. */
	dec	bc
	ld	a,d	/* Stop if that length was the zero */
	or	e	/* terminator (end of the list). */
	jr	nz,FND110
FND120:
	pop	hl	/* No such alias: return null name */
	ld	(hl),a	/* and value strings (A=0), */
	pop	de
	ld	(de),a
	ld	b,a	/* and BC = 0. */
	ld	c,a
	call	RSTPG2
	ret

FND130:
	ld	e,(hl)	/* DE = record length. */
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d	/* Zero length: end of the list. */
	or	e
	jr	z,FND120
	pop	de	/* Copy the name to the caller's name */
	push	de	/* buffer... */
	call	NCOPY
	pop	bc
	pop	de	/* ...and the value (NCOPY left HL */
	push	de	/* just past the name's null) to */
	push	bc	/* the value buffer. */
	call	NCOPY
	ld	b,h	/* BC = address of the next record, */
	ld	c,l	/* for the next call. */
	pop	hl
	pop	de
	call	RSTPG2	/* Previous page-2 segment back. */
	ret

/* Get the value of the alias whose name is at (HL) (ASCIIZ). The */
/* name match is an exact string compare, so command names must have */
/* been upper-cased first. */

/* On entry, HL -> name, DE -> buffer for the value. */
/* On exit,  the value is copied to (DE) as an ASCIIZ string - a null */
/* string if the alias is not defined - with DE preserved. */
/* Returns Z (there is no failure path). */

GETALIAS:
	ld	a,(SHRAMFL)	/* No segment (SHELLRAM OFF): no alias */
	or	a	/* is defined - return a null */
	jr	z,GET50_io	/* string as the value. */
	xor	a
	ld	(de),a
	ret

GET50_io:
	push	de	/* Save value buffer pointer. */
	push	hl	/* Save name pointer. */
	call	SETPG2	/* Alias segment into page 2. */
	call	GETALIADDR	/* HL = alias area offset, made into */
	set	7,h	/* a page-2 address. */
GET60:
	ld	e,(hl)	/* DE = record length. */
	inc	hl
	ld	d,(hl)
	inc	hl
	pop	bc	/* BC = the name wanted. */
	ld	a,d	/* Zero length record: end of the */
	or	e	/* list, alias not defined. */
	jr	z,GET90
	push	bc
	push	hl
	call	STRCMP	/* Name matches ? */
	jr	z,GET70
	pop	hl	/* No: skip to the next record (HL */
	add	hl,de	/* was already 2 past its start_io). */
	dec	hl
	dec	hl
	jr	GET60

GET70:
	pop	bc	/* Found: HL is just past the name's */
	pop	bc	/* null, ie. at the value. */
	pop	de	/* DE = the caller's value buffer: */
	push	de	/* copy the value there. */
	call	NCOPY
GET80:
	call	RSTPG2	/* Previous page-2 segment back. */
	pop	de	/* DE preserved. */
	ret

GET90:
	pop	de	/* Not defined: return a null string */
	xor	a	/* as the value. */
	ld	(de),a
	push	de
	jr	GET80

/* Set, replace or delete an alias. Any existing record with the */
/* given name is deleted by copying the records after it down over it; */
/* then, if the new value is not null, a new record is appended at the */
/* end of the list and a fresh zero terminator record written after it. */

/* On entry, HL -> name (ASCIIZ), DE -> new value (ASCIIZ); a null value */
/* just deletes the alias. */
/* On exit,  Z => done. NZ with A = .NORAM => the alias space is full; */
/* the half-written record is harmless (its length word */
/* was never set so the list still ends before it), but a */
/* replaced alias has already been deleted by then. */

SETALIAS:
	ld	a,(SHRAMFL)	/* No segment (SHELLRAM OFF): no alias */
	or	a	/* can be stored. */
	jr	z,SET10_io
	ld	a,E_NORAM
	or	a
	ret

SET10_io:
	push	de	/* Save value pointer. */
	push	hl	/* Save name pointer. */
	call	SETPG2	/* Alias segment into page 2. */
	call	GETALIADDR	/* HL = alias area offset, made into */
	set	7,h	/* a page-2 address. */
SET20:
	ld	e,(hl)	/* DE = record length. */
	inc	hl
	ld	d,(hl)
	dec	hl
	pop	bc	/* BC = the name. */
	ld	a,d	/* Zero length: end of the list, no */
	or	e	/* old record to delete. */
	ex	de,hl	/* (DE = record pointer now) */
	push	bc
	jr	z,SET50
	ex	de,hl
	push	hl	/* Save the record start_io; point past */
	inc	hl	/* the length word and compare the */
	inc	hl	/* names. */
	call	STRCMP
	jr	z,SET30
	pop	hl	/* No match: on to the next record. */
	add	hl,de
	jr	SET20

SET30:
	pop	hl	/* Old record found: delete it by */
	ld	c,(hl)	/* copying all the following */
	inc	hl	/* records down over it. */
	ld	b,(hl)	/* BC = its length. */
	dec	hl
	ld	d,h	/* DE = where the records land, */
	ld	e,l
	add	hl,bc	/* HL = the next record. */
SET40:
	ld	c,(hl)	/* BC = length of the record to move; */
	inc	hl	/* the zero terminator record ends */
	ld	b,(hl)	/* the copying. */
	dec	hl
	ld	a,b
	or	c
	jr	z,SET50
	ldir	/* Copy one whole record down. */
	jr	SET40

SET50:
	ld	b,d	/* BC = end of the list = where the */
	ld	c,e	/* new record goes. */
	pop	hl	/* HL = name. */
	pop	de	/* DE = value. */
	ld	a,(de)	/* Null value: nothing to add, just */
	or	a	/* write a fresh terminator record. */
	jr	z,SET110
	push	bc	/* Save the new record's address: its */
	push	de	/* length word is filled in at the */
	ld	d,b	/* end. DE = past the length word. */
	ld	e,c
	inc	de
	inc	de
	ld	bc,0x2	/* Record length so far (the length */
SET60:
	ld	a,(hl)	/* word counts itself). Copy the */
	ld	(de),a	/* name... */
	inc	hl
	push	hl
	ld	hl,(ALIEND+0x8000)	/* Hit the end of the alias */
	set	7,h	/* space ? The header word is read */
	or	a	/* directly: the alias segment is */
	sbc	hl,de	/* in page 2 here. (2.41 read the */
	pop	hl	/* TPA address ALIEND = #0C, so */
/* the check never worked.) */
	jr	z,SET90
	inc	de
	inc	bc
	or	a	/* ...up to and including the null. */
	jr	nz,SET60
	pop	hl	/* HL = the value. */
SET70:
	push	hl	/* Copy the value likewise, giving up */
	ld	hl,(ALIEND+0x8000)	/* when DE reaches the end of the */
	set	7,h	/* alias space, less the room for */
	dec	hl	/* the 2-byte terminator record */
	dec	hl	/* written below. (2.41 only stopped */
	dec	hl	/* at the top of page 2, #C000, so a */
	or	a	/* long value could overrun into the */
	sbc	hl,de	/* variable swap area first.) */
	pop	hl
	jr	c,SET100
	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	inc	bc
	or	a
	jr	nz,SET70
	ld	(de),a	/* Write the new zero terminator */
	inc	de	/* record after the value, */
	ld	(de),a
	pop	hl	/* and fill in the length word at */
	ld	(hl),c	/* the start_io of the new record. */
	inc	hl
	ld	(hl),b
SET80:
	call	RSTPG2	/* Previous page-2 segment back. */
	ret

SET90:
	pop	hl	/* Out of alias space: give up and */
SET100:
	pop	hl	/* return 'Not enough memory'. */
	call	RSTPG2
	ld	a,E_NORAM
	or	a
	ret

SET110:
	ld	(bc),a	/* Delete only: write a terminator */
	inc	bc	/* record at the end of the list. */
	ld	(bc),a
	jr	SET80

/* Locate the mapper support routines (new in 2.40): the extended */
/* BIOS is asked for the DOS 2 mapper support jump table (MAPADDR, used */
/* by the trampolines below) and for the mapper variable table (MAPTAB, */
/* used by the MEMORY command), and the MSX version byte is read from */
/* the main ROM into MSXVER. Called once, from the startup code. */
/* Every register, including the alternate set and IX/IY, is */
/* preserved; the calls are made on the page-3 stack, which stays */
/* addressable while EXTBIO/RDSLT switch slots and pages about. */
/* (2.31's SETLANG had this same skeleton but queried the Kanji */
/* mode here; 2.40 replaced the query with these lookups. The Kanji query */
/* lives again in SETLANG above, so this routine got the truthful name */
/* SETMAPPER.) */

SETMAPPER:
	push	af	/* Save every register, including the */
	push	bc	/* alternate set and IX/IY. */
	push	de
	push	hl
	exx
	ex	af,af
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	ex	af,af
	exx
	xor	a
	ld	h,a
	ld	l,a
	add	hl,sp	/* Switch to the page-3 stack at */
	ld	sp,0xF51F	/* #F51F, saving the current SP */
	push	hl	/* on it. */
	ld	de,0x402	/* Extended BIOS, device 4 (memory */
	call	EXTBIO	/* mapper), function 2: HL = the */
	ld	(MAPADDR),hl	/* mapper support jump table. */
	ld	de,0x401	/* Function 1: HL = the mapper */
	call	EXTBIO	/* variable table. */
	ld	(MAPTAB),hl
	ld	a,(EXPTBL)	/* Read the MSX version byte from */
	ld	hl,0x2D	/* main ROM address #002D */
	call	RDSLT	/* (0=MSX1, 1=MSX2, 2=MSX2+, */
	ld	(MSXVER),a	/* 3=turbo R). */
	pop	hl	/* Normal stack back. */
	ld	sp,hl
	exx
	ex	af,af
	pop	iy
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	ex	af,af
	exx
	pop	hl
	pop	de
	pop	bc
	pop	af
	ret

/* Mapper support (new in 2.40). These are trampolines into the */
/* DOS 2 mapper support routines, whose jump table was located through */
/* the extended BIOS by SETMAPPER above (MAPADDR). The entries used are: */

/* ALL_SEG (+#00): allocate a 16K segment. A=0/1 => user/system */
/* segment, B=0 => from any mapper slot. */
/* Returns the segment number in A, or Cy set */
/* if no free segment is left. */
/* FRE_SEG (+#03): free segment A. */
/* RD_SEG  (+#06): read the byte at offset HL of segment A into */
/* A (the top two address bits are ignored, and */
/* the paging is unchanged on return). */
/* WR_SEG  (+#09): write E to offset HL of segment A. */
/* PUT_P2  (+#24): switch page 2 (#8000-#BFFF) to segment A. */
/* GET_P2  (+#27): return in A the segment now in page 2. */

/* XCAL makes the actual call: the routine offset (in DE) is */
/* added to the table address and patched into the CALL instruction at */
/* JMPADDR, which is zeroed again afterwards so that the resident image */
/* always checksums the same. The call runs on the page-3 stack at */
/* #F51F, which stays addressable whatever the routine does to the */
/* paging. BC, DE and HL are preserved; A and the flags are those of the */
/* mapper routine. */

ALL_SEG:
	push	de	/* Allocate a 16K segment. */
	ld	de,0x0
	jr	XCAL

FRE_SEG:
	push	de	/* Free segment A. */
	ld	de,0x3
	jr	XCAL

RD_SEG:
	push	de	/* A = byte at offset HL of segment A. */
	ld	de,0x6
	jr	XCAL

WR_SEG:
	push	de	/* Write E at offset HL of segment A. */
	ld	de,0x9
	jr	XCAL

PUT_P2:
	push	de	/* Switch page 2 to segment A. */
	ld	de,0x24
	jr	XCAL

GET_P2:
	push	de	/* A = segment now in page 2. */
	ld	de,0x27
XCAL:
	push	hl
	ld	hl,(MAPADDR)	/* Point the CALL below at the mapper */
	add	hl,de	/* routine wanted. */
	ld	(JMPADDR+1),hl
	pop	hl
	pop	de	/* Caller's DE back. */
	push	bc
	push	hl
	push	de
	exx
	ld	hl,0x0	/* Switch to the page-3 stack at */
	add	hl,sp	/* #F51F, saving the current SP */
	ld	sp,0xF51F	/* on it (uses HL' to leave the */
	push	hl	/* main registers for the routine). */
	exx
JMPADDR:
	call	0x0	/* (address patched in above) */
	pop	hl	/* Get the old SP back */
	ld	sp,hl	/* and restore it. */
	pop	de	/* Restore the caller's registers. */
	ld	hl,0x0	/* Re-zero the patched address, to */
	ld	(JMPADDR+1),hl	/* keep the image checksum stable. */
	pop	hl
	pop	bc
	ret

/* SETPG2 switches page 2 to COMMAND's private mapper segment */
/* (MAPPAGE, the history/alias segment), first saving the number of the */
/* segment that was there in TMPPAGE; RSTPG2 puts that one back. Every */
/* SETPG2 must be paired with an RSTPG2 before anything else runs: there */
/* is a single TMPPAGE cell (also used by OPENBTM and GETBATCHR), so the */
/* pair does not nest. */

SETPG2:
	call	GET_P2	/* Save the current page-2 segment */
	ld	(TMPPAGE),a	/* and switch to COMMAND's own. */
	ld	a,(MAPPAGE)
	call	PUT_P2
	ret

RSTPG2:
	ld	a,(TMPPAGE)	/* Switch the saved segment back in. */
	call	PUT_P2
	ret

/* This  routine  waits  for  a  key  to  be  pressed and then echos the */
/* character and prints a CR,LF, returning the character in L.  Before  reading */
/* the  character,  FLUSHKB  is  called,  which  ensures  that no characters are */
/* immediately waiting to be read, thus flushing the keyboard buffer first. */
/* FLUSHKB (also used by INKEY) reads and discards, without echo, every */
/* character waiting in the keyboard buffer. Returns A = 0 and Z set. */
FLUSHKB:
	ld	c,_CONST	/* Console status. */
	call	BDOS
	ret	z	/* Return if no key waiting. */
	ld	c,_INNOE	/* Else get it with no echo, and */
	call	BDOS	/* look again. */
	jr	FLUSHKB

INCH:
	call	FLUSHKB	/* Flush the keyboard buffer. */
	ld	c,_CONIN	/* Wait for, read & echo another key. */
	call	BDOS	/* Character in L. */
	jp	LPRINT

INLI:
	ld	de,ENVDATA
	ld	a,0x7F
	ld	(de),a
	ld	hl,EXPAND_S
	call	OFF_Q
	sbc	a,a
	ld	c,_BUFIN
	call	z,BDOS
	call	nz,EDLINE
	call	LPRINT
	ld	hl,ENVDATA+1
	push	hl
	ld	e,(hl)
	xor	a
	ld	d,a
	add	hl,de
	inc	hl
	ld	(hl),d
	pop	hl
	ret
__endasm;
