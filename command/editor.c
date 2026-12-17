__asm
	.text
start_editor:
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

/* The command line editor, new in COMMAND2.COM 2.40: line input with */
/* insert/overwrite modes and word movement, filename completion with TAB, */
/* and the command history, kept in a mapper segment. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* EDLINE is the line editor proper, called from INLI unless the EXPAND */
/* environment item is OFF. It replaces the plain _BUFIN line input with */
/* insert/overwrite editing, word movement, filename completion on TAB and a */
/* command history kept in COMMAND's mapper RAM segment. */

/* On entry, DE -> a _BUFIN style buffer: byte 0 = maximum length, byte 1 = */
/* returned length, characters from byte 2 onwards. */
/* On exit,  the buffer holds the line entered, its length in byte 1. */

/* Throughout the editor HL -> the length byte of this buffer, and INSPOS is */
/* the cursor position within the line (0 = leftmost). INSFLAG bits: b0 = */
/* insert mode, b1 = TAB completion cycle in progress, b2 = current line is a */
/* history line recalled by CURUP/CURDOWN and not modified since. */

EDLINE:
	push	iy	/* RETKEY pops this on exit. */
	ld	a,(INSFLAG)
	and	4	/* Keep only b2 (unmodified recalled line); */
	ld	(INSFLAG),a	/* the TAB cycle starts off, and so does */
/* insert mode unless BUFINSERT is ON (below). */
	xor	a
	ld	(APPENDF),a
	ld	(INSPOS),a	/* Cursor at the start_editor of the line. */
	ld	(MININSPOS),a
	ex	de,hl
	inc	hl	/* HL -> length byte, kept there throughout. */
	ld	(hl),0	/* Start with an empty line. */
	ld	a,(BUFINSF)	/* BUFINSERT is ON (cached by GETBUFI in */
	or	a	/* io.mac): start_editor in insert mode, with the */
	call	nz,SETINS	/* underline cursor, as the kernel editor does. */
/* The key read & dispatch loop. */
RDLINE:
	call	RDKEY	/* Get next key. */
	cp	9
	jp	z,TABKEY	/* TAB: filename completion. */
	push	af
	ld	a,(INSFLAG)
	res	1,a	/* Any other key restarts the completion */
	ld	(INSFLAG),a	/* cycle from scratch. */
	pop	af
	cp	13
	jp	z,RETKEY	/* CR: line finished. */
	cp	30
	jp	z,CURUP	/* Cursor up: previous history line. */
	cp	31
	jp	z,CURDOWN	/* Cursor down: next history line. */
	cp	28
	jp	z,CURRIGHT	/* Cursor right (also CTRL/SHIFT+right). */
	cp	29
	jp	z,CURLEFT	/* Cursor left (also CTRL/SHIFT+left). */
	cp	11
	jp	z,HOME	/* HOME: cursor to start_editor of line. */
	cp	127
	jp	z,DELCHR	/* DEL (also CTRL-DEL and SHIFT-DEL). */
	cp	8
	jp	z,BACKSPC	/* BS. */
	cp	18
	jp	z,INSKEY	/* INS (also CTRL-INS). */
	call	RSTLINE	/* Line no longer counts as unmodified. */
	cp	27
	jp	z,SELECT	/* ESC, CTRL-X (SELECT key) and CTRL-U */
	cp	24	/* all discard the line. */
	jp	z,SELECT
	cp	21
	jp	z,SELECT
	cp	32
	jr	c,RDLINE	/* Ignore other control characters. */
	call	PUTLINE	/* Put the character in the line and */
	call	PRCHAR	/* echo it (or beep if line is full). */
	jr	RDLINE

/* Get a key from the console without echoing it. Preserves HL. */
RDKEY:
	push	hl
	ld	c,_INNOE	/* Console input, no echo. */
	call	BDOS
	pop	hl
	ret

/* PUTLINE adds the character in A to the line at the cursor position, */
/* overwriting or inserting according to INSFLAG bit 0, and advances the */
/* cursor. Nothing is printed here (except by INSERT's redraw of the tail); */
/* the caller is expected to print the returned character. */

/* On entry, A = character, HL -> length byte of the line. */
/* On exit,  A = character for the caller to print: the character itself, a */
/* cursor-right (28) after an insertion (which already redrew */
/* the shifted tail), or BEL (7) if the line is full. */

PUTLINE:
	ex	af,af	/* Save the character. */
	ld	a,(INSFLAG)
	bit	0,a
	jr	nz,INSERT	/* NZ => insert mode. */
	dec	hl	/* HL -> maximum length. */
	ld	a,(INSPOS)
	cp	(hl)	/* Cursor at the buffer limit? */
	inc	hl
	jr	z,BEEP	/* Yes: line full. */
	inc	a
	ld	(INSPOS),a	/* Advance the cursor. */
	ld	c,a
	ld	b,0x0
	add	hl,bc	/* HL -> character cell at the new cursor. */
	ex	af,af
	ld	(hl),a	/* Store the character there. */
	or	a
	sbc	hl,bc	/* HL -> length byte again. */
	ld	c,a	/* Save character while testing length. */
	ld	a,(INSPOS)
	cp	(hl)	/* Went past the current end of the line? */
	ld	a,c
	ret	c	/* No: overwrote inside the line. */
	ret	z	/* No: overwrote the last character. */
	inc	(hl)	/* Yes: the line is one longer now. */
	ret

/* Insert mode: shift the tail of the line one place right, put the */
/* new character in the gap and redraw from the cursor onwards. */
INSERT:
	ld	a,(hl)
	dec	hl
	cp	(hl)	/* Line already at the buffer limit? */
	inc	hl
	jr	z,BEEP	/* Yes: can't insert. */
	push	hl	/* Save pointer to the length byte. */
	ld	a,(INSPOS)
	cp	(hl)	/* Cursor at the end of the line? */
	jr	z,INS30	/* Yes: plain append, nothing to shift. */
	ld	c,a
	ld	a,(hl)
	sub	c	/* Length - cursor position = */
	ld	c,a
	ld	b,0x0
	inc	bc	/* number of bytes to shift, plus one. */
	push	bc
	ld	c,(hl)
	inc	bc
	add	hl,bc	/* HL -> one past the last character. */
	ld	e,l
	ld	d,h
	inc	de	/* DE = HL+1: shift one place right. */
	pop	bc
	lddr	/* Open up a gap at the cursor. */
	inc	hl	/* HL -> the gap. */
INS20:
	ex	af,af
	ld	(hl),a	/* Store the new character. */
	pop	hl	/* HL -> length byte. */
	inc	(hl)
	inc	(hl)	/* Length +2: PRTLINE prints (HL)-INSPOS-1 */
	call	PRTLINE	/* chars, so this redraws the whole tail. */
	dec	(hl)	/* Now correct the length (net +1). */
	ld	a,(INSPOS)
	inc	a
	ld	(INSPOS),a	/* Advance the cursor, and return 28 so */
	ld	a,28	/* it also moves right on screen. */
	ret

INS30:
	ld	c,a	/* Append at the end of the line: */
	ld	b,0x0
	inc	bc
	add	hl,bc	/* HL -> first free character cell. */
	jr	INS20

BEEP:
	ld	a,7	/* Line full: return BEL to the caller. */
	ret

/* Re-enter the key loop after a non-typing key: clear MININSPOS, the */
/* CLRLINE limit that is set while insert mode is being used. */
RDLINE2:
	xor	a
	ld	(MININSPOS),a
	jp	RDLINE

/* Cursor left key: plain = one position left, with CTRL held = to the */
/* start_editor of the line, with SHIFT held = to the start_editor of the previous word. */
/* The modifier keys are read directly from the keyboard matrix (#FBEB = */
/* NEWKEY row 6: b0 = SHIFT, b1 = CTRL; a pressed key reads as 0). */

CURLEFT:
	ld	a,(0xFBEB)
	bit	1,a
	jp	z,HOME	/* CTRL held: to the start_editor of the line. */
	bit	0,a
	jp	z,WRDLEFT	/* SHIFT held: to the previous word. */
	ld	a,(INSPOS)
	or	a
	jp	z,RDLINE2	/* Already at the start. */
	call	MOVLEFT
	jp	RDLINE2

/* Move the cursor one position left, in INSPOS and on screen. */
MOVLEFT:
	ld	a,(INSPOS)
	dec	a
	ld	(INSPOS),a
	ld	a,29	/* Cursor left control character. */
	call	PRCHAR
	ret

/* Cursor right key: plain = one position right, with CTRL held = to */
/* the end of the line, with SHIFT held = to the start_editor of the next word. */
CURRIGHT:
	ld	a,(0xFBEB)
	bit	1,a
	jp	z,ENDKEY	/* CTRL held: to the end of the line. */
	bit	0,a
	jp	z,WRDRIGHT	/* SHIFT held: to the next word. */
	ld	a,(INSPOS)
	cp	(hl)
	jp	z,RDLINE2	/* Already at the end. */
	call	MOVRIGHT
	jp	RDLINE2

/* Move the cursor one position right, in INSPOS and on screen. */
MOVRIGHT:
	ld	a,(INSPOS)
	inc	a
	ld	(INSPOS),a
	ld	a,28	/* Cursor right control character. */
	call	PRCHAR
	ret

/* BS key: move the cursor one position left and delete the character */
/* now under it, closing up the line. DELCHR joins at BAC10 to delete the */
/* character under the cursor without the move. */

BACKSPC:
	ld	a,(hl)
	or	a
	jp	z,RDLINE2	/* Empty line: nothing to delete. */
	ld	a,(INSPOS)
	or	a
	jp	z,RDLINE2	/* At the start_editor of the line there is */
/* nothing to the left to delete */
/* (2.41 deleted the character */
/* under the cursor instead). */
	dec	a
	ld	(INSPOS),a
	ld	a,29
	call	PRCHAR	/* Move the cursor left; the line now */
	call	RSTLINE	/* counts as modified. */
BAC10:
	push	hl
	ld	a,(INSPOS)
	ld	c,a
	ld	a,(hl)
	sub	c	/* Characters from cursor to end of line. */
	jr	z,BAC20	/* Nothing to shift. */
	ld	c,a
	ld	b,0
	push	bc	/* Shift count. */
	ld	a,(INSPOS)
	ld	c,a
	ld	b,0x0
	inc	bc
	add	hl,bc	/* HL -> character under the cursor, */
	ld	e,l
	ld	d,h
	inc	hl	/* overwritten by the ones after it: */
	pop	bc
	ldir	/* close up the line. */
BAC20:
	pop	hl
	call	PRTLINE	/* Redraw the tail (old length still set), */
	dec	(hl)	/* then make the line one shorter. */
	jp	RDLINE2

/* DEL key: with CTRL held = wipe the history buffer, with SHIFT held */
/* = delete from the cursor to the end of the line, plain = delete the */
/* character under the cursor. */

DELCHR:
	ld	a,(0xFBEB)
	bit	1,a
	jr	z,CTRLDEL	/* CTRL held: clear the history. */
	bit	0,a
	jp	z,CTRLE	/* SHIFT held: delete to end of line. */
	ld	a,(hl)
	or	a
	jp	z,RDLINE2	/* Empty line: nothing to delete. */
	call	RSTLINE
	ld	b,a
	ld	a,(INSPOS)
	cp	b
	jp	z,RDLINE2	/* At the end: nothing under the cursor. */
	jr	BAC10	/* Delete like BS, without the move. */

/* The line has been modified: clear INSFLAG bit 2, so that RETKEY */
/* will store it in the history even if it started out as a recalled line. */
/* Preserves AF. */
RSTLINE:
	push	af
	ld	a,(INSFLAG)
	res	2,a
	ld	(INSFLAG),a
	pop	af
	ret

/* CTRL-DEL: empty the history buffer by resetting its pointers, and */
/* beep as feedback. */
CTRLDEL:
	ld	a,(SHRAMFL)	/* No history to clear without the */
	or	a	/* mapper segment (SHELLRAM OFF): */
	jr	nz,CTD10	/* just beep. */
	push	hl
	ld	hl,BUFADDR
	call	SETPUTADDR	/* Next line will be stored at the start_editor, */
	call	SETRDADDR	/* history cursor there as well, */
	dec	hl
	call	SETENDADDR	/* end of data = BUFADDR-1: no data. */
	pop	hl
CTD10:
	ld	a,7
	call	PRCHAR	/* Beep. */
	jp	RDLINE2

/* Redraw the line from the cursor onwards after an insertion or a */
/* deletion: print (HL)-INSPOS-1 characters starting with the one under the */
/* cursor, then a space to erase a leftover character on screen, then move */
/* the cursor back to its original column. Callers adjust the length byte */
/* around the call so that the right number of characters gets drawn. */
/* Preserves HL. */

PRTLINE:
	push	hl
	ld	a,(INSPOS)
	ld	c,a
	ld	a,(hl)
	sub	c	/* Characters from cursor to end of line. */
	ld	b,0x0
	add	hl,bc	/* HL -> character left of the cursor. */
	dec	a
	ld	b,a	/* Number of characters to print. */
	push	bc
	or	a
	jr	z,PRT20_editor	/* None to print. */
PRT10_editor:
	inc	hl
	ld	a,(hl)
	call	PRCHAR	/* Print the tail of the line. */
	djnz	PRT10_editor
PRT20_editor:
	ld	a,32
	call	PRCHAR	/* Erase what was after it on screen. */
	pop	bc
	inc	b	/* Printed characters plus the space: */
PRT30_editor:
	ld	a,29
	call	PRCHAR	/* move back to the original column. */
	djnz	PRT30_editor
	pop	hl
	ret

/* HOME key (and CTRL+cursor-left): move the cursor to the start_editor of */
/* the line, one position at a time. */
HOME:
	ld	a,(INSPOS)
	or	a
	jp	z,RDLINE2	/* Reached the start. */
	dec	a
	ld	(INSPOS),a
	ld	a,29
	call	PRCHAR
	jr	HOME

/* CTRL+cursor-right: move the cursor to the end of the line. */
ENDKEY:
	ld	a,(INSPOS)
	cp	(hl)
	jp	z,RDLINE2	/* Reached the end. */
	inc	a
	ld	(INSPOS),a
	ld	a,28
	call	PRCHAR
	jr	ENDKEY

/* SHIFT+cursor-left: move to the start_editor of the previous word. First */
/* skip the spaces left of the cursor, then the word characters, leaving the */
/* cursor on the first character of the word. */

WRDLEFT:
	call	WRDLEFTC
	jp	z,RDLINE2	/* At the start_editor of the line. */
	cp	32
	jr	nz,WRDLEFT2	/* Not a space: now skip the word itself. */
	call	MOVLEFT	/* Skip the spaces. */
	jr	WRDLEFT
WRDLEFT2:
	call	WRDLEFTC
	jp	z,RDLINE2	/* At the start_editor of the line. */
	cp	32
	jp	z,RDLINE2	/* Space before the word: stop here. */
	call	MOVLEFT	/* Skip the word characters. */
	jr	WRDLEFT2
/* Get the character immediately left of the cursor. */
/* On exit, Z set if the cursor is at the start_editor of the line, else A = char. */
WRDLEFTC:
	ld	a,(INSPOS)
	or	a
	ret	z	/* Z => at the start_editor of the line. */
	ld	c,a
	ld	b,0x0
	add	hl,bc
	ld	a,(hl)	/* Character left of the cursor. */
	sbc	hl,bc	/* Restore HL (carry is clear here). */
	or	a	/* NZ: characters are never zero. */
	ret

/* SHIFT+cursor-right: move to the start_editor of the next word. First skip */
/* the rest of the current word, then the spaces after it. */

WRDRIGHT:
	call	WRDRIGHTC
	jp	z,RDLINE2	/* At the end of the line. */
	cp	32
	jr	z,WRDRIGHT2	/* On a space: now skip the spaces. */
	call	MOVRIGHT	/* Skip the word characters. */
	jr	WRDRIGHT
WRDRIGHT2:
	call	WRDRIGHTC
	jp	z,RDLINE2	/* At the end of the line. */
	cp	32
	jp	nz,RDLINE2	/* Start of the next word: stop here. */
	call	MOVRIGHT	/* Skip the spaces. */
	jr	WRDRIGHT2

/* Get the character under the cursor. */
/* On exit, Z set if the cursor is at the end of the line, else A = char. */
WRDRIGHTC:
	ld	a,(INSPOS)
	cp	(hl)
	ret	z	/* Z => at the end of the line. */
	ld	c,a
	ld	b,0x0
	inc	bc
	add	hl,bc
	ld	a,(hl)	/* Character under the cursor. */
	sbc	hl,bc	/* Restore HL (carry is clear here). */
	or	a	/* NZ: characters are never zero. */
	ret

/* ESC, CTRL-X (SELECT) or CTRL-U: discard the line and start_editor over. */
SELECT:
	call	CLRLINE
	call	BLKCURS	/* Also leaves insert mode, unless the */
	ld	a,(BUFINSF)	/* line is to start_editor in insert mode */
	or	a	/* (BUFINSERT is ON): then switch it */
	call	nz,SETINS	/* on again, as for a new line. */
	jp	RDLINE2

/* Erase the line on screen and in the buffer: move the cursor back */
/* to MININSPOS (normally 0; while insert mode is on, the position where it */
/* was switched on), then truncate the line there. */
CLRLINE:
	push	hl
	ld	hl,MININSPOS
CLR10:
	ld	a,(INSPOS)
	cp	(hl)
	jr	z,CLR20	/* Cursor back at the limit. */
	dec	a
	ld	(INSPOS),a
	ld	a,29
	call	PRCHAR	/* Move it one position left. */
	jr	CLR10
CLR20:
	pop	hl
	jr	SHFTDEL	/* Now delete to the end of the line. */

/* INS key: toggle insert mode (INSFLAG bit 0). Insert mode is shown */
/* by changing the cursor shape, and MININSPOS remembers where insertion */
/* started. With CTRL held the line is instead stored in the history without */
/* being executed. */

INSKEY:
	ld	a,(0xFBEB)
	bit	1,a
	jr	z,CTRLINS	/* CTRL held. */
	ld	a,(INSFLAG)
	bit	0,a	/* Toggle insert mode: */
	jr	nz,INS50	/* currently on => off, block cursor; */
	call	SETINS	/* currently off => on, underline cursor. */
INS40:
	jp	RDLINE
INS50:
	call	BLKCURS
	jr	INS40

/* Enter insert mode: set INSFLAG bit 0, show the underline cursor */
/* and remember where insertion starts. Also used to start_editor a line in insert */
/* mode when the BUFINSERT environment item is ON (see EDLINE and SELECT). */
SETINS:
	ld	a,(INSFLAG)
	set	0,a	/* Insert mode on. */
	ld	(INSFLAG),a
	ld	a,27
	call	PRCHAR	/* ESC "y4": */
	ld	a,121
	call	PRCHAR	/* insert mode cursor */
	ld	a,52
	call	PRCHAR	/* (underline). */
	ld	a,(INSPOS)
	ld	(MININSPOS),a	/* Remember where insertion starts. */
	ret

/* CTRL-INS: store the line at the bottom of the history without */
/* executing it, then clear it. */
CTRLINS:
	push	hl
	call	HISPUT	/* Add the line to the history and step */
	call	HISPREV	/* the history cursor back one byte. */
	pop	hl
	call	CLRLINE	/* Erase the line, which no longer */
	call	RSTLINE	/* counts as an unmodified recall. */
	jp	RDLINE2

/* Leave insert mode: clear INSFLAG bit 0, restore the block cursor */
/* and forget the insert start_editor position. */
BLKCURS:
	ld	a,(INSFLAG)
	res	0,a	/* Insert mode off. */
	ld	(INSFLAG),a
	ld	a,27
	call	PRCHAR	/* ESC "x4": */
	ld	a,120
	call	PRCHAR	/* block cursor */
	ld	a,52
	call	PRCHAR	/* (overwrite mode). */
	xor	a
	ld	(MININSPOS),a
	ret

/* SHIFT-DEL: delete from the cursor to the end of the line. */
CTRLE:
	call	SHFTDEL
	jp	RDLINE2

/* Truncate the line at the cursor: set the length to the cursor */
/* position, blank the removed characters on screen and move back. */
SHFTDEL:
	ld	a,(INSPOS)
	cp	(hl)
	ret	z	/* Already at the end of the line. */
	call	RSTLINE
	ld	a,(INSPOS)
	ld	b,a
	ld	a,(hl)
	ld	(hl),b	/* New length = cursor position. */
	sub	b
	ld	b,a	/* B = number of characters removed. */
	push	bc
SHF10_editor:
	ld	a,32
	call	PRCHAR	/* Blank them on screen, */
	djnz	SHF10_editor
	pop	bc
SHF20_editor:
	ld	a,29
	call	PRCHAR	/* and put the cursor back. */
	djnz	SHF20_editor
	ret

/* TABKEY is called when TAB is pressed, and replaces the last item on */
/* the command line with the first matching filename; each further TAB (with */
/* INSFLAG bit 1 still set) replaces it with the next match, wrapping around */
/* to the first one after the last (circular search). CTRL-TAB keeps the */
/* name already on the line and appends "+" plus the next match instead. */

/* The item runs from the last STOPLST$ separator up to the cursor; */
/* anything after the cursor is deleted first. The item is parsed and "*.*" */
/* (just "*" if its filename part already has a wildcard) is appended; the */
/* resulting filespec is saved in XBUF1 so the search can be restarted, and */
/* APPENDF records the cursor position of its last path component: only that */
/* component is replaced by the names found. The TABORDER environment item, */
/* looked up in ORDTAB, determines whether files, directories or both are */
/* offered and in which order (FDFLAGS b0 = files, b1 = directories, b2 = */
/* the other kind follows when the first is exhausted). Names are */
/* lower-cased when LOWER is ON, and "\" is appended to directory names. */

TABKEY:
	push	hl
	ld	a,(INSFLAG)
	bit	1,a
	jp	nz,NEXTTAB	/* TAB again: just get the next match. */
	set	1,a	/* Start a completion cycle; the line */
	res	2,a	/* counts as modified. */
	ld	(INSFLAG),a
	ld	hl,TABORD_S
	ld	de,XBUF2
	call	GENV3	/* Get the TABORDER item into XBUF2. */
	push	de
	ld	b,0x0
TAB10:
	ld	a,(de)	/* Count its length into B. */
	or	a
	jr	z,TAB20
	inc	b
	inc	de
	jr	TAB10

TAB20:
	pop	de
	dec	de	/* COMPARE wants DE -> string minus one. */
	ld	hl,ORDTAB-1
	xor	a	/* Z for the first loop entry. */
TAB30:
	jr	nz,TAB40	/* Entries are sorted by length: a longer */
	inc	hl	/* one means no match, use the default. */
	ld	a,(hl)
	or	a
	jr	z,TAB40	/* End of the table: use the default. */
	call	COMPARE	/* Compare TABORDER value with the entry. */
	jr	c,TAB30	/* No match: try the next entry. */
	ld	a,(hl)	/* Match: A = flags byte after the name; */
	.db	0x21	/* "LD HL,.." swallows the default load. */
TAB40:
	ld	a,3	/* Default: files and directories. */
	ld	(FDFLAGS),a
	pop	hl
	push	hl
	call	SHFTDEL	/* Delete from the cursor to the end, */
	ld	c,(hl)
	ld	b,0
	inc	bc
	add	hl,bc
	ld	(hl),0	/* and zero-terminate the line. */
	pop	hl
	push	hl
	ld	a,(INSPOS)
	or	a
	jr	z,TAB80	/* Cursor at the start_editor: empty item. */
	ld	c,a
	ld	b,0
	add	hl,bc	/* HL -> character left of the cursor. */
TAB50:
	ld	de,STOPLST_S
TAB60:
	ld	a,(de)	/* Is it one of the separators? */
	or	a
	jr	z,TAB70
	cp	(hl)
	jr	z,TAB80	/* Yes: the item starts after it. */
	inc	de
	jr	TAB60
TAB70:
	dec	hl	/* No: move back one character, until */
	dec	c	/* the start_editor of the line. */
	jr	nz,TAB50
TAB80:
	ex	de,hl
	inc	de	/* DE -> first character of the item. */
	push	de
	ld	bc,_PARSE	/* Parse it as a pathname (B=0). */
	call	BDOS
	ex	de,hl	/* HL -> its termination character. */
	bit	4,b	/* Filename part already ambiguous? */
	jr	nz,TAB90
	ld	(hl),42	/* No: append "*.*". */
	inc	hl
	ld	(hl),46
	inc	hl
TAB90:
	ld	(hl),42	/* (Yes: append just "*".) */
	inc	hl
	ld	(hl),0
	pop	bc	/* BC -> start_editor of the item. */
	pop	hl
	push	hl
	push	bc
	ex	de,hl	/* HL -> last item (from _PARSE), DE -> */
	sbc	hl,de	/* line buffer: the difference minus */
	ld	a,l	/* one is the cursor position of the */
	dec	a	/* last path component. */
	ld	(APPENDF),a	/* The names found will be put there. */
	ld	de,DSKERR
	ld	c,_DEFER
	call	BDOS	/* Auto-abort on disk errors; aborts */
	ld	de,ABEXIT7
	ld	c,_DEFAB
	call	BDOS	/* return NZ to the editor (no exit). */
	pop	hl
	ld	de,XBUF1
	push	de
	call	NCOPY	/* Save the filespec in XBUF1 for the */
	pop	de	/* wraparound searches. */
TAB100:
	xor	a	/* Fresh cycle: reset the skip count. */
	ld	(TABSKIP),a
	call	TABFIRST	/* Search the first match. */
	pop	hl
	jp	nz,ERRBEEP	/* Error or nothing found: beep. */
	push	hl
/* Names starting with "." ("." and "..") are never offered, but only */
/* up to two can be skipped in a row: a third one in a row means the search */
/* has wrapped around without finding anything else (a directory with no */
/* other entries), so the completion ends with a beep. (Before 2.44 this */
/* case hung the editor; 2.44 fixes it with a wrap flag instead.) */
TAB110:
	ld	a,(FIB1+1)
	cp	46
	jr	nz,TAB115
	ld	hl,TABSKIP
	inc	(hl)
	ld	a,(hl)
	cp	3
	jp	c,NEXTTAB2	/* Skip it and get the next match. */
	pop	hl
	jp	ERRBEEP	/* Only "." and ".." here: give up. */
TAB115:
	xor	a
	ld	(TABSKIP),a	/* A real name: reset the skip count. */
	ld	a,(INSPOS)
	ld	b,a
	ld	a,(APPENDF)
	ld	(INSPOS),a	/* Cursor back to the insert position, */
	ld	c,a
	ld	a,b
	sub	c
	jr	z,TAB130	/* (it was already there) */
	ld	b,a
TAB120:
	ld	a,29
	call	PRCHAR	/* on screen as well. */
	djnz	TAB120
TAB130:
	pop	hl
	push	hl
	call	SHFTDEL	/* Delete the previous match, if any. */
	push	hl
	ld	de,FIB1+1
	call	CHKLOW	/* Lower-case the name if LOWER is ON. */
	pop	hl
TAB140:
	ld	a,(de)
	or	a
	jr	z,TAB150
	call	PUTLINE	/* Put the found name in the line, */
	call	PRCHAR	/* echoing it. */
	inc	de
	jr	TAB140

TAB150:
	ld	a,(FIB1+14)	/* Found file's attribute byte. */
	bit	4,a
	jr	z,TAB160
	ld	a,92	/* It is a directory: append a "\". */
	call	PUTLINE
	call	PRCHAR
TAB160:
	ld	de,0
	ld	c,_DEFER
	call	BDOS	/* Restore the default error handling */
	ld	de,CLI_ABORT
	ld	c,_DEFAB
	call	BDOS	/* and abort routine. */
	pop	hl
	jp	RDLINE2

STOPLST_S:
	.ascii	" +^<>|['"	/* Characters that delimit the item. */
	.db	0x22, 0

/* Find the first name matching a filespec, honouring the FDFLAGS */
/* selection: search one kind (files or directories) first, falling back to */
/* the other kind when the first yields nothing and FDFLAGS bit 2 is set. */

/* On entry, DE -> ASCIIZ filespec, FDFLAGS set up. */
/* On exit,  Z set and the name in FIB1 if one was found, else NZ and */
/* A = error code. */

TABFIRST:
	ld	b,0x6	/* Search attributes: hidden + system, */
	ld	a,(FDFLAGS)
	bit	1,a
	jr	z,TAB170
	set	4,b	/* plus directories if wanted. */
TAB170:
	ld	ix,FIB1
	ld	c,_FFIRST
	call	BDOS	/* Find the first match. */
TAB180:
	jr	z,TAB190	/* Found one. */
	cp	E_NOFIL
	call	z,CHKNEXT	/* No (more) files: try the other kind. */
	ret	nz	/* Error: give up. */
TAB190:
	ld	a,(FDFLAGS)
	bit	0,a
	jr	z,TAB210	/* Files not wanted: directories only. */
TAB200:
	xor	a	/* Accept the name found: Z. */
	ret

TAB210:
	ld	a,(FIB1+14)
	bit	4,a
	jr	nz,TAB200	/* It is a directory: accept it. */
	ld	ix,FIB1
	ld	c,_FNEXT
	call	BDOS	/* It is a file: skip it. */
	jr	TAB180

/* Find the next matching name, continuing TABFIRST's search. When */
/* both kinds are exhausted the search restarts from the beginning with the */
/* filespec saved in XBUF1: this is what makes the completion circular. */
/* Exit conditions as TABFIRST. */

TABNEXT:
	ld	ix,FIB1
	ld	c,_FNEXT
	call	BDOS
	jr	z,TAB220	/* Found one. */
	cp	E_NOFIL
	ret	nz	/* Error: give up. */
	call	CHKNEXT	/* No more: try the other kind. */
	jr	z,TAB220
	cp	E_NOFIL
	ret	nz
	ld	de,XBUF1	/* Both kinds exhausted: wrap around */
	jr	TABFIRST	/* to the first match again. */

TAB220:
	ld	a,(FDFLAGS)
	bit	0,a
	jr	nz,TAB200	/* Files are wanted: accept it. */
	ld	a,(FIB1+14)
	bit	4,a
	jr	nz,TAB200	/* It is a directory: accept it. */
	jr	TABNEXT	/* Files not wanted: skip this one. */

/* One kind (files or directories) is exhausted. If FDFLAGS bit 2 */
/* says the other kind follows, swap the b0/b1 selection and restart the */
/* search with the filespec saved in XBUF1; else return NZ with A = .NOFIL. */
CHKNEXT:
	ld	a,(FDFLAGS)
	bit	2,a
	jr	nz,CHK40	/* The other kind follows. */
	ld	a,E_NOFIL
	or	a	/* NZ: really nothing left. */
	ret

CHK40:
	xor	3	/* Swap files <-> directories. */
	ld	(FDFLAGS),a
	ld	de,XBUF1	/* Restart with the saved filespec. */
	ld	b,0x6	/* Hidden + system, */
	bit	1,a
	jr	z,CHK50
	set	4,b	/* plus directories if wanted now. */
CHK50:
	ld	ix,FIB1
	ld	c,_FFIRST
	call	BDOS
	ret

/* TAB pressed while a completion cycle is active: get the next */
/* match. With CTRL held (CTRL-TAB) the name already on the line is kept: */
/* "+" is appended and becomes the new insert position, so the next match */
/* is added after it. */

NEXTTAB:
	ld	a,(0xFBEB)
	bit	1,a
	jr	nz,NEXTTAB2	/* CTRL not held: plain next match. */
	ld	a,43
	call	PUTLINE	/* CTRL-TAB: append a "+"; further */
	call	PRCHAR	/* matches go after it. */
	ld	a,(INSPOS)
	ld	(APPENDF),a
NEXTTAB2:
	ld	de,DSKERR
	ld	c,_DEFER
	call	BDOS	/* Auto-abort on disk errors; aborts */
	ld	de,ABEXIT7
	ld	c,_DEFAB
	call	BDOS	/* return NZ to the editor (no exit). */
	call	TABNEXT
	jp	z,TAB110	/* Got one: put it on the line. */
	pop	hl

/* No match, error or abort: beep, end the completion cycle and */
/* restore the default error and abort handling. */
ERRBEEP:
	ld	a,7
	call	PRCHAR	/* Beep. */
	ld	a,(INSFLAG)
	res	1,a	/* End the completion cycle; the line */
	res	2,a	/* counts as modified. */
	ld	(INSFLAG),a
	push	hl
	ld	de,0x0
	ld	c,_DEFER
	call	BDOS	/* Restore the default error handling */
	ld	de,CLI_ABORT
	ld	c,_DEFAB
	call	BDOS	/* and abort routine. */
	pop	hl
	jp	RDLINE2

/* The command history lives in COMMAND's mapper RAM segment as a */
/* circular buffer of zero-terminated lines: BUFLEN bytes (default 1024, */
/* settable with the HISTORY command) starting at BUFADDR. Three pointers, */
/* kept in the segment as well, control it: PUTADDR = where the next line */
/* will be stored, ENDADDR = last byte written so far (BUFADDR-1 when the */
/* buffer is empty), and RDADDR = the read position ("history cursor") used */
/* to walk the stored lines. */

/* PUTCIRC stores one byte in the buffer: the byte at (HL) is written */
/* at address DE of the segment, and DE advances with wraparound at */
/* BUFADDR+BUFLEN. ENDADDR grows along until the whole buffer is in use. */

/* On entry, HL -> the byte to store, DE = write address in the segment. */
/* On exit,  DE = advanced write address; NZ if the byte overwrote part of a */
/* previously stored line (only once the buffer has filled */
/* up). HL is preserved. */

PUTCIRC:
	push	hl
	push	de
	ld	a,(hl)	/* The byte to store. */
	ex	de,hl
	ex	af,af
	call	RDCHR	/* Get the byte it will overwrite; */
	or	a	/* Z flag = that was a terminator. */
	ex	af,af
	call	WRCHR	/* Store the new byte. */
	pop	de
	inc	de	/* Advance the write pointer, */
	push	de
	push	hl
	call	GETBUFLEN
	push	de
	ld	de,BUFADDR
	add	hl,de	/* HL = one past the end of the buffer. */
	pop	de
	call	COMPARE4	/* Reached it? */
	pop	hl
	pop	de
	jr	nz,PUT10
	ld	de,BUFADDR	/* wrapping around to the start. */
PUT10:
	call	GETENDADDR
	inc	hl
	push	de
	push	hl
	ex	de,hl
	call	GETBUFLEN
	push	de
	ld	de,BUFADDR
	add	hl,de
	pop	de
	call	COMPARE4	/* Has the buffer filled up yet? */
	pop	hl
	pop	de
	jr	z,PUT20	/* Yes: ENDADDR stays put. */
	call	SETENDADDR	/* No: the data grew one byte, and */
	xor	a
	ex	af,af	/* nothing was overwritten: force Z. */
PUT20:
	pop	hl
	ex	af,af	/* NZ => clobbered part of an old line. */
	ret

/* RETURN key: the line is finished. Store it in the history, unless */
/* it is a history line recalled and not modified (then only advance the */
/* history cursor past it, so that cursor down recalls the next line of the */
/* original sequence) or CTRL is held. This is the only editor exit path: */
/* it restores the IY pushed by EDLINE. */

RETKEY:
	ld	a,(INSFLAG)
	bit	2,a
	jr	nz,RET20	/* Unmodified recalled line. */
	ld	a,(0xFBEB)
	bit	1,a
	call	nz,HISPUT	/* Store it, unless CTRL is held. */
	jr	RET30

RET20:
	call	HISNEXT	/* Just move the history cursor on. */
RET30:
	call	BLKCURS	/* Insert mode off, block cursor back. */
	pop	iy	/* Pushed by EDLINE. */
	ret

/* Store the line at (HL) in the history buffer at PUTADDR, followed */
/* by a zero terminator. If the stored line lands in the middle of the */
/* oldest stored line, the remainder of that line is zeroed out as well, so */
/* that no truncated entry is ever left in the buffer. The history cursor */
/* (RDADDR) ends up pointing into the newly stored line. */

/* On entry, HL -> length byte of the line. Empty lines are not stored. */

HISPUT:
	ld	a,(SHRAMFL)	/* Nowhere to store it without the */
	or	a	/* mapper segment (SHELLRAM OFF). */
	ret	nz
	ld	a,(hl)
	or	a
	ret	z	/* Don't store empty lines. */
	ld	b,a	/* B = character count. */
	push	hl
	call	GETPUTADDR
	inc	hl
	call	SETRDADDR	/* History cursor = PUTADDR+1. */
	dec	hl
	ex	de,hl	/* DE = store address. */
	pop	hl
HIS70:
	inc	hl
	call	PUTCIRC	/* Store the line character by character, */
	djnz	HIS70
	inc	hl
	ld	(hl),0
	call	PUTCIRC	/* then a zero terminator after it. */
	jr	z,HIS90
	push	de	/* It cut an old line in two: zero out */
HIS80:
	call	PUTCIRC	/* the rest of that line (PUTADDR is */
	jr	nz,HIS80	/* not advanced over these zeroes). */
	pop	de
HIS90:
	ex	de,hl
	call	SETPUTADDR	/* The next line goes after this one. */
	ret

/* Move the history cursor (RDADDR) one byte backward, wrapping from */
/* the start_editor of the buffer to ENDADDR, and get the byte at the new position. */

/* On exit, A = that byte, Z set if it is a line terminator. HL and DE */
/* are preserved. */

HISPREV:
	push	hl
	push	de
	call	GETRDADDR
	ld	de,BUFADDR
	call	COMPARE4	/* At the start_editor of the buffer? */
	dec	hl
	call	SETRDADDR	/* RDADDR = RDADDR-1. */
	jr	nz,HIS110
	call	GETENDADDR	/* Was at the start_editor: wrap to ENDADDR. */
HIS100:
	call	SETRDADDR
HIS110:
	call	RDCHR	/* Get the byte at the new position; */
	or	a	/* Z => line terminator. */
	pop	de
	pop	hl
	ret

/* Move the history cursor (RDADDR) one byte forward, wrapping from */
/* ENDADDR back to the start_editor of the buffer, and get the byte at the new */
/* position. Exit conditions as HISPREV. */

HISNEXT:
	push	hl
	push	de
	call	GETRDADDR
	push	hl
	call	GETENDADDR
	ex	de,hl
	pop	hl
	or	a
	sbc	hl,de	/* Compare RDADDR with ENDADDR. */
	call	GETRDADDR
	inc	hl
	call	SETRDADDR	/* RDADDR = RDADDR+1. */
	jr	c,HIS110	/* Was below ENDADDR: fine. */
	jr	nz,HIS110
	ld	hl,BUFADDR	/* Was at ENDADDR: wrap to the start. */
	jr	HIS100

/* Read the byte at address HL of COMMAND's mapper segment into A. */
/* Corrupts AF only. */
RDCHR:
	ld	a,(MAPPAGE)	/* Segment number of the mapper segment. */
	call	RD_SEG
	ret

/* Write A to the byte at address HL of COMMAND's mapper segment. */
/* All registers are preserved. */
WRCHR:
	push	de
	push	af
	ld	e,a	/* WR_SEG takes the value in E. */
	ld	a,(MAPPAGE)
	call	WR_SEG
	pop	af
	pop	de
	ret

/* Cursor up: recall the previous history line. The history cursor is */
/* moved back to the start_editor of the previous entry, then the line being edited */
/* is erased and replaced by that entry, and INSFLAG bit 2 marks it as a */
/* recalled, not yet modified line. */

CURUP:
	ld	a,(SHRAMFL)	/* No history without the mapper */
	or	a	/* segment (SHELLRAM OFF): ignore. */
	jp	nz,RDLINE
	push	hl
	call	GETENDADDR
	ld	de,BUFADDR
	call	COMPARE4	/* Any history stored at all? */
	pop	hl
	jp	c,RDLINE	/* No (ENDADDR < BUFADDR): ignore. */
	push	hl
CUR10:
	call	HISPREV	/* Back over the terminator(s) onto the */
	jr	z,CUR10	/* previous line, */
CUR20:
	call	HISPREV	/* back to the terminator before that */
	jr	nz,CUR20	/* line, */
	call	HISNEXT	/* then onto its first character. */
CUR30:
	pop	hl
	call	CLRLINE	/* Erase the line being edited. */
	push	hl
	call	GETRDADDR
	ex	de,hl
	pop	hl
	push	de	/* Save the entry's start_editor position. */
	call	HISPREV	/* One back, then forward char by char: */
CUR40:
	call	HISNEXT
	or	a
	jr	z,CUR50	/* Terminator: whole entry copied. */
	call	PUTLINE	/* Put each character in the line */
	call	PRCHAR	/* and echo it. */
	jr	CUR40
CUR50:
	pop	de
	ex	de,hl
	call	SETRDADDR	/* Cursor back to the entry's start. */
	ex	de,hl
	ld	a,(INSFLAG)
	set	2,a	/* Recalled and not modified yet. */
	ld	(INSFLAG),a
	jp	RDLINE

/* Cursor down: recall the next history line, by skipping forward */
/* past the end of the current entry, then displaying from there via CUR30. */

CURDOWN:
	ld	a,(SHRAMFL)	/* No history without the mapper */
	or	a	/* segment (SHELLRAM OFF): ignore. */
	jp	nz,RDLINE
	push	hl
	call	GETENDADDR
	ld	de,BUFADDR
	call	COMPARE4	/* Any history stored at all? */
	pop	hl
	jp	c,RDLINE	/* No: ignore the key. */
	push	hl
	call	HISPREV	/* One back, then forward to the end */
CUR60:
	call	HISNEXT	/* of the current entry, */
	jr	nz,CUR60
CUR70:
	call	HISNEXT	/* then past the terminator(s) onto */
	jr	z,CUR70	/* the next line's first character. */
	jr	CUR30	/* Erase the line and show that entry. */

/* Abort routine installed while tab completion accesses the disk: */
/* discard the return address of the aborted BDOS call and return NZ from */
/* it, so that TABFIRST/TABNEXT's error checks unwind and the editor just */
/* beeps instead of COMMAND aborting the whole line input. */

ABEXIT7:
	pop	de	/* Drop the aborted call's return address. */
	or	0x1	/* NZ: report an error. */
	ret

/* Get/set accessors for the 16-bit control variables kept at the */
/* bottom of the mapper segment: the history buffer pointers (RDADDR, */
/* PUTADDR, ENDADDR) and length (BUFLEN), and the alias space bounds */
/* (ALIADDR, ALIEND). */

/* GETxx: on exit, HL = the value read. Corrupts AF; preserves DE. */
/* SETxx: on entry, HL = the value to store; HL and DE are preserved. */

GETALIADDR:
	ld	hl,ALIADDR
	jr	GET110
GETBUFLEN:
	ld	hl,BUFLEN
	jr	GET110
GETRDADDR:
	ld	hl,RDADDR
	jr	GET110
GETPUTADDR:
	ld	hl,PUTADDR
	jr	GET110
GETENDADDR:
	ld	hl,ENDADDR
GET110:
	call	RDCHR	/* Read the low byte, */
	push	af
	inc	hl
	call	RDCHR	/* then the high byte. */
	ld	h,a
	pop	af
	ld	l,a
	ret

SETALIEND:
	push	de
	push	hl	/* The value, popped into DE at SET120. */
	ld	hl,ALIEND
	jr	SET120
SETALIADDR:
	push	de
	push	hl
	ld	hl,ALIADDR
	jr	SET120
SETBUFLEN:
	push	de
	push	hl
	ld	hl,BUFLEN
	jr	SET120
SETRDADDR:
	push	de
	push	hl
	ld	hl,RDADDR
	jr	SET120
SETPUTADDR:
	push	de
	push	hl
	ld	hl,PUTADDR
	jr	SET120
SETENDADDR:
	push	de
	push	hl
	ld	hl,ENDADDR
SET120:
	pop	de	/* DE = the value to store. */
	push	de
	ld	a,e
	call	WRCHR	/* Write the low byte, */
	inc	hl
	ld	a,d
	call	WRCHR	/* then the high byte. */
	pop	hl	/* Return the value in HL again, */
	pop	de	/* with the original DE. */
	ret
__endasm;
