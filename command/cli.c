__asm
	.text
START_cli:
start_cli:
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

/* The main command loop: prompting, reading and expanding the command */
/* line (aliases, %-variables and %-parameters), command separators, I/O */
/* redirection and piping, and dispatching to internal commands and to */
/* .COM, .BAT and .BTM files. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

CLI:
	ld	hl,0x80
	ld	c,(hl)
	ld	b,0x0
	add	hl,bc
	inc	hl
	ld	(hl),b
	sbc	hl,bc
	call	GETCH
	ld	(CMDCHR1),a
	ld	(CMDCHR2),a
	exx
	ld	hl,TEMPFN
	ld	de,PIPEFN
	ld	bc,0x7
	ldir
	ld	a,r
	and	0x7
	add	a,48
	ld	(de),a
	inc	de
	ld	c,0x4
	ldir
	xor	a
	ld	(REDIRID),a
	ld	(PIPEID),a
	ld	(INHNDL),a
	ld	(OUTHNDL),a
	ld	(XTRACRLF),a
	ld	l,a
	ld	h,a
	ld	(PIPEADDR),hl
	ld	(NEXTADDR),hl
	dec	a
	ld	(BATHNDL),a
	ld	(STRCODE),a
	ld	hl,CMDTEND
	ld	(LINEADDR),hl
	ld	hl,GOSUBLIST
	ld	(GOSUBADDR),hl
	ld	hl,IFFLIST
	ld	(IFFADDR),hl
	ld	d,h
	ld	e,l
	inc	de
	ld	bc,15
	ld	(hl),0x0
	ldir
	ld	de,CLI_ABORT
	ld	c,_DEFAB
	call	BDOS
CLI10:
	call	SETLANG	/* Refresh the message language. */
	call	SETYEN	/* Redefine the yen sign as a backslash */
/* again if YENFLAG says so (the main */
/* registers are free here, HL' is not). */
	xor	a	/* No hint message pending from the */
	ld	(HINTMSG),a	/* previous command (see ERROR). */
	ld	iy,REDIRST
	ld	(iy+0xE),0x0
	ld	(iy+0x10),0x0
	ld	(iy+0x0),0x0
	ld	(iy+0x29),0x0
	ld	(iy+0x2A),0x0
	ld	c,_CURDRV
	call	BDOS
	inc	a
	ld	(CURDRIVE),a
	ld	de,(PIPEADDR)	/* Another command in the pipeline */
	ld	a,d	/* pending ? */
	or	e
	jp	nz,REPIPE	/* Go and execute it if yes. */
	ld	de,(NEXTADDR)	/* Another ^-separated command */
	ld	a,d	/* pending (see MULTICMD) ? */
	or	e
	jp	nz,CMD10	/* Run it (aliasing is already done). */
	ld	hl,REDIR_S	/* REDIRST bit 7 set <= REDIR is OFF */
	call	OFF_Q	/* (redirection/piping disabled). */
	ccf
	sbc	a,a
	ld	(REDIRST),a
	ld	hl,ALIAS_S	/* ALISTATE bit 7 set <= ALIAS is OFF */
	call	OFF_Q	/* (alias expansion disabled). */
	ccf
	sbc	a,a
	ld	(ALISTATE),a
	ld	hl,SEPAR_S	/* SEPSTATE bit 7 set <= SEPAR is OFF */
	call	OFF_Q	/* (^ separators disabled). */
	ccf
	sbc	a,a
	ld	(SEPSTATE),a
	exx
	ld	a,(hl)
	or	a
	jp	nz,CMD
	ld	a,(BATHNDL)
	inc	a
	jr	z,NOBAT
	ld	hl,ERRCODE
	ld	a,(hl)
	ld	(hl),0x0
	or	a
	jr	z,NOTEND
	push	af
	ld	a,(REDIRID2)
	ld	(REDIRID),a
	ld	hl,CMDTEND
	ld	(LINEADDR),hl
	ld	a,0xFF
	ld	(BATHNDL),a
	ld	a,(BATPAGE)
	or	a
	call	nz,FREEBTM
	pop	af
	cp	E_OKCMD
	jr	nz,JERROR
	xor	a
JERROR:
	jp	ERROR

NOTEND:
	call	ECHO_Q	/* Batch file ECHO ON ? */
	jr	c,PRO20	/* Go & read command if not. */
	scf
	jr	PROMPT	/* Else print prompt & get command. */

NOBAT:
	ld	a,(CMDCHR2)	/* If EXITF is NZ, then exit COMMAND.COM */
	or	a	/* with the error code from the last */
	jr	z,PROMPT	/* command, which is in ERR (NC). */
	ld	a,(ABORTERR)	/* If no error, then return .OKCMD, */
	or	a	/* which does not produce an error */
	jr	nz,JEXIT	/* but which is used by MSX-DOS.SYS to */
	ld	a,E_OKCMD	/* prevent a spurious re-load of */
JEXIT:
	jp	EXIT

PROMPT:
	push	af
	ld	hl,XTRACRLF
	xor	a
	cp	(hl)
	ld	(hl),a
	call	nz,LPRINT
	ld	hl,PROMPT_S
	call	GENV2
	ld	a,(de)
	or	a
	jr	z,PRO6	/* Use the default prompt if not set. */
	ld	b,0xFF	/* Else get the length of the value, to */
	push	de	/* compare it against the special */
PRO2:
	inc	b	/* values "ON" and "OFF" (restored in */
	ld	a,(de)	/* 2.44 for compatibility with the */
	inc	de	/* original COMMAND.COM). */
	or	a
	jr	nz,PRO2
	pop	de
	push	de
	dec	de
	ld	hl,ONWORD_S
	call	COMPARE	/* "ON" (however cased) selects the */
	pop	de	/* default prompt, "%_CWD%>". */
	jr	nc,PRO6
	push	de
	dec	de
	ld	hl,OFFWORD_S
	call	COMPARE	/* "OFF" selects the drive letter only, */
	pop	de	/* "%_DISK%>". */
	jr	c,PRO10
	ld	hl,OPROMPT_S
	ld	bc,9
	jr	PRO8
PRO6:
	ld	hl,DPROMPT_S
	ld	bc,8
PRO8:
	push	de
	ldir
	pop	de
PRO10:
	ld	hl,BUFFER1
	ld	ix,XBUF3
	ld	(ix),0x0
	call	REPLACE
	ex	de,hl
	inc	de
	call	PRTSTR
	pop	af
	jr	nc,GETCON
PRO20:
	call	INBAT
	jr	c,PRO20
	jr	z,GOTBAT
	cp	E_EOF
	jr	z,BATEOF
	push	af
	call	LPRINT
	pop	af
	jp	ERROR

BATEOF:
	ld	a,E_OKCMD	/* OKCMD => return no error. */
GOTBAT:
	ld	(ERRCODE),a
	scf	/* Skip console read. */
GETCON:
	call	nc,INLI	/* Read from console if not batch file. */
	inc	hl
CMD:
	ex	de,hl
	call	ALIASING
	jp	nz,ERROR
CMD10:
	call	MULTICMD
	ld	hl,BUFFER1
	ld	ix,XBUF3
	ld	(ix),0x0
	call	REPLACE
	jr	nz,ERROR
	ex	de,hl
	inc	de
	push	de
	ld	a,(BATHNDL)
	inc	a
	scf
	call	nz,ECHO_Q
	call	nc,DMSCR
	ld	c,_FORK
	call	BDOS
	pop	de
	jr	nz,ERROR
	ld	a,b
	ld	(REDIRID),a
	ld	hl,BUFFER2
	call	REDIRECT
	jr	nz,ERROR
	ex	de,hl
	inc	de
	xor	a
	ld	(INHNDL),a
	ld	(OUTHNDL),a
	ld	h,a
	ld	l,a
	ld	(PIPEADDR),hl
REPIPE:
	push	de
	call	PIPE	/* Set up any piping. */
	pop	hl
	jr	nz,ERROR
	push	hl
	call	ISCALL	/* Remove quote characters, but those */
	call	nz,UNQUOTE	/* of a CALL statement, BASIC's. */
	pop	hl
	call	DO_CMD	/* Execute the command. */
	cp	E_BADCMD	/* 'Unrecognized command' ? */
	jr	nz,ERROR
	ld	hl,UNKCMD_S	/* Then, if an alias UNKNOWN_CMD is */
	ld	de,ENVDATA	/* defined, its value replaces the */
	call	GETALIAS	/* failed command line and is */
	jr	nz,ERROR	/* dispatched again. */
	ld	a,(de)
	or	a
	jr	nz,CMD10
	ld	a,E_BADCMD	/* No such alias: the usual error. */
	jr	ERROR

UNKCMD_S:
	.ascii	"UNKNOWN_CMD"	/* Alias run on 'Unrecognized command'. */
	.db	0

CLI_ABORT:
	cp	E_INERR	/* Error on standard input ? */
	jr	z,CLI20	/* Go if yes. */
	cp	E_OUTERR	/* Error on standard output ? */
	jr	nz,ERROR	/* Give error if not. */
	ld	a,0x3D	/* Error type = output error. */
	.db	0x21
CLI20:
	ld	a,0x3C
	ld	(STRCODE),a
	ld	a,(REDIRID)	/* If not forked, then exit with error */
	or	a	/* code since there's no way of recov- */
	ld	a,b	/* ering from this situation. */
	jp	z,EXIT	/* Else give error. */
ERROR:
	ld	sp,BOOTSTRAP	/* Set up SP again in case an abort. */
	ld	(ABORTERR),a	/* Save error for terminating COMMAND. */
	ld	b,a	/* B=error code. */
	push	bc	/* Save it for later. */
	xor	a	/* Turn /P paging off before printing */
	ld	(ROWMAX),a	/* anything: after a transient */
	ld	(COLCNT),a	/* program ROWMAX and COLCNT hold */
	ld	a,b	/* whatever it left there (they are */
/* past BUFFER1, so they are not */
/* restored at re-load), and CLI10 */
/* only resets them once the message */
/* has been printed; garbage there */
/* made the message pause with 'Press */
/* any key to continue'. */
	ld	de,ENVNAME	/* DE -> buffer to get message into. */
	cp	32	/* User error ? */
	jr	c,ERR10	/* Go if yes (no message required). */
	cp	E_OKCMD	/* Means command executed OK from */
	jr	z,ERR10	/* COMMAND, so no msg for this either. */
	cp	0x80	/* Means 'Y' response from 'Terminate */
	jr	z,ERR10	/* batch file ?' so no message. */
	ld	c,_EXPLAIN	/* Get message to (DE) from system. */
	call	BDOS
	.db	0x21
ERR10:
	xor	a
	ld	(de),a
	ld	bc,0xFF5F	/* Flush buffers for all drives. */
	ld	d,0x0	/* Flush but don't invalidate. */
	call	BDOS	/* (error ignored) */
	pop	bc	/* B=error code. */
	ld	c,b	/* And C. */
	ld	hl,CMDCHR1
	ld	a,(hl)	/* Suppress error message (<>0 => yes) ? */
	ld	(hl),0x0	/* (reset again for next time round) */
	or	a
	jr	nz,TSTBAT	/* Test for ending batch file if yes. */
	ld	a,b	/* Get error code. */
	cp	E_BADCMD	/* Turn off redirection if command abort */
	call	nz,ABORT_Q	/* error or 'Unrecognized command'. */
	jr	nz,NABERR
	push	bc
	ld	bc,_REDIR
	ld	a,0x1	/* No redirection of error messages if */
	call	BDOS	/* command aborted prematurely. */
	pop	bc
	ld	a,b
	cp	E_ABORT	/* Extra CR,LF if command aborted, but */
	jr	z,NABERR	/* not if .ABORT or if .BADCMD. */
	cp	E_BADCMD
	call	nz,LPRINT
NABERR:
	ld	a,(ENVNAME)
	or	a	/* Message given ? */
	jr	z,TSTBAT	/* Go if not. */
	call	LPRINT	/* CR, LF before error message. */
	ld	a,0xD	/* Three stars before message. */
	call	DMESS
	ld	a,(STRCODE)	/* Get error type. */
	add	a,0x1	/* Print type message if not FF. */
	dec	a
	push	af
	call	nc,DMESS
	ld	de,ENVNAME
	call	PRTSTR	/* Print actual error message. */
	ld	a,0xE	/* Followed by message after error. */
	call	DMESSCR
	ld	hl,HINTMSG	/* Print the pending hint message, */
	ld	a,(hl)	/* if any (e.g. where the help */
	ld	(hl),0x0	/* index file is expected to be), */
	or	a	/* then forget it. */
	call	nz,DMESSCR
	pop	af
	cp	0x3B	/* If error from reading batch file, */
	jr	z,TBF	/* then issue 'Terminate' prompt. */
	cp	0x3A	/* If piping error, then cancel all */
	jr	z,NOPIPE	/* piping and issue prompt. */
TSTBAT:
	ld	a,c	/* Get error code. */
	cp	0x80	/* If it's .BATEND, then immediately */
	jr	z,ENDBAT	/* terminate any executing batch file. */
	or	a	/* If it's a command abort error, then */
	jr	z,NABORT	/* issue 'Terminate batch file' prompt */
	call	ABORT_Q	/* but only if the secondary error */
	jr	nz,NABORT	/* code is non-zero. */
NOPIPE:
	call	DELPIPE
TBF:
	ld	bc,_REDIR	/* Turn off redirection to */
	ld	a,0x1	/* do 'Terminate batch file' */
	call	BDOS	/* prompting. */
	ld	a,(BATHNDL)
	inc	a
	ld	a,0x36	/* Prompt 'Terminate batch file (Y/N)?' */
	call	nz,YN	/* and get response if in batch file. */
	jr	z,NABORT	/* Don't abort if response was 'N'. */
ENDBAT:
	ld	hl,ERRCODE	/* BATEND=NZ => end batch file, if any. */
	ld	(hl),0x80	/* Error for 'batch file terminated'. */
NABORT:
	ld	a,0x3A	/* Set error type to piping error. */
	ld	(STRCODE),a
	call	UNPIPE	/* Tidy up if command was piped. */
	jp	nz,ERROR
	dec	a	/* Clear ERRTYPE. */
	ld	(STRCODE),a
	ld	de,(PIPEADDR)
	ld	a,d	/* Another command in pipe to execute ? */
	or	e
	jr	nz,DONE	/* Execute it if yes. */
	ld	hl,REDIRID	/* If forked, then do a join to cancel */
	ld	b,(hl)	/* redirection. */
	xor	a
	ld	(hl),a	/* 0 => not forked. */
	or	b
	ld	c,_JOIN
	call	nz,BDOS	/* Join, and give error if any (should */
	jp	nz,ERROR	/* not normally occur). */
	ld	hl,CMDTEND	/* No command to execute. */
	exx
DONE:
	jp	CLI10

ABORT_Q:
	cp	E_ABORT	/* Return Z if command abort error. */
	ret	z
	cp	E_STOP
	ret	z
	cp	E_CTRLC
	ret	z
	ld	a,(STRCODE)	/* Get error type. */
	cp	0x3C	/* If an input or output error then */
	ret	z	/* command was aborted. */
	cp	0x3D
	ret

DSKERR:
	ld	a,0x1	/* Disk error routine for printing */
	ret	/* prompt just auto-aborts. */

ABRT:
	pop	hl
	ld	a,0xFF
	ret

/* The alias expansion engine (new in 2.40). Aliases are named */
/* commands kept in the mapper segment (see io.mac); whenever the first */
/* word of a command matches an alias name, the whole command - name and */
/* parameters - is replaced by the alias value, which can refer to those */
/* parameters as %n / %n&. */

/* Each ^-separated command in the line is treated in turn: the */
/* command is copied to ENVNAME, its first word upper-cased and looked */
/* up with GETALIAS. If an alias exists, its value is expanded with */
/* REPLACE - with LINEADDR temporarily pointed at the ENVNAME copy, so */
/* that %n picks up the parameters typed after the alias name - and the */
/* result is spliced into the line in place of the original command. */
/* Scanning then resumes at the start_cli of the spliced-in text, so the */
/* result is itself alias-expanded again (recursive aliases; a _CONST */
/* call in the loop gives CTRL-STOP a chance to break alias loops like */
/* ALIAS A=B / ALIAS B=A). A command prefixed with @ is not expanded */
/* (the @ is removed), and when the ALIAS environment item is OFF no */
/* expansion is done at all (the line is just copied to LINEBUF). */

/* On entry, DE -> ASCIIZ command line. */
/* On exit,  Z  => DE -> the expanded line, now copied to LINEBUF. */
/* NZ => A = .BUFUL (the line grew past 255 characters). */

ALIASING:
	push	de	/* Save start_cli of the command line. */
	xor	a
	bit	7,(iy+0x29)	/* ALIAS OFF: no aliasing, just copy */
	jp	nz,ALI100	/* the line to LINEBUF. */
ALI10:
	ld	a,(de)	/* Skip spaces and ^ separators to the */
	inc	de	/* start_cli of the command word. */
	cp	32
	jr	z,ALI10
	cp	94
	jr	z,ALI10
	dec	de
	ld	hl,ENVNAME
	push	de	/* Save start_cli of this command. */
	ld	a,(de)
	cp	64	/* @ prefix: no aliasing for this */
	jr	nz,ALI30	/* command. */
	ld	l,e
	ld	h,d
ALI20:
	inc	hl	/* Remove the @ by shifting the rest */
	ld	a,(hl)	/* of the line down one place, */
	ld	(de),a
	inc	de
	or	a
	jr	nz,ALI20
	pop	de
	ld	c,0x0	/* and go skip to the next command. */
	jr	ALI90

ALI30:
	ld	(hl),a	/* Copy the whole command (up to the */
	inc	hl	/* end of the line or a ^) into */
	inc	de	/* ENVNAME. */
	ld	a,(de)
	or	a
	jr	z,ALI40
	cp	94
	jr	nz,ALI30
ALI40:
	ld	(hl),0x0
	ex	de,hl	/* HL -> the terminator or ^ in the */
	call	GETCH	/* line, ie. the rest of the line. */
	push	hl	/* Save it. */
	ld	hl,ENVNAME
	push	hl
	dec	hl
ALI50:
	inc	hl	/* Upper-case the copied command name */
	ld	a,(hl)	/* in place, up to the first space */
	call	MKUPPER	/* or / option (the alias lookup is */
	ld	(hl),a	/* an exact match). */
	or	a
	jr	z,ALI60
	cp	32
	jr	z,ALI60
	cp	47
	jr	nz,ALI50
ALI60:
	ld	a,(hl)	/* Cut the name there, saving the */
	ld	(hl),0x0	/* delimiter character, */
	ld	b,h
	ld	c,l
	pop	hl	/* HL = ENVNAME = the name: */
	push	af
	push	bc
	ld	de,XBUF1	/* look it up; the value goes to */
	call	GETALIAS	/* XBUF1 (null if no such alias). */
	pop	bc
	pop	af
	ld	(bc),a	/* Put the delimiter back. */
	ld	hl,(LINEADDR)	/* Point LINEADDR (the %n source */
	ld	(FIB2+1),hl	/* line) at the copied command, so */
	ld	hl,ENVNAME	/* that %n in the alias value picks */
	ld	(LINEADDR),hl	/* up the parameters typed after */
	ld	hl,XBUF2	/* the alias name (FIB2+1 is just */
	call	REPLACE	/* scratch for the old LINEADDR), */
	ld	hl,(FIB2+1)	/* expand the value from XBUF1 into */
	ld	(LINEADDR),hl	/* XBUF2, and restore LINEADDR. */
	pop	hl	/* HL = rest of the line. */
	ld	a,(XBUF1)
	pop	de	/* DE = start_cli of this command. */
	ld	c,0x0
	or	a	/* Null value: no such alias, leave */
	jr	z,ALI90	/* the command as it is. */
	push	de
	call	NCOPY	/* Delete the command (name and all */
	pop	hl	/* parameters) by copying the rest */
	push	hl	/* of the line down over it. */
	ld	de,XBUF2	/* Then insert the expanded alias */
	ld	a,(de)	/* value (length byte first) in its */
	or	a	/* place, byte by byte. */
	jr	z,ALI80
	inc	de
ALI70:
	ld	a,(de)
	or	a
	jr	z,ALI80
	ld	c,a
	call	INSBYTE
	inc	hl
	inc	de
	jr	ALI70

ALI80:
	ld	c,_CONST	/* Poll the console, so that CTRL-C / */
	call	BDOS	/* CTRL-STOP can break alias loops. */
	pop	de	/* Re-scan from the start_cli of the */
	jp	ALI10	/* spliced-in text (recursion). */

ALI90:
	call	RDCHAR	/* Skip to the next command: find the */
	jr	z,ALI100	/* next unquoted ^ (Z = end of the */
	jr	c,ALI90	/* line). */
	cp	94
	jr	nz,ALI90
	jp	ALI10

ALI100:
	ld	b,a	/* A=0, so B=0: 256 byte limit. */
	ld	de,LINEBUF	/* Copy the expanded line to LINEBUF. */
	pop	hl
ALI110:
	ld	a,(hl)
	ld	(de),a
	or	a
	jr	z,ALI120
	inc	hl
	inc	de
	dec	b
	jr	nz,ALI110
	ld	a,E_BUFUL	/* Line too long (over 255 chars). */
	ret

ALI120:
	ld	de,LINEBUF	/* Return DE -> the expanded line, */
	xor	a	/* no error. */
	ret

/* Split off the first of several ^-separated commands (new in */
/* 2.40): the line at (DE) is terminated at the first unquoted ^, and */
/* the address of what follows is stored in NEXTADDR - the main loop */
/* picks that up on the next time round, like a pipe continuation. No */
/* splitting is done when the SEPAR environment item is OFF. */

/* On entry, DE -> ASCIIZ command line. */
/* On exit,  DE is preserved; NEXTADDR = rest of the line, or 0 if none. */

MULTICMD:
	push	de
	xor	a
	bit	7,(iy+0x2A)	/* SEPAR OFF: no ^ splitting. */
	jr	nz,MUL20
	ld	c,0x0	/* Clear quotes flag. */
MUL10:
	call	RDCHAR	/* Find the first unquoted ^ */
	jr	z,MUL20	/* (Z = end of line: no separator). */
	jr	c,MUL10
	cp	94
	jr	nz,MUL10
	ex	de,hl
	dec	hl	/* Terminate the first command where */
	ld	(hl),0x0	/* the ^ was, */
	inc	hl
	call	GETCH	/* skip blanks after it, */
	jr	nz,MUL30	/* and save what follows - if */
MUL20:
	ld	h,a	/* anything - in NEXTADDR (A=0 */
	ld	l,a	/* here, so HL=0 = none). */
MUL30:
	ld	(NEXTADDR),hl
	pop	de
	ret

/* Remove the quote characters from the command line at (HL), in */
/* place. Quotes (" or ') protect text from the expansion, redirection */
/* and separator processing; by now they have served their purpose and */
/* are removed in pairs, keeping the text between them. An unmatched */
/* quote is removed too. Called just before DO_CMD. */

/* Z when the command at (HL) is a CALL statement of the kernel, by */
/* its name (cmd.c, KCALL), whose quotes are BASIC's. HL and DE are */
/* kept. */
ISCALL:
	push	hl
	call	GETCH
	call	KCALLQ
	pop	hl
	ret

/* Z when the word at (HL) is one of KCALLTAB, with its length in B. HL */
/* and DE are kept. */
KCALLQ:
	push	de
	push	hl
	ld	b,0
KQ10:
	ld	a,(hl)	/* The word ends at a separator, at "(", */
	cp	40	/* at ":" or at the end of the line. */
	jr	z,KQ20
	cp	58
	jr	z,KQ20
	call	SEP_Q
	jr	z,KQ20
	inc	hl
	inc	b
	jr	KQ10
KQ20:
	pop	hl
	push	hl
	ld	a,b
	or	a
	jr	z,KQ_NO
	dec	hl	/* COMPARE: DE -> before the word. */
	ex	de,hl
	ld	hl,KCALLTAB-2
	xor	a
KQ30:
	jr	nz,KQ_NO
	inc	hl
	inc	hl
	ld	a,(hl)
	or	a
	jr	z,KQ_NO
	call	COMPARE
	jr	c,KQ30
	xor	a	/* Z: found. */
	jr	KQ40
KQ_NO:
	or	1	/* NZ */
KQ40:
	pop	hl
	pop	de
	ret

UNQUOTE:
	ld	a,(hl)	/* Find the next quote character */
	inc	hl	/* (end of line: done). */
	or	a
	ret	z
	cp	0x22
	jr	z,UNQ10
	cp	39
	jr	nz,UNQUOTE
UNQ10:
	ld	b,a	/* B = the quote character. */
	ld	d,h
	ld	e,l
	dec	de	/* DE = position of the quote itself. */
UNQ20:
	ld	a,(hl)	/* Shift the quoted text down one */
	cp	b	/* place, over the opening quote, */
	jr	z,UNQ30	/* until the closing quote. */
	ld	(de),a
	or	a	/* Unmatched quote: the rest of the */
	ret	z	/* line has been shifted; done. */
	inc	hl
	inc	de
	jr	UNQ20

UNQ30:
	push	hl
UNQ40:
	inc	hl	/* Closing quote: remove it as well */
	ld	a,(hl)	/* by shifting the rest of the line */
	ld	(de),a	/* down over it, */
	inc	de
	or	a
	jr	nz,UNQ40
	pop	hl
	dec	hl	/* then continue scanning for more */
	jr	UNQUOTE	/* quoted sections. */

/* The %-expansion engine (2.31's REPLACE, much extended in */
/* 2.40/41). Copies the ASCIIZ string at (DE) into the buffer at (HL) */
/* (which gets a length byte followed by the text and a null - the */
/* WRCHAR format), expanding on the way: */

/* %n, %n&    batch parameters (n = 0 to 255, decimal), taken from the */
/* command line saved at (LINEADDR) by EXPAND below. %n& */
/* gives parameter n and all the following ones; %& means */
/* %1&. */
/* %%         a single % character. */
/* %NAME%     the value of environment item NAME (via _GENV), nothing */
/* if it is not set. If _GENV rejects the name the text is */
/* copied unchanged (less the opening %). */
/* %_NAME%    an internal variable: the handler from IVTAB is called */
/* and returns DE -> the ASCIIZ value. */
/* %@FUN[arg]% a function: the argument is first run through REPLACE */
/* itself (into a fresh buffer carved out of the scratch */
/* area chained through IX), then the handler from FNTAB is */
/* called with HL -> the expanded argument, returning DE -> */
/* the ASCIIZ result. */

/* While scanning for the % that closes a name, [ and ] are */
/* counted and any % inside brackets is skipped, so constructs like */
/* %@LEN[%PATH%]% nest properly. Characters inside single or double */
/* quotes are copied without any expansion (RDCHAR keeps the quote state */
/* in C). Unknown variable/function names expand to nothing. */

/* Called on every command line, on the PROMPT string, and */
/* recursively on alias values and function arguments. */

/* On entry, DE -> ASCIIZ input string. */
/* HL -> output buffer (the text is limited to 127 characters */
/* by WRCHAR). */
/* IX -> scratch buffer for nested expansion; the top level */
/* caller initialises it empty ((IX)=0, usually XBUF3). */
/* On exit,  HL is preserved and points to the output length byte. */
/* Z => OK, NZ => error code in A (eg. .BUFUL). */

REPLACE:
	xor	a
	ld	(hl),a	/* Initialise length byte. */
	ld	c,a	/* Not in quotes initially. */
	ld	(FIB2),a	/* FIB2+0 is scratch: the %n& flag. */
REP10:
	call	RDCHAR	/* Get character. */
	jp	c,RP30	/* Quoted characters are not expanded. */
	cp	37	/* Start of a % construct ? */
	jp	nz,RP30
	ld	a,(de)	/* Look at what follows the %. */
	inc	de
	cp	38	/* %& => all parameters (= %1&). */
	jr	z,REP20
	cp	48
	jr	c,RP20	/* Not a digit: try %name% etc. */
	cp	57+1
	jr	nc,RP20
	dec	de
	push	bc	/* Save quotes flag, */
	push	hl	/* output buffer pointer, */
	push	de	/* and command line pointer. */
	ex	de,hl
	call	GET8	/* Get the parameter number (0-255). */
	jr	z,REP30
	pop	de	/* Number no good: emit the digits as */
	pop	hl	/* ordinary text. */
	pop	bc
	ld	a,(de)
	inc	de
	jr	RP20

REP20:
	push	bc	/* (as above) */
	push	hl
	push	de
	ex	de,hl
	ld	a,0xFF	/* Flag 'expand all the following */
	ld	(FIB2),a	/* parameters as well', */
	ld	e,0x1	/* starting at parameter 1. */
REP30:
	ld	a,e	/* Parameter number, +1 as EXPAND */
	inc	a	/* wants it (1 => %0). */
	pop	de	/* Recover the pointers: DE = past */
	ex	de,hl	/* the number (as left in HL by */
	pop	hl	/* GET8), HL = output buffer, */
	pop	bc	/* C = quotes flag. */
	push	bc
	push	af
	ld	a,(de)	/* %n& (number followed by '&') ? */
	cp	38
	jr	nz,REP40
	ld	a,0xFF	/* Yes: set the 'all following' flag */
	ld	(FIB2),a	/* and swallow the &. */
	inc	de
REP40:
	pop	af
	push	de
	call	EXPAND	/* Expand parameter(s) from (LINEADDR). */
	pop	de
	pop	bc
	ret	nz	/* Return if error. */
	jr	REP10	/* Continue with the rest of the line. */

RP20:
	cp	37	/* %% => a single %. */
	jr	z,RP30
	dec	de
	push	bc	/* Save quotes flag and output buffer */
	push	hl	/* pointer. */
	xor	a
	ld	(ENVNAME),a
	ld	l,e	/* HL scans for the % that closes the */
	ld	h,d	/* name. */
	push	de	/* Save start_cli of the name. */
	ld	d,0x0	/* D = [] nesting depth. */
RPC10:
	ld	a,(hl)
	inc	hl
	or	a
	jr	z,RPC50	/* End of line: no closing %. */
	cp	91
	jr	nz,RPC20
	inc	d
RPC20:
	cp	93
	jr	nz,RPC30
	dec	d
RPC30:
	inc	d	/* (tests D without changing A) */
	dec	d
	jr	nz,RPC10	/* A % inside [] does not close the */
	cp	37	/* name - this is what lets */
	jr	nz,RPC10	/* %@FUN[..%VAR%..]% nest. */
	pop	de	/* DE = start_cli of the name. */
	push	hl	/* Save pointer past the closing %. */
	push	de
	dec	hl
	ld	(hl),0x0	/* Make the name ASCIIZ (the closing */
	ex	de,hl	/* % becomes the terminator). */
	ld	de,ENVNAME
	ld	a,(hl)
	cp	95	/* %_name% => internal variable. */
	jr	z,RPC60
	cp	64	/* %@FUN[..]% => function. */
	jr	z,RPC100
	ld	bc,0xFF6B	/* Else environment item: _GENV with */
	call	BDOS	/* B=255, value to ENVNAME. */
	jr	nz,RP28	/* Bad name: emit the text unchanged. */
	push	ix
RPC40:
	pop	ix	/* Common return path for env items, */
	pop	hl	/* internal variables and functions. */
	pop	hl	/* Recover the pointer past the */
	ex	(sp),hl	/* closing %, swapping it with the */
RP22:
	ld	a,(de)	/* saved output pointer: HL = the */
	inc	de	/* output buffer again. Then copy */
	call	WRCHAR	/* the ASCIIZ value at (DE) into */
	jr	nz,RP23	/* the output, until the null (or */
	jr	c,RP22	/* an error). */
RP23:
	pop	de	/* DE = past the closing %: continue */
	pop	bc	/* with the rest of the line. */
	ret	nz	/* Return if error. */
	jp	REP10

RPC50:
	pop	de	/* No closing %: drop the % and */
	jr	RP29	/* rescan from the character after. */

RP28:
	pop	de	/* _GENV did not like the name: put */
	pop	hl	/* the closing % back and re-emit */
	dec	hl	/* the text as it stands (less the */
	ld	(hl),37	/* opening %). */
RP29:
	pop	hl
	pop	bc
	ld	a,(de)
	inc	de
RP30:
	call	WRCHAR	/* Put character in the output buffer. */
	ret	nz	/* Return if error. */
	jp	c,REP10	/* Repeat for next character if not end. */
	ret	/* Else return with no error. */

/* %_NAME%: look up an internal variable (%_CWD%, %_TIME%, ...). */

RPC60:
	ex	de,hl	/* DE = the name (at the '_'). */
	push	de
	ld	b,0xFF	/* Measure the name: B = length not */
RPC70:
	inc	de	/* counting the leading _ (IVTAB */
	inc	b	/* names are stored without it, and */
	ld	a,(de)	/* COMPARE skips the character at */
	or	a	/* (DE) itself). */
	jr	nz,RPC70
	pop	de
	ld	hl,IVTAB-2	/* Look the name up in the internal */
	xor	a	/* variables table. */
RPC80:
	jr	nz,RPC90	/* (NZ from COMPARE => name shorter */
	inc	hl	/* than the rest of the table, */
	inc	hl	/* which is sorted by length) */
	ld	a,(hl)
	or	a	/* End of table: no such variable. */
	jr	z,RPC90
	call	COMPARE
	jr	c,RPC80
	ld	a,(hl)	/* Found: fetch the handler address */
	inc	hl	/* and 'call' it with a return */
	ld	h,(hl)	/* address of RPC40 - the handler */
	ld	l,a	/* returns DE -> the ASCIIZ value, */
	push	ix	/* which RPC40 copies to the */
	ld	de,RPC40	/* output. */
	push	de
	push	hl
	xor	a	/* Handlers are entered with A=0. */
	ret

RPC90:
	ld	de,CMDTEND	/* Unknown name: the value is the */
	push	ix	/* null string (CMDTEND is a zero */
	jr	RPC40	/* byte). */

/* %@FUN[argument]%: expand the argument, then call the function. */

RPC100:
	ex	de,hl	/* DE = the name (at the '@'). */
	push	de
	ld	b,0xFF	/* Measure the name up to the '[': */
RPC110:
	inc	de	/* B = length not counting the @ */
	inc	b	/* (FNTAB names are stored without */
	ld	a,(de)	/* it). */
	or	a
	jr	z,RPC160	/* No '[' at all: A=0 there makes */
	cp	91	/* RPC160 give the null value. */
	jr	nz,RPC110
	ex	de,hl	/* HL -> after the '[', DE = ENVNAME. */
	inc	hl
	push	bc	/* Save the name length, */
	push	hl	/* and the start_cli of the argument. */
	ld	d,0x1	/* D = bracket nesting depth. */
RPC120:
	ld	a,(hl)	/* Find the matching ']'. */
	inc	hl
	or	a
	jr	z,RPC140	/* End of line: no closing ']'. */
	cp	91
	jr	nz,RPC130
	inc	d
RPC130:
	cp	93
	jr	nz,RPC120
	dec	d
	jr	nz,RPC120
	dec	hl	/* Make the argument ASCIIZ (the ']' */
	ld	(hl),0x0	/* becomes the terminator). */
	push	ix	/* Expand the argument itself with a */
	pop	hl	/* recursive REPLACE, into a fresh */
	pop	de	/* buffer carved out just past the */
	push	ix	/* text already in the scratch */
	ld	c,(hl)	/* buffer at IX: */
	ld	b,0x0
	add	hl,bc	/* new buffer = IX + (IX) + 2. */
	inc	hl
	inc	hl
	push	hl
	pop	ix
	call	REPLACE
	jr	RPC150

RPC140:
	pop	hl	/* No matching ']': discard the */
	pop	hl	/* argument start_cli, the name length */
	pop	hl	/* and the name pointer, and give */
	jp	RP28	/* up on this % construct, */
/* re-emitting it as plain text. */
/* (2.41 fell into RPC150 here, */
/* loading the name length into IX */
/* - the output pointer - and */
/* leaving the stack skewed.) */

RPC150:
	pop	ix	/* Scratch buffer pointer back. */
	jp	nz,RP29
	pop	bc	/* Recover the name length, and */
	ld	a,b	/* juggle the registers into: B = */
	ex	af,af	/* name length (for COMPARE), BC = */
	ld	a,(hl)	/* the expanded argument buffer */
	ld	b,h	/* (via A'), A = the expanded */
	ld	c,l	/* argument's length. */
	ex	af,af
	ld	b,a
	ld	a,h
	ex	af,af
RPC160:
	pop	de	/* DE = the function name (at '@'). */
	or	a	/* No (or empty) [argument] => the */
	jr	z,RPC90	/* null value. */
	ld	hl,FNTAB-2	/* Look the name up in the functions */
	xor	a	/* table (same scheme as IVTAB */
RPC170:
	jr	nz,RPC90	/* above; not found => the null */
	inc	hl	/* value). */
	inc	hl
	ld	a,(hl)
	or	a
	jr	z,RPC90
	call	COMPARE
	jr	c,RPC170
	ex	af,af	/* Found: BC -> the expanded argument */
	ld	b,a	/* text (skipping its length byte), */
	inc	bc
	push	bc
	ld	c,(hl)	/* fetch the handler address, */
	inc	hl
	ld	b,(hl)
	pop	hl	/* HL -> the argument, and 'call' the */
	ld	de,RPC40	/* handler with RPC40 as return */
	push	ix	/* address - it returns DE -> the */
	push	de	/* ASCIIZ result, which RPC40 */
	push	bc	/* copies to the output. */
	ret

/* This routine is called during the command line parsing to expand  the */
/* user's batch file replacable parameters, accessed as %0 to %9. */
/* When  the  batch  file  was  invoked, the command line was saved in a */
/* buffer and the pointer PERC0 pointed to the start_cli of it. When not in a batch */
/* file,  PERC0  points  to a null (a dummy null command line) so that %0 to %9 */
/* are replaced by a null string. */
/* On entry, B is the number of the parameter, 1 to 10 for parameters %0 */
/* to %9. The length byte of the current command line is saved, and  the  first */
/* parameter expanded from the command at (PERC0). Then B is decremented and if */
/* not 0, then the old length byte is restored which causes the  just  expanded */
/* parameter  to  be  ignored, and then the next parameter is expanded.  When B */
/* decrements to 0 the length byte is  not  restored,  thus  making  the  newly */
/* expanded  parameter part of the command line. This is not the most efficient */
/* way of doing it but it is adequate. */
/* On entry, B is the parameter number required (1 to 10). */
/* HL points to the length byte of the new expanded command line. */
/* On exit,  HL is preserved and the parameter has been expanded. */
/* AF = error code. */
EXPAND:
	ld	b,a	/* Save parameter number, 1 => %0. */
	ld	c,0x0	/* Not in quotes initially. */
	ld	de,(LINEADDR)	/* Point to parameter's command line. */
	ld	a,(hl)	/* Save current length byte. */
	ex	af,af
EXP10:
	call	RDCHAR
	jr	c,EXP20
	cp	47
	jr	z,GOTSEP
	call	SEP_Q
	jr	nz,EXP20
GOTSEP:
	ex	de,hl
	dec	hl
	push	bc
	call	GETCH
	pop	bc
	ex	de,hl
	djnz	NXTPAR
	ld	a,(FIB2)
	or	a
	ret	z
	dec	de
	ld	a,(de)
	call	SEP_Q
	jr	z,GOT10
	inc	de
GOT10:
	ld	a,(de)
	inc	de
	call	WRCHAR
	ret	nz
	jr	c,GOT10
	ret

NXTPAR:
	ex	af,af
	ld	(hl),a	/* Restore old command line. */
	ex	af,af
	ld	a,(de)	/* Get first character of next param. */
	cp	47	/* Fiddle to make sure / options are */
	jr	nz,EXP10	/* separate parameters. */
	inc	de
EXP20:
	call	WRCHAR	/* Put character in buffer. */
	ret	nz	/* return if error. */
	jr	c,EXP10	/* Repeat for next character if not end. */
	ret	/* Else return with no error. */

/* This routine is called after all the other  parameter  expansion  has */
/* been  performed when parsing a command line. It removes all re-direction and */
/* piping information from the command line, so that commands and  programs  do */
/* not know anything about them. */
/* On entry, DE points to the first character of the ASCIIZ command line. */
/* HL points the start_cli of a buffer for the new command line. */
/* On exit,  AF = error code. */
/* HL is preserved, and points to the length byte of the new command. */
/* The actual entry point is at REDIRECT. */
BADFN:
	ld	a,E_IFNM
	or	a
	ret

REDIRECT:
	xor	a
	ld	(ENVDATA),a	/* No output redirection yet. */
	ld	(ENVNAME),a	/* No input redirection yet. */
	ld	c,a	/* Clear quotes flag. */
	ld	(hl),a	/* Initialise length byte. */
RED10:
	call	RDCHAR
	jr	c,NXTRED
	bit	7,(iy+0x0)
	jr	nz,NXTRED
	cp	60
	jr	z,RED20
	cp	62
	jr	nz,NXTRED
	push	de
	exx
	ld	hl,ENVDATA
	jr	RED30

RED20:
	push	de	/* Save start_cli of input filename. */
	exx	/* Save other registers. */
	ld	hl,ENVNAME	/* Copy input filename to BUFF2. */
RED30:
	ex	(sp),hl	/* Save buffer ptr, get filename. */
	push	hl	/* Save it again. */
	cp	(hl)	/* Skip double >> and <<. */
	jr	nz,NDBL
	inc	hl
NDBL:
	call	GETCH	/* Remove spaces after > or <. */
	ex	de,hl	/* DE -> filename to parse. */
	ld	bc,_PARSE	/* Parse redirection filename. */
	ld	a,0x39	/* Error type = redirection. */
	ld	(STRCODE),a
	call	BDOS
	ex	af,af
	ld	a,b	/* Get parse flags. */
	pop	bc	/* Get back pointer to filename start. */
	pop	hl	/* Get back buffer pointer. */
	ex	af,af
	ret	nz	/* Return if error. */
	ex	af,af
	bit	5,a
	jr	nz,BADFN	/* no filename and no extension. */
	and	0x18
	jr	z,BADFN
	push	de	/* Save pointer to terminating char. */
	ex	de,hl	/* HL -> end of filename, DE -> buffer. */
	sbc	hl,bc	/* HL = size of filename. */
	push	bc	/* Save start_cli of filename. */
	ex	(sp),hl	/* Get start_cli, save size. */
	pop	bc	/* Get size. */
	jr	z,NOFN	/* Go if null filename. */
	ldir	/* Copy filename to buffer. */
NOFN:
	xor	a
	ld	(de),a	/* Terminate with a null. */
	exx	/* Get back command line pointers. */
	pop	de	/* Continue after filename. */
	dec	a
	ld	(STRCODE),a	/* Normal errors again. */
	jr	RED10	/* Continue with rest of command line. */

NXTRED:
	call	WRCHAR
	ret	nz
	jr	c,RED10
	ld	a,0x39
	ld	(STRCODE),a
	exx
	ld	hl,ENVDATA
	ld	a,(hl)
	or	a
	jr	z,GOTOUT
	push	hl
	ld	bc,0x145
	call	BDOS
	pop	hl
	ret	nz
	ld	a,(hl)
	cp	62
	jr	nz,CRTOUT
	inc	hl
	push	hl
	call	GETCH
	ex	de,hl
	ld	c,_OPEN
	ld	a,0x6
	call	BDOS
	pop	hl
	cp	E_NOFIL
	jr	z,CRTOUT
	or	a
	ret	nz
	ld	bc,0x14A
	ld	a,0x2
	sbc	hl,hl
	ld	e,l
	ld	d,h
	call	BDOS
	ret	nz
	jr	GOTOUT

CRTOUT:
	call	GETCH	/* Allow spaces etc. after '>' and '>>'. */
	ex	de,hl
	ld	bc,_CREATE
	ld	a,0x6	/* Inheritable, not read. */
	call	BDOS
	ret	nz	/* Return if can't create it. */
GOTOUT:
	ld	hl,ENVNAME	/* Point to input filename. */
	ld	a,(hl)
	or	a
	jr	z,GOTIN	/* Go if no input redirection. */
	push	hl
	ld	bc,_CLOSE	/* Close standard input. */
	call	BDOS
	pop	hl
	ret	nz	/* Return if error. */
	ld	a,(hl)	/* Double << ? */
	cp	60
	jr	nz,OPNIN	/* Go if not. */
	inc	hl	/* Skip last < character. */
OPNIN:
	call	GETCH	/* Allow spaces after '<'. */
	ex	de,hl
	ld	c,_OPEN	/* Attempt to open file. */
	ld	a,0x5	/* Inheritable, not write. */
	call	BDOS
	ret	nz
	bit	7,b	/* 'File not found' if this is */
	ld	a,E_NOFIL	/* sub-directory. */
	ret	nz
GOTIN:
	exx	/* Restore command line pointers. */
	ld	a,0xFF	/* Error type = normal again. */
	ld	(STRCODE),a
	ret	/* With error code. */

/* This routine is called to set up any piping that is necessary. */
/* On entry, DE -> command line. */
/* On exit, command is terminated at |. */
PIPE:
	ld	a,0x3A	/* Set error type to piping error. */
	ld	(STRCODE),a
	xor	a
	ld	c,a	/* Zero quotes flag. */
	ld	l,a
	ld	h,a
	ld	(PIPEADDR),hl	/* Assume no following command. */
	ld	a,(OUTHNDL)	/* Save current pipe output. */
	ex	af,af
RDPIPE:
	call	RDCHAR
	jr	c,NPIPE
	bit	7,(iy+0x0)
	jr	nz,NPIPE
	cp	124
	jr	nz,NPIPE
	ld	l,e
	ld	h,d
	call	GETCH
	ld	(PIPEADDR),hl
	dec	de
	xor	a
	ld	(de),a
	call	TEMPFILE
	ret	nz
	ld	a,b
	ld	(OUTHNDL),a
	jr	DOPIPE

NPIPE:
	or	a	/* End of command line ? */
	jr	nz,RDPIPE	/* Check next character for | if not. */
	ld	(OUTHNDL),a	/* Last in pipeline, so no output file. */
DOPIPE:
	ex	af,af
	or	a
	jr	z,FIRSTP	/* Go if no previous command in pipe. */
	ld	(INHNDL),a	/* Else make last output this input. */
	ld	b,a
	xor	a	/* Position file ptr to file start. */
	ld	l,a
	ld	h,a
	ld	e,a
	ld	d,a
	ld	c,_SEEK
	call	BDOS
	ret	nz
FIRSTP:
	ld	a,(OUTHNDL)	/* If no piping at all being done, then */
	ld	hl,INHNDL	/* don't fork. */
	or	(hl)
	jr	z,PIPRET
	ld	c,_FORK	/* Do fork for piping. */
	call	BDOS
	ret	nz
	ld	a,b
	ld	(PIPEID),a	/* Save process id for pipe. */
	ld	a,(INHNDL)	/* Get input file handle. */
	or	a	/* First file in pipe ? */
	jr	z,CLOSOUT	/* Go if yes. */
	push	af	/* Else close standard input and */
	ld	bc,_CLOSE	/* dup the input handle. */
	call	BDOS
	pop	bc
	ld	c,_DUP
	call	z,BDOS
	ret	nz
CLOSOUT:
	ld	a,(OUTHNDL)	/* Get output file handle. */
	or	a	/* Last file in pipe ? */
	jr	z,PIPRET	/* Go if yes. */
	push	af	/* Else close standard output */
	ld	bc,0x145	/* and dup the output handle. */
	call	BDOS
	pop	bc
	ld	c,_DUP
	call	z,BDOS
	ret	nz
PIPRET:
	ld	a,0xFF	/* Reset error type. */
	ld	(STRCODE),a
	xor	a	/* No error. */
	ret

TEMPFILE:
	ld	hl,PIPEFN+7
INCDIG:
	ld	a,(hl)	/* temporary piping filename. */
	inc	a
	ld	(hl),a
	cp	57+1
	jr	c,DIGOK	/* Go if digit '0' - '9'. */
	ld	(hl),48	/* If it was >='9', then set it to '0' */
	dec	hl	/* and repeat for next character. */
	jr	INCDIG

DIGOK:
	ld	hl,TEMP_S	/* Read the TEMP environment string to */
	call	GENV2	/* find out where to create it. */
	ld	bc,_PARSE
	call	BDOS
	ret	nz
	ld	a,b	/* A=parse flags. */
	and	0x18	/* If non-null filename, then add a */
	jr	z,NULLFN	/* '\'. */
	ld	a,92
	ld	(de),a
	inc	de
NULLFN:
	ld	hl,PIPEFN	/* Copy temporary filename to end of */
	ld	bc,0xC	/* TEMP pathname. */
	ldir
	xor	a
	ld	(de),a	/* Terminate the string. */
	ld	de,ENVDATA	/* Attempt to create the file, */
	ld	bc,0x8044	/* but don't overwrite any */
	ld	a,0x4	/* existing file of the */
	call	BDOS	/* same name. */
	ret	z
	cp	E_FILEX	/* If the file already exists, then */
	jr	z,TEMPFILE	/* loop back and try another filename. */
	ret	/* Else return the error. */

/* This routine is called after executing a command  and  printing  it's */
/* error  message  if  appropriate,  and  it  deals  with  various  tidying  up */
/* operations which are necessary after piping the output or input of a command */
/* On exit, DE -> next command in pipe, or 0 if none. */
UNPIPE:
	ld	hl,PIPEID
	ld	b,(hl)
	xor	a
	ld	(hl),a	/* (not forked now) */
	or	b
	ld	c,_JOIN
	call	nz,BDOS	/* Do the join if yes. */
	ret	nz
	ld	hl,INHNDL
	ld	b,(hl)
	xor	a
	ld	(hl),a
	or	b
	ld	c,_HDELETE
	call	nz,BDOS
	ret

DELPIPE:
	ld	hl,0x0	/* Abandon pipe. */
	ld	(PIPEADDR),hl
	ld	hl,INHNDL
	ld	b,(hl)
	xor	a
	ld	(hl),a
	or	b
	ld	c,_HDELETE	/* Delete input pipe handle, if any. */
	call	nz,BDOS	/* (error ignored) */
	ld	hl,OUTHNDL
	ld	b,(hl)
	xor	a
	ld	(hl),a
	or	b
	ld	c,_HDELETE	/* Delete output pipe handle, if any. */
	call	nz,BDOS	/* (error ignored) */
	ld	hl,PIPEID
	ld	b,(hl)
	xor	a
	ld	(hl),a
	or	b
	ld	c,_JOIN
	call	nz,BDOS	/* Join, if forked. */
	ret

/* Get the next command line character, tracking quoted text for */
/* all the line scanning routines above. 2.31 additionally handled */
/* 16-bit Kanji characters here through _CHKCHR; 2.41 assumes single */
/* byte characters, and adds ' as a quote character. */

/* On entry, DE -> next character; C = quote state: the active quote */
/* character, or 0 when outside quotes (callers initialise */
/* it to 0). */
/* On exit,  A = the character, DE advanced, C updated. */
/* Z, NC  => end of line (the null). */
/* Cy     => the character is quoted, or is a quote character */
/* itself: not to be interpreted (the quotes stay in */
/* the line until UNQUOTE removes them). */
/* NZ, NC => ordinary unquoted character. */

RDCHAR:
	ld	a,(de)	/* Get character. */
	inc	de
	or	a	/* End of line ? */
	ret	z
	inc	c	/* In quotes at the moment ? */
	dec	c
	jr	z,RDC10
	cp	c	/* Yes: only the matching quote */
	scf	/* character ends them. */
	ret	nz
	ld	c,0x0	/* Closing quote: quotes off, but the */
	or	a	/* quote itself returns Cy too. */
	scf
	ret

RDC10:
	ld	c,a	/* Not in quotes: a " or ' opens */
	cp	0x22	/* them (C = the quote character */
	jr	z,RDC20	/* to match). */
	cp	39
	jr	z,RDC20
	ld	c,0x0	/* Ordinary character: NZ, NC. */
	or	a
	ret

RDC20:
	or	a	/* Opening quote: Cy. */
	scf
	ret

/* Write the character in A on the end of the command line whose */
/* length byte is at (HL). Only AF is corrupted. */

/* On exit, NZ => A = .BUFUL (line longer than 127 characters). */
/* Z, Cy => character stored, not at the end of the line yet. */
/* Z, NC => the null terminator was stored: end of line. */

WRCHAR:
	bit	7,(hl)
	jr	nz,BUFUL
	push	bc	/* Save BC. */
	ld	c,(hl)
	ld	b,0x0	/* BC = offset to next buffer position. */
	inc	bc
	add	hl,bc
	ld	(hl),a	/* Put character in buffer. */
	sbc	hl,bc	/* Restore HL. */
	pop	bc	/* Restore BC. */
	or	a	/* Null (end of line) ? */
	ret	z	/* Return with no error if yes (NC). */
	inc	(hl)	/* Else include character in length. */
	xor	a	/* No error, NC. */
	scf	/* Cy => not end of line. */
	ret

BUFUL:
	ld	a,E_BUFUL
	ret	/* NZ => error. */

XORET:
	xor	a
	ret

DO_CMD:
	call	GETCH
	call	KCALLQ	/* A CALL statement of the kernel, */
	jr	nz,DO_CMD_WORD	/* by its name (cmd.c, KCALL). */
	push	hl
	ld	hl,(IFFADDR)	/* (not while IFF skips) */
	bit	0,(hl)
	pop	hl
	jr	nz,XORET
	jp	KCALL
DO_CMD_WORD:
	ex	de,hl
	push	de
	ld	bc,_PARSE
	call	BDOS
	ld	(iy+0xA),b
	ld	(iy+0xB),c
	ex	(sp),hl
	ex	de,hl
	pop	bc
	ret	nz
	sbc	hl,de
	ld	a,l
	add	hl,de
	ld	(PATHLEN),a
	dec	hl
	ld	a,(hl)
	inc	hl
	cp	92
	jr	nz,DOC20
	push	hl
	ld	hl,(IFFADDR)
	bit	0,(hl)
	pop	hl
	jr	nz,DOC20
DOC10:
	push	de
	ld	hl,IY_CHDIR
	jr	DCC10
DOC20:
	ld	a,(PRSFLAGS)
	bit	6,a
	jr	nz,DOC10
	exx
	bit	2,a
	jr	z,DOC30
	bit	0,a
	jr	nz,DOC30
	exx
	call	GETCH
	jr	nz,BADRV
	ld	hl,(IFFADDR)
	bit	0,(hl)
	ret	nz
	ld	a,(LOGDRV)
	dec	a
	ld	e,a
	ld	c,_SELDSK
	call	BDOS
	ld	c,_ERROR
	call	BDOS
	ld	a,b
	ret

DOC30:
	bit	0,a
	jr	z,XORET
	bit	3,a
	jp	z,BADCMDZ
	and	0x40
BADRV:
	ld	a,E_BADCMD	/* or '..' given. */
	ret	nz
	exx	/* Get registers. */
	dec	de	/* Point to length byte of command. */
	push	hl	/* Save pointer to start_cli of parameters. */
	push	bc	/* Save pointer to start_cli of last item. */
	ld	a,(PATHLEN)	/* Get length of first word. */
	ld	b,a	/* B=length of command. */
	ld	hl,CMDTAB-2	/* First test for an internal command. */
	xor	a	/* Set Z for loop entry. */
DC10:
	jr	nz,NOTINT
	inc	hl
	inc	hl
	ld	a,(hl)
	or	a
	jr	z,NOTINT
	call	COMPARE
	jr	c,DC10
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	pop	bc
DCC10:
	ld	bc,IY_ELSE
	sbc	hl,bc
	add	hl,bc
	jr	z,DCC20
	ld	bc,IY_ENDIFF
	or	a
	sbc	hl,bc
	add	hl,bc
	jr	z,DCC20
	ld	bc,IY_IFF
	or	a
	sbc	hl,bc
	add	hl,bc
	jr	z,DCC20
	push	hl
	ld	hl,(IFFADDR)
	bit	0,(hl)
	pop	hl
	jr	z,DCC20
	pop	de
	xor	a
	ret

DCC20:
	ld	bc,IY_ECHO
	or	a
	sbc	hl,bc
	add	hl,bc
	jr	z,DCC30
	ld	bc,IY_ECHOS
	or	a
	sbc	hl,bc
	add	hl,bc
	ex	(sp),hl
	jr	nz,DCC40
	ex	(sp),hl
DCC30:
	ex	(sp),hl
	ld	a,(hl)
	call	BLANK_Q
	jr	nc,DCC40
	inc	hl
	.db	0x6
DCC40:
	or	a
	call	nc,GETCH
	xor	a
	ld	(DIRFLAG),a
	ld	b,a
	dec	a
	ret

/* Not an internal command, so look for a command file on disk. */
/* First, the user's drive/path is copied into ENVNAME and null */
/* terminated. The filename - wildcards are allowed in it - is copied */
/* into XBUF1, and if no extension was given '.*' is appended so that */
/* any executable extension can match. The routine FNDCMD, which looks */
/* for a command file on disk, then concatenates them again and does */
/* 'search for first' and 'search for next' calls. If a .COM, .BAT or */
/* .BTM file is found, then it is executed (EXECMD below); a file whose */
/* extension is an 'executable extension' alias re-enters the dispatcher */
/* from within FNDCMD instead (see GOTFIL). Otherwise, if a drive/path */
/* was specified by the user, then an 'unrecognised command' error is */
/* given. If the user did not give a drive/path, then the current PATH */
/* is searched. Each path item in the PATH is copied in turn to ENVNAME */
/* and FNDCMD again called. If any error occurs from FNDCMD whilst */
/* searching the PATH items, then it is ignored and the next item */
/* searched. Such errors are likely to be 'invalid drive' or 'invalid */
/* pathname', which can result from invalid paths or non-existant paths */
/* in the PATH string. */

NOTINT:
	pop	bc	/* BC -> last item. */
	pop	hl	/* HL -> start_cli of parameters. */
	push	hl
	ld	hl,(IFFADDR)	/* In IFF 'skipping' mode external */
	bit	0,(hl)	/* commands are not even looked */
	pop	hl	/* for. */
	ret	nz
	inc	de	/* DE -> first character of command. */
	push	hl
	push	bc
	push	de
	exx	/* (the old HL/BC/DE stay in the */
	pop	de	/* alternate set: HL' = parameters) */
	pop	hl	/* HL -> start_cli of last item. */
	push	hl	/* Save again. */
	xor	a	/* NC, A=0. */
	sbc	hl,de	/* Calculate size of given drive/path */
	ld	c,l	/* (NB. may be zero). */
	ld	b,h
	ld	hl,ENVNAME	/* Copy given drive/path to ENVNAME. */
	ex	de,hl
	jr	z,NDP	/* Go if no drive/path. */
	ldir
NDP:
	ld	(de),a	/* Terminate with a null. */
	pop	de	/* DE -> start_cli of last item. */
	pop	hl	/* HL -> terminating character. */
	sbc	hl,de	/* Calculate size of given filename. */
	ld	c,l
	ld	b,h
	ld	hl,XBUF1	/* Copy given filename to BUFF3. */
	push	hl
	ex	de,hl
	jr	z,NFN	/* Go if no filename (should not occur). */
	ldir
NFN:
	ld	(de),a	/* Terminate with a null. */
	ex	de,hl
	pop	de
	bit	4,(iy+0xA)	/* If no extension was given, look */
	jr	nz,GOTEXT	/* for '<command>.*' so that any */
	ld	(hl),46	/* executable extension matches. */
	inc	hl
	ld	(hl),42
	inc	hl
	ld	(hl),0x0
GOTEXT:
	call	FNDCMD	/* Look for command. */
	jr	z,EXECMD	/* Execute command if file found. */
	cp	E_NOFIL
	ret	nz	/* Return error if not 'file not found'. */
	ld	a,(PRSFLAGS)	/* Get parse flags for command. */
	and	0x6	/* If drive or path specified, then */
	ld	a,E_BADCMD	/* don't search the current PATH. */
	ld	hl,PATH_S	/* Get the current PATH environment */
	call	z,GENV2	/* string to BUFF1. */
	ret	nz
	ex	de,hl	/* HL -> PATH string in BUFF1. */
USEPTH:
	call	GETCH	/* Ignore leading separators. */
BADCMDZ:
	ld	a,E_BADCMD	/* Command file not found if end of */
	ret	z	/* PATH string. */
	ld	bc,ENVNAME	/* Copy next item to ENVNAME. */
	call	CPYSTR
	ret	c	/* Return if fatal error. */
	ld	(VALUEL),hl	/* Save pointer to next item in PATH. */
	call	FNDCMD	/* Look for command with this path. */
	ld	hl,(VALUEL)	/* If still not found, then look */
	jr	nz,USEPTH	/* again with next item from PATH. */

/* A command file was found, so execute it. FIB1 is the File Info */
/* Block for the file, and FILEBUF holds its parsed 8+3 name. */

/* On entry, C is set if a batch file (.BAT or .BTM) was found, else a */
/* .COM file (the FNDCMD/COMBAT flags). */

EXECMD:
	jr	nc,EXECOM	/* Go and execute if a .COM file. */
	ld	hl,PIPEID	/* If batch command was piped, then */
	ld	b,(hl)	/* just ignore it by joining again */
	xor	a	/* (batch files can't be piped). */
	ld	(hl),a
	or	b
	ld	c,_JOIN
	call	nz,BDOS	/* (error ignored) */
	ld	a,(BATHNDL)	/* If not already in a batch file, */
	inc	a	/* then just open batch file. */
	jr	z,OPNBAT
	inc	a	/* If the old batch file was a .BTM */
	call	z,FREEBTM	/* (#FE), release its segment. */
	ld	a,(REDIRID)	/* Join the newly-forked process. */
	ld	b,a
	ld	c,_JOIN
	call	BDOS	/* (error ignored) */
	ld	a,(REDIRID2)	/* Set up REDIRID to process id of */
	ld	(REDIRID),a	/* first batch file. */
	ld	a,(BATHNDL)	/* Close the old batch file - unless */
	cp	0xFE	/* it was a .BTM, which has no file */
	jr	z,OPNBAT	/* handle. */
	ld	b,a
	ld	c,_CLOSE
	call	BDOS	/* (error ignored) */
OPNBAT:
	ld	a,0x3B	/* Error type = batch file error. */
	ld	(STRCODE),a
	ld	hl,REDIRID
	ld	a,(hl)	/* Save process id for batch process. */
	ld	(REDIRID2),a
	xor	a
	ld	(hl),a
	ld	de,FILEBUF+7	/* Is the batch file found a .BTM ? */
	ld	hl,BTMEXT_S	/* (FILEBUF was parsed by COMBAT) */
	ld	b,(hl)
	call	COMPARE
	jr	c,OPN10	/* No: open it as a plain .BAT file. */
	call	OPENBTM	/* Yes: load it whole into a mapper */
	ld	b,0xFE	/* segment; the pseudo-handle #FE */
	jr	OPN20	/* marks 'batch file is a .BTM'. */

OPN10:
	ld	de,FIB1	/* Attempt to open new batch file */
	ld	a,0x1	/* (can't write to it). */
	ld	c,_OPEN
	call	BDOS
OPN20:
	ld	(ERRCODE),a	/* End batch files if error (none */
	ret	nz	/* open now !) but print error msg. */
	ld	l,a	/* Initialise batch file buffer to */
	ld	h,a	/* empty. */
	ld	(BATLINLEN),hl
	dec	a	/* Reset error type. */
	ld	(STRCODE),a
	ld	a,b	/* Remember handle for new batch file */
	ld	(BATHNDL),a	/* (#FE for a .BTM). */
	exx
	push	de	/* Get pointer to start_cli of command */
	exx	/* (kept in DE'). */
	pop	hl
	ld	de,ORIGLINE	/* Copy command line to ORIGLINE and */
	ld	(LINEADDR),de	/* save pointer to start_cli as %0. */
	jp	NCOPY

EXECOM:
	ld	hl,EXPERT_S
	call	ON_Q	/* if "EXPERT" switch is ON. */
	jr	nc,EXPERT
	ld	a,(FIB1+25)	/* Otherwise look at the media where */
	ld	l,a	/* the .COM file was found and */
	ld	de,ENVDATA	/* if it is formatted by MSX-DOS2 */
	ld	c,_DPARM	/* (by checking the volume_id field) */
	call	BDOS	/* we can proceed. */
	ret	nz	/* Report any errors. */
	ld	a,(ENVDATA+20)	/* We had better define "FIB_VOLUME_ID". */
	bit	7,a	/* This is not actuall a */
	ld	a,E_BADVER	/* "Wrong DOS version" what the error */
	ret	nz	/* code was intended for. */
EXPERT:
	ld	c,_FORK
	call	BDOS	/* so that the corresponding join will */
	ret	nz	/* tidy up it's open files. */
	ld	a,b
	ld	(EXECID),a	/* Save id of transient program process. */
	ld	de,FIB1	/* Attempt to open command file. */
	ld	c,_OPEN
	ld	a,0x1	/* Read only. */
	call	BDOS
	ret	nz	/* Return if error. */
	ld	a,b
	ex	af,af
	ld	hl,ENVDATA	/* Set up whole path string in BUFF with */
	ld	a,(LOGDRV)	/* a drive : \ at the start_cli, so that */
	add	a,64	/* programs can find out where they */
	ld	(hl),a	/* were loaded from. */
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),92
	inc	hl
	ex	de,hl
	ld	c,_WPATH
	call	BDOS
	ret	nz
	ld	de,FIB1+1	/* Copy upper-case filename in FIB on */
CPYFN:
	ld	a,(de)
	ld	(hl),a
	inc	de
	inc	hl
	or	a
	jr	nz,CPYFN
	ld	de,ENVDATA
	ld	hl,PROG_S
	ld	c,_SENV
	call	BDOS
	exx
	push	hl
	exx
	pop	de
	push	de
	ld	hl,PARAM_S
	ld	c,_SENV
	call	BDOS
	pop	hl
	call	LDCOME
	ret	nz
	ld	a,(SHRAMFL)	/* With SHELLRAM OFF the variables are */
	or	a	/* not pushed onto the segment's */
	jr	nz,EXE50	/* swap stack but saved whole */
	call	SETPG2	/* below the resident code. */
	ld	de,(ALIEND+0x8000)
	ld	hl,(VAREND+0x8000)
	res	7,h
	call	RSTPG2
	or	a
	sbc	hl,de
	ld	de,BUFFER1-EXITADDR
	call	COMPARE4
	ld	a,E_NORAM
	ret	c
	call	SETPG2
	ld	de,(VAREND+0x8000)
	push	de
	ld	hl,BUFFER1-1
	ld	bc,BUFFER1-EXITADDR
	lddr
	ex	de,hl
	pop	de
	ld	(hl),d
	dec	hl
	ld	(hl),e
	dec	hl
	ld	(VAREND+0x8000),hl
	call	RSTPG2
	ld	de,(EXITADDR)
	ld	hl,EXITADDR-1
	ld	bc,EXITADDR-BOOTSTRAP+1
	lddr
	jr	EXE60

EXE50:
	ld	de,(EXITADDR)	/* SHELLRAM OFF: the whole variable */
	ld	hl,BUFFER1-1	/* region goes below the resident */
	ld	bc,BUFFER1-BOOTSTRAP	/* code (the ENDTPA ceiling */
	lddr	/* keeps the slot out of the */
/* TPA), as COMMAND 2.31 did. */
EXE60:
	ld	hl,0xFFD8
	add	hl,de
	ex	de,hl
	ld	e,0x8
	ld	hl,(0x6)
	ld	l,e
	ld	bc,0x9
	lddr
	push	de
	inc	d
	ld	e,0x6
	ld	(0x6),de
	xor	a
	ld	(0x3),a
	ld	a,(CURDRIVE)
	dec	a
	ld	(0x4),a
	ld	de,0x0
	ld	c,_DEFAB
	call	BDOS
	pop	de
	dec	d
	ld	hl,LDCOME-1
	ld	bc,0x59
	lddr
	inc	de
	push	de
	ret

	ld	sp,(ENDTPA)
	push	de
	ld	hl,STACK-1
	ld	bc,STACK-START_cli
	lddr
	inc	de
	ex	de,hl
	ex	(sp),hl
	dec	h
	push	hl
	ex	af,af
	ld	b,a
	push	bc
	ld	c,_READ
	ld	de,0x100
	call	BDOS
	pop	bc
	pop	de
	jr	nz,CPY10
	sbc	hl,de
	ld	a,E_NORAM
	jr	z,CPY10
	ld	c,_CLOSE
	call	BDOS
	jr	nz,CPY10
	ld	de,0x80
	ld	c,_SETDTA
	call	BDOS
	ld	a,0xFF
	ld	(0x37),a
	ld	de,(0x1)
	dec	de
	dec	de
	dec	de
	dec	de
	ld	hl,(0x6)
	ld	l,0x0
	ld	sp,hl
	xor	a
	ld	b,a
	ld	l,a
	ld	h,a
	ld	c,0xFF
	push	hl
	jp	0x100

CPY10:
	ld	b,a
	ld	c,_TERM
	jp	BDOS

LDCOME:
	ex	de,hl
	ld	hl,0x80	/* Zero FCBs. */
	ld	b,0x24
	xor	a
FILFCB:
	dec	hl
	ld	(hl),a
	djnz	FILFCB
	push	de	/* Save ptr to start_cli of parameters. */
	call	SETFCB	/* Set up first FCB. */
	jr	nz,FCBERR
	ex	de,hl	/* Skip separators. */
	call	GETCH
	ex	de,hl
	ld	hl,0x6C
	call	SETFCB	/* Set up second FCB. */
FCBERR:
	pop	hl	/* HL -> command line again. */
	ret	nz
	ld	bc,0x80	/* Copy & upper-case parameters to 80H. */
	xor	a
	ld	d,a	/* Initialise character flags. */
	dec	a
	ld	(bc),a	/* Initialise count. */
	inc	bc
CPYCMD:
	ld	e,(hl)	/* Get character. */
	push	hl
	push	bc
	ld	hl,0x80	/* Increment count in anticipation. */
	inc	(hl)
	ld	c,_CHKCHR	/* Get upper cased character. */
	ld	hl,UPPER_S	/* Upper case the character only */
	call	ON_Q	/* if upper casing is ON. */
	ccf
	sbc	a,a
	call	nz,BDOS
	pop	bc
	pop	hl
	ret	nz
	or	e	/* Get character, test for end of line. */
	ld	(bc),a
	ret	z	/* Ret with no error if done. */
	inc	bc	/* Else do next. */
	inc	hl
	jr	CPYCMD

SETFCB:
	ex	de,hl
	call	GETCH	/* Skip separators. */
	ex	de,hl
	push	hl	/* Save FCB pointer. */
	ld	bc,_PARSE
	call	BDOS	/* Do a parse path on parameter. */
	ex	de,hl	/* DE -> start_cli of last item. */
	pop	hl	/* Get pointer to CP/M FCB. */
	ret	nz
	bit	2,b
	jr	nz,GOTDRV	/* Go if yes, else use 0. */
	ld	c,0x0	/* 0 => use default drive. */
GOTDRV:
	ld	(hl),c	/* Set up drive. */
	inc	hl	/* Then parse filename to set up FCB. */
	ld	c,_PFILE
	jp	BDOS	/* Leaves DE -> terminating character. */

/* This routine is called to actually find a command file on */
/* disk. The drive/path is in ENVNAME (and may be destroyed by this */
/* routine) and the filename - which may contain wildcards - is in */
/* XBUF1. The search includes hidden and system files, and returns the */
/* first matching file that has a .COM, .BAT or .BTM extension or an */
/* extension for which an 'executable extension' alias is defined; in */
/* that last case GOTFIL below rebuilds the command line and re-enters */
/* DO_CMD directly instead of returning. FIB1 is the File Info Block */
/* for the file that was found, FILEBUF its parsed 8+3 name. */
/* (2.31 kept searching for a .COM file when a .BAT file matched */
/* first; from 2.40 the first executable file found is the one used.) */

/* On return, NZ,  C => error from BDOS etc (.NOFIL if no suitable file). */
/* Z,  C => .BAT or .BTM file found. */
/* Z, NC => .COM file found. */

FNDCMD:
	ld	de,ENVNAME	/* DE -> drive/path. */
	ld	bc,_PARSE
	call	BDOS	/* Parse it. */
	scf
	ret	nz	/* Return with C & NZ if error. */
	ld	a,c
	ld	(LOGDRV),a	/* Save drive for EXECOM. */
	ld	hl,XBUF1	/* Point to filename. */
	ld	a,b	/* Get flags. */
	and	0x18	/* Null last item (eg. A: or A:\) ? */
	jr	z,FND10	/* Just add filename to end if yes. */
	ld	a,92	/* Else separate end of path & filename */
	ld	(de),a	/* with a backslash. */
	inc	de
FND10:
	call	NCOPY	/* Copy filename to end of path string. */
	ex	af,af	/* (2.31's 'batch file found' flag, */
	ld	de,ENVNAME	/* saved here with NC and no longer */
	ld	ix,FIB1	/* changed during the search) */
	ld	b,0x6	/* Look also for hidden & system files. */
	ld	c,_FFIRST
FCMD10:
	call	BDOS	/* Search for file. */
	jr	z,GOTFIL	/* Go if file found. */
	cp	E_NOFIL
	scf	/* Return C and NZ if error not */
	ret	nz	/* 'file not found'. */
	ex	af,af	/* AF' was saved above with NC, so */
	ccf	/* this always gives Cy here: */
	sbc	a,a	/* FF => batch file not found. */
	and	E_NOFIL	/* Return .NOFILE, NZ and C if batch */
	scf	/* file not found, else Z and C. */
	ret

/* A file matching the command name was found. If its extension */
/* is .COM, .BAT or .BTM, return to GOTEXT with the COMBAT flags. */
/* Otherwise look for an 'executable extension' (new in 2.40): an alias */
/* named '.EXT', ie. a dot plus the extension of the found file. If no */
/* such alias exists, the directory search simply continues with the */
/* next matching file. If it does exist, a new command line is built in */
/* BUFFER1 as */

/* <alias value> <drive/path><found filename> <parameters> */

/* and dispatched by re-entering DO_CMD (FNDCMD's return address is */
/* dropped, so this recursion replaces the normal return). Note that */
/* .COM/.BAT/.BTM always win: COMBAT checks them first, so those */
/* extensions cannot be overridden by an alias. */

/* If the name has wildcards but the extension is literal (*.MUS, A?.MUS), */
/* the name as typed goes in the command instead of <found filename>, so */
/* that the alias target gets to process all the matching files. If the */
/* extension has wildcards too (*.M*, or A* which got a .* appended) the */
/* matches could belong to different aliases: the first found file is used. */

GOTFIL:
	ld	de,FIB1+1	/* DE -> filename just found. */
	call	COMBAT	/* Check for .COM, .BAT or .BTM: */
	ret	z	/* return with its flags if so. */
	exx	/* The alternate registers hold the */
	push	bc	/* command line pointers: save them */
	push	de	/* (the mapper calls inside */
	push	hl	/* GETALIAS clobber HL'). */
	exx
	ld	de,BUFFER1+1	/* Build '.EXT' in BUFFER1: copy the */
	ld	hl,FILEBUF+8	/* extension of the found file */
	ld	b,3	/* (up to 3 chars, space padded). */
GOT20:
	ld	a,(hl)
	cp	32
	jr	z,GOT30
	ld	(de),a
	inc	hl
	inc	de
	djnz	GOT20
GOT30:
	ex	de,hl
	ld	(hl),0x0
	ld	hl,BUFFER1
	ld	(hl),46	/* The leading dot. */
	ld	de,ENVDATA	/* Look up the executable extension */
	call	GETALIAS	/* alias; value to ENVDATA. */
	exx
	pop	hl	/* Restore the saved alternate */
	pop	de	/* registers. */
	pop	bc
	exx
	ld	a,(de)	/* No such alias: go on searching */
	or	a	/* with the next matching file. */
	ld	c,_FNEXT
	jr	z,FCMD10
	ex	de,hl	/* Found one: build the new command. */
	ld	de,BUFFER1	/* Copy the alias value to BUFFER1 */
	call	NCOPY	/* (overwriting the '.EXT' name), */
	dec	de
	ld	a,32	/* followed by a space. */
	ld	(de),a
	inc	de
	push	de	/* Save the append position. */
	ld	de,ENVNAME	/* Parse the search path in ENVNAME */
	push	de	/* (HL from _PARSE -> start of last */
	ld	bc,_PARSE	/* item, DE -> its end, B = flags). */
	call	BDOS
	bit	5,b	/* Last item not ambiguous: use the */
	jr	z,GOT34	/* found name. */
GOT32:
	dec	de	/* Ambiguous: scan it backwards. It has */
	ld	a,(de)	/* a wildcard, so this always stops. */
	cp	46	/* Dot before any wildcard: the */
	jr	z,GOT85	/* extension is literal. */
	cp	42
	jr	z,GOT34
	cp	63
	jr	nz,GOT32
GOT34:
	ld	(hl),0x0	/* Cut ENVNAME at the start of the last */
	pop	hl	/* item, leaving just the drive/path. */
	pop	de
	call	NCOPY	/* Append the drive/path, */
	dec	de
	ld	b,8	/* then the actual name of the */
	ld	hl,FILEBUF	/* found file (8 chars, stop at */
GOT40:
	ld	a,(hl)	/* the space padding)... */
	cp	32
	jr	z,GOT50
	ld	(de),a
	inc	de
	inc	hl
	djnz	GOT40
GOT50:
	ld	a,46	/* ...a dot... */
	ld	(de),a
	inc	de
	ld	hl,FILEBUF+8	/* ...and its extension (up to 3 */
	ld	b,3	/* chars). */
GOT60:
	ld	a,(hl)
	cp	32
	jr	z,GOT70
	ld	(de),a
	inc	de
	inc	hl
	djnz	GOT60
GOT70:
	exx	/* Append the parameters of the */
	push	hl	/* original command (kept in HL') */
	exx	/* and terminate. */
	pop	hl
	call	NCOPY
	ex	de,hl
	ld	(hl),0x0
	pop	hl	/* Drop FNDCMD's return address and */
	ld	hl,BUFFER1	/* dispatch the rebuilt command. */
	jp	DO_CMD

GOT85:
	pop	hl	/* Wildcard name, literal extension: */
	pop	de	/* append ENVNAME whole (drive/path */
	call	NCOPY	/* and the name as typed) instead of */
	dec	de	/* the found file name. */
	jr	GOT70

/* Checks whether or not the filename at (DE) has an extension of */
/* .COM, .BAT or .BTM. This is done by parsing the filename into an 11 */
/* byte buffer in an FCB format, so that the extension can be checked */
/* easily. (The parsed name stays in FILEBUF; GOTFIL and OPNBAT use it */
/* from there.) */

/* On exit, NZ,  C => error. */
/* NZ, NC => not .COM, .BAT or .BTM. */
/* Z,  C => .BAT or .BTM. */
/* Z, NC => .COM. */

COMBAT:
	ld	hl,FILEBUF	/* Point to buffer for filename. */
	ld	c,_PFILE
	call	BDOS
	scf	/* Return with C and NZ if error. */
	ret	nz
	ld	de,FILEBUF+7	/* Point to start_cli of extension - 1. */
	ld	hl,COMEXT_S	/* Compare with COM. */
	ld	b,(hl)	/* Length byte. */
	call	COMPARE
	dec	a	/* Z & NC if COM. */
	ret	nc	/* Return if COM, else DE -> 'BAT'. */
	call	COMPARE	/* Compare with BAT. */
	dec	a
	ccf	/* Return Z and C if BAT. */
	ret	z
	call	COMPARE	/* Compare with BTM: return Z and C */
	dec	a	/* if BTM, else NZ and NC. */
	ccf
	ret

/* The three executable extensions, length byte first, in the */
/* order COMBAT compares them (COMPARE leaves HL past each string, so */
/* they must stay adjacent). */

COMEXT_S:
	.db	3
	.ascii	"COM"
BATEXT_S:
	.db	3
	.ascii	"BAT"
BTMEXT_S:
	.db	3
	.ascii	"BTM"

/* This routine is used to compare two strings, mainly to decode commands */
/* from the command table. */
/* The command at (DE) with length in B (and at (DE)) is  compared  with */
/* the  string at (HL), length byte first. If the strings match, then the carry */
/* is returned reset (NC). Otherwise, if the Z flag is not set  (NZ)  then  the */
/* command had a length byte smaller than the string originally at (HL). */
/* On exit,  BC and DE are not corrupted, and HL points to the byte after the */
/* string originally at (HL). */
COMPARE:
	push	bc
	push	de
	ld	a,b	/* Get count. */
	ld	b,(hl)	/* Get length from table. */
	cp	b	/* Compare length bytes. */
	jr	c,CMP30	/* Go with NZ to stop search. */
	inc	b	/* Compare length bytes too. */
CMP10:
	jr	c,CMP20	/* Go if mismatch has occured. */
	sub	(hl)	/* Chars match ? */
	add	a,0xFF	/* NC => yes, else no. */
CMP20:
	inc	hl	/* Point to next char pair. */
	inc	de
	ld	a,(de)
	call	UC	/* Upper case, carry not corrupted. */
	djnz	CMP10	/* Compare next character. */
	sbc	a,a	/* C & FF => no match. */
	inc	a	/* Set Z if Cy set, Cy preserved. */
CMP30:
	pop	de
	pop	bc
	ret

/* This highly complex routine upper cases the character in A, */
/* without corrupting the carry flag. The characters '{', '|', '}' and */
/* '~' are turned into the characters '[', '\', ']' and '_' */
/* respectively. In the context in which this routine is used, this */
/* does not matter since both sets of characters are invalid. */

UC:
	bit	7,a	/* Top bit set ? */
	ret	nz	/* Don't upper case if yes. */
	bit	6,a	/* 40H to 7FH ? */
	ret	z	/* Ret if not. */
	res	5,a	/* Ensure it's upper case. */
	ret

/* Convert the character in A to lower case ('A'-'Z' only; any */
/* other character is returned unchanged). */

MKLOWER:
	cp	65
	ret	c
	cp	90+1
	ret	nc
	set	5,a
	ret

/* Convert the character in A to upper case ('a'-'z' only; any */
/* other character is returned unchanged). */

MKUPPER:
	cp	97
	ret	c
	cp	122+1
	ret	nc
	res	5,a
	ret

DATE_S:
	.ascii	"DATE"
	.db	0
TIME_S:
	.ascii	"TIME"
	.db	0
ON_S:
	.ascii	"ON"
	.db	0
OFF_S:
	.ascii	"OFF"
	.db	0
ECHO_S:
	.ascii	"ECHO"
	.db	0
HELP_S:
	.ascii	"HELP"
	.db	0
PATH_S:
	.ascii	"PATH"
	.db	0
CDPATH_S:
	.ascii	"CDPATH"
	.db	0
PROMPT_S:
	.ascii	"PROMPT"
	.db	0
TABORD_S:
	.ascii	"TABORDER"
	.db	0
PARAM_S:
	.ascii	"PARAMETERS"
	.db	0
PROG_S:
	.ascii	"PROGRAM"
	.db	0
TEMP_S:
	.ascii	"TEMP"
	.db	0
UPPER_S:
	.ascii	"UPPER"
	.db	0
LOWER_S:
	.ascii	"LOWER"
	.db	0
REDIR_S:
	.ascii	"REDIR"
	.db	0
EXPERT_S:
	.ascii	"EXPERT"
	.db	0
ALIAS_S:
	.ascii	"ALIAS"
	.db	0
SEPAR_S:
	.ascii	"SEPAR"
	.db	0
EXPAND_S:
	.ascii	"EXPAND"
	.db	0
SHRAM_S:
	.ascii	"SHELLRAM"
	.db	0
YENSL_S:
	.ascii	"YENSLASH"
	.db	0
BUFINS_S:
	.ascii	"BUFINSERT"
	.db	0
PUSHD_S:
	.ascii	"PUSHD"
	.db	0
TEMPFN:
	.ascii	"%PIPE00.$$$"
DPROMPT_S:
	.ascii	"%_CWD%>"
	.db	0
OPROMPT_S:
	.ascii	"%_DISK%>"
	.db	0
DTABORD_S:
	.ascii	"BOTH"
	.db	0
__endasm;
