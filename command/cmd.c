__asm
	.text
start_cmd:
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

/* The internal commands that do not deal with files: batch flow */
/* control (GOTO/GOSUB/RETURN/END), IF and IFF/THEN/ELSE/ENDIFF, screen and */
/* keyboard commands, environment and alias management, HISTORY, MEMORY, */
/* date and time. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* The REM command does nothing, so that remark lines in batch files */
/* parse as valid commands. */
IY_REM:
	xor	a	/* Return with no error. */
	ret

/* The BEEP command just prints a BEL control character. Note that on */
/* entry to an internal command handler HL points to the parameter text and */
/* A=FF, so the initial AND (HL) sets Z when there are no parameters. */
IY_BEEP:
	and	(hl)	/* No parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	a,0x7	/* Print BEL. */
	jp	PRCHAR

/* The BOOT command (new in 2.44) sets the drive that MSX-DOS will */
/* boot from the next time it starts up, for example when coming back from */
/* BASIC: the validated drive number is stored in the BOOTDRV variable of */
/* the DOS kernel. Only existing drives from A: to H: are accepted. */
IY_BOOT:
	and	(hl)
	ld	a,E_NOPAR
	jr	z,BOOERR	/* The drive letter is mandatory. */
	call	PARSDR	/* D = drive number (1 = A:). */
	call	z,GCHKEOL	/* Nothing may follow it. */
	ret	nz
	ld	a,d
	cp	9
	jr	nc,BOODRV	/* Only drives A: to H: can be set. */
	push	de
	ld	c,_LOGIN
	call	BDOS	/* L = bit map of existing drives. */
	pop	de
	ld	b,d
BOO10:
	rr	l	/* Move the drive's bit into Cy. */
	djnz	BOO10
	jr	nc,BOODRV	/* The drive does not exist. */
	ld	a,d
	ld	(BOOTDRV),a	/* Set the new boot drive. */
	xor	a
	ret

BOODRV:
	ld	a,E_IDRV	/* 'Invalid drive'. */
BOOERR:
	or	a
	ret

/* The HERTZ command (new in 2.44) sets the VDP interrupt frequency: */
/* HERTZ 50 or HERTZ 60. Bit 1 of VDP register 9 is updated through the */
/* WRTVDP BIOS routine, which keeps the register shadow in sync, skipping */
/* the call when the bit already has the wanted value. On a first */
/* generation MSX, whose VDP has no such register, the command does */
/* nothing at all. */
IY_HERTZ:
	and	(hl)
	ld	a,E_NOPAR
	jr	z,HRTERR	/* The frequency is mandatory. */
	ld	a,(MSXVER)
	or	a
	ret	z	/* First generation MSX: do nothing. */
	call	GET8	/* E = the frequency. */
	ret	nz
	ld	a,e
	ld	b,0x0	/* Frequency bit: 0 => 60Hz, */
	cp	60
	jr	z,HRT10
	ld	b,0x2	/* 1 => 50Hz. */
	cp	50
	jr	z,HRT10
	ld	a,E_IPARM	/* Anything else is an error. */
HRTERR:
	or	a
	ret
HRT10:
	ld	a,(RG9SAV)	/* Nothing to do if the bit already */
	ld	c,a	/* has the wanted value. */
	and	0x2
	cp	b
	ret	z
	ld	a,c	/* Else update bit 1, preserving the */
	and	0xFD	/* other bits. */
	or	b
	ld	b,a
	ld	c,0x9
	ld	ix,WRTVDP
	jp	CALLSLOT	/* WRTVDP updates the shadow too. */

/* This module contains the command routines for the  assorted  commands */
/* which are not directly related to the disk system eg. CLS and DATE. */
/* This  is  the  ASSIGN  command  routine,  which  either  sets  up  an */
/* assignment,  clears all assignments or displays the current assignment for a */
/* specified drive. Note that a drive can be un-assigned without affecting  the */
/* other drives by assigning it to itself. */
IY_ASSIGN:
	and	(hl)	/* If no parameters, then just cancel */
	ld	b,a	/* all assigns. */
	ld	d,a
	ld	c,_ASSIGN
	jp	z,BDOS

	call	PARSDR	/* Parse a drive letter. */
	ret	nz
	ld	b,d	/* Save in B. */
	call	GETCH
	jr	nz,ASN10	/* Go if second drive given. */
	ld	d,0xFF	/* Else get current assign for this */
	ld	c,_ASSIGN	/* drive. */
	push	bc
	call	BDOS
	pop	bc
	ret	nz
	ld	hl,LPRINT	/* Print CRLF at end. */
	push	hl
	call	DDRV	/* Print drive. */
	ld	a,61	/* Print '=' and the other drive. */
	call	PRCHAR
	ld	b,d
DDRV:
	ld	a,b
	add	a,64
	call	PRCHAR	/* Print drive letter. */
	ld	a,58
	jp	PRCHAR

ASN10:
	call	PARSDR	/* Get second drive. */
	ret	nz
	call	GETCH	/* Make sure there's no garbage on the */
	ld	a,E_INP	/* end of the line. */
	ret	nz
	ld	c,_ASSIGN	/* Attempt to set up new assign. */
	jp	BDOS

PARSDR:
	ld	a,(hl)	/* Get drive letter. */
	call	UC
	sub	64	/* Attempt to convert to drive number. */
	jr	c,IDRV	/* Invalid drive if < 'A'. */
	jr	z,IDRV
	cp	0x1B	/* Invalid drive if > 'Z'. */
	jr	nc,IDRV
	ld	d,a	/* Return drive in D. */
	inc	hl
	ld	a,(hl)	/* Allow a colon afterwards. */
	cp	58
	jr	nz,NCOL
	inc	hl
NCOL:
	ld	a,(hl)	/* Make sure drive is followed by a */
	call	SEP_Q	/* separator character. */
	ret	z	/* OK if it is. */
IDRV:
	ld	a,E_IDRV
	or	a
	ret

IY_BASIC:
	call	LDCOME
	ret	nz
BAS_GO:	/* KCALL comes here, with its statement at 80h */
	ld	a,(SHRAMFL)	/* No segment to tidy up when SHELLRAM */
	or	a	/* is OFF. */
	jr	nz,BAS10
	call	RSTVAR	/* Release variable memory. */
BAS10:
	ld	sp,0xF51F
	call	0xF368
	jp	0x4022



/* The CALL statements of the kernel that are commands of the shell (new */
/* in 3.0; tables.c, KCALLTAB; cli.c, KCALLQ): <name> [<arguments>], HL */
/* -> the name, of B characters. They are Disk BASIC statements, which */
/* need BASIC in pages 0 to 2: BASIC is started as the BASIC command */
/* does, with the statement "_<name>..." as its command line at 80h, which */
/* the kernel runs as it is, with no title and on the screen as it is, */
/* and then comes back to DOS as CALL SYSTEM does, also when it fails */
/* (kernel: init.c, NOT_BLANK; dskbasic.c, SHELL_CALL). Not in a batch */
/* file, which the trip through BASIC would end. The statement is written */
/* as BASIC wants it: with no arguments, _<name>; with them in */
/* parentheses, as they are typed; else */
/* each one, separated by blanks or commas, a number (a digit, &, or a */
/* sign and a digit first) or a quoted string as it is, any other word as */
/* a string: SETSCREEN 1 is _SETSCREEN(1), IDRIVER A:\X.DRV is */
/* _IDRIVER("A:\X.DRV"). */
KCALL:
	ld	a,(BATHNDL)	/* FFh: no batch file. */
	inc	a
	jr	z,KC05
	ld	a,0x87
	call	DMESSCR
	xor	a
	ret
KC05:
	ld	de,0x81
	ld	a,95
	ld	(de),a
	inc	de
KC10:
	ld	a,(hl)	/* "_" and the name, upper-cased. */
	call	MKUPPER
	ld	(de),a
	inc	hl
	inc	de
	djnz	KC10
	call	GETCH	/* Z: no arguments. */
	jr	z,KC_END
	cp	40
	jr	nz,KC_ARGS
KC_RAW:
	ld	a,(hl)	/* In parentheses: as they are, up */
	or	a	/* to the end of the line. */
	jr	z,KC_END
	ld	(de),a
	inc	hl
	inc	e	/* (80h-FFh: E = 0 is too long) */
	jr	nz,KC_RAW
	ld	a,E_BUFUL
	ret
KC_ARGS:
	push	hl	/* At most 56 characters of arguments, */
	ld	b,57	/* so that each one may get quotes and */
KC20:	/* a comma within the 127 of 80h. */
	ld	a,(hl)
	or	a
	jr	z,KC30
	inc	hl
	djnz	KC20
	pop	hl
	ld	a,E_BUFUL
	ret
KC30:
	pop	hl
	ld	a,40	/* "(" */
KC_ARG:
	ld	(de),a	/* "(" or "," before each argument. */
	inc	de
	ld	a,(hl)
	cp	34
	jr	z,KC_QUOTED
	call	KC_NUMQ
	jr	z,KC_WORD
	ld	a,34	/* A word: as a string. */
	ld	(de),a
	inc	de
	call	KC_COPY
	ld	a,34
	ld	(de),a
	inc	de
	jr	KC_NEXT
KC_QUOTED:
	ld	(de),a	/* "...": up to its closing quote. */
	inc	hl
	inc	de
KC40:
	ld	a,(hl)
	or	a
	jr	z,KC_NEXT
	ld	(de),a
	inc	hl
	inc	de
	cp	34
	jr	nz,KC40
	jr	KC_NEXT
KC_WORD:
	call	KC_COPY
KC_NEXT:
	ld	a,(hl)	/* Blanks and commas between them. */
	cp	32
	jr	z,KC50
	cp	9
	jr	z,KC50
	cp	44
	jr	nz,KC60
KC50:
	inc	hl
	jr	KC_NEXT
KC60:
	or	a
	ld	a,44
	jr	nz,KC_ARG
	ld	a,41	/* ")" */
	ld	(de),a
	inc	de
KC_END:
	ld	a,e
	sub	0x81
	ld	(0x80),a
	jp	BAS_GO

/* The word at (HL) to (DE), up to a blank, a comma or the end */
KC_COPY:
	ld	a,(hl)
	or	a
	ret	z
	cp	32
	ret	z
	cp	9
	ret	z
	cp	44
	ret	z
	ld	(de),a
	inc	hl
	inc	de
	jr	KC_COPY

/* Z when the argument at (HL), first character A, is a number */
KC_NUMQ:
	cp	38	/* &H..., &B..., &O... */
	ret	z
	cp	45
	jr	z,KCN10
	cp	43
	jr	nz,KCN20
KCN10:
	inc	hl	/* A sign: the digit after it. */
	ld	a,(hl)
	dec	hl
KCN20:
	sub	48
	cp	10
	jr	nc,KCN30
	xor	a
	ret
KCN30:
	or	1
	ret

IY_BUFFERS:
	and	(hl)
	jr	nz,SETBUF
	ld	bc,_BUFFER
	call	BDOS
	ret	nz
	push	bc
	ld	a,0x27
	call	DMESS
	pop	af
	ld	ix,ENVDATA
	push	ix
	call	D8
	pop	de
	jp	DMSCR

SETBUF:
	call	GET8	/* Get the number specified into E. */
	call	z,CHKNO
	ret	nz
	ld	a,(hl)	/* Check for garbage on the end of the */
	or	a	/* line. */
	ld	a,E_INP
	ret	nz	/* Give error if too many parameters. */
	ld	b,e	/* Get specified number. */
	ld	c,_BUFFER
	jp	BDOS	/* Attempt to set that number. */

IY_CLS:
	and	(hl)
	ld	a,E_INP
	ret	nz
	ld	a,0xC
	jp	PRCHAR

/* The CPU command (new in 2.40) displays or sets the CPU mode of an */
/* MSX turbo R: 0 = Z80, 1 = R800 ROM, 2 = R800 DRAM. It uses the CHGCPU and */
/* GETCPU BIOS entries, which exist from MSX version 3 upwards; on older */
/* machines setting the mode is silently ignored and the mode is always */
/* reported as Z80. */
IY_CPU:
	and	(hl)	/* Display the mode if no parameter. */
	jr	z,CAL20
	ld	a,(hl)	/* Get the mode: a digit 0..2. */
	inc	hl
	sub	48
	jr	c,CAL10
	cp	3
	jr	nc,CAL10
	ex	af,af	/* Save the mode. */
	call	GETCH	/* No further parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	a,(MSXVER)	/* Return quietly, doing nothing, on */
	cp	3	/* machines below MSX turbo R. */
	ld	a,0
	ret	c
	ex	af,af	/* Get mode; set b7 to also update */
	or	128	/* the CPU LED. */
	ld	ix,0x180	/* CHGCPU BIOS entry. */

/* Call the main BIOS ROM routine whose address is in IX, via CALSLT. */
/* The stack is first moved to free RAM in page 3, where it remains visible */
/* whatever slots the inter-slot call switches in. */
/* On exit, E = A as returned by the BIOS routine, A = 0 with Z set, and IY */
/* is restored to the base of the IY-addressed variables (CALSLT corrupts */
/* it). The alternate register set is corrupted as well (by CALSLT, when the */
/* main ROM is in an expanded slot), which is harmless while a command runs; */
/* the command loop itself keeps its line pointer in HL' (see YENPAT in */
/* io.mac, which is called from there). */
CALLSLOT:
	ld	iy,(EXPTBL-1)	/* IYh = main ROM slot. */
	ld	hl,0x0	/* Switch to a stack in page 3, */
	add	hl,sp	/* saving the current one. */
	ld	sp,0xF51F
	push	hl
	call	CALSLT
	pop	hl	/* Restore the original stack. */
	ld	sp,hl
	ld	e,a	/* Return the BIOS result in E. */
	xor	a
	ld	iy,REDIRST	/* Restore the variables base. */
	ret

CAL10:
	ld	a,E_BADNO	/* 'Invalid number' unless 0..2. */
	or	a
	ret

CAL20:
	ld	a,0x43	/* Print 'CPU mode is ', then 'Z80' */
	call	DMESS	/* if not a turbo R, */
	ld	a,(MSXVER)
	cp	3
	ld	a,0x44
	jp	c,DMESSCR
	ld	ix,0x183	/* else ask GETCPU: message #44+n */
	call	CALLSLOT	/* = 'Z80'/'R800-ROM'/'R800-RAM'. */
	ld	a,e
	add	a,0x44
	jp	DMESSCR

IY_DATE:
	push	hl
	call	DFORM
	pop	hl
	ld	a,(hl)
	or	a
	jr	nz,RDAT
	ld	c,_GDATE
	call	BDOS
	push	hl
	push	de
	push	af
	ld	a,0x16
	call	DMESS
	pop	af
	add	a,0x17
	call	DMESS
	ld	a,0x1E
	call	DMESS
	pop	de
	pop	hl
	ld	bc,0xF844
	add	hl,bc
	ld	a,d
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	rl	l
	or	e
	ld	d,l
	ld	hl,ENVNAME+1
	ld	(hl),d
	dec	hl
	ld	(hl),a
	ld	c,0xFF
	ld	ix,ENVNAME+2
	push	ix
	call	DDATE
	pop	de
	call	PRTSTR
	ld	a,0x1F
	call	DMESSCR
NEWDAT:
	ld	a,0x20	/* Print 'Enter new date'. */
	call	DMESS
	ld	hl,DATE_S	/* Get the DATE environment string. */
	call	GENV2
	jr	nz,NDFORM	/* Don't print the format if error. */
	ld	a,(de)	/* DATE in the environment ? */
	or	a
	jr	z,NDFORM	/* Go if not. */
	push	de
	ld	a,0x22	/* Else print the format from the */
	call	DMESS	/* environment. */
	pop	de
	call	PRTSTR
	ld	a,0x23
	call	DMESS
NDFORM:
	ld	a,0x21	/* Print end message. */
	call	DMESS
	call	INLI	/* Input a line. */
	jr	z,DAT5	/* Go if no error. */
	cp	E_EOF
	ret	nz	/* Return if not end of file error. */
DAT5:
	inc	hl	/* Point passed length byte. */
	call	GETCH	/* Skip leading separators. */
	ret	z	/* Just return if new date not given. */
RDAT:
	exx	/* Hide the input line pointer. */
	ld	c,_GDATE	/* Get current date again for defaults. */
	call	BDOS
	exx	/* Save current values, get input ptr. */
	ld	a,(iy+0x12)
	add	a,a	/* Ignore top two bits. */
	add	a,a
	ld	b,0x3	/* Read 3 numbers. */
	push	af	/* Save format variable. */
	jr	DAT20

DAT10:
	call	DTSKIP	/* Skip date/time separators. */
	jr	c,BADAT	/* Go if invalid. */
DAT20:
	call	GETNO	/* Get a number. */
	exx
	ld	b,a	/* Save number. */
	sbc	a,a	/* FF => invalid number, 0 => OK. */
	ld	c,a	/* Save error flag. */
	pop	af	/* Get & adjust format variable for this */
	rlca	/* iteration. */
	rlca
	push	af
	inc	c	/* Error ? */
	jr	z,DAT50	/* Use default value if yes. */
	and	0x3	/* Mask out other grotty bits. */
	jr	z,DAT50	/* Go if invalid field value. */
	dec	a	/* Day ? */
	jr	z,DAT40	/* Go if yes. */
	dec	a	/* Month ? */
	jr	z,DAT30	/* Go if yes, else year. */
	exx
	call	GETDIG	/* See if more digits of the number. */
	jr	c,NOCENT	/* Go if not (century not given). */
	inc	hl	/* Point to next digit. */
	call	GNO	/* Get second digit. */
	jr	c,BADAT	/* Error if invalid. */
	exx
	sub	0x50	/* Convert 80-99 to offset from 1980. */
	ld	c,a	/* Save year part. */
	ld	a,b	/* Get century. */
	cp	0x13
	jr	z,ADD1980	/* Go if 19xx with offset from 1980. */
	cp	0x14
	ld	a,c	/* Get year. */
	jr	z,CENT20	/* Go if 20xx. */
BADAT:
	pop	af	/* Balance stack. */
	ld	b,E_IDATE	/* Give 'Invalid date' error. */
	jr	DAT60	/* Print error, re-prompt. */

NOCENT:
	exx
	ld	a,b	/* Get given year. */
	sub	0x50	/* 80-99 -> 0-19 (offset from 1980). */
	jr	nc,CENT19	/* Go if 1980-1999. */
CENT20:
	add	a,0x64	/* Convert to offset into 2000.. */
CENT19:
	ld	c,a
ADD1980:
	ld	b,0x0	/* BC=offset from 1980. */
	ld	hl,0x7BC
	add	hl,bc	/* HL=new date. */
	ld	b,d	/* Skip to DAT50. */
DAT30:
	ld	d,b	/* Save month. */
	.db	0x6
DAT40:
	ld	e,b
DAT50:
	exx	/* Save new date, get line ptr. */
	djnz	DAT10	/* Get separator & next digit. */
	call	GETCH	/* Skip trailing spaces. */
	jr	nz,BADAT	/* Error if end of line. */
	pop	af	/* Balance stack. */
	exx	/* Get the new date. */
	ld	c,_SDATE
	call	BDOS	/* Attempt to set the new date. */
	and	E_IDATE	/* .IDATE if error, else 0. */
	ret	z	/* Return if no error. */
	ld	b,a
DAT60:
	ld	de,ENVNAME
	ld	c,_EXPLAIN
	call	BDOS
	push	de
	call	LPRINT
	ld	a,0xD
	call	DMESS
	pop	de
	call	PRTSTR
	ld	a,0xE
	call	DMESSCR
	jp	NEWDAT

/* The ECHO command just prints it's arguments on the screen. It is used */
/* for displaying comments ans messages in batch files. */

/* ECHOS (new in 2.40) does the same, but without the trailing CR/LF. */

/* ECHO ON and ECHO OFF (as in MS-DOS and in the DOS 1 mode, so that a */
/* batch file can start with @ECHO OFF) set the ECHO environment item */
/* instead of printing the word. */

IY_ECHO:
	ex	de,hl	/* DE -> arguments. */
	ld	hl,ON_S
	call	ECHO_W
	jr	z,ECHO_SET
	ld	hl,OFF_S
	call	ECHO_W
	jp	nz,DMSCR	/* Print rest of command line & CR,LF. */
ECHO_SET:
	ex	de,hl	/* DE -> "ON" or "OFF". */
	ld	hl,ECHO_S
	ld	c,_SENV
	jp	BDOS

/* ECHO_W: Z if the arguments at DE are the word at HL (upper case), */
/* however cased and with any spaces after it. DE and HL preserved. */
ECHO_W:
	push	de
	push	hl
EW10:
	ld	a,(de)
	call	UC
	cp	(hl)
	jr	nz,EW20
	or	a
	jr	z,EW40	/* Both ended: Z. */
	inc	de
	inc	hl
	jr	EW10
EW20:
	ld	a,(hl)	/* A mismatch is fine only at the end */
	or	a	/* of the word, with spaces to the end */
	jr	nz,EW40	/* of the arguments. */
EW30:
	ld	a,(de)
	inc	de
	cp	32
	jr	z,EW30
	or	a
EW40:
	pop	hl
	pop	de
	ret

IY_ECHOS:
	ex	de,hl	/* DE -> arguments. */
	jp	PRTSTR	/* Print rest of command line only. */

/* The EXIT command reads an optional error number as it's argument  and */
/* then  exits  this invokation of COMMAND with the error code. It restores the */
/* pointers at the bottom of page 0, the BIOS re-boot jump entry point and  the */
/* environment strings which COMMAND saved when it was first entered. */
IY_EXIT:
	and	(hl)
	jr	z,EXIT	/* EXIT with no error if no parameters. */
	call	GET8	/* Else read a number into E. */
	call	z,CHKNO	/* Check for garbage after number. */
	call	z,CHKEOL	/* Check for garbage on end of line. */
	ret	nz
	ld	a,e

EXIT:
	push	af	/* Save error code for returning. */
	ld	hl,BOOTSTRAP	/* Restore vectors in page 0 to what */
	ld	de,0x0	/* they were when COMMAND was invoked. */
	ld	bc,0x8
	ldir
	cp	E_OKCMD	/* Restore environment strings unless */
	jr	z,ENVDON	/* end of COMMAND <command> (eg. */
/* ;   AUTOEXEC.BAT). */
	ld	de,0x1	/* Delete first environment string. */
DELENV:
	push	de
	call	FENV	/* Get name of item. */
	pop	de
	inc	de
	jr	nz,DELENV	/* Do next if error. */
	or	(hl)	/* Name null (end of strings) ? */
	jr	z,SETENV	/* All deleted if yes. */
	push	de
	ld	de,ENVDATA
	xor	a
	ld	(de),a	/* Set to a null string to delete. */
	ld	c,_SENV	/* Else set item to null. */
	call	BDOS
	pop	de	/* Now the 1st string's deleted, the 2nd */
	dec	de	/* string's become the new first */
	jr	DELENV	/* string so DE not incremented. */

SETENV:
	ld	hl,(0x6)	/* Find out address of saved environment */
	dec	hl	/* strings, and restore them. */
	dec	hl
	dec	hl
	dec	hl
	dec	hl
	dec	hl
	dec	hl
CPYENV:
	ld	a,(hl)	/* End of environment string list ? */
	or	a
	jr	z,ENVDON
	ld	de,ENVNAME	/* Copy name of item to BUFF2. */
CPY20:
	ld	a,(hl)	/* Get character. */
	ld	(de),a
	dec	hl
	inc	de
	or	a
	jr	nz,CPY20	/* Copy until null at end. */
	ld	de,ENVDATA	/* Copy saved value of item to BUFF. */
CPY30:
	ld	a,(hl)
	ld	(de),a
	dec	hl
	inc	de
	or	a
	jr	nz,CPY30	/* Copy until null at end. */
	push	hl
	call	SENV	/* Set value. */
	pop	hl	/* HL -> next string. */
	jr	CPYENV

ENVDON:
	ld	hl,(0x1)
	inc	hl
	ld	de,(WARMBOOT)	/* Restore re-boot BIOS jump */
	ld	(hl),e	/* table entry point. */
	inc	hl
	ld	(hl),d
	ld	de,0x0	/* Un-define abort routine. */
	ld	c,_DEFAB
	call	BDOS	/* (error ignored) */
	pop	bc	/* Restore error code in B. */
	ld	c,_TERM
	jp	BDOS	/* Terminate with error code. */

/* This is the FORMAT command routine: FORMAT [d:] [choice] [/X], or */
/* FORMAT [d:] /Q [/X] for a quick format (_FORMAT choice FBh: only the FAT */
/* and the root directory are cleared). The format choice string is obtained */
/* in RAM with the msxdos A=80h _FORMAT call, so drives on MSX-DOS and */
/* msxdos drivers can both be formatted; /X skips the warning prompt. */
/* /S, anywhere, is taken out of the line first: once formatted, the disk */
/* gets the boot sector (_FORMAT choice FFh) and, by COPY, the system files */
/* of the boot drive. */
IY_FORMAT:
	push	af
	push	hl
	ld	(FMTTAIL),hl
	xor	a
	ld	(FMTSYS),a
FMS10:
	ld	a,(hl)
	or	a
	jr	z,FMS40
	inc	hl
	cp	47
	jr	nz,FMS10
	ld	a,(hl)
	call	MKUPPER
	cp	83
	jr	nz,FMS10
	ld	(FMTSYS),a
	inc	hl
	ld	d,h	/* DE := what follows; HL := the end of */
	ld	e,l	/* what is before, without the blanks. */
	dec	hl
	dec	hl
FMS20:
	dec	hl
	ld	a,(hl)
	call	BLANK_Q
	jr	z,FMS20
	inc	hl
	push	hl
FMS30:
	ld	a,(de)
	ld	(hl),a
	inc	de
	inc	hl
	or	a
	jr	nz,FMS30
	pop	hl
	jr	FMS10

FMTTAIL:
	.dw	0
FMTSYS:
	.db	0

FMS40:
	pop	hl
	pop	af
	and	(hl)
	ld	b,a	/* Use default drive if none specified. */
	jr	nz,FMT_HAS_ARG
	ld	l,0x0
	ld	bc,0x867
FMT_CHK_DRIVE:
	add	hl,hl
	push	hl
	push	bc
	ld	hl,ENVDATA	/* See if format is supported by */
	ld	de,0x200	/* drive [B]: try to get its choice */
	ld	a,0x80	/* string (works for MSX-DOS and */
	call	BDOS	/* msxdos drivers alike). */
	pop	bc
	pop	hl
	jr	nz,FMT_NO_DRIVE	/* Any error means drive does not exist */
	inc	hl	/* Add to the selection list. */
FMT_NO_DRIVE:
	djnz	FMT_CHK_DRIVE
	ld	a,l	/* If nothing remains, no way to proceed. */
	or	a
	ld	a,E_IDRV
	ret	z
	ld	a,l
	dec	a
	and	l
	ld	a,l	/* If only one drive, */
	jr	z,FMT_1DRIVE	/* no need to ask for drive name */
	push	hl	/* Save drive list. */
	ld	a,0x2A
	call	DMESS	/* "Drive name? (". */
	pop	hl
	push	hl
	ld	a,64
FMT_ASK_LOOP:
	inc	a
	srl	l
	jr	nc,FMT_SKIPDRV
	push	af
	call	PRCHAR	/* Print drive name. */
	pop	af
	push	af
	ld	a,44
	call	nz,PRCHAR	/* Print separator if something remain. */
	pop	af
FMT_SKIPDRV:
	jr	nz,FMT_ASK_LOOP
	ld	a,0x2B
	call	DMESS	/* ") " after drive name list. */
	pop	hl	/* Restore drive list */
FMT_ASKAGAIN:
	push	hl
	ld	c,_CONST	/* Get a character, gobbling up chars */
	call	BDOS	/* in the keyboard buffer. */
	push	af
	ld	c,_INNOE
	call	BDOS
	ld	c,a
	pop	af
	pop	hl
	jr	nz,FMT_ASKAGAIN
	ld	a,c
	call	UC	/* Force to upper case */
	ld	c,a
	sub	65
	cp	0x8
	jr	nc,FMT_ASKAGAIN	/* Invalid drive name. */
	ld	b,a
	inc	b
	xor	a
	scf
FMT_GETMASK:
	rla
	djnz	FMT_GETMASK
	and	l
	jr	z,FMT_ASKAGAIN	/* Drive does not exist */
/* or does not support format. */
	push	af
	ld	a,c
	call	PRCHAR	/* Echo to the console. */
	call	LPRINT
	pop	af
FMT_1DRIVE:
	inc	b	/* Always comes here with B=0. */
	rrca
	jr	nc,FMT_1DRIVE
	jp	NFDRV

FMT_HAS_ARG:
	inc	hl	/* A drive letter plus a colon must */
	ld	a,(hl)	/* have been given. */
	cp	58
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)
	call	SEP_Q
	ld	a,E_IPARM
	ret	nz
	ld	a,b	/* Convert the letter to a drive */
	call	UC	/* number, 1..26. */
	cp	90+1
	jr	nc,NCIDRV
	sub	65
	ld	b,a
	ccf
NCIDRV:
	ld	a,E_IDRV
	ret	nc
	inc	b
	call	GETCH	/* No format choice given: use the */
	jp	z,NFDRV	/* _FORMAT prompt. */
	cp	47	/* An option here can only be /Q. */
	jr	z,NCIQ
	push	bc	/* Get the format choice, 1..9. */
	call	GET8
	pop	bc
	ret	nz
	or	e
	ld	a,E_IPARM
	ret	z
	ld	a,e
	cp	0xA
	ld	a,E_IPARM
	ret	nc
NCI05:
	ld	a,(hl)	/* Go if anything follows the */
	or	a	/* choice. */
	jr	nz,NCI10
	ld	a,e	/* The typed choice is 1-based */
	exx	/* already: skip the INC A at */
	jp	NSTR1	/* NSTR. */

NCI10:
	cp	47	/* Only the /X option may follow */
	jr	z,NCI20	/* the choice number. */
	call	SEP_Q
	ld	a,E_IPARM
	ret	nz
	call	GETCH
	cp	47
	ld	a,E_INP
	ret	nz
NCI20:
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	88	/* /X: format at once, skipping the */
	ld	a,E_IOPT	/* warning prompt. */
	ret	nz
	inc	hl
	call	CHKEOL
	call	z,GCHKEOL
	ret	nz
	ld	a,e
	jp	NST10

NCIQ:
	inc	hl	/* /Q: quick format. Only the FAT */
	ld	a,(hl)	/* and the root directory are */
	call	MKUPPER	/* cleared, so the disk must */
	cp	81	/* already have a valid FAT */
	ld	a,E_IOPT	/* boot sector. */
	ret	nz
	inc	hl
	call	GETCH	/* The end of the line, or /X, may */
	jr	z,NCIQ2	/* follow. */
	cp	47
	ld	a,E_INP
	ret	nz
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	88	/* /X: skip the 'all data will be */
	ld	a,E_IOPT	/* destroyed' warning (the not a */
	ret	nz	/* floppy warning still shows). */
	inc	hl
	call	CHKEOL
	call	z,GCHKEOL
	ret	nz
	call	QCHK	/* Validate the target drive and */
	ret	nz	/* warn if it is not a floppy. */
	jr	c,NCIQ3
	ld	a,0xFB
	jp	NST10

NCIQ2:
	call	QCHK	/* Validate and warn as above, then */
	ret	nz	/* warn about the data loss too. */
	jr	c,NCIQ3
	ld	a,0xFB
	exx
	jp	NSTR1

NCIQ3:
	xor	a	/* The user declined, or the drive */
	ret	/* cannot be quick formatted. */

NFDRV:
	ld	a,b
	exx	/* Save drive in B'. */
	ld	b,a
	ld	hl,ENVDATA	/* Get the choice string into RAM: */
	ld	de,0x200	/* works for drives on MSX-DOS */
	ld	a,0x80	/* and msxdos drivers alike (the */
	ld	c,_FORMAT	/* old A=0 call only worked for */
	call	BDOS	/* the former). */
	jr	z,NFD10
	cp	E_IFORM	/* Not a floppy: say what to use. */
	ld	de,NFDMSG
	push	af
	call	z,PRTSTR
	pop	af
	or	a
	ret
NFDMSG:
	.ascii	"Hard disks: use FDISK, or FORMAT /Q"
	.db	13, 10, 0
NFD10:
	ld	a,(ENVDATA)
	or	a	/* Empty string => single choice: */
	jr	z,NSTR	/* don't ask, use choice 1. */
	ld	de,ENVDATA	/* Print the choice string. */
	call	PRTSTR
	ld	a,63
	call	PRCHAR
	call	SPACE
INCHAR:
	ld	c,_CONST	/* Get a character, gobbling up chars */
	call	BDOS	/* in the keyboard buffer. */
	push	af
	ld	c,_INNOE
	call	BDOS
	ld	c,a
	pop	af
	jr	nz,INCHAR
	ld	a,c
	cp	57+1	/* If not '1' to '9' to get another. */
	jr	nc,INCHAR
	sub	49
	jr	c,INCHAR
	push	af	/* Save choice. */
	ld	a,c	/* Echo it. */
	call	PRCHAR
	call	LPRINT
	pop	af
NSTR:
	inc	a	/* The keyboard choice and the "no */
NSTR1:
	push	af	/* choice string" case are 0-based; */
	call	LPRINT	/* typed choices and /Q (FBh) */
/* enter 1-based at NSTR1. */
	ld	a,0x2C
	call	DMESS
	exx
	ld	a,b
	exx
	dec	a
	ld	c,_CURDRV
	call	m,BDOS
	add	a,65
	call	PRCHAR
	ld	a,0x2D
	call	DMESSCR
	call	PAUSE
	pop	af
	exx
NST10:
	ld	e,a
	ld	a,(FMTSYS)
	or	a
	ld	a,e
	jr	z,NST20
	ld	a,(BOOTDRV)	/* /S: the files are on the boot */
	cp	b	/* drive, which must not be erased. */
	jr	nz,NST15
	ld	a,E_IDRV
	or	a
	ret
NST15:
	ld	a,e
	push	bc
	call	NST20
	pop	bc
	or	a
	ret	nz
	push	bc
	ld	a,0xFF	/* The boot sector. */
	ld	c,_FORMAT
	call	BDOS
	pop	bc
	or	a
	ret	nz
	ld	c,b	/* The line of COPY, in place of ours. */
	ld	de,(FMTTAIL)
	push	de
	ld	hl,FMTCOPY
FMC10:
	ld	a,(hl)
	inc	hl
	cp	63
	jr	nz,FMC20
	ld	a,(BOOTDRV)
	add	a,64
FMC20:
	cp	42
	jr	nz,FMC30
	ld	a,c
	add	a,64
FMC30:
	ld	(de),a
	inc	de
	or	a
	jr	nz,FMC10
	pop	hl
	jp	IY_COPY

/* ? is the boot drive and * the new disk */
FMTCOPY:
	.ascii	"?:\\IO.SYS+?:\\MSXDOS.SYS+?:\\COMMAND.COM *:\\"
	.db	0

NST20:
	push	bc
	push	af
	ld	de,WORKBUF	/* Format, using all memory from */
	ld	hl,(EXITADDR)	/* there up to the resident code as */
	or	a	/* the work buffer. */
	sbc	hl,de
	push	hl
	ld	b,h	/* It gets zeros, which is what FAh */
	ld	c,l	/* (FBh, with a buffer) wants. */
	dec	bc
	ld	h,d
	ld	l,e
	inc	de
	ld	(hl),0
	ldir
	pop	de
	ld	hl,WORKBUF
	pop	af
	pop	bc
	cp	0xFB
	jr	nz,NST30
	dec	a
NST30:
	ld	c,_FORMAT
	jp	BDOS

/* Validate the target drive of a quick format with _GDLI, since */
/* clearing the FAT of the wrong drive is catastrophic: unmapped drives, */
/* the RAM disk and mounted disk image files are refused with a message, */
/* and a drive on a msxdos driver whose device is not a floppy disk */
/* (only floppy disk devices have a format choice string, so probing for */
/* one tells them apart) asks for an explicit confirmation first. */
/* No warning is shown unless the quick format could actually run: */
/* the media must be accessible and hold a FAT12/16 filesystem, which is */
/* checked with _DPARM (so e.g. an offline removable device fails here */
/* with the usual disk error handling, before any warning). */
/* On entry, B = drive, 1 = A:. */
/* On exit,  NZ    => error code in A. */
/* Z, Cy => abort quietly (message printed / user declined). */
/* Z, NC => go ahead with the quick format. */
QCHK:
	ld	a,b
	dec	a	/* _GDLI counts drives from 0. */
	push	bc
	ld	hl,ENVDATA	/* 64 byte drive info buffer. */
	ld	c,_GDLI
	call	BDOS
	pop	bc
	or	a
	ret	nz	/* (drive beyond the system maximum) */
	ld	a,(ENVDATA)	/* The drive status decides: */
	ld	e,0x59	/* 0 = unassigned and 2 = unused */
	or	a	/* => not mapped; */
	jr	z,QCK30
	cp	0x2
	jr	z,QCK30
	ld	e,0x5A	/* 4 = the RAM disk; */
	cp	0x4
	jr	z,QCK30
	ld	e,0x5B	/* 3 = a mounted image file; */
	cp	0x3
	jr	z,QCK30
	push	af	/* Save the drive status. */
	push	bc
	ld	l,b	/* The device must be accessible */
	ld	de,ENVDATA+64	/* before any warning is shown: */
	ld	c,_DPARM	/* an offline removable device */
	call	BDOS	/* fails here, with the usual */
	pop	bc	/* disk error handling. */
	or	a
	jr	z,QCK05
	pop	de	/* Discard the saved status and */
	or	a	/* return the error code. */
	ret
QCK05:
	ld	a,(ENVDATA+64+28)	/* The disk must hold a FAT12/16/32 */
	cp	0x3	/* filesystem, or the quick */
	jr	c,QCK06	/* format would refuse it */
	pop	de	/* anyway. */
	ld	a,E_NDOS	/* 'Not a DOS disk'. */
	or	a
	ret
QCK06:
	pop	af	/* A = the drive status again. */
	cp	0x5	/* 5 = ghost drive, a floppy for */
	jr	z,QCK10	/* sure; */
	ld	a,(ENVDATA+5)	/* 1 = a device on a driver: 0 */
	or	a	/* here means an MSX-DOS driver, */
	jr	z,QCK10	/* also a floppy for sure. */
	push	bc	/* msxdos driver: probe for the */
	ld	hl,ENVDATA	/* format choice string to know */
	ld	de,0x200	/* whether the device is a */
	ld	a,0x80	/* floppy disk. */
	ld	c,_FORMAT
	call	BDOS
	pop	bc
	or	a
	jr	nz,QCK20	/* Not a floppy: ask first. */
QCK10:
	xor	a	/* Go ahead: Z and NC. */
	ret

QCK20:
	push	bc	/* Print the warning with the */
	ld	a,0x5C	/* drive letter in it and get */
	call	DMESS	/* an explicit confirmation. */
	pop	bc
	ld	a,b
	add	a,64
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	push	bc
	ld	a,0x5D
	call	DMESS
	call	INCH	/* Answer key in L, echo + CRLF. */
	pop	bc
	ld	a,l
	and	223	/* Upper case the answer. */
	cp	89
	jr	z,QCK10	/* Sure: go ahead. */
	cp	78
	jr	nz,QCK20	/* Ask again until Y or N. */
	jr	QCK40	/* No: abort quietly. */

QCK30:
	push	de	/* Refused: print 'Drive X: ' and */
	push	bc	/* the reason (message number in */
	ld	a,0x58	/* E), then abort. */
	call	DMESS
	pop	bc
	ld	a,b
	add	a,64
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	SPACE
	pop	de
	ld	a,e
	call	DMESSCR
QCK40:
	xor	a	/* Abort quietly: Z and Cy. */
	scf
	ret

/* The MEMORY command (new in 2.40) displays the state of the system */
/* RAM: for every memory mapper the total RAM and the amounts free, in use */
/* by the system and in use by the user (from the mapper table provided by */
/* the DOS 2 mapper support routines); the TPA size available to a transient */
/* program; and the total and free sizes of the three areas carved out of */
/* COMMAND's private mapper segment: the command history buffer, the alias */
/* area and the variable swap space used for running nested COMMAND's. */
/* /K prints figures of 1K and over in kilobytes, /P pages the */
/* output. */
IY_MEMORY:
	and	(hl)	/* Parse options first if present. */
	ld	a,0x0	/* Default is to print byte counts. */
	ld	(OPTFLAG1),a
	jp	nz,MEM60
MEM10:
	ld	hl,(MAPTAB)	/* Walk the mapper table: per mapper */
MEM20:
	ld	a,(hl)	/* +0 = slot address (0 ends the */
	or	a	/* table), +1 = total segments, */
	jr	z,MEM40	/* +2 = free, +3 = used by system, */
	push	af	/* +4 = used by user, +5..+7 not */
	inc	hl	/* used here. */
	ld	b,(hl)	/* Print total segments as a byte */
	call	MUL16	/* (or K) count, then ' total RAM */
	ld	a,0x49	/* in Slot '. */
	call	DMESS
	pop	af
	ld	b,a
	and	3	/* Print the primary slot number, */
	add	a,48
	call	PRCHAR
	bit	7,b	/* plus '-' and the subslot number */
	jr	z,MEM30	/* if the slot is expanded. */
	ld	a,45
	call	PRCHAR
	ld	a,b
	rra
	rra
	and	3
	add	a,48
	call	PRCHAR
MEM30:
	call	LPRINT
	inc	hl
	ld	b,(hl)	/* Free segments, */
	call	MUL16
	ld	a,0x6	/* as bytes/K plus ' free'. */
	call	DMESSCR
	inc	hl
	ld	b,(hl)	/* Segments used by the system. */
	call	MUL16
	ld	a,0x4A	/* ' used by system'. */
	call	DMESSCR
	inc	hl
	ld	b,(hl)	/* Segments used by the user. */
	call	MUL16
	ld	a,0x4B	/* ' used by user'. */
	call	DMESSCR
	call	LPRINT
	inc	hl	/* Advance to the next table entry. */
	inc	hl
	inc	hl
	inc	hl
	jr	MEM20

MEM40:
	call	GETTPA	/* Compute the TPA available to a */
	ld	(VALUEL),hl	/* transient program. */
	ld	hl,0x0	/* (32-bit high word = 0.) */
	ld	(VALUEH),hl
	call	PRINT32
	ld	a,0x4C	/* ' total TPA memory'. */
	call	DMESSCR
	call	LPRINT
	ld	a,(SHRAMFL)	/* Without the mapper segment there */
	or	a	/* is no history, alias or swap */
	jp	nz,SHROFF	/* memory to report. */
	call	GETBUFLEN	/* Total size of the history buffer. */
	push	hl
	ld	(VALUEL),hl
	call	PRINT32
	ld	a,0x4D	/* ' total history buffer'. */
	call	DMESSCR
	call	GETENDADDR	/* Free history bytes = size minus */
	ex	de,hl	/* what is in use, i.e. from the */
	pop	hl	/* buffer start_cmd to the end */
	sbc	hl,de	/* pointer. */

	ld	de,BUFADDR
	add	hl,de
	dec	hl
	ld	(VALUEL),hl
	call	PRINT32
	ld	a,0x6	/* ' free'. */
	call	DMESSCR
	call	LPRINT
	call	SETPG2	/* Total alias memory: from the */
	ld	hl,(ALIEND+0x8000)	/* start_cmd of the alias area to its */
	call	RSTPG2	/* end, both kept in the mapper */
	set	7,h	/* segment. SET 7,H turns a */
	push	hl	/* segment offset into a page 2 */
	call	GETALIADDR	/* address. */
	set	7,h
	ex	de,hl
	pop	hl
	push	hl
	push	de
	sbc	hl,de
	ld	(VALUEL),hl
	call	PRINT32
	ld	a,0x4E	/* ' total alias memory'. */
	call	DMESSCR
	call	SETPG2
	pop	hl
MEM50:
	ld	c,(hl)	/* Find the end of the alias */
	inc	hl	/* records: each starts with its */
	ld	b,(hl)	/* total length, a zero length */
	dec	hl	/* ends the list. */
	add	hl,bc
	ld	a,b
	or	c
	jr	nz,MEM50
	call	RSTPG2
	ex	de,hl	/* Free alias memory = area end */
	pop	hl	/* minus end of the records. */
	sbc	hl,de
	ld	(VALUEL),hl
	call	PRINT32
	ld	a,0x6	/* ' free'. */
	call	DMESSCR
	call	LPRINT
	call	SETPG2	/* Total variable swap memory: from */
	ld	de,(ALIEND+0x8000)	/* the end of the alias area to */
	push	de	/* the top of the 16K segment. */
	ld	hl,0x3FFF
	sbc	hl,de
	ld	(VALUEL),hl
	call	PRINT32
	ld	a,0x4F	/* ' total variable swap memory'. */
	call	DMESSCR
	ld	hl,(VAREND+0x8000)	/* Free = the bottom of the in-use */
	res	7,h	/* swap area (it grows downwards) */
	pop	de	/* minus the end of the alias */
	sbc	hl,de	/* area. */
	ld	(VALUEL),hl
	call	RSTPG2
	call	PRINT32
	ld	a,0x6	/* ' free'. */
	jp	DMESSCR

MEM60:
	ld	a,(hl)	/* Options: /P pages the output, /K */
	cp	47	/* prints in kilobyte units. */
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	80
	jr	z,MEM70
	cp	75
	jr	z,MEM90
	ld	a,E_IOPT
	ret

MEM70:
	call	SETP	/* /P: set up the pause line count. */
MEM80:
	inc	hl
	call	GETCH	/* More options may follow. */
	jr	nz,MEM60
	jp	MEM10

MEM90:
	ld	a,0x1	/* /K: flag kilobyte units. */
	ld	(OPTFLAG1),a
	jr	MEM80

/* MUL16 computes B (a number of 16K mapper segments) times 16384 */
/* into the 32-bit number at VALUEL/VALUEH, then falls through into PRINT32 */
/* to print it. */
MUL16:
	push	hl
	push	de
	ld	hl,0x0	/* Zero the 32-bit accumulator, */
	ld	(VALUEL),hl
	ld	(VALUEH),hl
	ld	de,0x4000	/* then add 16384 B times. */
	inc	b	/* (B may be 0.) */
	dec	b
	jr	z,MUL60
MUL40:
	ld	hl,(VALUEL)
	add	hl,de
	ld	(VALUEL),hl
	jr	nc,MUL50	/* Carry into the high word. */
	ld	hl,(VALUEH)
	inc	hl
	ld	(VALUEH),hl
MUL50:
	djnz	MUL40
MUL60:
	pop	de
	pop	hl
/* PRINT32 prints the 32-bit number at VALUEL/VALUEH, preserving HL */
/* and DE. Normally D32 renders it as eight space-padded decimal characters */
/* in BUFF3, two more spaces are inserted to group the digits in thousands, */
/* and ' bytes' is printed after the number. When /K is in effect (OPTFLAG1 */
/* bit 0), PRLEN2 is used instead: it prints values of 1K and over as 'nK' */
/* and smaller ones as 'n byte(s)'. */
PRINT32:
	ld	a,(OPTFLAG1)
	bit	0,a	/* /K in effect ? */
	jr	nz,PRI10
	push	hl
	push	de
	ld	ix,XBUF1	/* Render the number in BUFF3 as 8 */
	push	ix	/* space-padded decimal digits. */
	ld	de,VALUEL
	ld	a,32	/* ' ' = padding character. */
	call	D32
	pop	hl
	push	hl
	inc	hl	/* Insert two spaces to group the */
	inc	hl	/* digits in thousands. */
	ld	c,32
	call	INSBYTE
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	call	INSBYTE
	pop	de	/* Print the number, */
	call	PRTSTR
	ld	a,0x48	/* then ' bytes'. */
	call	DMESS
	pop	de
	pop	hl
	ret

PRI10:
	push	hl	/* /K: print as 'nK', or as 'n */
	push	de	/* byte(s)' if less than 1K. */
	ld	a,32	/* ' ' = padding character. */
	call	PRLEN2
	pop	de
	pop	hl
	ret

/* The MEM command (new in 3.0): a compact memory mapper listing, */
/* modelled on the MEM.COM tool and sized to fit a 40 column screen. */
/* For every mapper in the DOS 2 mapper variable table located at */
/* startup (MAPTAB, entries of 8 bytes: slot, total, free, user and */
/* system allocated segment counts, 3 unused; a zero slot byte ends the */
/* table): the slot, the total memory, the reserved memory (user plus */
/* system allocations) and the free memory, in kilobytes. Then the */
/* totals over all mappers, the RAM disk size (only when one exists) */
/* and the TPA end address with the equivalent size in kilobytes. */
IY_MEM:
	and	(hl)	/* No parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	hl,0x0
	ld	(FILECNT),hl	/* The three running totals (DIR's */
	ld	(FILETOT1),hl	/* counters borrowed as scratch: */
	ld	(FILETOT2),hl	/* total, reserved, free). */
	ld	a,0x5E	/* The header line. */
	call	DMESSCR
	ld	ix,(MAPTAB)
MMM10:
	ld	a,(ix)	/* A zero slot byte ends the table. */
	or	a
	jr	z,MMM40
	push	af	/* The slot, right-aligned under */
	call	SPACE	/* the 'Slot' label: ' p-s' for */
	pop	af	/* an expanded slot (bit 7 set), */
	bit	7,a	/* '   p' for a primary one. */
	jr	nz,MMM20
	push	af
	call	SPACE
	call	SPACE
	pop	af
	and	3
	add	a,48
	jr	MMM30
MMM20:
	push	af
	and	3
	add	a,48
	call	PRCHAR
	ld	a,45
	call	PRCHAR
	pop	af
	and	12
	rrca	/* The subslot, from bits 2-3. */
	rrca
	add	a,48
MMM30:
	call	PRCHAR
	call	SPACE	/* The first column starts one */
/* character left of the others */
/* (32 column screens!). */
	ld	l,(ix+1)	/* Total memory. */
	ld	h,0x0
	ld	de,FILECNT
	call	MEMCOL
	ld	a,(ix+3)	/* Reserved memory: user plus */
	add	a,(ix+4)	/* system allocated segments. */
	ld	l,a
	ld	h,0x0
	ld	de,FILETOT1
	call	MEMCOL
	ld	l,(ix+2)	/* Free memory. */
	ld	h,0x0
	ld	de,FILETOT2
	call	MEMCOL
	call	LPRINT
	ld	de,0x8	/* On to the next table entry. */
	add	ix,de
	jr	MMM10

MMM40:
	ld	a,0x5F	/* The totals line: after the */
	call	DMESS	/* longer 'Total:' label the */
	ld	hl,(FILECNT)	/* first column is one character */
	call	MEMCL3	/* narrower, so it still aligns. */
	ld	hl,(FILETOT1)
	call	MEMCL2
	ld	hl,(FILETOT2)
	call	MEMCL2
	call	LPRINT
	call	LPRINT
	ld	b,0xFF	/* RAM disk size: B = FFh only */
	ld	c,_RAMD	/* asks, B comes back as the */
	call	BDOS	/* size in segments. */
	ld	a,b
	or	a	/* No RAM disk: no line at all. */
	jr	z,MMM50
	push	bc	/* 'RAM disk size: ' (DMESS eats */
	ld	a,0x60	/* B, which holds the size). */
	call	DMESS
	pop	bc
	ld	l,b
	ld	h,0x0
	add	hl,hl	/* Segments to kilobytes. */
	add	hl,hl
	add	hl,hl
	add	hl,hl
	call	MEMNUM	/* (Compact, no padding, here.) */
	ld	a,75
	call	PRCHAR
	call	LPRINT
MMM50:
	ld	a,0x61	/* 'TPA end address: ' */
	call	DMESS
	call	GETTPA
	push	hl
	ld	a,h	/* Four hexadecimal digits. */
	call	PRHEX2
	pop	hl
	push	hl
	ld	a,l
	call	PRHEX2
	ld	a,0x62	/* 'h' and the 'TPA size: ' line. */
	call	DMESS
	pop	hl
	ld	a,h	/* Kilobytes: the address divided */
	rrca	/* by 1024. */
	rrca
	and	63
	ld	l,a
	ld	h,0x0
	call	MEMNUM
	ld	a,75
	call	PRCHAR
	jp	LPRINT

/* Print HL, a number of 16K segments, as a nine character */
/* column (the kilobyte count right-aligned in eight characters plus a */
/* 'K') and add the kilobytes to the 16-bit accumulator at (DE). */
/* Preserves IX. */
MEMCOL:
	add	hl,hl	/* Segments to kilobytes. */
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	a,(de)	/* Add them to the accumulator. */
	add	a,l
	ld	(de),a
	inc	de
	ld	a,(de)
	adc	a,h
	ld	(de),a
/* fall through into MEMCL2 */

/* Print HL, a number of kilobytes, as a nine character column */
/* (MEMCL2, where MEMCOL falls in), or as an eight character one */
/* (MEMCL3, which drops one leading padding character - safe, a 16-bit */
/* kilobyte count has at most five digits). */
MEMCL2:
	push	ix
	call	MEMREN
	ld	de,XBUF1
	jr	MEMCL9

MEMCL3:
	push	ix
	call	MEMREN
	ld	de,XBUF1+1
MEMCL9:
	call	PRTSTR
	ld	a,75
	call	PRCHAR
	pop	ix
	ret

/* Render HL as eight space-padded decimal characters in XBUF1. */
MEMREN:
	ld	(VALUEL),hl
	ld	hl,0x0
	ld	(VALUEH),hl
	ld	de,VALUEL
	ld	a,32	/* ' ' = padding character. */
	ld	ix,XBUF1
	jp	D32

/* Print HL as a plain decimal number, no padding. */
MEMNUM:
	ld	ix,XBUF1
	push	ix
	call	D16
	pop	de
	jp	PRTSTR

/* Print A as two hexadecimal digits. */
PRHEX2:
	push	af
	rrca
	rrca
	rrca
	rrca
	call	PRHEX1
	pop	af
PRHEX1:
	and	15
	add	a,48
	cp	57+1
	jr	c,PRHEX0
	add	a,65-57-1
PRHEX0:
	jp	PRCHAR

/* Compute the TPA available to a transient program: the bottom */
/* of the resident code less a margin for the program loader, rounded */
/* down to the CP/M compatible xx06 shape of the (0006) vector that a */
/* child program sees. With SHELLRAM OFF the save slot for the variable */
/* region eats into the TPA as well (subtracted before the rounding so */
/* that the shape is kept). */
GETTPA:
	ld	hl,(EXITADDR)
	ld	de,0xFFD8
	add	hl,de
	ld	a,(SHRAMFL)
	or	a
	jr	z,GTP10
	ld	de,BUFFER1-EXITADDR
	sbc	hl,de
GTP10:
	ld	l,0x8
	ld	de,0x9
	or	a
	sbc	hl,de
	ld	l,0x6
	dec	h
	ret

/* The strings of the MEM command (messages #5E-#62) live in */
/* messages.mac/jmessages.mac, together with the description of the 32 */
/* character wide column layout. */

/* The batch file flow control commands (all new in 2.40). They work */
/* only in .BTM batch files, which are loaded whole into a mapper segment */
/* (batch handle FE); anywhere else they give 'Unrecognized command'. */
/* GOTO searches the batch file from the start_cmd for a line equal to */
/* the '~label' given as its parameter and continues execution from the line */
/* after it. If the label is not found, the batch file is ended and 'Invalid */
/* parameter' given. */
IY_GOTO:
	ld	a,(BATHNDL)	/* Only allowed in a .BTM file. */
	cp	0xFE
	ld	a,E_BADCMD
	ret	nz
	ld	a,(hl)	/* A label must be given. */
	or	a
	ld	a,E_NOPAR
	ret	z
	push	hl	/* Save pointer to the label. */
GOT80:
	ld	hl,0x0	/* Rewind the batch file to the */
	ld	(BATLINADDR),hl	/* start. */
GOT90:
	call	INBAT	/* Read the next batch line: Cy set */
	jr	z,GOT100	/* if it is a '~label' line. */
	pop	hl
	cp	E_EOF	/* Errors other than end of file are */
	ret	nz	/* returned as they are. */
	call	END10	/* Label not found: end the batch */
	ld	a,0xFF	/* file and give 'Invalid */
	ld	(STRCODE),a	/* parameter', without a 'Batch */
	ld	a,E_IPARM	/* file error:' prefix. */
	ret

GOT100:
	jr	nc,GOT90	/* Skip lines that are not labels. */
	ld	hl,ENVDATA+1	/* Compare the line with the given */
	call	GETCH	/* label, case sensitively. */
	pop	bc
	push	bc
	call	STRCMP
	jr	nz,GOT90	/* Keep searching if no match. */
	pop	hl
	ret

/* END terminates the batch file: the read pointer is rewound and an */
/* EOF mark is written at the very start_cmd of the batch segment, so the next */
/* attempt to read a line ends the batch file. */
IY_END:
	ld	a,(BATHNDL)	/* Only allowed in a .BTM file. */
	cp	0xFE
	ld	a,E_BADCMD
	ret	nz
	ld	a,(hl)	/* No parameters allowed. */
	or	a
	ld	a,E_INP
	ret	nz
END10:
	ld	hl,0x0	/* Rewind to the start_cmd of the file */
	ld	(BATLINADDR),hl	/* and write a ^Z there. */
	ld	a,(BATPAGE)
	ld	e,0x1A
	jp	WR_SEG

/* GOSUB pushes the current batch file position onto the GOSUB list */
/* (up to 8 levels) and then does a GOTO to the given label. */
IY_GOSUB:
	ld	a,(BATHNDL)	/* Only allowed in a .BTM file. */
	cp	0xFE
	ld	a,E_BADCMD
	ret	nz
	ld	a,(hl)	/* A label must be given. */
	or	a
	ld	a,E_NOPAR
	ret	z
	push	hl
	ld	hl,(GOSUBADDR)	/* 'Too many parameters' when eight */
	ld	de,GOSUBLIST+16	/* GOSUBs are already active. */
	or	a
	sbc	hl,de
	pop	hl
	ld	a,E_INP
	ret	z
	push	hl
	ld	hl,(GOSUBADDR)	/* Push the current batch position */
	ld	de,(BATLINADDR)	/* onto the GOSUB list, */
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(GOSUBADDR),hl
	jr	GOT80	/* and do the GOTO. */

/* RETURN pops the position saved by GOSUB and continues the batch */
/* file there; if a '~label' parameter is given, it continues at that label */
/* instead. */
IY_RETURN:
	ld	a,(BATHNDL)	/* Only allowed in a .BTM file. */
	cp	0xFE
	ld	a,E_BADCMD
	ret	nz
	push	hl
	ld	hl,(GOSUBADDR)	/* Nothing to pop if the GOSUB list */
	ld	de,GOSUBLIST	/* is empty. */
	push	hl
	sbc	hl,de
	pop	hl
	jr	z,RET10
	dec	hl	/* Pop the saved batch position into */
	ld	d,(hl)	/* BATLINADDR. */
	dec	hl
	ld	e,(hl)
	ld	(GOSUBADDR),hl
	ex	de,hl
	ld	(BATLINADDR),hl
RET10:
	pop	hl
	ld	a,(hl)	/* If a label was given, then GOTO */
	or	a	/* it rather than just returning. */
	ret	z
	push	hl
	jp	GOT80

/* The SHIFT command (new in 2.44) shifts the batch file parameters */
/* one position to the left: %1 becomes %0, %2 becomes %1 and so on. With */
/* SHIFT /n the shift starts at parameter n instead, leaving the parameters */
/* below n untouched. Nothing happens when there is nothing to shift. Only */
/* useful inside batch files, where the parameter line at (LINEADDR) is the */
/* line that invoked the batch file. */
IY_SHIFT:
	and	(hl)
	ld	e,0x0	/* Default: start_cmd the shift at %0. */
	jr	z,SHF10_cmd
	ld	a,(hl)
	inc	hl
	cp	47	/* Only a /n option may be given. */
	ld	a,E_NOPAR
	jr	nz,SHFERR
	call	GET8	/* E = first parameter to shift. */
	ret	nz
SHF10_cmd:
	ld	hl,(LINEADDR)
SHF20_cmd:
	ld	a,e	/* Advance to the parameter where the */
	or	a	/* shift starts. */
	jr	z,SHF30
	dec	e
	call	SHFSKP
	jr	nz,SHF20_cmd
	ret	/* End of line first: nothing to do. */
SHF30:
	push	hl	/* Destination: the parameter to be */
	call	SHFSKP	/* replaced. The source is the next */
	jr	z,SHF50	/* one; if there is none, there is */
	push	hl	/* nothing to shift. */
	ld	bc,0x0
SHF40:
	inc	bc	/* Measure the rest of the line, */
	ld	a,(hl)	/* terminator included. */
	inc	hl
	or	a
	jr	nz,SHF40
	pop	hl	/* Move it one parameter down. */
	pop	de
	ldir
	ret
SHF50:
	pop	hl
	ret

/* Skip one parameter word and the separator that follows it. */
/* On exit, HL points past the separator and Z is set if the end of the */
/* line was reached instead. */
SHFSKP:
	ld	a,(hl)
	inc	hl
	call	SEP_Q
	jr	nz,SHFSKP
	or	a
	ret

SHFERR:
	or	a	/* NZ and the error code in A. */
	ret

/* The IF command, much extended in 2.40: the condition is evaluated */
/* by COND2 and, when it is true, the rest of the line is executed as a */
/* command. An optional THEN needs no handling here, because THEN is itself */
/* an internal command which just executes the rest of its own line. */
IY_IF:
	call	COND2	/* Evaluate the condition. */
	ret	nz
	jr	c,EXEC2	/* Execute the command if true. */
	xor	a
	ret

/* Execute the command line at (HL) as a new command: it is copied to */
/* BUFF, alias expanded, split at a '^' separator (unless a following */
/* command is already pending), stripped of quotes and handed back to the */
/* dispatcher. Used by IF, IFF, THEN, ELSE and ENDIFF. */
EXEC2:
	ld	de,ENVDATA	/* Copy the command to BUFF. */
	push	de
	call	NCOPY
	pop	de
	call	ALIASING	/* Expand aliases in it. */
	ret	nz
	ld	hl,(NEXTADDR)	/* Split at '^', unless a next */
	ld	a,h	/* command is already pending. */
	or	l
	call	z,MULTICMD
	ex	de,hl
	push	hl
	call	UNQUOTE	/* Remove quote characters. */
	pop	hl
	jp	DO_CMD	/* Dispatch it. */

/* COND2 evaluates a complete IF/IFF condition, including AND, OR and */
/* XOR combinations of elementary conditions. After the first condition is */
/* evaluated by COND, the following word is examined: if it is AND, OR or */
/* XOR then the rest of the line is evaluated by a recursive call - which is */
/* why chained conditions combine last-to-first - and the two truth values */
/* are combined. A truth value is kept as a mask in A (bit 0 set => true) so */
/* that the combining operation works directly on it. */
/* The line pointer is duplicated into the other register set before */
/* the look-ahead word is consumed; when that word turns out not to be a */
/* combining operator, CON30 switches register sets, so the caller sees HL */
/* still pointing at the word: the command to be executed. */
/* On entry, HL points to the condition text. */
/* On exit,  Z & Cy => condition true. */
/* Z & NC => condition false. */
/* NZ     => error, code in A. */
/* HL points to the rest of the line (the command). */
COND2:
	call	COND	/* Evaluate one condition: COND */
	ret	nz	/* returns NC for true; turn that */
	ccf	/* into the mask FF (true) / 00 */
	sbc	a,a	/* (false) and save it in AF'. */
	ex	af,af
	push	hl	/* Duplicate the line pointer into */
	exx	/* the other register set. */
	pop	hl
	call	STRIP
	ld	bc,ENVDATA	/* Fetch the next word. */
	push	bc
	call	CPYSTR
	pop	bc
	ret	nz
	push	hl	/* Is it AND ? */
	push	bc
	ld	hl,D_AND
	call	COMPARE3
	pop	bc
	pop	hl
	jr	nz,CON10
	call	STRIP	/* Evaluate the rest of the line, */
	ex	af,af	/* then AND the two truth masks. */
	push	af
	call	COND2
	pop	bc
	ret	nz
	and	b
	cp	a	/* Z, and Cy = bit 0 of the result. */
	rra
	ret

CON10:
	push	hl	/* Is it OR ? */
	push	bc
	ld	hl,D_OR
	call	COMPARE3
	pop	bc
	pop	hl
	jr	nz,CON20
	call	STRIP	/* Evaluate the rest of the line, */
	ex	af,af	/* then OR the two truth masks. */
	push	af
	call	COND2
	pop	bc
	ret	nz
	or	b
	cp	a	/* Z, and Cy = bit 0 of the result. */
	rra
	ret

CON20:
	push	hl	/* Is it XOR ? */
	push	bc
	ld	hl,D_XOR
	call	COMPARE3
	pop	bc
	pop	hl
	jr	nz,CON30
	call	STRIP	/* Evaluate the rest of the line, */
	ex	af,af	/* then XOR the two truth masks. */
	push	af
	call	COND2
	pop	bc
	ret	nz
	xor	b
	cp	a	/* Z, and Cy = bit 0 of the result. */
	rra
	ret

CON30:
	exx	/* No combining word: restore the */
	ex	af,af	/* pointer to it, get the truth */
	cp	a	/* mask and return Z with Cy = */
	rra	/* bit 0. */
	ret

/* The IFF command (new in 2.40) turns "command mode" on or off */
/* depending on its condition. Command mode is a stack of state bytes in */
/* IFFLIST, with IFFADDR pointing at the current level: 00 => commands are */
/* executed, FF => commands are skipped, and 9F marks a level opened while */
/* the enclosing level was already skipping, so that ELSE must leave it off. */
/* While the current state is odd, the dispatcher executes only IFF, ELSE */
/* and ENDIFF (see DO_CMD). */
/* IFF opens a new level (16 maximum), ELSE toggles the current level */
/* and ENDIFF closes it. All three execute the rest of their command line, */
/* so for example 'ENDIFF command' works. */
IY_IFF:
	push	hl
	ld	hl,(IFFADDR)	/* 'Too many parameters' when 16 */
	ld	de,IFFLIST+16	/* levels are already open. */
	call	COMPARE4
	jr	z,IFF20
	ld	a,(hl)	/* Get the enclosing state and open */
	inc	hl	/* a new level. */
	ld	(IFFADDR),hl
	ld	(hl),a
	ex	de,hl	/* DE -> the new state byte. */
	pop	hl
	ld	b,a	/* B = enclosing state. */
	push	bc
	push	de
	call	COND2	/* Evaluate the condition; */
	ccf	/* Cy now set => false. */
	pop	de
	pop	bc
	ret	nz
	bit	0,b	/* New state: if the enclosing level */
	jr	z,IFF10	/* is skipping, A = 9F ('LD A,n' */
	.db	0x3E
IFF10:
	sbc	a,a	/* eats this opcode); else FF/00. */
	ld	(de),a
	ld	a,(hl)	/* Execute the rest of the line, if */
	or	a	/* any. */
	ret	z
	jp	EXEC2

IFF20:
	pop	hl
	ld	a,E_INP
	ret

/* THEN executes the rest of its line as a command: after 'IF cond */
/* THEN cmd' the IF executes 'THEN cmd', which in turn executes 'cmd'. When */
/* command mode is off, a THEN is simply never dispatched. */
IY_THEN:
	and	(hl)	/* Nothing to do for THEN alone. */
	ret	z
	jp	EXEC2

/* ELSE inverts the command mode of the current IFF level. */
IY_ELSE:
	push	hl
	ld	hl,(IFFADDR)	/* Nothing to toggle when not within */
	ld	de,IFFLIST	/* an IFF. */
	call	COMPARE4
	jr	z,ELS10
	ld	a,(hl)	/* Don't toggle a level that was */
	cp	0x9F	/* opened while skipping. */
	jr	z,ELS10
	cpl	/* Toggle 00 <-> FF. */
	ld	(hl),a
ELS10:
	pop	hl
	ld	a,(hl)	/* Execute the rest of the line, if */
	or	a	/* any. */
	ret	z
	jp	EXEC2

/* ENDIFF closes the current IFF level. */
IY_ENDIFF:
	push	hl
	ld	hl,(IFFADDR)	/* Close the current level, unless */
	ld	de,IFFLIST	/* already at the outermost one. */
	call	COMPARE4
	jr	z,END20
	dec	hl
	ld	(IFFADDR),hl
END20:
	pop	hl
	ld	a,(hl)	/* Execute the rest of the line, if */
	or	a	/* any. */
	ret	z
	jp	EXEC2

/* COND evaluates one elementary condition: */
/* [NOT] EXIST filespec */
/* [NOT] expr1 ==|EQ|GT|LT expr2 */
/* The words are fetched with MKPATH2, so an expression containing spaces or */
/* other separator characters can be enclosed in { and }. NOT evaluates the */
/* rest of the condition and inverts its result. */
/* On entry, HL points to the condition text. */
/* On exit,  Z & NC => condition true    (note that this is the opposite */
/* Z & Cy => condition false    convention to COND2's exit!) */
/* NZ     => error, code in A. */
COND:
	ld	bc,ENVDATA	/* Fetch the first word to BUFF. */
	push	bc
	call	MKPATH2
	pop	bc
	ret	nz	/* Return if error */
	ex	de,hl	/* NOT prefix: evaluate the rest of */
	ld	hl,D_NOT	/* the condition and invert it. */
	call	COMPARE3
	ex	de,hl
	jr	nz,EXIST_Q
	call	COND10
	ccf	/* Reverse GO condition */
	ret

COND10:
	call	GETCH	/* Fetch the word after NOT. */
	ld	bc,ENVDATA
	call	MKPATH2
	ret	nz
EXIST_Q:
	ld	bc,ENVDATA	/* EXIST keyword: the condition is */
	ex	de,hl	/* whether the given file exists. */
	ld	hl,D_EXIST
	call	COMPARE3
	ex	de,hl
	jr	nz,EQUAL_Q	/* Else it must be a comparison. */
	call	GETCH
	call	PRS	/* Get path string. */
	ret	nz	/* Return if error. */
	bit	3,b	/* 'Not found' at once if no */
	ld	a,E_NOFIL	/* filename was given. */
	jr	z,EX10
	ld	c,(hl)	/* Save terminating char. */
	ld	(hl),0x0	/* Terminate path. */
	push	hl
	push	bc
	ld	ix,FIB1	/* Search the first matching file, */
	ld	bc,0x640	/* hidden and system ones too. */
	call	BDOS
	pop	bc	/* Restore terminating char. */
	pop	hl	/* in case this was the end of line. */
	ld	(hl),c
EX10:
	or	a
	ret	z	/* Z & NC => if no error */
	cp	E_NODIR
	scf
	ret	z	/* Z & C => if directory not found */
	cp	E_NOFIL
	scf	/* Z & C => if file not found, */
	ret	/* NZ otherwise. */

/* Comparison condition: expr1 ==|EQ|GT|LT expr2. The relational */
/* operator is decoded into a code (1 = equal, 2 = greater than, 3 = less */
/* than) which is kept in AF' while the second expression is fetched to */
/* BUFF+128; then the expressions are compared as strings, strictly and */
/* case sensitively. */
EQUAL_Q:
	call	STRIP
	ld	a,(hl)	/* '==' ? */
	call	MKUPPER
	cp	61
	jr	nz,EQU10
	inc	hl
	ld	a,(hl)
	cp	61
	jr	nz,EQU80
	ld	a,0x1
	jr	EQU40

EQU10:
	cp	69	/* 'EQ' ? */
	jr	nz,EQU20
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	81
	jr	nz,EQU80
	ld	a,0x1
	jr	EQU40

EQU20:
	cp	71	/* 'GT' ? */
	jr	nz,EQU30
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	84
	jr	nz,EQU80
	ld	a,0x2
	jr	EQU40

EQU30:
	cp	76	/* 'LT' ? */
	jr	nz,EQU80
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	84
	jr	nz,EQU80
	ld	a,0x3
EQU40:
	ex	af,af	/* Save the operator code. */
	inc	hl
	call	STRIP
	ld	bc,ENVDATA+0x80	/* Fetch the second expression to */
	push	bc	/* BUFF+128. */
	call	MKPATH2
	pop	bc
	ret	nz
	ex	de,hl
	ld	hl,ENVDATA	/* Compare the strings: Z => equal, */
	call	STRCMP	/* Cy => expr1 > expr2. */
	ex	de,hl
	ex	af,af	/* Dispatch on the operator, with */
	dec	a	/* the string comparison flags */
	jr	z,EQU70	/* saved in AF'. */
	dec	a
	jr	z,EQU60
	dec	a	/* LT: equal strings => false (Cy); */
	ex	af,af	/* else Cy (=> false) exactly */
	jr	nz,EQU50	/* when expr1 > expr2. */
	scf
	ret

EQU50:
	ld	a,0x0	/* Force Z, keeping the carry: NC */
	bit	0,a	/* means condition true here. */
	ret

EQU60:
	ex	af,af	/* GT: true (NC) exactly when */
	ld	a,0x0	/* expr1 > expr2; equal strings */
	bit	0,a	/* give false. Force Z, keep the */
	ccf	/* carry, invert it. */
	ret

EQU70:
	ex	af,af	/* ==: equal => Z & NC (true), else */
	ret	z	/* force Z and Cy (false). */
	cp	a
	scf
	ret

EQU80:
	pop	hl	/* Invalid operator: drop one return */
	ld	a,E_IPARM	/* level (skips NOT's inversion) */
	or	a	/* and give 'Invalid parameter'. */
	ret

/* Compare the ASCIIZ strings at (BC) and (HL): Z => they are equal. */
/* Otherwise Cy set => the (BC) string is the lower one; this ordering is */
/* what the GT/LT conditions use. */
STRCMP:
	ld	a,(bc)
	cp	(hl)
	ret	nz
	inc	bc
	inc	hl
	or	a
	jr	nz,STRCMP
	ret

/* Like STRCMP, but returns Z as soon as the (HL) string ends, i.e. */
/* Z => the string at (HL) is a leading substring of the one at (BC). Used */
/* by the @INSTR function (intvar.mac). */
CHKEQ:
	ld	a,(hl)
	or	a
	ret	z
	ld	a,(bc)
	cp	(hl)
	ret	nz
	inc	bc
	inc	hl
	or	a
	jr	nz,CHKEQ
	ret

/* Compare the string at (BC), upper-cased, against the upper case */
/* keyword at (HL): Z => equal. */
COMPARE3:
	ld	a,(bc)
	call	MKUPPER
	cp	(hl)
	ret	nz
	inc	bc
	inc	hl
	or	a
	jr	nz,COMPARE3
	ret

/* 16-bit compare of HL against DE: Z => equal, Cy => HL < DE. Only */
/* AF is corrupted. */
COMPARE4:
	ld	a,h
	sub	d
	ret	nz
	ld	a,l
	sub	e
	ret

/* The condition keywords. */
D_NOT:
	.ascii	"NOT"
	.db	0
D_EXIST:
	.ascii	"EXIST"
	.db	0
D_AND:
	.ascii	"AND"
	.db	0
D_OR:
	.ascii	"OR"
	.db	0
D_XOR:
	.ascii	"XOR"
	.db	0

/* The COLOR command (new in 2.40) sets the foreground and optionally */
/* the background and border colours (each 0..15). They are stored in the */
/* BIOS variables FORCLR/BAKCLR/BDRCLR and made effective with the CHGCLR */
/* BIOS routine. */
IY_COLOR:
	and	(hl)	/* At least one colour is required. */
	ld	a,E_NOPAR
	ret	z
	call	GET8	/* Get the foreground colour, 0..15. */
	ret	nz
	ld	a,e
	cp	0x10
	jr	nc,COL_BAD
	ld	(FORCLR),a
	call	GETCH
	jr	z,COL10
	call	GET8	/* Get the background colour, 0..15. */
	ret	nz
	ld	a,e
	cp	0x10
	jr	nc,COL_BAD
	ld	(BAKCLR),a
	call	GETCH
	jr	z,COL10
	call	GET8	/* Get the border colour, 0..15; */
	call	z,CHKNO	/* nothing may follow it. */
	call	z,CHKEOL
	ret	nz
	ld	a,e
	cp	0x10
	jr	nc,COL_BAD
	ld	(BDRCLR),a
COL10:
	ld	ix,0x62	/* Set the new colours with the */
	jr	GOT110	/* CHGCLR BIOS routine. */

COL_BAD:
	ld	a,E_IPARM
	ret

/* The MODE command sets the number of columns (1..80) and, new in */
/* 2.40, optionally the number of rows (1..26) on the screen. With 33 or */
/* more columns the text screen is selected via LINL40 and the INITXT BIOS */
/* routine, with fewer the 32-column screen via LINL32 and INIT32; the */
/* screen is cleared by the re-initialisation. */
IY_MODE:
	and	(hl)	/* At least the columns required. */
	ld	a,E_NOPAR
	ret	z
	ld	a,(CRTCNT)	/* Default rows = current rows. */
	ld	(XBUF1),a
	call	GET8	/* Get the number of columns. */
	ret	nz
	call	GETCH
	jr	z,MOD10
	push	de	/* Get the number of rows; nothing */
	call	GET8	/* may follow it. */
	ld	c,e
	pop	de
	call	z,CHKNO
	call	z,CHKEOL
	ret	nz
	ld	a,c
	ld	(XBUF1),a
	xor	a
MOD10:
	or	e	/* Columns must be 1..80. */
	jr	z,GOT120
	cp	0x51
	jr	nc,GOT120
	cp	41	/* An MSX1 VDP has no 80-column text mode. */
	jr	c,MOD_VDP_OK
	ld	a,(MSXVER)
	or	a
	jr	z,GOT120
	ld	a,e
MOD_VDP_OK:
	ld	ix,0x6C	/* 33..80 columns: text screen via */
	ld	hl,LINL40	/* LINL40 and INITXT; */
	cp	0x21
	jr	nc,GOTCOLS
	ld	ix,0x6F	/* 1..32 columns: via LINL32 and */
	inc	hl	/* INIT32. */
GOTCOLS:
	ld	(hl),a
	ld	a,(XBUF1)	/* Rows must be 1..26. */
	or	a
	jr	z,GOT120
	cp	0x1B
	jr	nc,GOT120
	ld	(CRTCNT),a
GOT110:
	jp	CALLSLOT	/* Re-init (and clear) the screen. */

GOT120:
	ld	a,E_IPARM	/* Parameter out of range. */
	ret

/* INKEY and INPUT (new in 2.40) read a keystroke or a line of input */
/* into an environment item: */
/* INKEY [prompt text] %name [flags]     INPUT [prompt text] %name */
/* (the name is typed as %%name; parameter expansion reduces it to %name). */
/* The prompt text, if present, is printed first. INKEY reads a single key, */
/* INPUT a line with all the editing facilities that _BUFIN provides. The */
/* two entries share their code: the carry kept in AF' tells them apart. */
/* The optional flags number of INKEY (new in 3.0) is the sum of: */
/* 1 => don't wait for a key: if none is waiting in the keyboard buffer, */
/* the item is set to the empty string (which deletes it) at once, */
/* and nothing but the prompt text is printed. Otherwise the key is */
/* read, echoed and followed by a CR/LF as usual. */
/* 2 => empty the keyboard buffer after reading the key (or after finding */
/* no key with 1). Without 1 the buffer is always emptied before */
/* waiting for the key too (as INCH does). */
/* 4 => store the code of the key as two hexadecimal digits instead of */
/* the key itself (so that keys like space, ESC, TAB or BS can be */
/* tested). The key is then read without echo, and nothing but the */
/* prompt text is printed, not even a CR/LF (an echoed control key */
/* would mess up the screen). */
IY_INKEY:
	scf	/* Cy => INKEY. */
IY_INPUT:
	ex	af,af	/* Save the INKEY/INPUT flag. */
	xor	a
	ld	(ENVNAME),a	/* No name seen yet. */
	ld	(ENVDATA),a	/* No prompt text yet. */
	or	(hl)	/* A parameter must be given. */
	ld	a,E_NOPAR
	ret	z
	call	PRSENV	/* A '%name' first => no prompt text. */
	jr	z,INP40
	ld	de,ENVDATA	/* Else copy the prompt text to BUFF, */
INP20:
	ld	a,(hl)	/* up to a '%' or the end of the */
	or	a	/* line. */
	jr	z,INP30
	cp	37
	jr	z,INP30
	ld	(de),a
	inc	de
	inc	hl
	jr	INP20
INP30:
	xor	a	/* Terminate the prompt text. */
	ld	(de),a
	or	(hl)	/* Parse the '%name' if the text ended */
	call	nz,PRSENV	/* with one (else .NOPAR below). */
INP40:
	call	GETCH	/* Anything after the name ? */
	ld	e,0x0	/* (the flags default to 0) */
	jr	z,INP50
	ex	af,af	/* INPUT: 'too many parameters'. */
	jp	nc,INP45
	ex	af,af
	call	GET8	/* INKEY: read the flags number into E; */
	call	z,CHKNO	/* nothing may follow it, and it */
	call	z,CHKEOL	/* must be 0 to 7. */
	ret	nz
	ld	a,e
	cp	0x8
	ld	a,E_IPARM
	ret	nc
INP50:
	ld	a,(ENVNAME)	/* A '%name' must have been given. */
	or	a
	ld	a,E_NOPAR
	ret	z
	push	de	/* E = the flags. */
	ld	de,ENVDATA	/* Print the prompt text. */
	call	PRTSTR
	pop	de
	ex	af,af
	jr	nc,INP70	/* Go if INPUT. */
	push	de	/* INKEY: keep the flags (BDOS calls */
	ld	a,e	/* may corrupt DE). */
	rra	/* Flags bit 0 => don't wait. */
	jr	c,INP55
	call	FLUSHKB	/* Else empty the keyboard buffer first, */
	jr	INP57	/* as INCH does, and wait for a key. */
INP55:
	ld	c,_CONST	/* A key waiting in the buffer ? */
	call	BDOS
	ld	l,a	/* No (A=0): the item gets the empty */
	jr	z,INP60	/* string, and nothing is printed. */
INP57:
	pop	de	/* Flags bit 2 => read the key without */
	push	de	/* echo, and no CR/LF either. */
	bit	2,e
	jr	nz,INP58
	ld	c,_CONIN	/* Else read and echo it, then CR/LF, */
	call	BDOS	/* as INCH does. */
	ld	l,a
	call	LPRINT
	jr	INP60
INP58:
	ld	c,_INNOE
	call	BDOS
	ld	l,a
INP60:
	pop	de	/* E = the flags again. */
	ld	a,l	/* A = the key, or 0 if none. */
	ld	hl,ENVDATA
	or	a	/* None: the item gets the empty string. */
	jr	z,INP65
	bit	2,e	/* Flags bit 2 => the code of the key as */
	jr	z,INP65	/* two hexadecimal digits in BUFF */
	call	MKBYTE	/* (then A = 0, the terminator). */
	xor	a
INP65:
	ld	(hl),a	/* Else a one-character string of the */
	inc	hl	/* key (or the empty string). */
	ld	(hl),0x0
INP67:
	bit	1,e	/* Flags bit 1 => empty the keyboard */
	call	nz,FLUSHKB	/* buffer now. */
	ld	de,ENVDATA
	jr	INP80
INP70:
	ld	hl,ENVDATA	/* INPUT: read a line of up to 127 */
	ld	(hl),0x7F	/* characters into BUFF, */
	ex	de,hl
	ld	c,_BUFIN
	call	BDOS
	call	LPRINT
	ld	hl,ENVDATA+1	/* null-terminate it and point DE */
	push	hl	/* at the typed text. */
	ld	c,(hl)
	ld	b,0
	inc	hl
	add	hl,bc
	ld	(hl),0
	pop	de
	inc	de
INP80:
	ld	hl,ENVNAME	/* Set the environment item named at */
	ld	c,_SENV	/* BUFF2 to the value at (DE). */
	jp	BDOS

INP45:
	ld	a,E_INP	/* Garbage after the name of INPUT. */
	or	a
	ret

/* Parse a '%name' argument: if (HL) does not point at a '%' then NZ */
/* is returned with nothing done. Otherwise the name after the '%' is copied */
/* to BUFF2, terminated at a space or the end of the line, and Z is returned */
/* with HL on the terminating character and DE pointing at the null after */
/* the name. */
PRSENV:
	ld	a,(hl)
	cp	37
	ret	nz
	ld	de,ENVNAME
PRS60:
	inc	hl
	ld	a,(hl)
	or	a
	jr	z,PRS70
	cp	32
	jr	z,PRS70
	ld	(de),a
	inc	de
	jr	PRS60
PRS70:
	xor	a
	ld	(de),a
	ret

/* The RESET command (new in 2.40) resets the machine by calling */
/* address 0 of the main BIOS ROM. The stack is moved to page 3 first, as in */
/* CALLSLOT; there is no return. */
IY_RESET:
	and	(hl)	/* No parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	iy,(EXPTBL-1)	/* IYh = main ROM slot. */
	ld	sp,0xF51F
	ld	ix,0x0	/* Call the reset entry point. */
	jp	CALSLT

/* PATH displays or sets the command search path, and CDPATH (new in */
/* 2.40) the directory search path used by CHDIR and friends. Both are kept */
/* as environment items and share all of this code; only the item name */
/* differs, and it is kept in HL' throughout. */
/* With no parameters the current value is printed. A parameter list */
/* starting with '-' deletes each given item from the path ('Invalid path' */
/* if one of them is not there), one starting with '+' appends each item */
/* (deleting it first if already present, so items can be re-ordered), and */
/* a plain list replaces the whole path. */
IY_CDPATH:
	push	hl	/* CDPATH works on the CDPATH item, */
	ld	hl,CDPATH_S
	jr	PAT10

IY_PATH:
	push	hl	/* PATH on the PATH item. */
	ld	hl,PATH_S
PAT10:
	push	hl	/* Keep the item name pointer in */
	exx	/* HL'. */
	pop	hl
	exx
	call	GENV2	/* Get the current value into BUFF. */
	pop	hl
	ret	nz
	or	(hl)	/* If no parameters, then just print */
	jp	z,Q_DMSCR	/* the current value. */
	inc	hl
	cp	45	/* '-' => delete items; */
	jr	z,DELP
	cp	43	/* '+' => append items; */
	jr	z,ADDP
	xor	a	/* else replace: clear the current */
	ld	(de),a	/* value, then append to that. */
	dec	hl
ADDP:
	ex	de,hl	/* HL -> current PATH string. */
	push	hl	/* If only separators there, then set */
	call	GETCH	/* the PATH string to a null string. */
	pop	hl	/* This fiddle is done because the */
	jr	nz,PTH10	/* PATH string is initialised to '; '. */
	ld	(hl),a
PTH10:
	ex	de,hl
AP10:
	call	GETCH	/* Skip separators. */
	jr	z,APC10	/* Set new path if end of user's items. */
	ld	bc,XBUF1
	push	bc
	call	CPYSTR	/* Copy & uppercase item, HL -> next. */
	push	hl	/* Save ptr to next item in user string. */
	call	nc,DELSTR	/* Delete item if it exists. */
	pop	hl
	pop	bc	/* BC -> item copied to BUFF3. */
	ret	c	/* Return if error. */
	ld	de,ENVDATA-1	/* Find end of current PATH string, */
AP20:
	inc	de	/* then append separator and the new */
	ld	a,(de)	/* item. */
	or	a
	jr	nz,AP20
	ld	a,59	/* Add separator to PATH string. */
	ld	(de),a
	inc	de
	ld	a,32
	ld	(de),a
AP30:
	inc	de
	ld	a,(bc)
	inc	bc
	ld	(de),a
	or	a
	jr	nz,AP30
	jr	AP10

APC10:
	exx	/* Set the new path: recover the */
	push	hl	/* item name pointer from HL' and */
	exx	/* set the value built in BUFF. */
	pop	hl
	jp	SENV2

DELP:
	call	GETCH	/* Skip separators. */
	jr	z,APC10	/* Attempt to set PATH if end of items. */
	ld	bc,XBUF1	/* Else copy to BUFF3 & upper case. */
	call	CPYSTR	/* HL -> start_cmd of next item. */
	push	hl	/* Save pointer to next item. */
	call	nc,DELSTR	/* Attempt to delete item from string. */
	pop	hl
	ret	c	/* Return if error. */
	ld	a,E_IPATH	/* Return .IPATH if item not found. */
	ret	z
	jr	DELP	/* Repeat for next item. */

/* Delete the item at BUFF3 from the path string in BUFF. Each item */
/* of the path in turn is copied to BUFF3+128 and compared with it; when a */
/* match is found, the rest of the path string is copied down over the item. */
/* On exit, Cy => error, Z => item not found, NZ => item deleted. */
DELSTR:
	ld	hl,ENVDATA
DS5:
	push	hl	/* Save start_cmd of this item. */
	pop	ix
	call	GETCH	/* Skip leading separators. */
	ret	z	/* Return with Z if user item not found. */
	ld	bc,XBUF1+0x80	/* Copy item to BUFF3+128 & upper case. */
	push	bc
	call	CPYSTR	/* Leaves HL -> next item. */
	pop	bc
	ret	c
	ld	de,XBUF1	/* Compare with string at BUFF3. */
DS10:
	ld	a,(bc)
	ex	de,hl
	cp	(hl)
	ex	de,hl
	jr	nz,DS5
	inc	de
	inc	bc
	or	a
	jr	nz,DS10
	push	ix	/* Found: copy the rest of the path */
	pop	de	/* down over this item, */
	call	NCOPY
	inc	a	/* and return NZ. */
	ret

/* Copy one item from the command line at (HL) to the buffer at (BC), */
/* stopping at a separator or the end of the line and null-terminating the */
/* copy. Every character is passed through the DOS check character function */
/* so that double byte (Kanji) characters are handled properly. */
/* On exit, HL points to the terminating character; Cy set => error. */
CPYSTR:
	ld	d,0x0	/* Zero character flags. */
CS10:
	ld	e,(hl)	/* Check the character. */
	push	bc
	push	hl
	ld	c,_CHKCHR
	call	BDOS
	pop	hl
	pop	bc
	scf	/* Cy => error from the check. */
	ret	nz
	ld	(bc),a	/* Terminate the copy (A is 0): */
	or	e	/* done if at the end of the line */
	ret	z	/* or at a separator, */
	call	SEP_Q
	ret	z
	ld	a,e	/* else overwrite the null with */
	ld	(bc),a	/* the character and carry on. */
	inc	bc
	inc	hl
	jr	CS10

/* MKPATH2 is CPYSTR's brace-aware variant, used to fetch IF/IFF */
/* condition words: between { and } separator characters lose their special */
/* meaning, and the braces themselves are not copied. VALUEL holds the */
/* "inside braces" state. */
MKPATH2:
	ld	d,0x1	/* Initialise character flags. */
	xor	a	/* Not inside braces. */
	ld	(VALUEL),a
MKP10:
	ld	a,(hl)	/* '{' : set the brace flag and */
	cp	123	/* skip the character. */
	jr	nz,MKP20
	ld	(VALUEL),a
	inc	hl
	jr	MKP10
MKP20:
	cp	125	/* '}' : clear the brace flag and */
	jr	nz,MKP30	/* skip the character. */
	xor	a
	ld	(VALUEL),a
	inc	hl
	jr	MKP10
MKP30:
	ld	e,(hl)	/* The rest is as CPYSTR, */
	push	bc
	push	hl
	ld	c,_CHKCHR
	call	BDOS
	pop	hl
	pop	bc
	scf
	ret	nz
	ld	(bc),a
	or	e
	ret	z
	ld	a,(VALUEL)	/* except that separators end the */
	or	a	/* item only outside braces. */
	ld	a,e
	call	z,SEP_Q
	ret	z
	ld	a,e
	ld	(bc),a
	inc	bc
	inc	hl
	jr	MKP10

/* The  PAUSE  command is similar to the ECHO command, except that after */
/* printing the message on the reast of the command line, it prompts for a  key */
/* to be pressed.  This is used in batch file processing  to  prompt  for,  for */
/* example,  the user to change disks. The entry point PAUSE is called from the */
/* character output routine OUTCH at the end of a screenful ot text if /P is in */
/* effect. */
IY_PAUSE:
	ex	de,hl	/* DE -> command arguments. */
	call	Q_DMSCR	/* Print arguments & CR,LF if non-null. */
PAUSE:
	ld	a,0xF
	call	DMESS
	jp	INCH

IY_RAMDISK:
	and	(hl)
	jr	nz,SETRAM
	ld	bc,0xFF68
	call	BDOS
	ret	nz
	ld	h,a
	or	b
	ld	a,E_NRAMD
	ret	z
	ld	l,b
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	a,0x29
	call	DMESS
	ld	ix,ENVDATA
	push	ix
	call	D16
	pop	de
	call	PRTSTR
	ld	a,75
	call	PRCHAR
	jp	LPRINT

SETRAM:
	ex	af,af
	call	CHKD	/* Check for /D. */
	ret	nz	/* Ret if error. */
	ex	af,af
	jr	nz,ND	/* Go if not. */
	or	(hl)	/* Any number given ? */
	ld	b,a
	jr	z,NRAM	/* Just delete RAM disk if not. */
	xor	a	/* Else AF' = Z again, get number. */
ND:
	ex	af,af
	call	GET16	/* Get size of RAM disk required. */
	ret	nz
	ld	a,(hl)	/* Allow 'K' to be given after number. */
	call	UC
	cp	75
	jr	nz,NK
	inc	hl	/* Skip passed K if given. */
NK:
	ld	a,(hl)	/* Get character after number. */
	cp	47	/* Start of /D ? */
	call	nz,CHKNO	/* Check for garbage if not. */
	call	z,CHKD	/* Check for /D if no error. */
	ret	nz	/* if not. */
	call	GETCH	/* Check for garbage on end of line. */
	ld	a,E_INP	/* 'Too many parameters' if not eol. */
	ret	nz
	ld	b,0x4
	ld	hl,0xF	/* Round up to next 16K boundary. */
	add	hl,de
DIV16:
	srl	h	/* Divide by 16 for no. segments. */
	rr	l
	djnz	DIV16
	ld	a,E_IPARM	/* If > 254 16K segments, then give */
	inc	h	/* error. */
	dec	h
	ret	nz
	ld	b,l	/* B=no. segments in new RAM disk. */
	inc	l
	ret	z	/* Ret if 255 segments specified. */
	exx	/* Save new size in B'. */
	ex	af,af
	jr	z,DELRAM	/* Destroy existing RAM disk if yes. */
	ld	bc,0xFF68
	call	BDOS	/* See if RAM disk already exists. */
	ret	nz	/* Return any errors. */
	or	b	/* NZ => RAM disk currently exists. */
	jr	z,NEWRAM	/* Create one if one doesn't exist. */
	ld	a,0x34
	call	YN	/* Prompt with 'Delete RAM disk (Y/N) ?' */
	ld	a,0x0
	ret	z	/* Ret with no error if 'N' pressed. */
DELRAM:
	ld	bc,_RAMD	/* Delete current RAM disk. */
	call	BDOS
	ret	nz
NEWRAM:
	exx	/* B=size of new RAM disk. */
NRAM:
	ld	c,_RAMD	/* Create new RAM disk. */
	jp	BDOS

CHKD:
	ld	a,(hl)	/* Start of option ? */
	cp	47
	jr	nz,OKRET	/* Return no error if not. */
	inc	hl
	ld	a,(hl)	/* Else get option character. */
	call	UC
	cp	68	/* /D ? */
	ld	a,E_IOPT
	ret	nz	/* Return 'invalid option' error if not. */
	inc	hl
	xor	a
	ex	af,af
	call	GETCH	/* Skip following separators. */
	jr	CHKD	/* Repeat so invalid /s give .IOPT. */

OKRET:
	xor	a
	ret

/* This is the SET command routine.  SET  alone  prints  out  the  whole */
/* environment,  SET followed by a name prints out the string for that name and */
/* SET followed by a name, separator and string sets that environment  name  to */
/* the string. */
IY_SET:
	and	(hl)	/* Any name given ? */
	jr	nz,DST10	/* Go if yes, else print environment. */
SET10_cmd:
	ld	hl,0x1	/* Initialise item number. */
DENV:
	push	hl	/* Save item number. */
	ex	de,hl
	call	FENV	/* Get name of item. */
	jr	nz,NXTENV	/* Ignore this item if error. */
	pop	bc
	or	(hl)	/* Null name ? */
	ret	z	/* Done if yes. */
	push	bc
	call	GENV	/* Get string value of this name. */
	jr	nz,NXTENV	/* Ignore this item if error. */
	ex	de,hl	/* DE -> name. */
	call	PRTSTR	/* Print name of string. */
	ld	a,0x41
	call	DMESS	/* Print '='. */
	ex	de,hl	/* DE -> value of name. */
	call	DMSCR	/* Followed by the string & CR,LF. */
NXTENV:
	pop	hl	/* Get back current item number. */
	inc	hl	/* Next item. */
	jr	DENV

SETNAME:
	push	hl	/* HL -> start_cmd of name. */
	ld	d,0x0	/* Zero character flags. */
	dec	hl
NXTCHR:
	inc	hl
	ld	e,(hl)
	push	hl
	ld	c,_CHKCHR
	call	BDOS
	pop	hl
	pop	bc
	ret	nz
	push	bc
	or	e
	jr	z,DSTR
	call	SEP_Q
	jr	nz,NXTCHR
	push	hl
	call	STRIP
	pop	hl
	ld	(hl),0x0
	jr	z,DSTR
	inc	hl
	call	GETCH
	ex	de,hl
	pop	hl
	ld	c,_SENV
	call	BDOS
	ret	nz	/* Error setting the item. */
	jp	GETBUFI	/* Refresh the cached BUFINSERT state, in */
/* case that was the item (see io.mac). */

DSTR:
	pop	hl	/* HL -> start_cmd of name. */
	call	GENV2
	ret	nz
Q_DMSCR:
	ld	a,(de)	/* Print the string at (DE) plus a */
	or	a	/* CRLF, unless it is null. */
	ret	z
	jp	DMSCR

DST10:
	ld	a,(hl)	/* An option must be /P, which pages */
	cp	47	/* the environment listing; */
	jr	nz,SETNAME	/* anything else is a name. */
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	80
	ld	a,E_IOPT
	ret	nz
	call	SETP
	inc	hl
	call	GETCH	/* List all if nothing follows /P. */
	jr	nz,SETNAME
	jr	SET10_cmd

/* The ALIAS command (new in 2.40) maintains the alias list, which */
/* lives in the private mapper segment between the command history buffer */
/* and the variable swap area (see FNDALIAS and friends in io.mac). It is */
/* structured like SET: no parameters lists all aliases as 'name = value', a */
/* name alone prints that alias's value, and 'name value' defines an alias */
/* ('Not enough memory' when the alias space is full) while a name with an */
/* empty value deletes it. In addition, /P pages the listing, /R clears the */
/* whole list, /S file saves the alias area to a file and /L file loads such */
/* a file back, replacing all current aliases. An alias file starts with the */
/* 12-byte signature 'Alias File'+^Z, which /L checks. */
IY_ALIAS:
	ld	e,a	/* Aliases live in the mapper */
	ld	a,(SHRAMFL)	/* segment: 'Shell RAM is */
	or	a	/* off' when there is none. */
	jp	nz,SHROFF
	ld	a,e
	and	(hl)	/* No parameters => list all. */
	jr	nz,ALI180
ALI130:
	ld	bc,0x0	/* Start with the first alias. */
ALI140:
	ld	hl,ENVNAME	/* Get the name and value of the */
	ld	de,ENVDATA	/* next alias; BC advances through */
	call	FNDALIAS	/* the list. */
	ld	a,(hl)	/* A null name ends the list. */
	or	a
	ret	z
	push	bc
	ex	de,hl	/* Print 'name = value'. */
	call	PRTSTR
	ld	a,0x41
	call	DMESS
	ex	de,hl
	call	DMSCR
	pop	bc
	jr	ALI140

ALI150:
	push	hl	/* HL -> start_cmd of the alias name. */
	ld	d,0x0	/* Zero character flags. */
	dec	hl
ALI160:
	inc	hl	/* Scan the name for a separator or */
	ld	e,(hl)	/* the end of the line, checking */
	push	hl
	ld	c,_CHKCHR
	call	BDOS
	pop	hl
	ld	(hl),e	/* each character and storing it */
	pop	bc
	ret	nz
	push	bc
	or	e
	jr	z,ALI170	/* back. End of line: query it. */
	call	SEP_Q
	jr	nz,ALI160
	push	hl	/* Separator: if only blanks follow, */
	call	STRIP	/* query the alias, else define it */
	pop	hl
	ld	(hl),0x0	/* with the rest of the line as */
	jr	z,ALI170	/* its value. */
	inc	hl
	call	GETCH
	ex	de,hl	/* DE -> value. */
	pop	hl	/* HL -> name. */
	jp	SETALIAS

ALI170:
	pop	hl	/* Print the value of the alias, if */
	ld	de,ENVDATA	/* it is defined. */
	call	GETALIAS
	jr	Q_DMSCR

ALI180:
	ld	a,(hl)	/* Check for an option: */
	cp	47
	jr	nz,ALI150
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	83	/* /S file = save the aliases, */
	jr	z,ALI200
	cp	76	/* /L file = load an alias file, */
	jr	z,ALI250
	cp	82	/* /R = remove all aliases, */
	jp	z,ALI260
	cp	80	/* /P = page the listing, */
	jr	z,ALI190
	dec	hl	/* anything else is a name. */
	jr	ALI150

ALI190:
	call	SETP	/* /P: set up the pause line count; */
	inc	hl
	call	GETCH	/* list all if nothing follows. */
	jr	nz,ALI150
	jr	ALI130

ALI200:
	call	PRSPATH	/* /S: parse the file name and */
	or	a	/* create the file. */
	ret	nz
	ld	bc,_CREATE
	call	BDOS
	ret	nz
	push	bc	/* B = file handle. */
	ld	c,_WRITE	/* Write the 12-byte 'Alias File' */
	ld	de,TALIAS_S	/* signature. */
	ld	hl,0xC
	call	BDOS
	pop	bc
	ret	nz
	push	bc
	call	SETPG2	/* Find the end of the alias records */
	call	GETALIADDR	/* in the mapper segment. */
	set	7,h
ALI210:
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	dec	hl
	ld	a,d
	or	e
	jr	z,ALI220
	add	hl,de
	jr	ALI210

ALI220:
	push	hl	/* Compute the used length of the */
	call	GETALIADDR	/* alias area, including the zero */
	set	7,h	/* terminator record, and write */
	dec	hl	/* the whole area to the file. */
	dec	hl
	ex	de,hl
	pop	hl
	sbc	hl,de
	inc	de
	inc	de
	pop	bc
	push	bc
	ld	c,_WRITE
ALI230:
	call	BDOS	/* Read or write the alias area, */
	ld	e,a	/* then close the file, restore */
	pop	bc	/* page 2 and return any error. */
ALI240:
	push	de
	ld	c,_CLOSE
	call	BDOS
	push	af
	call	RSTPG2
	pop	af
	pop	de
	ret	nz
	ld	a,e
	ret

ALI250:
	call	PRSPATH	/* /L: parse the file name and open */
	or	a	/* the file. */
	ret	nz
	ld	c,_OPEN
	call	BDOS
	ret	nz
	push	bc
	ld	c,_READ	/* Read the 12-byte signature and */
	ld	de,ENVNAME	/* check that this really is an */
	ld	hl,0xC	/* alias file. */
	call	BDOS
	pop	bc
	ret	nz
	push	bc
	ld	hl,ENVNAME
	ld	bc,TALIAS_S
	call	STRCMP
	pop	bc
	ld	e,E_IFNM	/* 'Invalid filename' if it is not. */
	jr	nz,ALI240
	push	bc
	call	SETPG2	/* Read the file straight into the */
	pop	bc	/* alias area (at most its full */
	push	bc	/* size), replacing all aliases. */
	ld	hl,(ALIADDR+0x8000)
	set	7,h
	ex	de,hl
	ld	hl,(ALIEND+0x8000)
	set	7,h
	or	a
	sbc	hl,de
	ld	c,_READ
	jr	ALI230

ALI260:
	inc	hl	/* /R: no more parameters allowed; */
	call	GETCH	/* empty the list by writing a */
	ld	a,E_INP	/* zero length record at the start_cmd */
	ret	nz	/* of the alias area. */
	call	GETALIADDR
	xor	a
	call	WRCHR
	inc	hl
	jp	WRCHR

/* The signature written at the start_cmd of an alias file. */
TALIAS_S:
	.ascii	"Alias File"
	.db	26, 0

/* Parse a single file name given after an option letter, for the */
/* ALIAS /S and /L options. On entry HL points at the option letter. */
/* On exit,  Z & A=0 => OK, DE -> null-terminated file name. */
/* NZ => error: .NOPAR if no name given, .IPATH if it does not */
/* end cleanly, .INP if anything follows it. */
PRSPATH:
	inc	hl	/* Skip the option letter and any */
	call	GETCH	/* separators; a name must follow. */
	ld	a,E_NOPAR
	ret	z
	ld	bc,_PARSE	/* Parse the file name. */
	ex	de,hl
	push	de
	call	BDOS
	pop	hl
	ret	nz
	ex	de,hl	/* HL -> terminating character, */
	ld	a,(hl)	/* DE -> start_cmd of the name. */
	or	a
	jr	z,PRS80
	cp	32	/* The name must end at a space or */
	ld	a,E_IPATH	/* at the end of the line. */
	ret	nz
	ld	(hl),0x0	/* Null-terminate the name; nothing */
	inc	hl	/* may follow it. */
	call	GETCH
	ld	a,E_INP
	ret	nz
PRS80:
	xor	a
	ret

/* The HISTORY command (new in 2.40) handles the command history that */
/* the line editor keeps in a circular buffer at the start_cmd of the private */
/* mapper segment. With no parameters the whole history is printed, oldest */
/* command first; /P pages the output and /D clears the history. */
/* A number (128..4095) sets a new size for the history buffer. The */
/* alias area, which follows the history buffer in the segment, is moved up */
/* or down to make this possible, and the history itself is cleared. */
IY_HISTORY:
	ld	e,a	/* The history lives in the mapper */
	ld	a,(SHRAMFL)	/* segment: 'Shell RAM is */
	or	a	/* off' when there is none. */
	jp	nz,SHROFF
	ld	a,e
	and	(hl)	/* Print the history if no */
	jp	z,HIS30	/* parameters. */
	ld	a,(hl)	/* Check for /D or /P. */
	cp	47
	jp	z,CHECKP
	call	GET16	/* Else it is a new history buffer */
	call	z,GCHKEOL	/* size, 128..4095 bytes. */
	ret	nz
	ex	de,hl
	ld	de,(MAXBUFLEN)	/* 'Invalid number' unless below */
	call	COMPARE4	/* 4096... */
	ld	a,E_BADNO
	ret	nc
	ld	de,128	/* ...and at least 128. */
	call	COMPARE4
	ld	a,E_BADNO
	ret	c
	call	SETBUFLEN	/* Set the new buffer length. */
	ld	de,BUFADDR	/* Start of the history buffer. */
	add	hl,de	/* Add the new length to it: */
	push	hl	/* this is the new alias area start. */
	call	GETALIADDR	/* Get the current alias area start. */
	pop	de	/* New start_cmd address. */
	call	COMPARE4	/* Are they equal? */
	ret	z	/* Yes, then we are done. */
	ex	af,af	/* Save the comparison for later. */
	set	7,h	/* Real address in memory (page 2). */
	push	hl	/* Save it. */
	call	SETPG2	/* Page 2 switched for the duration. */
HIS10:
	ld	c,(hl)	/* Length of this alias record. */
	inc	hl
	ld	b,(hl)
	dec	hl
	add	hl,bc	/* Add it to the address. */
	ld	a,b	/* Is the length zero? */
	or	c
	jr	nz,HIS10	/* No, then the next record. */
	inc	hl
	inc	hl	/* End address of the alias area. */
	push	hl	/* Save it in HL'. */
	exx
	pop	hl
	exx
	pop	de	/* Get the alias area start_cmd address */
	push	de	/* and save it again. */
	sbc	hl,de	/* Subtract it from the end address: */
	ld	b,h	/* so this is the length. */
	ld	c,l
	push	bc	/* Save the length. */
	exx
	push	hl
	exx
	call	GETBUFLEN	/* Get the new history buffer length. */
	ld	de,BUFADDR	/* Start address of the buffer. */
	add	hl,de	/* Add them: the new alias start. */
	ex	de,hl	/* To DE. */
	push	de
	exx
	pop	hl	/* And back into HL'. */
	pop	de	/* DE' restored too. */
	pop	bc	/* And BC'. */
	add	hl,bc	/* Add the length to the alias start. */
	ex	de,hl
	exx
	pop	hl	/* Old alias area start_cmd back. */
	ex	af,af	/* Result of the comparison: */
	jr	c,HIS20	/* Cy means copy backwards. */
	push	de	/* Save the new start_cmd address. */
	set	7,d	/* Make the real (page 2) address. */
	ldir	/* Copy (forwards). */
	call	RSTPG2	/* Restore page 2. */
	pop	hl	/* Get the new start_cmd address back */
	call	SETALIADDR	/* and set it. */
	jr	CHE10	/* Clear the history buffer. */

HIS20:
	exx	/* Get the alternate registers. */
	dec	hl
	dec	de
	set	7,d	/* Make the real (page 2) address. */
	lddr	/* And copy backwards. */
	call	GETBUFLEN	/* New buffer length. */
	ld	de,BUFADDR	/* Buffer start. */
	add	hl,de	/* Add them: the new alias start. */
	push	hl	/* Save the alias area start. */
	call	RSTPG2	/* Restore page 2. */
	pop	hl	/* Get it back */
	call	SETALIADDR	/* and set the new alias start. */
	jr	CHE10	/* Clear the history buffer. */

HIS30:
	call	GETRDADDR	/* Save the editor's read pointer. */
	ld	(VALUEL),hl
	call	GETPUTADDR	/* Nothing to print if the buffer is */
	ld	de,BUFADDR	/* still empty. */
	call	COMPARE4
	ret	z
	call	SETRDADDR	/* Start at the write pointer and */
	call	HISPREV	/* step back one character: that */
	call	GETRDADDR	/* is where the dump must stop. */
	ld	d,h
	ld	e,l
HIS40:
	call	HISNEXT	/* Get the next character, moving */
	jr	nz,HIS60	/* circularly through the buffer. */
HIS50:
	call	GETRDADDR	/* At the end of a command: done */
	call	COMPARE4	/* when the whole buffer has been */
	jr	nz,HIS40	/* walked. */
	ld	hl,(VALUEL)	/* Restore the editor's read */
	call	SETRDADDR	/* pointer. */
	xor	a
	ret

HIS60:
	call	z,LPRINT	/* CRLF at the end of each command, */
	jr	z,HIS50
	call	PRCHAR	/* else print the character. */
	call	HISNEXT
	jr	HIS60

CHECKP:
	inc	hl	/* Get the option letter: */
	ld	a,(hl)
	call	MKUPPER
	cp	68	/* /D clears the history, */
	jr	z,CHECKD
	cp	80	/* /P pages the listing. */
	ld	a,E_IOPT
	ret	nz
	inc	hl
	call	SETP
	call	GETCH	/* Nothing may follow /P. */
	jr	z,HIS30
	ld	a,E_INP
	ret

CHECKD:
	inc	hl	/* Nothing may follow /D. */
	call	GETCH
	ld	a,E_INP
	ret	nz
CHE10:
	ld	hl,BUFADDR	/* Empty the history: read and write */
	call	SETPUTADDR	/* pointers to the buffer start_cmd, */
	call	SETRDADDR	/* end pointer just before it. */
	dec	hl
	call	SETENDADDR
	xor	a
	ret

/* This is the TIME command routine. The time is  printed  using  DTIME, */
/* which  prints  the  time  as  printed  by DIR ie. excluding seconds, so this */
/* routine prints seconds afterwards. DTIME  prints  the  time  in  the  format */
/* defined  by  the  TIME environment string, but this routine does not need to */
/* know about this since the time can be input in either format  unambiguously. */
/* Although  100ths  of  a  second  are  not  printed,  they  are accepted when */
/* inputting the time. */
IY_TIME:
	push	hl	/* Save pointer to command line. */
	call	TFORM	/* Set up TM_FORM, the time format var. */
	pop	hl
	ld	a,(hl)
	or	a	/* New time given on command line ? */
	jr	nz,RTIM	/* Attempt to set new time if yes. */
	ld	a,0x24	/* Print 'Current time is' */
	call	DMESS
	ld	c,_GTIME	/* Get current time for printing. */
	call	BDOS
	push	de	/* Save seconds in D. */
	ld	a,l	/* Convert hours & mins to FIB format. */
	add	a,a
	add	a,a
	ld	b,0x3
TIM2:
	add	a,a
	rl	h
	djnz	TIM2
	ld	c,h
	ld	hl,ENVNAME
	ld	(hl),a
	inc	hl
	ld	(hl),c
	ld	ix,ENVNAME+2
	push	ix
	call	DTIME
	pop	de
	pop	bc
	push	af
	call	PRTSTR
	ld	a,58
	call	PRCHAR
	ld	a,b
	ld	d,0xFF
	call	DDT
	pop	af
	cp	32
	call	nz,PRCHAR
	ld	a,0xE
	call	DMESSCR
NEWTIM:
	ld	a,0x26	/* Print 'Enter new time:'. */
	call	DMESS
	call	INLI	/* Input a line. */
	jr	z,TIM5	/* Go if no error. */
	cp	E_EOF
	ret	nz	/* Return if not end of file error. */
TIM5:
	inc	hl	/* Point passed length byte. */
	call	GETCH	/* Skip leading separators. */
	ret	z	/* Just return if new time not given. */
RTIM:
	exx	/* Hide the input line pointer. */
	ld	c,_GTIME	/* Get current values for defaults. */
	call	BDOS
	exx	/* Save current values, get input ptr. */
	call	GETNO	/* Get hours. */
	jr	c,TIM10	/* Go if invalid number. */
	exx
	ld	h,a	/* Else save new hours. */
	exx
TIM10:
	call	DTSKIP	/* Skip separators. */
	call	nc,GETNO	/* Get minutes. */
	jr	c,TIM20	/* Go if invalid number. */
	exx
	ld	l,a	/* Else save new minutes. */
	exx
TIM20:
	call	DTSKIP	/* Skip separators. */
	call	nc,GETNO	/* Get seconds. */
	jr	c,TIM30	/* Go if invalid number. */
	exx
	ld	d,a	/* Else save new number. */
	exx
TIM30:
	call	DTSKIP	/* Skip separators. */
	call	nc,GETNO	/* Get 100ths. */
	jr	c,TIM35	/* Go if invalid number. */
	exx
	ld	e,a	/* Else save new 100ths second. */
	exx
TIM35:
	call	GETCH	/* Strip spaces etc. */
	call	UC	/* Upper case next character. */
	cp	65	/* am. indicator ? */
	jr	z,TIM40	/* Go if yes, NC => am. */
	cp	80	/* pm. indicator ? */
	scf
	jr	z,TIM40	/* Go if yes, C => pm. */
	or	a	/* Else end of line ? */
	exx
	jr	z,SETIME	/* Set new time if yes. */
	.db	0x3E	/* Else give error. */
TIM70:
	pop	af
BADTIM:
	ld	b,E_ITIME
	jr	TIM60	/* Print error & re-prompt. */

TIM40:
	push	af
	inc	hl
	call	GETCH
	jr	nz,TIM70
	pop	af
	exx
	ld	b,0xC
	ld	a,h
	jr	c,TIM50
	cp	b
	jr	z,TIM45
	jr	nc,BADTIM
	.db	0xD2
TIM45:
	ld	h,0x0
	jr	SETIME

TIM50:
	or	a	/* Hour=0 pm is invalid. */
	jr	z,BADTIM
	cp	b	/* Convert to 24 hour hours. */
	jr	nc,TIM55	/* (no change if >12) */
	add	a,b
TIM55:
	ld	h,a	/* H=new hours. */
SETIME:
	ld	c,_STIME
	call	BDOS	/* Attempt to set the new time. */
	and	E_ITIME	/* 0 => OK, else .ITIME => invalid time. */
	ret	z	/* Return if no error. */
	ld	b,a	/* B=error code. */
TIM60:
	ld	de,ENVNAME	/* Get message into BUFF2. */
	ld	c,_EXPLAIN
	call	BDOS
	push	de	/* Save message ptr. */
	call	LPRINT	/* New line & '***'. */
	ld	a,0xD
	call	DMESS
	pop	de
	call	PRTSTR	/* Print actual message. */
	ld	a,0xE	/* Followed by message after error. */
	call	DMESSCR
	jp	NEWTIM	/* Prompt & input for another date. */

/* The VER command simply prints the version number. */
IY_VER:
	and	(hl)
	ld	a,E_INP	/* Error if any parameters. */
	ret	nz
	ld	de,VI_TITLE	/* What the system that runs says of */
	call	DMSCR	/* itself: the MSX generation from */
	call	LPRINT	/* MSXVER (002Dh) of the BIOS ROM, */
	ld	de,VI_HW	/* the CPU from GETCPU on a turbo R */
	call	DMSCR	/* (a Z80 on the others), the kernel */
	ld	de,VI_MSX	/* and the MSX-DOS API it offers from */
	call	PRTSTR	/* _DOSVER, and this program's version */
	ld	a,(MSXVER)	/* from its build.  (The BIOS has no */
	ld	de,VI_GENS	/* version of its own: MSXVER is the */
	call	VI_NTH	/* generation, not that.) */
	call	DMSCR
	ld	de,VI_CPU
	call	PRTSTR
	ld	a,(MSXVER)
	cp	3
	ld	a,0x44	/* 'Z80' */
	jr	c,VI_CPU1
	ld	ix,0x183	/* GETCPU: 'Z80', 'R800-ROM', */
	call	CALLSLOT	/* 'R800-RAM' (messages #44+n). */
	ld	a,e
	add	a,0x44
VI_CPU1:
	call	DMESSCR
	call	LPRINT
	ld	de,VI_OS
	call	DMSCR
	ld	b,0x5A	/* With the magic numbers, the kernel */
	ld	hl,0x1234	/* of this system says IXh = 1 and its */
	ld	de,0xABCD	/* version in IXl, IYh and IYl; B.C is */
	ld	ix,0	/* the version of the MSX-DOS API. */
	ld	c,_DOSVER
	call	BDOS
	push	bc
	push	ix
	push	iy
	ld	iy,REDIRST	/* Restore the variables base. */
	ld	de,VI_KER
	call	PRTSTR
	pop	hl	/* HL := IY */
	pop	de	/* DE := IX */
	ld	a,d
	dec	a
	jr	nz,VI_KER_NA
	ld	a,e
	call	VI_DEC
	ld	a,46	/* '.' */
	call	PRCHAR
	ld	a,h
	call	VI_DEC
	ld	a,l
	or	a
	jr	z,VI_KER_END
	ld	a,46
	call	PRCHAR
	ld	a,l
	call	VI_DEC
VI_KER_END:
	call	LPRINT
	jr	VI_API
VI_KER_NA:
	ld	de,VI_NA
	call	DMSCR
VI_API:
	ld	de,VI_DOSAPI
	call	PRTSTR
	pop	bc
	ld	a,b
	call	VI_DEC
	ld	a,46
	call	PRCHAR
	ld	a,c	/* The minor number, two BCD digits. */
	rrca
	rrca
	rrca
	rrca
	and	0xF
	add	a,48
	call	PRCHAR
	ld	a,c
	and	0xF
	add	a,48
	call	PRCHAR
	call	LPRINT
	ld	de,VI_SHELL
	call	PRTSTR
	ld	de,VERNUM_S
	call	DMSCR
	call	LPRINT
	ld	a,0x57	/* 'TYPE COMMAND.COM for more details'. */
	call	DMESSCR
	jp	LPRINT

/* DE := the string number A of the list at DE (the last one when A is
 * past it). */
VI_NTH:
	cp	VI_NGENS
	jr	c,VI_NTH_LOOP
	ld	a,VI_NGENS
VI_NTH_LOOP:
	or	a
	ret	z
	ex	af,af
VI_NTH_SKIP:
	ld	a,(de)
	inc	de
	or	a
	jr	nz,VI_NTH_SKIP
	ex	af,af
	dec	a
	jr	VI_NTH_LOOP

/* A in decimal, without leading zeros. */
VI_DEC:
	push	bc
	push	de
	ld	e,0	/* E := a digit was printed */
	ld	b,100
	call	VI_DIGIT
	ld	b,10
	call	VI_DIGIT
	add	a,48
	call	PRCHAR
	pop	de
	pop	bc
	ret
VI_DIGIT:
	ld	d,47
VI_DIGIT_SUB:
	inc	d
	sub	b
	jr	nc,VI_DIGIT_SUB
	add	a,b
	push	af
	ld	a,d
	cp	48
	jr	nz,VI_DIGIT_PUT
	bit	0,e
	jr	z,VI_DIGIT_END
VI_DIGIT_PUT:
	set	0,e
	call	PRCHAR
VI_DIGIT_END:
	pop	af
	ret

VI_TITLE:
	.ascii	"MSX-DOS System Information"
	.db	0
VI_HW:
	.ascii	"Hardware:"
	.db	0
VI_MSX:
	.ascii	"  MSX    : "
	.db	0
VI_CPU:
	.ascii	"  CPU    : "
	.db	0
VI_NA:
	.ascii	"Not available"
	.db	0
VI_OS:
	.ascii	"Operating System:"
	.db	0
VI_KER:
	.ascii	"  Kernel : "
	.db	0
VI_DOSAPI:
	.ascii	"  DOS API: MSX-DOS "
	.db	0
VI_SHELL:
	.ascii	"  Shell  : "
	.db	0
VI_NGENS = 4	/* MSXVER 0 to 3, then "Unknown" */
VI_GENS:
	.ascii	"MSX1"
	.db	0
	.ascii	"MSX2"
	.db	0
	.ascii	"MSX2+"
	.db	0
	.ascii	"MSX turboR"
	.db	0
	.ascii	"Unknown"
	.db	0

/* Read the byte at address (HL) from the master disk ROM (entry */
/* _RDSLT) or from the slot given in A (entry RDSLOT), with the RDSLT BIOS */
/* routine. As in CALLSLOT, the stack is moved to page 3 around the */
/* inter-slot call. */
/* On exit, A = the byte read; HL is preserved. */
_RDSLT:
	ld	a,(0xF348)	/* A = slot of the master DiskROM. */
RDSLOT:
	ex	de,hl
	push	de	/* Save the address to read. */
	ld	hl,0x0	/* Switch to a stack in page 3, */
	add	hl,sp	/* saving the current one. */
	ld	sp,0xF51F
	push	hl
	ex	de,hl	/* HL = address to read. */
	call	RDSLT
	pop	hl	/* Restore the original stack */
	ld	sp,hl	/* and the address in HL. */
	pop	hl
	ret

VERNUM_S:
	.ascii	COMMAND_VERSION
	.db	0

/* This  is  the  VERIFY  command   routine.   It   simply   sets   disk */
/* verify-after-write ON or OFF. */
IY_VERIFY:
	and	(hl)
	jr	nz,SETVFY	/* Go & set verify if parameters given. */
	ld	c,_GETVFY	/* Else get & print verify state. */
	call	BDOS
	ld	hl,OFFWORD_S+1	/* Assume disabled. */
	inc	b
	dec	b	/* 0 => disabled, else enabled. */
	jr	z,GOTVFY
	ld	hl,ONWORD_S+1
GOTVFY:
	ld	a,0x28	/* Print 'VERIFY='. */
	call	DMESS
	ex	de,hl	/* DE -> ON/OFF string. */
	jp	DMSCR	/* Print verify state. */

SETVFY:
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0xFF	/* NZ => ON. */
	call	COMPARE
	jr	nc,VFY10
	inc	b	/* Ready for OFF check. */
	inc	c	/* 0 => OFF. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if not ON or OFF. */
	ret	c
VFY10:
	inc	de	/* Skip DE past the matched word. */
	djnz	VFY10
	inc	de
	ex	de,hl
	ld	a,(hl)	/* A separator and nothing else may */
	call	SEP_Q	/* follow it. */
	ld	a,E_IPARM
	ret	nz
	call	GETCH
	ld	a,E_INP
	ret	nz
	ld	e,c	/* Set the new verify state. */
	ld	c,_VERIFY
	jp	BDOS

/* The DSKCHK command (new in 2.40) displays or sets the disk check */
/* state, using the DSKCHK function that MSX-DOS 2 always had but COMMAND */
/* 2.31 never exposed. The code mirrors VERIFY, except that for the DSKCHK */
/* function B=0 means checking enabled. */
IY_DSKCHK:
	and	(hl)	/* Go & set the state if parameters. */
	jr	nz,DSK20
	ld	c,_DSKCHK	/* Else get the current state: */
	xor	a	/* B = 0 => checking is on. */
	call	BDOS
	ld	hl,ONWORD_S+1	/* Assume enabled. */
	inc	b
	dec	b
	jr	z,DSK10
	ld	hl,OFFWORD_S+1
DSK10:
	ld	a,0x47	/* Print 'DiskCheck is ' and the */
	call	DMESS	/* state. */
	ex	de,hl
	jp	DMSCR

DSK20:
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0x0	/* 0 => ON. */
	call	COMPARE
	jr	nc,DSK30
	inc	b	/* Ready for OFF check. */
	dec	c	/* FF => OFF. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if neither. */
	ret	c
DSK30:
	inc	de	/* Skip DE past the matched word. */
	djnz	DSK30
	inc	de
	ex	de,hl
	ld	a,(hl)	/* A separator and nothing else may */
	call	SEP_Q	/* follow it. */
	ld	a,E_IPARM
	ret	nz
	call	GETCH
	ld	a,E_INP
	ret	nz
	ld	b,c	/* Set the new state. */
	ld	a,0x1	/* A = 1 => set. */
	ld	c,_DSKCHK
	jp	BDOS

/* The SHELLRAM command (new in 3.0): SHELLRAM [ON|OFF]. */
/* COMMAND normally allocates one 16K mapper segment and keeps the */
/* command history, the alias list and the variable swap stack in it (see */
/* command.inc). SHELLRAM OFF gives that segment back to the system, for users */
/* who need every mapper segment they can get for some other program: */
/* history, aliases and %_SHELL% stop working and the TPA shrinks by the */
/* size of the variable region, whose save slot moves below the resident */
/* code, as in COMMAND 2.31. SHELLRAM ON (the default state, unless no free */
/* segment was left at boot) re-enables everything, with an empty history */
/* and alias list unless a marked segment could be re-adopted. With no */
/* arguments the current state is displayed. */
/* SHELLRAM OFF is refused in a nested shell when outer shells share */
/* the segment: their saved variable images live on its swap stack and */
/* would be lost. (The stack pointer sits at its top, BFFFh, only when no */
/* image is stored, which is exactly the safe case.) */
/* With the /T (temporary) option the state is changed but not */
/* recorded in the environment item, so the next start_cmd of the interpreter */
/* goes back to whatever the item says. */
IY_SHELLRAM:
	and	(hl)
	jr	nz,SHR20
	ld	a,(SHRAMFL)	/* No arguments: display the state. */
	or	a
	ld	hl,ONWORD_S+1
	jr	z,SHR10
	ld	hl,OFFWORD_S+1
SHR10:
	ld	a,0x53	/* Print 'Shell RAM is ' and */
	call	DMESS	/* the state. */
	ex	de,hl
	jp	DMSCR

SHR20:
	call	ONOFF	/* C = 0 for ON, FF for OFF; B = FF */
	ret	nz	/* when /T was given. */
	push	bc	/* Keep the /T flag for SHRENV. */
	ld	a,(SHRAMFL)	/* Already in the requested state ? */
	or	a	/* Then there is nothing to do. */
	jr	z,SHR40	/* (SHRAMFL is 0/1, C is 0/FF: */
	ld	a,0xFF	/* normalise before comparing.) */
SHR40:
	cp	c
	jr	z,SHRENV	/* (Still record the state: a SET */
/* may have left the item saying */
/* otherwise.) */
	inc	c	/* C was FF => switch OFF. */
	jr	z,SHR50
	call	FINDSEG	/* Switch ON: re-adopt the marked */
	jr	nc,SHR45	/* segment, or allocate and */
	pop	bc	/* initialise a fresh one; 'Not */
	ld	a,E_NORAM	/* enough memory' if none is */
	ret	/* free. */
SHR45:
	xor	a
	ld	(SHRAMFL),a
	call	SETSHR	/* Sync the stub and the ceiling. */
	jr	SHRENV	/* Record the state. */

SHR50:
	call	SETPG2	/* Switch OFF: refused when saved */
	ld	hl,(VAREND+0x8000)	/* variable images of outer */
	call	RSTPG2	/* shells are on the swap stack. */
	ld	de,0xBFFF
	or	a
	sbc	hl,de
	jr	z,SHR60
	pop	bc
	ld	a,0x54	/* 'Cannot be changed from a */
	call	DMESSCR	/* nested shell'. */
	xor	a
	ret

SHR60:
	ld	a,(MAPPAGE)	/* Give the segment back and forget */
	call	FRE_SEG	/* it (RTYCNT = 0: nothing left */
	xor	a	/* to re-adopt). */
	ld	(RTYCNT),a
	inc	a
	ld	(SHRAMFL),a
	call	SETSHR	/* Sync the stub and the ceiling. */
/* fall through into SHRENV */

/* Record the current state in the 'SHELLRAM' environment item, */
/* unless /T was given (B = FF on the stack). The item is read at */
/* startup, which is what makes the state survive a BASIC + CALL SYSTEM */
/* round trip (environment strings live in the kernel, not in the TPA). */
/* Any error is ignored. */
SHRENV:
	pop	bc
	inc	b	/* /T: leave the item alone. */
	jr	z,SHRE20
	ld	a,(SHRAMFL)
	or	a
	ld	de,ONWORD_S+1
	jr	z,SHRE10
	ld	de,OFFWORD_S+1
SHRE10:
	ld	hl,SHRAM_S
	ld	c,_SENV
	call	BDOS
SHRE20:
	xor	a
	ret

/* Parse the "ON|OFF [/T]" arguments of the state switching commands */
/* (SHELLRAM, YENSLASH) at (HL). On exit, Z with A = 0, C = 0 for ON or */
/* FF for OFF and B = FF when the /T (temporary) option was given, 0 if */
/* not; or NZ with the error in A: 'Invalid parameter' for a word that is */
/* neither, 'Invalid option' for an option other than /T, 'Too many */
/* parameters' for anything else. */
ONOFF:
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0x0	/* 0 => ON. */
	call	COMPARE
	jr	nc,ONO10
	inc	b	/* Ready for OFF check. */
	dec	c	/* FF => OFF. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if neither. */
	ret	c
ONO10:
	inc	de	/* Skip DE past the matched word. */
	djnz	ONO10
	inc	de
	ex	de,hl
	ld	b,0x0	/* No /T so far. */
	ld	a,(hl)	/* The option may follow the word */
	cp	47	/* directly... */
	jr	z,ONO20
	call	SEP_Q	/* ...else a separator must, and */
	ld	a,E_IPARM	/* then the option or nothing. */
	ret	nz
	call	GETCH
	ret	z
	cp	47
	ld	a,E_INP
	ret	nz
ONO20:
	inc	hl
	ld	a,(hl)
	call	MKUPPER
	cp	84	/* Only /T exists. */
	ld	a,E_IOPT
	ret	nz
	inc	hl
	dec	b	/* B = FF: temporary. */
	call	GETCH	/* Nothing may follow it. */
	ld	a,E_INP
	ret	nz
	xor	a
	ret

/* Report that a feature is unavailable because the mapper segment */
/* has been given back: print 'Shell RAM is off' and return no */
/* error. */
SHROFF:
	ld	a,0x53
	call	DMESS
	ld	de,OFFWORD_S+1
	call	DMSCR
	xor	a
	ret

/* The YENSLASH command (new in 3.0): YENSLASH [ON|OFF]. */
/* On Japanese (and Korean) computers character 92 of the ROM */
/* character set is the yen (won) sign, so paths are displayed with that */
/* sign as the directory separator. YENSLASH ON redefines the character */
/* as a regular backslash in the VRAM pattern generator table, in SCREEN */
/* 0 (40 and 80 columns) and SCREEN 1; YENSLASH OFF puts the ROM glyph */
/* back. With no arguments the current state is displayed. */
/* The state lives in the YENFLAG variable: the command loop (SETYEN */
/* in io.mac) re-applies the redefinition before every prompt while the */
/* flag is set, since any screen initialisation (MODE, a transient */
/* program) restores the ROM character set. The flag is recorded in the */
/* YENSLASH environment item, which ON creates with the value ON and OFF */
/* removes, purely for persistence: the item lives in the kernel, so it */
/* survives a BASIC + CALL SYSTEM round trip, and GETYEN loads the flag */
/* from it when the interpreter starts. Changing the item with SET has no */
/* effect until then. With the /T (temporary) option the state is changed */
/* but the item is left alone. Nothing is visible while the Kanji driver */
/* is installed (it draws the characters itself, on a bitmap screen; see */
/* SETYEN). */
IY_YENSLASH:
	and	(hl)
	jr	nz,YEN20
	ld	a,(YENFLAG)	/* No arguments: display the state. */
	or	a
	ld	hl,ONWORD_S+1
	jr	nz,YEN10
	ld	hl,OFFWORD_S+1
YEN10:
	ld	a,0x86	/* Print 'Backslash instead of yen sign */
	call	DMESS	/* is ' and the state. */
	ex	de,hl
	jp	DMSCR

YEN20:
	call	ONOFF	/* C = 0 for ON, FF for OFF; B = FF */
	ret	nz	/* when /T was given. */
	ld	a,c	/* A = FF for ON, 0 for OFF: the */
	cpl	/* value YENFLAG gets. */
	ld	c,a
	inc	b	/* /T: leave the item alone. */
	jr	z,YEN50
	ld	de,ON_S	/* ON: create the item with the value */
	or	a	/* 'ON'; OFF: remove it (a null */
	jr	nz,YEN40	/* value deletes an item). */
	ld	de,CMDTEND
YEN40:
	push	bc
	ld	hl,YENSL_S
	ld	c,_SENV
	call	BDOS
	pop	bc
	ret	nz	/* 'Not enough memory' and the like. */
YEN50:
	ld	a,c	/* Record the state in the flag and */
	ld	(YENFLAG),a	/* redefine the character now */
	call	YENPAT	/* (nonzero => the backslash, 0 => */
	xor	a	/* the ROM glyph). */
	ret

/* The LOCK command (new in 3.0): LOCK [d: [ON|OFF]]. */
/* Locks or unlocks a drive with the _LOCK function: while a drive */
/* is locked msxdos never checks its media change status (the inserted */
/* media is assumed to never change), which speeds up access to removable */
/* devices used as fixed storage. Any aborted disk error unlocks the */
/* drive again. */
/* With no arguments the locked drives are listed; with only a */
/* drive letter, the lock state of that drive is shown. */
IY_LOCK:
	and	(hl)
	jr	nz,LCK20
	ld	d,0x0	/* No arguments: list the locked */
	ld	e,d	/* drives. D counts them, E is */
LCK10:
	push	de	/* the drive number (0 = A:). */
	call	GETLCK
	pop	de
	jr	z,LCK15	/* Not locked (or not lockable). */
	inc	d	/* Locked: count it and print */
	ld	a,e	/* 'X: '. */
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	SPACE
LCK15:
	inc	e
	ld	a,e
	cp	0x8
	jr	c,LCK10
	ld	a,d	/* End the list, or say that no */
	or	a	/* drive is locked at all. */
	jp	nz,LPRINT
	ld	a,0x63
	jp	DMESSCR

LCK20:
	call	PARSDR	/* Parse 'd:' into D (1 = A:). */
	ret	nz
	ld	a,d
	cp	0x8+1	/* Only drives A: to H: exist. */
	ld	a,E_IDRV
	ret	nc
	call	GETCH	/* Anything after the drive ? */
	jr	nz,LCK30
	dec	d	/* No: show the drive's lock state */
	ld	e,d	/* as 'X: is (not) locked'. */
	push	de
	call	GETLCK
	pop	de
	ld	b,0x64
	jr	nz,LCK25
	ld	b,0x65
LCK25:
	ld	a,e
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	SPACE
	ld	a,b
	jp	DMESSCR

LCK30:
	push	de	/* Save the drive (in D). */
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0xFF	/* FF => lock. */
	call	COMPARE
	jr	nc,LCK40
	inc	b	/* Ready for OFF check. */
	inc	c	/* 0 => unlock. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if neither. */
	jr	c,LCKERR
LCK40:
	inc	de	/* Skip DE past the matched word. */
	djnz	LCK40
	inc	de
	ex	de,hl
	ld	a,(hl)	/* A separator and nothing else may */
	call	SEP_Q	/* follow it. */
	ld	a,E_IPARM
	jr	nz,LCKERR
	call	GETCH
	ld	a,E_INP
	jr	nz,LCKERR
	pop	de	/* D = drive again. */
	dec	d
	ld	e,d	/* E = drive, 0 = A:. */
	ld	b,c	/* B = FF => lock, 0 => unlock. */
	ld	a,0x1	/* Set the new lock state. */
	ld	c,_LOCK
	jp	BDOS

LCKERR:
	pop	de	/* Drop the saved drive and return */
	or	a	/* the error code in A with NZ. */
	ret

/* Get the lock state of drive E (0 = A:). */
/* On exit,  NZ => the drive is locked. Errors (the drive is not mapped or */
/* not accessible) count as not locked. */
GETLCK:
	xor	a
	ld	b,a	/* Preset 'not locked' for the */
	ld	c,_LOCK	/* error case. */
	call	BDOS
	or	a
	ld	a,b
	jr	z,GLK10
	xor	a	/* Error => not locked. */
GLK10:
	or	a	/* NZ => locked. */
	ret

/* The MAPDRV command (new as an internal command in 3.0; it has */
/* existed as the MAPDRV.COM tool since msxdos 2.0): */

/* MAPDRV [/L] d: partition|d|u|s [device] [slot[-sub][:seg]] */
/* MAPDRV d: [/]filename [/RO] */
/* MAPDRV /F filename: the lines of the file, each one as typed after */
/* MAPDRV; blank ones and those that start with ; are skipped. It stops at */
/* the first error, after showing its line. */

/* Maps a drive to a partition of a device of a msxdos driver, or */
/* mounts a disk image file on a drive. 'd' reverts the drive to its */
/* boot time mapping and 'u' unmaps it (further arguments are ignored); */
/* 's' attaches the drive to the device without a partition, so that a */
/* suitable one is searched on each access. Partition 0 maps the drive */
/* directly to the device; when the first extended partition of the */
/* primary partition table is K, partitions K and above mean the */
/* extended partitions K-1, K-2..., otherwise they are primary ones. */
/* When the slot (0 = the master disk ROM slot) is omitted, the driver */
/* currently controlling the drive is kept; when the device is omitted */
/* or 0, the device the drive is mapped to is kept (both require the */
/* drive to be on a msxdos driver). The segment (default FFh = ROM) is */
/* only meaningful for RAM loaded drivers. /L locks the drive after a */
/* successful partition mapping. A file name starting with a digit must */
/* be prefixed with '/' to distinguish it from a partition number, and */
/* /RO mounts the file in read only mode. */
/* The work variables live in the ENVNAME scratch area, laid out */
/* exactly like the tool's block so that _GPART and _MAPDRV get the */
/* same structures: +0 drive, +1 primary, +2 extended, +3 slot, */
/* +4 segment, +5 device, +6 LUN (always 0), +7-10 start_cmd sector (the */
/* 8 bytes from +3 up are the _MAPDRV B=2 mapping table), +11 */
/* partition, +12 skip-partition flag, +13 /L (or /RO) flag. The GDLI/ */
/* GDRVR calls use ENVDATA as their buffer, and a mounted file's FIB is */
/* built in XBUF1. */

/* PT_EXT = 0x5: in the headers */
PT_EXTL = 0xF	/* (CHS and LBA variants.) */

IY_MAPDRV:
	and	(hl)
	ld	a,E_NOPAR
	ret	z
	xor	a	/* Initialise the work variables: */
	ld	(ENVNAME+6),a	/* LUN, */
	ld	(ENVNAME+11),a	/* partition, */
	ld	(ENVNAME+12),a	/* skip-partition flag, */
	ld	(ENVNAME+13),a	/* /L flag. */
	ld	a,0xFF
	ld	(ENVNAME+3),a	/* Slot: FF = not specified. */
	ld	(ENVNAME+4),a	/* Segment: FF = ROM driver. */
	ld	a,(hl)	/* /L before the drive ? */
	cp	47
	jr	nz,MDR10
	inc	hl
	ld	a,(hl)
	or	0x20
	cp	102
	jp	z,MDRLST
	cp	108
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)	/* A separator must follow it. */
	call	SEP_Q
	ld	a,E_IPARM
	ret	nz
	ld	a,0xFF
	ld	(ENVNAME+13),a
	call	GETCH
	ld	a,E_NOPAR
	ret	z
MDR10:
	call	PARSDR	/* Parse 'd:' into D (1 = A:). */
	ret	nz
	ld	a,d
	cp	0x8+1	/* Only drives A: to H: exist. */
	ld	a,E_IDRV
	ret	nc
	dec	d
	ld	a,d
	ld	(ENVNAME+0),a	/* The drive, counted from 0. */
	call	GETCH
	ld	a,E_NOPAR
	ret	z
	ld	a,(hl)	/* A leading '/' forces the rest to */
	cp	47	/* be taken as a file name. */
	jr	nz,MDR20
	inc	hl
	jp	MDRFIL
MDR20:
	push	hl	/* A number is a partition, when a */
	call	GET8	/* separator follows it (else it */
	jr	nz,MDR30	/* is a file name like 2GAMES.DSK). */
	ld	a,(hl)
	call	SEP_Q
	jr	nz,MDR30
	pop	af	/* Drop the saved pointer. */
	ld	a,e
	ld	(ENVNAME+11),a	/* The partition number. */
	jr	MDRDEV
MDR30:
	pop	hl	/* Not a partition: 'd', 'u', 's' */
	inc	hl	/* (one letter and a separator) */
	ld	a,(hl)	/* or a file name. */
	dec	hl
	call	SEP_Q
	jp	nz,MDRFIL
	ld	a,(hl)
	or	0x20
	cp	117
	ld	b,0x0	/* B = 0: unmap the drive. */
	jr	z,MDRDU
	cp	100
	ld	b,0x1	/* B = 1: boot time mapping. */
	jr	z,MDRDU
	cp	115
	jp	nz,MDRFIL
	ld	a,0xFF	/* 's': attach to the device with */
	ld	(ENVNAME+12),a	/* no partition assigned. */
	inc	hl
	jr	MDRDEV

MDRDU:
	ld	a,(ENVNAME+0)	/* Unmap / map to the default; */
	ld	c,_MAPDRV	/* any further arguments are */
	jp	BDOS	/* ignored, as in the tool. */

MDRDEV:
	call	GETCH	/* Optional device number. */
	jr	z,MDMAP
	call	GET8
	ret	nz
	ld	a,e
	ld	(ENVNAME+5),a
	call	GETCH	/* Optional slot[-subslot][:segment] */
	jr	z,MDMAP	/* (see PARSLT further down). */
	call	PARSLT
	ret	nz
	ld	a,d	/* The driver slot... */
	ld	(ENVNAME+3),a
	ld	a,e	/* ...and segment (FFh when not */
	ld	(ENVNAME+4),a	/* given: a driver in ROM). */
	call	GETCH	/* Nothing else may follow. */
	ld	a,E_INP
	ret	nz
/* fall through into MDMAP */

/* Map to a partition and device. First resolve the current */
/* mapping when no slot was specified, as the tool does. */
MDMAP:
	ld	a,(ENVNAME+3)
	inc	a	/* FF => no slot was given. */
	jr	nz,MDM20
	ld	a,(ENVNAME+0)	/* Get the current mapping of the */
	ld	hl,ENVDATA	/* drive. */
	ld	c,_GDLI
	call	BDOS
	or	a
	ret	nz
	ld	a,(ENVDATA)	/* It must be mapped to a block */
	cp	0x1	/* device. */
	ld	a,E_IDRV
	ret	nz
	ld	a,(ENVNAME+5)	/* Device not given or 0: keep the */
	or	a	/* one the drive is mapped to. */
	jr	nz,MDM10
	ld	a,(ENVDATA+4)
	ld	(ENVNAME+5),a
MDM10:
	ld	hl,ENVDATA+1	/* Get the information of the */
	ld	d,(hl)	/* driver controlling the drive */
	inc	hl	/* (D = slot, E = segment). */
	ld	e,(hl)
	xor	a
	ld	hl,ENVDATA
	ld	c,_GDRVR
	call	BDOS
	or	a
	ret	nz
	ld	a,(ENVDATA+4)	/* It must be a msxdos driver. */
	and	0x1
	ld	a,E_IDRVR
	ret	z
	ld	a,(ENVDATA)	/* Keep its slot and segment. */
	ld	(ENVNAME+3),a
	ld	a,(ENVDATA+1)
	ld	(ENVNAME+4),a
MDM20:
	ld	a,(ENVNAME+12)	/* 's': mapping sector FFFFFFFFh */
	or	a	/* attaches the drive to the */
	jr	z,MDM30	/* device with no partition */
	ld	hl,0xFFFF	/* assigned. */
	ld	de,0xFFFF
	jp	MDM60
MDM30:
	ld	a,(ENVNAME+11)	/* Adjust the partition number N: */
	or	a	/* 0 = direct mapping (sector 0), */
	jr	z,MDM55
	ld	b,0x0	/* if the first extended primary */
MDM32:
	inc	b	/* partition is K, N >= K means */
	ld	a,b	/* extended K-(N-K+1), else N is */
	cp	0x5	/* a primary partition. Only */
	jr	nc,MDM40	/* primaries 1 to N need to be */
	dec	a	/* examined. */
	ld	hl,ENVNAME+11
	cp	(hl)
	jr	nc,MDM40
	push	bc
	ld	ix,ENVNAME
	ld	a,(ix+3)
	ld	h,b
	ld	b,(ix+4)
	ld	d,(ix+5)
	ld	e,0x0
	ld	l,0x0
	ld	c,_GPART
	call	BDOS
	pop	de	/* D = the primary partition. */
	cp	E_IPART	/* An empty one is skipped, */
	jr	z,MDM35	/* other errors are fatal. */
	or	a
	ret	nz
	ld	a,b	/* B = the partition type. */
	cp	PT_EXT
	jr	z,MDM45
	cp	PT_EXTL
	jr	z,MDM45
MDM35:
	ld	b,d
	jr	MDM32
MDM40:
	ld	a,(ENVNAME+11)	/* Primary partition, as given */
	cp	0x5	/* (5 on don't exist, and must */
	jr	c,MDM42	/* not reach _GPART as they are, */
	ld	a,0x5	/* since bit 7 has a meaning). */
MDM42:
	ld	(ENVNAME+1),a
	xor	a
	ld	(ENVNAME+2),a
	jr	MDM50
MDM45:
	ld	a,d	/* Extended partition K-(N-K+1). */
	ld	(ENVNAME+1),a
	ld	a,(ENVNAME+11)
	sub	d
	inc	a
	ld	(ENVNAME+2),a
MDM50:
	ld	ix,ENVNAME	/* Get the partition's starting */
	ld	a,(ix+3)	/* sector. */
	ld	b,(ix+4)
	ld	d,(ix+5)
	ld	e,0x0
	ld	h,(ix+1)
	ld	l,(ix+2)
	ld	c,_GPART
	call	BDOS
	or	a
	ret	nz
	jr	MDM60	/* DE:HL = the starting sector. */
MDM55:
	ld	hl,0x0
	ld	de,0x0
MDM60:
	ld	(ENVNAME+7),de	/* Store the sector and do the */
	ld	(ENVNAME+9),hl	/* mapping with the 8 byte table */
	ld	a,(ENVNAME+0)	/* at ENVNAME+3 (slot, segment, */
	ld	b,0x2	/* device, LUN, sector). */
	ld	hl,ENVNAME+3
	ld	c,_MAPDRV
	call	BDOS
	or	a
	ret	nz
	ld	a,(ENVNAME+13)	/* /L: lock the drive now that it */
	or	a	/* is mapped. */
	ret	z
	ld	a,(ENVNAME+0)
	ld	e,a
	ld	a,0x1
	ld	b,0xFF
	ld	c,_LOCK
	jp	BDOS

/* /F: the file is read whole to WORKBUF, and each line goes through */
/* IY_MAPDRV, which uses only ENVNAME, ENVDATA and XBUF1. */
MDRLST:
	inc	hl
	ld	a,(hl)	/* A separator must follow it. */
	call	SEP_Q
	ld	a,E_IPARM
	ret	nz
	call	GETCH
	ld	a,E_NOPAR
	ret	z
	ld	de,ENVDATA
MDL10:
	ld	a,(hl)	/* The name of the file, and nothing */
	cp	32+1	/* after it. */
	jr	c,MDL20
	ld	(de),a
	inc	hl
	inc	de
	jr	MDL10
MDL20:
	xor	a
	ld	(de),a
	call	GETCH
	ld	a,E_INP
	ret	nz
	ld	de,ENVDATA
	ld	a,1	/* Read only. */
	ld	c,_OPEN
	call	BDOS
	or	a
	ret	nz
	push	bc
	ld	hl,(EXITADDR)
	ld	de,WORKBUF
	sbc	hl,de	/* (NC) */
	dec	hl	/* One byte for the end mark. */
	ld	c,_READ
	call	BDOS
	pop	bc
	push	af
	push	hl
	ld	c,_CLOSE
	call	BDOS
	pop	hl
	pop	af
	cp	E_EOF	/* An empty file has no lines. */
	jr	z,MDL25
	or	a
	ret	nz
	ld	de,WORKBUF
	add	hl,de
	ld	(hl),0
	ex	de,hl	/* HL -> the first line. */
MDL30:
	ld	a,(hl)	/* The start of the next line. */
	or	a
	ret	z
	cp	0x1A
	jr	z,MDL25
	cp	32+1
	jr	nc,MDL40
	inc	hl
	jr	MDL30
MDL25:
	xor	a
	ret
MDL40:
	ld	d,h	/* DE -> the line, HL -> its end, */
	ld	e,l	/* which becomes a null. */
MDL50:
	inc	hl
	ld	a,(hl)
	cp	9
	jr	z,MDL50
	cp	32
	jr	nc,MDL50
	ld	(hl),0
	cp	13
	jr	z,MDL55
	cp	10
	jr	nz,MDL60	/* The last line: stay at its null. */
MDL55:
	inc	hl
MDL60:
	ld	a,(de)
	cp	59	/* ;: a comment. */
	jr	z,MDL30
	push	hl
	push	de
	ex	de,hl
	cp	47	/* No /F inside the file. */
	jr	nz,MDL70
	inc	hl
	ld	a,(hl)
	dec	hl
	or	0x20
	cp	102
	ld	a,E_IPARM
	jr	z,MDL80
MDL70:
	ld	a,0xFF
	call	IY_MAPDRV
MDL80:
	pop	de
	pop	hl
	or	a
	jr	z,MDL30
	push	af	/* The line with the error. */
	call	PRTSTR
	call	LPRINT
	pop	af
	or	a
	ret

/* Mount a file: copy the file spec to ENVDATA, take an optional */
/* /RO, locate the file and map it with _MAPDRV B=3. */
MDRFIL:
	ld	de,ENVDATA
MDF10:
	ld	a,(hl)	/* Copy up to a space, a control */
	cp	32+1	/* character, the end of the line */
	jr	c,MDF20	/* or a '/' (which may start_cmd the */
	cp	47	/* /RO option; file names cannot */
	jr	z,MDF20	/* contain slashes). */
	ld	(de),a
	inc	hl
	inc	de
	jr	MDF10
MDF20:
	xor	a
	ld	(de),a
	ld	(ENVNAME+13),a	/* No /RO so far. */
	call	GETCH
	jr	z,MDF40
	cp	47	/* Only /RO may follow. */
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)
	or	0x20
	cp	114
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)
	or	0x20
	cp	111
	ld	a,E_IPARM
	ret	nz
	inc	hl
	call	GETCH
	ld	a,E_INP
	ret	nz
	ld	a,0x1
	ld	(ENVNAME+13),a
MDF40:
	xor	a	/* Locate the file; directories, */
	ld	b,22	/* hidden and system files are */
	ld	de,ENVDATA	/* included, as in the tool. */
	ld	ix,XBUF1
	ld	c,_FFIRST
	call	BDOS
	or	a
	ret	nz
	ld	a,(ENVNAME+13)	/* D = 1 => mount read only. */
	ld	d,a
	ld	a,(ENVNAME+0)
	ld	b,0x3	/* Mount the file whose FIB is at */
	ld	hl,XBUF1	/* XBUF1 on the drive. */
	ld	c,_MAPDRV
	jp	BDOS

/* The DRIVERS command (new as an internal command in 3.0; it has */
/* existed as the DRIVERS.COM tool since msxdos 2.0): lists the disk */
/* drivers present in the system, one _GDRVR index at a time until the */
/* first error. For each driver: its description (see PRDRV below) and */
/* the drives assigned to it at boot time. */
IY_DRIVERS:
	and	(hl)	/* No parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	b,0x1	/* Driver index, counted from 1. */
DLS10:
	push	bc
	ld	a,b
	ld	hl,ENVDATA
	ld	c,_GDRVR
	call	BDOS
	pop	bc
	or	a
	jr	nz,DLS90	/* First error: end of the list. */
	push	bc
	ld	ix,ENVDATA
	call	PRDRV
	ld	a,(ENVDATA+2)	/* Number of drives assigned at */
	or	a	/* boot time. */
	jr	nz,DLS20
	ld	a,0x68	/* None at all. */
	call	DMESSCR
	jr	DLS40
DLS20:
	ld	a,0x69	/* 'Drives assigned at boot */
	call	DMESS	/* time: n'... */
	ld	a,(ENVDATA+2)
	add	a,48
	call	PRCHAR
	ld	a,44
	call	PRCHAR
	call	SPACE
	ld	a,(ENVDATA+2)
	cp	0x1	/* ...then 'X:' for a single */
	jr	nz,DLS30	/* drive... */
	ld	a,(ENVDATA+3)
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	LPRINT
	jr	DLS40
DLS30:
	ld	a,0x6A	/* ...or 'from X: to Y:' */
	call	DMESS	/* ('X: ~ Y:' in Japanese). */
	ld	a,(ENVDATA+3)
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	ld	a,0x6B
	call	DMESS
	ld	a,(ENVDATA+2)
	ld	c,a
	ld	a,(ENVDATA+3)
	add	a,c
	dec	a
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	LPRINT
DLS40:
	call	LPRINT	/* A blank line between drivers. */
	pop	bc
	inc	b
	jp	DLS10
DLS90:
	xor	a	/* The first _GDRVR error just ends */
	ret	/* the listing. */

/* The DRVINFO command (new as an internal command in 3.0; it has */
/* existed as the DRVINFO.COM tool since msxdos 2.0): for every drive */
/* letter (A: to H:) that is assigned, displays what it is assigned to: */
/* the RAM disk, another drive (ghost drives), a mounted file (with its */
/* read only state), or a driver (see PRDRV) plus the device number */
/* (msxdos drivers) or the relative unit (legacy drivers). */
/* The _GDLI letter buffer lives at ENVDATA and the _GDRVR */
/* driver buffer at ENVDATA+64; as in the tool, the driver info is not */
/* requested again when the drive is on the same slot and segment as */
/* the previous one (the mounted file case invalidates that cache, */
/* since it reuses the letter buffer). */
IY_DRVINFO:
	and	(hl)	/* No parameters allowed. */
	ld	a,E_INP
	ret	nz
	ld	a,0xFF	/* Invalidate the driver cache. */
	ld	(ENVDATA+64),a
	ld	(ENVDATA+65),a
	ld	b,0x0	/* Drive, counted from 0. */
DIN10:
	push	bc
	ld	a,b
	ld	hl,ENVDATA
	ld	c,_GDLI
	call	BDOS
	pop	bc
	or	a
	ret	nz
	ld	a,(ENVDATA)	/* Unassigned drives are skipped */
	or	a	/* silently. */
	jp	z,DIN80
	push	bc
	ld	a,b	/* 'Drive X: is assigned to:' */
	add	a,65	/* (the letter waits in C while */
	ld	c,a	/* DMESS eats the registers). */
	ld	a,0x58
	call	DMESS
	ld	a,c
	call	PRCHAR
	ld	a,0x6C
	call	DMESSCR
	ld	a,(ENVDATA)
	cp	0x4	/* The RAM disk. */
	jr	nz,DIN20
	ld	a,0x6D
	call	DMESSCR
	jp	DIN70
DIN20:
	cp	0x5	/* A ghost drive. */
	jr	nz,DIN30
	ld	a,0x6E
	call	DMESS
	ld	a,(ENVDATA+1)
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	LPRINT
	jp	DIN70
DIN30:
	cp	0x3	/* A mounted file. */
	jr	nz,DIN40
	ld	a,0x6F	/* 'File <path> on drive X:' */
	call	DMESS	/* (' (read only)'). */
	ld	de,ENVDATA+4
	call	PRTSTR
	ld	a,0x70
	call	DMESS
	ld	a,(ENVDATA+1)
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	ld	a,(ENVDATA+2)	/* Bit 0 = mounted read only. */
	and	0x1
	jr	z,DIN35
	ld	a,0x71
	call	DMESS
DIN35:
	call	LPRINT
	ld	a,0xFF	/* The letter buffer was reused: */
	ld	(ENVDATA+64),a	/* invalidate the driver cache. */
	ld	(ENVDATA+65),a
	jr	DIN70
DIN40:
	ld	a,(ENVDATA+1)	/* A device or a relative unit: */
	ld	d,a	/* get the controlling driver's */
	ld	a,(ENVDATA+2)	/* information (D = slot, */
	ld	e,a	/* E = segment), unless it is */
	ld	a,(ENVDATA+64)	/* the same driver as for the */
	cp	d	/* previous drive. */
	jr	nz,DIN45
	ld	a,(ENVDATA+65)
	cp	e
	jr	z,DIN50
DIN45:
	xor	a
	ld	hl,ENVDATA+64
	ld	c,_GDRVR
	call	BDOS
	or	a
	jr	nz,DIN90
DIN50:
	ld	ix,ENVDATA+64
	call	PRDRV
	ld	a,(ENVDATA+64+4)	/* msxdos driver (bit 0): device */
	and	0x1	/* number; legacy: relative unit. */
	jr	z,DIN60
	ld	a,0x72	/* 'Device n' */
	call	DMESS
	ld	a,(ENVDATA+4)
	ld	l,a
	ld	h,0x0
	call	MEMNUM
	call	LPRINT
	jr	DIN70
DIN60:
	ld	a,0x73	/* 'Relative unit n' */
	call	DMESS
	ld	a,(ENVDATA+3)
	add	a,48
	call	PRCHAR
	call	LPRINT
DIN70:
	call	LPRINT	/* A blank line between drives. */
	pop	bc
DIN80:
	inc	b
	ld	a,b
	cp	0x8
	jp	c,DIN10
	xor	a
	ret

DIN90:
	ld	e,a	/* Error from _GDRVR: report it. */
	pop	bc
	ld	a,e
	or	a
	ret

/* The DEVINFO command (new as an internal command in 3.0; it */
/* has existed as the DEVINFO.COM tool since msxdos 2.0): */

/* DEVINFO slot[-subslot][:segment]|0 */

/* Displays the devices handled by the msxdos driver in the */
/* given slot, by calling its DEVICE_QUERY routine directly with */
/* _CDRVR (with the msxdos 3 awareness flag set in the slot byte). For */
/* every device number from 1 up that the driver recognises: the */
/* manufacturer, device and medium names and the serial number (each */
/* one only when the driver provides it), the device type, the */
/* capacity (for block devices with 512 byte sectors that are online */
/* and report their sector count) and the flags (removable or fixed, */
/* read only, floppy). */
/* Scratch layout: ENVNAME +0/+1 = driver slot/segment, +2 to */
/* +9 = the _CDRVR register block (F,A,B,C,D,E,L,H), +19 = the device */
/* number. The buffer that the DRIVER itself writes the query results */
/* to (strings are ASCIIZ; GET_PARAMS uses the first 12 bytes: type, */
/* sector size, sector count, flags at +7) must NOT be in page 1: */
/* while the driver runs, page 1 holds the driver itself, and the */
/* kernel maps the TPA segment in page 2 (always) and page 0 (when it */
/* can) for exactly this purpose. ENVDATA lives in page 1, so a page 2 */
/* TPA scratch address is used instead. */
CDBUF = 0x9000	/* Page 2 TPA scratch for _CDRVR. */
IY_DEVINFO:
	and	(hl)	/* The slot argument is mandatory. */
	ld	a,E_NOPAR
	ret	z
	call	PARSLT
	ret	nz
	call	GETCH	/* Nothing else may follow. */
	ld	a,E_INP
	ret	nz
	ld	a,d	/* The slot... */
	ld	(ENVNAME+0),a
	ld	a,e	/* ...and segment of the driver. */
	ld	(ENVNAME+1),a
	push	de
	xor	a	/* The driver must exist... */
	ld	hl,ENVDATA
	ld	c,_GDRVR
	call	BDOS
	pop	de
	or	a
	ret	nz
	ld	a,(ENVDATA+4)	/* ...and be a msxdos driver. */
	and	128
	ld	a,E_IDRVR
	ret	z
	ld	a,0x1	/* The first device number. */
	ld	(ENVNAME+19),a
DVI10:
	ld	a,DEVICE_QUERY_STR_MANUFACTURER
	call	DVQSTR
	ret	c	/* (error from _CDRVR itself) */
	cp	DRIVER_RESULT_INVALID_DEVICE
	jp	z,DVI90	/* No such device: try the next. */
	push	af	/* 'Device number n' (the result */
	ld	a,0x74	/* of the manufacturer query is */
	call	DMESS	/* used after the header line). */
	ld	a,(ENVNAME+19)
	ld	l,a
	ld	h,0x0
	call	MEMNUM
	call	LPRINT
	pop	af
	ld	e,0x75	/* 'Device manufacturer: ' */
	call	DVPSTR
	ld	a,DEVICE_QUERY_STR_DEVICE_NAME
	call	DVQSTR
	ret	c
	ld	e,0x76	/* 'Device name: ' */
	call	DVPSTR
	ld	a,DEVICE_QUERY_STR_MEDIUM_NAME
	call	DVQSTR
	ret	c
	ld	e,0x77	/* 'Medium name: ' */
	call	DVPSTR
	ld	a,DEVICE_QUERY_STR_SERIAL_NUMBER
	call	DVQSTR
	ret	c
	ld	e,0x78	/* 'Device serial number: ' */
	call	DVPSTR
	ld	c,0x0	/* The device parameters. */
	ld	a,DEVICE_QUERY_GET_PARAMS
	call	DVQRY
	ret	c
	or	a
	jr	z,DVI20
	cp	DRIVER_RESULT_NOT_IMPLEMENTED
	jp	nz,DVI80	/* Other error: skip the details. */
	ld	hl,CDBUF	/* Not implemented: all-zero */
	ld	de,CDBUF+1	/* default parameters. */
	ld	bc,0xB
	ld	(hl),0x0
	ldir
DVI20:
	ld	c,0x0	/* Is the device available ? */
	ld	a,DEVICE_QUERY_GET_AVAILABILITY
	call	DVQRY
	ret	c
	or	a
	jr	z,DVI30	/* B = the availability. */
	cp	DRIVER_RESULT_NOT_IMPLEMENTED
	jp	nz,DVI80
	ld	b,0x1	/* Not implemented: assume online. */
DVI30:
	ld	a,b
	push	af	/* The device type. */
	ld	a,(CDBUF)
	ld	e,0x79	/* 'Block device' */
	or	a
	jr	z,DVI40
	ld	e,0x7A	/* 'CD-ROM' */
	dec	a
	jr	z,DVI40
	ld	e,0x7B	/* 'Unknown type' */
DVI40:
	ld	a,e
	call	DMESS
	pop	af	/* Offline: say so, no capacity. */
	or	a
	jr	nz,DVI50
	ld	a,0x7C
	call	DMESS
	jr	DVI70
DVI50:
	ld	a,(CDBUF)	/* The capacity, for online block */
	or	a	/* devices with 512 byte sectors */
	jr	nz,DVI70	/* and a known sector count. */
	ld	hl,(CDBUF+1)
	ld	de,0x200
	or	a
	sbc	hl,de
	jr	nz,DVI70
	ld	de,(CDBUF+3)	/* HL:DE = the sector count */
	ld	hl,(CDBUF+5)	/* (zero: unknown, e.g. floppy */
	ld	a,h	/* drives - print nothing). */
	or	l
	or	d
	or	e
	jr	z,DVI70
	srl	h	/* Halve: kilobytes. */
	rr	l
	rr	d
	rr	e
	ld	c,75	/* Show at most 4 digits: go to */
	ld	a,h	/* the next unit at 10240 or */
	or	l	/* more (as the tool does). */
	jr	nz,DVI55
	ld	a,d
	cp	0x28	/* 10240 = 2800h. */
	jr	c,DVI60
DVI55:
	ld	e,d	/* Divide by 1024: megabytes. */
	ld	d,l
	ld	l,h
	ld	h,0x0
	srl	l
	rr	d
	rr	e
	srl	l
	rr	d
	rr	e
	ld	c,77
	ld	a,l
	or	a
	jr	nz,DVI57
	ld	a,d
	cp	0x28
	jr	c,DVI60
DVI57:
	ld	e,d	/* Divide by 1024: gigabytes. */
	ld	d,l
	srl	d
	rr	e
	srl	d
	rr	e
	ld	c,71
DVI60:
	push	bc	/* ', n' and the unit and 'B'. */
	ld	a,44
	call	PRCHAR
	call	SPACE
	ld	l,e
	ld	h,d
	call	MEMNUM
	pop	bc
	ld	a,c
	call	PRCHAR
	ld	a,66
	call	PRCHAR
DVI70:
	ld	a,(CDBUF+7)	/* The flags: removable/fixed, */
	ld	c,a	/* read only, floppy. (DMESS */
	ld	e,0x7E	/* preserves C.) */
	bit	0,c
	jr	z,DVI72
	ld	e,0x7D
DVI72:
	ld	a,e
	call	DMESS
	bit	1,c
	jr	z,DVI74
	ld	a,0x7F
	call	DMESS
DVI74:
	bit	2,c
	jr	z,DVI76
	ld	a,0x80
	call	DMESS
DVI76:
	call	LPRINT	/* End the type/flags line. */
DVI80:
	call	LPRINT	/* A blank line between devices. */
DVI90:
	ld	a,(ENVNAME+19)	/* On to the next device number. */
	inc	a
	ld	(ENVNAME+19),a
	cp	0xFF
	jp	c,DVI10
	xor	a
	ret

/* Query a string of the current device: A = the sub-string */
/* code. DVQRY is the generic entry: A = the query code, C = the value */
/* for the C register of the call. On exit, Cy => error from _CDRVR */
/* itself, A = the error code; NC => A = the driver's result (which */
/* comes back in the high byte of IX), and B = the returned B (the */
/* availability, for GET_AVAILABILITY). */
DVQSTR:
	ld	c,a	/* C = the sub-string code. */
	ld	a,DEVICE_QUERY_GET_STRING
DVQRY:
	ld	hl,ENVNAME+2	/* Build the register block: */
	ld	(hl),0x0	/* F = 0, */
	inc	hl
	ld	(hl),a	/* A = the query code, */
	inc	hl
	ld	a,(ENVNAME+19)	/* B = the device number, */
	ld	(hl),a
	inc	hl
	ld	(hl),c	/* C = the sub-string code, */
	inc	hl
	ld	(hl),0x0	/* D = 0, */
	inc	hl
	ld	(hl),0xFF	/* E = the buffer size, */
	inc	hl
	ld	de,CDBUF	/* HL = the results buffer (in */
	ld	(hl),e	/* page 2, see above). */
	inc	hl
	ld	(hl),d
	ld	de,DRIVER_DEVICE_QUERY_ENTRY
	ld	hl,ENVNAME+2
	ld	a,(ENVNAME+1)	/* B = the driver segment, */
	ld	b,a
	ld	a,(ENVNAME+0)	/* A = the slot, with the msxdos 3 */
	or	16	/* awareness flag. */
	ld	c,_CDRVR
	call	BDOS
	or	a
	jr	z,DVQ10
	scf	/* _CDRVR itself failed. */
	ret
DVQ10:
	push	ix	/* The driver's result, with Cy */
	pop	af	/* clear. */
	or	a
	ret

/* Print the label whose message number is in E and then the */
/* string that a device query left in ENVDATA, when its result in A */
/* says it is there (also */
/* accepting a truncated string, which the tool meant to do but did */
/* not). No output at all otherwise. */
DVPSTR:
	or	a
	jr	z,DVP10
	cp	DRIVER_RESULT_TRUNCATED_STRING
	ret	nz
DVP10:
	ld	a,e
	call	DMESS
	ld	de,CDBUF
	call	PRTRIM
	jp	LPRINT

/* Print the ASCIIZ string at (DE), with its trailing spaces */
/* removed (cut off in place: the buffer is scratch). */
PRTRIM:
	ld	h,d
	ld	l,e
PRT10_cmd:
	ld	a,(hl)	/* Find the terminating zero. */
	or	a
	inc	hl
	jr	nz,PRT10_cmd
	dec	hl
PRT20_cmd:
	ld	a,h	/* Walk back over the trailing */
	cp	d	/* spaces, never moving before */
	jr	nz,PRT30_cmd	/* the start_cmd of the string. */
	ld	a,l
	cp	e
	jr	z,PRT35
PRT30_cmd:
	dec	hl
	ld	a,(hl)
	cp	32
	jr	z,PRT20_cmd
	inc	hl
PRT35:
	ld	(hl),0x0
	jp	PRTSTR

/* Parse a slot specification at (HL): slot[-subslot][:segment], */
/* where a plain 0 with no subslot means the master disk ROM slot. */
/* Used by MAPDRV and DEVINFO. */
/* On exit, NZ => error, A = the error code; Z => D = the slot byte, */
/* E = the segment (FFh when not given), HL past the specification. */
PARSLT:
	call	GET8	/* Primary slot, 0 to 3. */
	ret	nz
	ld	a,e
	cp	0x4
	ld	a,E_IPARM
	ret	nc
	ld	a,(hl)	/* A subslot may follow. */
	cp	45
	jr	nz,PSL10
	inc	hl
	push	de	/* (GET8 zeroes DE while parsing.) */
	call	GET8
	pop	bc	/* C = the primary slot. */
	ret	nz
	ld	a,e
	cp	0x4
	ld	a,E_IPARM
	ret	nc
	ld	a,e	/* Slot byte = expanded flag + */
	add	a,a	/* subslot + primary slot. */
	add	a,a
	or	c
	or	0x80
	jr	PSL20
PSL10:
	ld	a,e	/* With no subslot, a plain 0 */
	or	a	/* means the master disk ROM */
	jr	nz,PSL20	/* slot. */
	ld	a,(0xF348)
PSL20:
	ld	d,a
	ld	e,0xFF	/* Segment FFh = in ROM, unless */
	ld	a,(hl)	/* one is given after a colon. */
	cp	58
	jr	nz,PSL30
	inc	hl
	push	de	/* (GET8 corrupts both DE and B */
	call	GET8	/* while parsing.) */
	pop	bc	/* B = the slot byte. */
	ret	nz
	ld	d,b
PSL30:
	xor	a	/* Z: parsed fine. */
	ret

/* Print the description of the driver whose _GDRVR buffer is at */
/* (IX): the name (32 characters at +8, padded with spaces - trimmed in */
/* place, the buffer is scratch) and the version at +5/+6/+7 (the */
/* revision only when not zero) for a msxdos driver (bit 7 of the flags */
/* at +4 set), or 'Legacy MSX-DOS driver'; then ' on slot ' and the */
/* slot from +0 (as p or p-s), with ':segment' from +1 appended when it */
/* is not FFh (drivers loaded in RAM); then a CRLF. */
PRDRV:
	bit	7,(ix+4)
	jr	z,PRD30
	push	ix
	pop	hl
	ld	de,0x8
	add	hl,de
	push	hl	/* The start_cmd of the name. */
	ld	de,0x20
	add	hl,de	/* One past its end. */
	ld	b,0x20
PRD10_cmd:
	dec	hl	/* Find the last character that is */
	ld	a,(hl)	/* not a space. */
	cp	32
	jr	nz,PRD20
	djnz	PRD10_cmd
PRD20:
	inc	hl	/* Cut the padding off and print */
	ld	(hl),0x0	/* what remains. */
	pop	de
	call	PRTSTR
	call	SPACE
	ld	a,118
	call	PRCHAR
	ld	a,(ix+5)	/* Main version number. */
	add	a,48
	call	PRCHAR
	ld	a,46
	call	PRCHAR
	ld	a,(ix+6)	/* Secondary version number. */
	add	a,48
	call	PRCHAR
	ld	a,(ix+7)	/* Revision number, only when it */
	or	a	/* is not zero. */
	jr	z,PRD40
	push	af
	ld	a,46
	call	PRCHAR
	pop	af
	add	a,48
	call	PRCHAR
	jr	PRD40
PRD30:
	ld	a,0x66	/* 'Legacy MSX-DOS driver'. */
	call	DMESS
PRD40:
	ld	a,0x67	/* ' on slot ' and the slot, as */
	call	DMESS	/* PRSLOT of the SDK prints it. */
	ld	b,(ix+1)	/* B = the segment. */
	ld	a,(ix)
	push	bc
	push	af
	and	3
	add	a,48
	call	PRCHAR
	pop	af
	bit	7,a	/* Expanded: '-' and the subslot. */
	jr	z,PRD50
	rrca
	rrca
	and	3
	push	af
	ld	a,45
	call	PRCHAR
	pop	af
	add	a,48
	call	PRCHAR
PRD50:
	pop	bc
	ld	a,b	/* Segment FFh = in ROM: nothing; */
	cp	0xFF	/* else ':' and the number. */
	jr	z,PRD60
	ld	a,58
	call	PRCHAR
	ld	l,b
	ld	h,0x0
	call	MEMNUM
PRD60:
	jp	LPRINT

/* The strings of the DRIVERS, DRVINFO and DEVINFO commands are */
/* messages #66-#80 in messages.mac/jmessages.mac. */

/* The RALLOC command (new in 3.0): RALLOC [d: [ON|OFF]]. */
/* Displays or sets the reduced allocation information mode for a */
/* drive: while enabled, _ALLOC reports at most 32MB of total/free space */
/* for the drive so that the computed sector count fits in 16 bits; and if */
/* the ZALLOC environment item is "ON", the free space is reported as 0 */
/* instead, without scanning the FAT (the zero allocation information */
/* mode, which FREE, DIR and _DSPACE honour). */
/* With no arguments the drives with the mode enabled are listed; */
/* with only a drive letter, the state for that drive is shown. */
IY_RALLOC:
	and	(hl)
	jr	nz,RAL30
	call	GETRAL	/* No arguments: list the drives */
	ld	b,0x8	/* with the mode enabled from the */
	ld	c,0x0	/* vector in L. C counts them, */
	ld	a,65	/* A = the drive letter. */
RAL10:
	srl	l
	jr	nc,RAL15
	inc	c	/* Mode enabled: count the drive */
	push	af	/* and print 'X: '. */
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	SPACE
	pop	af
RAL15:
	inc	a
	djnz	RAL10
	ld	a,c	/* End the list, or say that the */
	or	a	/* mode is off everywhere. */
	jp	nz,LPRINT
	ld	a,0x84
	jp	DMESSCR

RAL30:
	call	PARSDR	/* Parse 'd:' into D (1 = A:). */
	ret	nz
	ld	a,d
	cp	0x8+1	/* Only drives A: to H: exist. */
	ld	a,E_IDRV
	ret	nc
	call	GETCH	/* Anything after the drive ? */
	jr	nz,RAL40
	push	de	/* No: show the state for the */
	call	GETRAL	/* drive as 'X: ON|OFF'. */
	pop	de
	ld	a,l
	ld	b,d	/* Rotate the drive's bit (number */
RAL35:
	rra	/* D-1) into the carry. */
	djnz	RAL35
	ld	hl,ONWORD_S+1
	jr	c,RAL37
	ld	hl,OFFWORD_S+1
RAL37:
	ld	a,d
	add	a,64	/* Drive 1 => 'A'. */
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	call	SPACE
	ex	de,hl
	jp	DMSCR

RAL40:
	push	de	/* Save the drive (in D). */
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0xFF	/* FF => enable. */
	call	COMPARE
	jr	nc,RAL50
	inc	b	/* Ready for OFF check. */
	inc	c	/* 0 => disable. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if neither. */
	jp	c,LCKERR
RAL50:
	inc	de	/* Skip DE past the matched word. */
	djnz	RAL50
	inc	de
	ex	de,hl
	ld	a,(hl)	/* A separator and nothing else may */
	call	SEP_Q	/* follow it. */
	ld	a,E_IPARM
	jp	nz,LCKERR
	call	GETCH
	ld	a,E_INP
	jp	nz,LCKERR
	pop	de	/* D = drive again. */
	push	de
	push	bc	/* (C = FF => enable, 0 => disable) */
	call	GETRAL	/* HL = the current vector. */
	pop	bc
	pop	de
	ld	a,0x1	/* Build the mask for bit D-1 of L. */
	ld	b,d
	dec	b
	jr	z,RAL60
RAL55:
	add	a,a
	djnz	RAL55
RAL60:
	ld	e,a	/* E = the drive's bit mask. */
	ld	a,c
	or	a	/* Enabling or disabling ? */
	ld	a,e
	jr	z,RAL65
	or	l	/* Set the drive's bit... */
	ld	l,a
	jr	RAL70
RAL65:
	cpl
	and	l	/* ...or clear it. */
	ld	l,a
RAL70:
	ld	a,0x1	/* Set the new vector. */
	ld	c,_RALLOC
	jp	BDOS

/* Get the reduced allocation information mode vector into HL */
/* (bit 0 of L = drive A:). DE is preserved. */
GETRAL:
	push	de
	xor	a
	ld	c,_RALLOC
	call	BDOS
	pop	de
	ret

/* The Z80MODE command (new in 3.0): Z80MODE slot[-subslot]|0 */
/* [ON|OFF]. Displays or sets the Z80 access mode of the MSX-DOS driver */
/* in the given slot (a plain 0 means the master disk ROM slot): while */
/* the mode is enabled, msxdos switches to the Z80 CPU before every */
/* access to the driver. The _Z80MODE function works on MSX Turbo-R and */
/* on MSX-DOS drivers only; anything else returns the kernel's 'Invalid */
/* device driver' error. */
IY_Z80MODE:
	and	(hl)
	ld	a,E_IPARM	/* The slot argument is mandatory. */
	ret	z
	call	GET8	/* Get the primary slot number, */
	ret	nz	/* 0 to 3. */
	ld	a,e
	cp	0x4
	ld	a,E_IPARM
	ret	nc
	ld	a,(hl)	/* A subslot may follow. */
	cp	45
	jr	nz,Z8M20
	inc	hl
	push	de	/* Save the primary slot (GET8 */
	call	GET8	/* zeroes DE while parsing). */
	pop	bc	/* C = primary slot. */
	ret	nz	/* Get the subslot number, 0 to 3. */
	ld	a,e
	cp	0x4
	ld	a,E_IPARM
	ret	nc
	ld	a,e
	add	a,a	/* Slot byte = expanded flag + */
	add	a,a	/* subslot + primary slot. */
	or	c
	or	0x80
	jr	Z8M30
Z8M20:
	ld	a,e	/* With no subslot, a plain '0' */
	or	a	/* means the master disk ROM */
	jr	nz,Z8M30	/* slot. */
	ld	a,(0xF348)
Z8M30:
	ld	e,a	/* E = the driver slot byte. */
	call	GETCH	/* Anything else on the line ? */
	jr	nz,Z8M40
	ld	a,e	/* No: display the current mode. */
	ld	b,0x0
	ld	c,_Z80MODE
	call	BDOS
	or	a
	ret	nz	/* (not Turbo-R / no legacy driver) */
	ld	hl,ONWORD_S+1
	ld	a,d	/* D = FF => the mode is enabled. */
	or	a
	jr	nz,Z8M35
	ld	hl,OFFWORD_S+1
Z8M35:
	ex	de,hl
	jp	DMSCR

Z8M40:
	push	de	/* Save the slot byte (in E). */
	ex	de,hl	/* DE -> parameter. */
	dec	de	/* Pretend DE -> length byte. */
	ld	hl,ONWORD_S	/* Check for ON. */
	ld	b,(hl)	/* Length of 'ON'. */
	ld	c,0xFF	/* FF => enable. */
	call	COMPARE
	jr	nc,Z8M50
	inc	b	/* Ready for OFF check. */
	inc	c	/* 0 => disable. */
	inc	hl	/* Point passed null at end of ON. */
	call	c,COMPARE	/* Check for OFF if not ON. */
	ld	a,E_IPARM	/* 'Invalid parameter' if neither. */
	jp	c,LCKERR
Z8M50:
	inc	de	/* Skip DE past the matched word. */
	djnz	Z8M50
	inc	de
	ex	de,hl
	ld	a,(hl)	/* A separator and nothing else may */
	call	SEP_Q	/* follow it. */
	ld	a,E_IPARM
	jp	nz,LCKERR
	call	GETCH
	ld	a,E_INP
	jp	nz,LCKERR
	pop	de	/* E = the slot byte. */
	ld	d,c	/* D = FF => enable, 0 => disable. */
	ld	a,e
	ld	b,0x1	/* Set the new mode. */
	ld	c,_Z80MODE
	jp	BDOS
__endasm;
