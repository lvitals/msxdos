__asm
	.text
start_batch:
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

/* Batch file input: .BAT files are read line by line, .BTM files */
/* (new in 2.40) are loaded whole into a mapper segment. Also the disk */
/* error handler used while a batch file is being read. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* Reads a line of input from the current batch file into ENVDATA */
/* (a length byte followed by the text, null terminated). Line feeds are */
/* ignored, a carriage return ends the line, and a ^Z gives a .EOF error. */
/* Used by the main command loop, and by GOTO/GOSUB/RETURN to search for */
/* labels. */

/* During the routine, a disk error routine is defined which turns */
/* .WDISK and .WFILE errors into 'Insert batch file disk...' prompts */
/* (BATERR below). The disk error routine is set back to 0 before */
/* returning. */

/* On exit, HL -> the length byte of the line read. */
/* Cy => the line is a .BTM ~label line (the main loop skips */
/* these; GOTO and GOSUB search for them). */
/* Else Z => line read OK, NZ => A = error code (.EOF at the end */
/* of the batch file, .BUFUL if the line exceeds 127 characters). */

INBAT:
	ld	de,BATERR	/* Define disk error routine. */
	ld	c,_DEFER
	call	BDOS	/* (error ignored) */
	ld	a,0x3B	/* Error type = batch file error. */
	ld	(STRCODE),a
	ld	hl,ENVDATA	/* HL -> start_batch of input buffer. */
	ld	(hl),0x0	/* Zero no. characters got so far. */
	call	IB10	/* Input stuff from batch file. */
	push	af
	push	hl
	ld	de,0x0	/* Undefine disk error routine. */
	ld	c,_DEFER
	call	BDOS	/* (error ignored) */
	pop	hl
	pop	af
	ret	nz	/* Return with error code if error. */
	dec	a	/* Else reset error type (A was 0, */
	ld	(STRCODE),a	/* so FF => no error type). */
	bit	7,(hl)	/* Return 'command too long' if buffer */
	ld	a,E_BUFUL	/* is full. */
	ret	nz
	ld	a,(BATHNDL)	/* If this is a .BTM file, check */
	cp	0xFE	/* whether the line is a ~label. */
	jr	nz,INB10
	push	hl
	ld	hl,ENVDATA+1
	call	GETCH	/* Find first non-blank character. */
	ld	a,(hl)
	pop	hl
	cp	126	/* A label line: return it with carry */
	scf	/* set so that it is skipped. */
	ret	z
INB10:
	xor	a	/* Else no error. */
	ret

/* Assemble one line in ENVDATA from the characters that GETBATCHR */
/* delivers, per the rules described above. Characters beyond the 127th */
/* are gobbled up but not stored (the length byte reaching 128 makes */
/* INBAT report .BUFUL). */

IB10:
	inc	hl
	ld	(hl),0x0	/* Terminate line so far with a null. */
IB15:
	call	GETBATCHR	/* Get a character from batch file. */
	ld	hl,ENVDATA	/* Return with HL -> start_batch of buffer. */
	ret	nz	/* Ret if error. */
	ld	d,a	/* D=0 for later. */
	ld	a,c
	cp	0xA	/* Ignore line feeds. */
	jr	z,IB15
	cp	0x1A	/* Treat ^Z as a .EOF error. */
	jr	z,IBB10
	sub	0xD	/* End on CR (no error). */
	ret	z
	bit	7,(hl)	/* Ignore character if buffer full */
	jr	nz,IB15	/* (gobble chars until end of line). */
	inc	(hl)	/* Inc length byte. */
	ld	e,(hl)	/* DE = length (D=0 from above). */
	add	hl,de	/* Point to next free byte in buffer. */
	ld	(hl),c	/* Put character in buffer. */
	jr	IB10

IBB10:
	ld	a,E_EOF	/* End of batch file. */
	or	a	/* Set flags (NZ). */
	ret

/* Get the next batch file character in C, with A = error code (0 */
/* and Z if none). For a .BAT file (BATHNDL = its file handle) the */
/* character comes from the file, buffered 256 bytes at a time in BATBUF */
/* by INBCHAR below; for a .BTM file (BATHNDL = #FE) it is read directly */
/* out of the mapper segment that OPENBTM loaded the whole file into, at */
/* offset (BATLINADDR) - GOTO/GOSUB/RETURN/END work simply by moving */
/* BATLINADDR. When the ^Z that ends a .BTM is read, the 16K segment is */
/* given back to the mapper. */

GETBATCHR:
	ld	a,(BATHNDL)
	cp	0xFE	/* Reading from a .BTM ? */
	jr	nz,INBCHAR	/* No: read from the .BAT file buffer. */
	ld	a,(BATPAGE)
	ld	hl,(BATLINADDR)	/* Read the next character out of the */
	call	RD_SEG	/* .BTM segment (RD_SEG leaves the */
/* paging alone). */
	ld	c,a
	inc	hl
	ld	(BATLINADDR),hl	/* Bump the read position. */
	cp	0x1A	/* End of the .BTM ? */
	jr	nz,GET100
	call	FREEBTM	/* Yes: release its mapper segment. */
/* (FREEBTM and not a bare FRE_SEG: */
/* BATPAGE must be zeroed too, or the */
/* command loop would free the - by */
/* then possibly reallocated - segment */
/* a second time when the batch ends.) */
GET100:
	xor	a	/* No error. */
	ret

/* Get the next character of a .BAT file through the 256-byte */
/* buffer at BATBUF, reading a new buffer full when it runs dry. When a */
/* read returns less than a full buffer the end of the file has been */
/* reached: a ^Z is placed after the last byte read and the file is */
/* closed, so that no further disk access happens once the tail of the */
/* file is in the buffer. */

INBCHAR:
	ld	hl,(BATLINLEN)	/* Return A=error, C=char. */
	ld	a,h
	or	l
	jr	nz,BUFOK	/* Go if some left. */
	ld	hl,0x100	/* No. bytes to read = size of buffer. */
	ld	de,BATBUF	/* Try to read another buffer full. */
	ld	(BATLINADDR),de	/* Save pointer to current character. */
	ld	a,(BATHNDL)	/* Get file handle for batch file. */
	ld	b,a
	ld	c,_READ
	call	BDOS	/* Leaves HL=no. bytes read into buffer. */
	ret	nz	/* Return if error. */
	push	hl
	ld	de,0x100	/* If we read buffer full */
	sbc	hl,de	/* it may not the end of batch file. */
	pop	hl
	jr	z,BUFOK
	push	hl
	ld	de,BATBUF	/* Put ^Z at the buffer end */
	add	hl,de	/* to avoid further reading. */
	ld	(hl),0x1A
	ld	a,(BATHNDL)	/* Close batch file. */
	ld	b,a
	ld	c,_CLOSE
	call	BDOS	/* (error ignored) */
	pop	hl
	inc	hl
BUFOK:
	dec	hl	/* Dec. count after reading character. */
	ld	(BATLINLEN),hl	/* Save new count. */
	ld	hl,(BATLINADDR)	/* Get pointer to current character. */
	ld	c,(hl)	/* Return it in C. */
	inc	hl	/* Ready for next character. */
	ld	(BATLINADDR),hl
	xor	a	/* No error. */
	ret

/* The disk error handler active while a batch file line is being */
/* read (installed by INBAT via _DEFER). If the disk holding the batch */
/* file has been changed (.WFILE / .WDISK errors), the user is prompted */
/* to put it back and press a key, and the failing operation is then */
/* retried; any other disk error gets the normal disk error handling. */

/* On entry, A = disk error code, B = drive (1=A:). */
/* On exit,  A = 2 => retry the operation. */
/* A = 0 => let the system do its usual error prompting. */

BATERR:
	cp	E_WFILE	/* Return with A=0 if .WFILE or .WDISK. */
	jr	z,WFILE
	cp	E_WDISK
	ld	a,0x0
	ret	nz
WFILE:
	push	bc	/* Save drive in B. */
	call	LPRINT
	ld	a,0x37	/* Print 'Insert batch file disk in */
	call	DMESS	/* drive '. */
	pop	af	/* A = drive number. */
	add	a,64	/* Convert to ASCII drive letter. */
	call	PRCHAR
	ld	a,0x38	/* Print ':'. */
	call	DMESS
	call	LPRINT
	call	PAUSE	/* Do 'Press any key' prompting. */
	ld	a,0x2	/* Return A=2 for 'retry'. */
	ret

/* Open a .BTM batch file (new in 2.40): the whole file is loaded */
/* into a freshly allocated 16K mapper segment, a ^Z is put after it, and */
/* it is then executed from memory (GETBATCHR reads it back byte by */
/* byte). This is what makes GOTO/GOSUB/RETURN/END possible: the read */
/* position (BATLINADDR) can be moved freely without re-reading the disk. */
/* The file size field of the FIB is checked first: a file of 16K */
/* or more does not fit (the ^Z needs one byte too) and gives a 'Not */
/* enough memory' error, as does failing to get a segment. */

/* On entry, FIB1 = File Info Block of the .BTM file (from FNDCMD). */
/* On exit,  A = 0 => file loaded; BATPAGE = the segment number and */
/* BATLINADDR = 0 (the read position). */
/* A = error otherwise (.NORAM, or a BDOS error from the open/ */
/* read/close). The 'file too big' case returns .NORAM with */
/* Z set: the caller then records it in ERRCODE as if the */
/* file had opened, and the top of the command loop reports */
/* the error and ends the batch file. */

OPENBTM:
	ld	hl,FIB1+0x18
	ld	d,(hl)	/* File size bytes 2 and 3: */
	dec	hl
	ld	a,(hl)	/* 64K or more is certainly too big. */
	or	d
	jr	z,OPE20
OPE10:
	ld	a,E_NORAM	/* Too big: return .NORAM, but with Z */
	cp	a	/* set (see above). */
	ret

OPE20:
	dec	hl
	ld	a,(hl)	/* File size byte 1: only less than */
	cp	0x40	/* #4000 bytes fits. */
	jr	nc,OPE10
	xor	a
	ld	b,a	/* Allocate one 16K segment: A=1 => */
	inc	a	/* system segment, B=0 => any slot. */
	call	ALL_SEG
	jr	nc,OPE15	/* No free segment => .NORAM error */
	ld	a,E_NORAM	/* with NZ. A is undefined when */
	or	a	/* ALL_SEG fails, so BATPAGE must be */
	ret	/* left at 0 (nothing to release). */
OPE15:
	ld	(BATPAGE),a	/* Remember the segment number. */
	ld	de,FIB1
	ld	a,0x1	/* Open the file, read only. */
	ld	c,_OPEN
	call	BDOS
	ret	nz	/* Return if error. */
	push	bc	/* Save file handle (B). */
	call	GET_P2	/* Save the current page-2 segment */
	ld	(TMPPAGE),a	/* and switch page 2 to the new one. */
	ld	a,(BATPAGE)
	call	PUT_P2
	ld	de,0x8000	/* Read the whole file (at most 16K-1 */
	ld	hl,0x3FFF	/* bytes) into the segment. */
	pop	bc
	push	bc
	push	de
	ld	c,_READ
	call	BDOS	/* Leaves HL = no. of bytes read. */
	pop	de
	push	af	/* Save the read error, if any. */
	add	hl,de	/* Put a ^Z after the last byte read, */
	ld	(hl),0x1A	/* as the end-of-file marker. */
	ld	a,(TMPPAGE)	/* Restore the original page-2 segment */
	call	PUT_P2	/* before touching the disk again. */
	pop	de	/* D = the read error code. */
	pop	bc	/* B = file handle. */
	push	de
	ld	c,_CLOSE	/* Close the file. */
	call	BDOS
	pop	de
	ret	nz	/* Return if close error. */
	ld	h,a	/* A=0: start_batch reading the .BTM at */
	ld	l,a	/* offset 0. */
	ld	(BATLINADDR),hl
	or	d	/* Return the read error, if any. */
	ret

/* Release the mapper segment holding the current .BTM file, and */
/* record that there is none. Returns A=0 and Z set. */

FREEBTM:
	ld	a,(BATPAGE)
	or	a	/* No .BTM segment allocated (or */
	ret	z	/* already released) => nothing to */
	call	FRE_SEG	/* do; never give FRE_SEG a 0. */
	xor	a
	ld	(BATPAGE),a	/* 0 => no .BTM segment allocated. */
	ret
__endasm;
