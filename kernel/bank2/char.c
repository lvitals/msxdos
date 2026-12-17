#include "kernel.h"

__asm
	.globl	Q_CHAR_INIT, Q_EAT_CBUF, Q_F_CNIN, Q_F_CNOUT, Q_F_INNOE, Q_F_CNST
	.globl	Q_F_DIO, Q_F_DIN, Q_CON_IN_REDIR, Q_F_AXIN, Q_F_AXOUT, Q_F_LSTOUT
	.globl	Q_CN_LINE, Q_ECHO_TEST, Q_CON_OUT, Q_CON_OUT_1, Q_CN_ST, Q_CN_IN
	.globl	Q_CN_OUT, Q_F_STROUT, Q_F_ZSTROUT
	.text
/* do_strout - emit an inline STROUT implementation (ESC-Y bug corrected). */

/* The macro body is defined here, not in macros.inc, because it references */
/* _CONOUT and the caller must therefore have it defined (either via an */
/* `kernel/sdk.h' or via an `extrn _CONOUT' */
/* declaration). Files that just include macros.inc don't pull this in unless */
/* they actually need it. */

/* Arguments: */
/* OUTDIR  - routine used to print a character. */
/* RETDIR  - routine jumped to at end. If 0, a RET is generated instead. */
/* LOADCE  - if non-blank, E and C registers are loaded prior to calling */
/* OUTDIR (E = char, C = _CONOUT). */

Q_CHAR_INIT:

/* This is the initialisation routine which is called when a  "JOIN  0"  is */
/* done.  It does any initialisation required for the BDOS character routines. */
/* This is primarily initialising the  line  input  circular  buffer  and  the */
/* buffer  for  ASCII  mode  console  device  input,  but  it  also clears the */
/* character input buffer and switches off printer echo. */

	ld	hl,CIRC_BUFF
	ld	(CUR_LINE),hl	/* Initialise pointers to */
	ld	(END_LINE),hl	/* the circular buffer. */
	ld	de,BUFF_END
	ex	de,hl
	or	a	/* Calculate the length of the */
	sbc	hl,de	/* circular buffer. */
	ex	de,hl
clear_buff_lp:
	ld	(hl),CR
	inc	hl	/* Fill the whole buffer with */
	dec	de	/* CR's to indicate blank */
	ld	a,d	/* lines. */
	or	e
	jr	nz,clear_buff_lp
	ld	(BUF_EM_FLAG),a	/* Flag that buffer is empty. */

Q_EAT_CBUF:
	xor	a
	ld	(CHAR_BUF),a	/* Clear single character buffer. */
	ld	(PR_ECHO),a	/* Disable printer echo. */
	ret

Q_F_CNIN:

/* This is the main CP/M console input routine.  It reads a character  from */
/* the  standard  input by calling the F_INNOE function, and then echoes it to */
/* the standard  output  by  calling  the  CON_OUT  routine  unless  it  is  a */
/* non-echoable control character. */

	call	Q_F_INNOE	/* Get a character into L and save it */
	push	hl	/* for return. */
	ld	a,l
	call	Q_ECHO_TEST	/* If it is a printable character then */
	call	nc,Q_CON_OUT_1	/* echo it to the standard output. */
	pop	hl
	xor	a	/* Return L=char A=H=0 */
	ret

Q_F_CNOUT:

/* This is the main CP/M "console output" routine.  All the work is done  by */
/* the "CON_OUT" routine, this just gets the parameters and results correct. */

	ld	a,e
	call	Q_CON_OUT	/* Send the character to standard output */
	xor	a
	ld	h,a	/* Return A=H=L=0 */
	ld	l,a
	ret

Q_F_INNOE:

/* This  function inputs a single character from the standard input without */
/* echoing it to the standard output.  If the  standard  input  is  redirected */
/* then  the  character  is  simply  read  from the file handle.  If it is not */
/* redirected the the "CN_IN" routine is used which reads a character from the */
/* console input BIOS routine, taking note of  the  single  character  buffer. */
/* The "CN_IN" routine will filter out the special control characters. */

	bit	0,(iy+IY_IO_RDR)	/* Jump to read from the STDIN */
	ld	c,0xFF	/* handle if standard input is */
	jr	nz,Q_CON_IN_REDIR	/* redirected. (C=FFh indicates */
/* ASCII mode.) */

	call	Q_CN_IN	/* Get a character from console */
	ld	l,a	/* input, gobbling up special */
	xor	a	/* control characters. */
	ld	h,a
	ret

Q_F_CNST:

/* This is the console status function.  It always checks the status of the */
/* console device, even if the standard input  is  redirected  from  somewhere */
/* else.   This  is  necessary  because of CP/M programs which gobble up input */
/* until there is no more in order to get something which has just been typed. */
/* This  is  a compromise solution which may have some rather strange effects. */
/* The status check routine used ("CN_ST") will  filter  out  special  control */
/* characters such as Ctrl-C. */

	call	Q_CN_ST	/* See if a character is ready and */
	ld	l,a	/* return result in L. */
	xor	a
	ld	h,a	/* Return L=result A=H=0 */
	ret

Q_F_DIO:

/* This is the CP/M "direct input/output" function call.  If E=FFh on entry */
/* then  it  returns  A=0  if no character is ready or if a character is ready */
/* then it is returned in register A without checks or echoing.  If E<>FFh  on */
/* entry then the character is written to the standard output. */

/* The input  and  output use the STDIN and STDOUT file handles if they are */
/* redirected, but if not they use the BIOS console routines directly. However */
/* the  status  check  always  uses  the  BIOS  console  status  check routine */
/* regardless of redirection. This may seem rather  strange  but  gets  around */
/* problems  with  certain  CP/M  programs  which  gobble up input waiting for */
/* "character not ready". */

	ld	a,e	/* If parameter is FFh then */
	inc	a	/* skip to do input operation. */
	jr	z,direct_io_in

	bit	1,(iy+IY_IO_RDR)	/* E<>FFh so must output the */
	ld	a,e	/* character.  Jump to use */
	ld	c,0	/* file handle if output is */
	jr	nz,CON_OUT_REDIR	/* redirected. (C=0 indicates */
/* binary mode.) */

	call	Q_CHR_OUT	/* Output is not redirected */
	xor	a	/* so send the character */
	ld	h,a	/* direct to the BIOS console */
	ld	l,a	/* output routine. */
	ret

direct_io_in:
	bit	0,(iy+IY_IO_RDR)	/* Jump to use file handle if */
	ld	c,0	/* the input is redirected. */
	jr	nz,Q_CON_IN_REDIR	/* (C=0 indicates binary mode.) */

	ld	hl,CHAR_BUF	/* If there is a character in */
	cp	(hl)	/* the input buffer then jump */
	jr	nz,dir_in_getch	/* to get it. */

	call	Q_CHR_ST	/* No buffered char, so ask BIOS */
	jr	nz,dir_in_getch	/* if it has a character ready */
	ld	l,a	/* and jump to read it if so, */
	ld	h,a	/* otherwise return A=HL=0; */
	ret

/* ---------------------------------------- */

Q_F_DIN:

/* This  is  the direct input function which reads a character from the */
/* standard input with redirection but without control character checks and so */
/* on.   It  uses the file handle if the input is redirected but uses the BIOS */
/* console input routine directly if not.  Also if it is not  redirected  then */
/* it checks the single character buffer to avoid loosing characters. */

	bit	0,(iy+IY_IO_RDR)	/* Jump to use file handle if */
	ld	c,0	/* the input is redirected. */
	jr	nz,Q_CON_IN_REDIR	/* (C=0 indicates binary mode.) */

dir_in_getch:
	ld	a,(CHAR_BUF)	/* If there is a character in the */
	or	a	/* buffer return that one, else */
	call	z,Q_CHR_IN	/* call the BIOS routine to get */
	ld	l,a	/* another character and return */
	xor	a	/* it directly. */
	ld	h,a
	ld	(CHAR_BUF),a
	ret

Q_CON_IN_REDIR:
	ld	b,STDIN	/* Read a character from standard */
	push	bc	/* input if it is redirected. */
	call	Q_RDCH_HANDLE
	pop	de	/* Get ASCII/binary flag back */
	or	a
	jr	nz,inerr_abort	/* Abort if any error */
	or	e
	jr	z,no_ctrl_c_chk	/* In ASCII mode only, if the */
	ld	a,b	/* character is Ctrl-C then */
	sub	CTRL_C	/* abort the program with */
	jr	z,inerr_abort	/* a ".INERR" error but a */
no_ctrl_c_chk:
	ld	l,b	/* secondary error code of */
	xor	a	/* zero. */
	ld	h,a
	ret

CON_OUT_REDIR:
	ld	b,STDOUT	/* Console output if it is */
	jr	handle_output_a	/* redirected. */

/* ---------------------------------------- */

Q_F_AXIN:
	ld	b,STDAUX	/* Auxilliary output always */
	ld	c,0xFF	/* goes through the file */
	call	Q_RDCH_HANDLE	/* handle in ASCII mode. */
	or	a
	ld	l,b
	ld	h,a
	ret	z
inerr_abort:
	ld	c,E_INERR
	jr	SIO_ABORT

/* ---------------------------------------- */

Q_F_AXOUT:
	ld	b,STDAUX	/* Auxilliary input always goes */
	jr	handle_out_asc	/* through the file handle */
/* in ASCII mode. */

/* ---------------------------------------- */

Q_F_LSTOUT:
	ld	b,STDLST	/* Printer output always goes */
handle_out_asc:
	ld	c,0xFF	/* through the file handle */
	ld	a,e	/* in ASCII mode. */
handle_output_a:
	call	Q_WRCH_HANDLE
	or	a
	ld	l,a
	ld	h,a
	ret	z	/* Drop through if error */
/* ; */
	ld	c,E_OUTERR
/* ; */

/* ---------------------------------------- */

SIO_ABORT:
	ld	b,a	/* Abort with original error in */
	ld	a,c	/* register B, and .INERR or */
/* .OUTERR in register A. */
	call	Q_GO_ABORT	/* Abort with an error code. */
	jr	.

Q_CN_LINE:

/* This  is  the  console  line  input  function  which is used by the CP/M */
/* buffered line input function when it is  not  redirected  and  by  the  CON */
/* device  when  it  is reading in ASCII mode.  The code is in bank 6 (CN_LINE */
/* in bank6/lnedit.c, together with the buffered line input function), this */
/* entry is for the CON device (dev.c). */

/* Entry:     DE -> Editing buffer.  (DE) = buffer length */
/* A = output redirection flag (00h=>yes, FFh=>no) */
/* Returns:   (DE+1) = length of line entered. */
/* (DE+2...) = characters of the line */
/* Corrupts:  AF,BC,DE,HL */

	push	ix
	ld	c,a	/* CN_LINE6 takes the flag in C */
	ld	ix,CN_LINE6+0x8000	/* Bit 15 = bank 6 */
	call	Q_CALL4_PRESERVE_ALT
	pop	ix
	ret

Q_ECHO_TEST:

/* This takes a character and does various compares on  it,  and  sets  the */
/* flags   according   to  the  results.   It  distinguishes  between  control */
/* characters and not since they are not printable, but it also  lets  through */
/* others such as CR, LF and BS. */

/* Entry:        A:  The character. */
/* Returns:      Z:  CR, LF, TAB, BS, DEL. */
/* C:  Control character. */
/* NC: Printable character. */
/* Corrupts:     F only */

	cp	CR
	ret	z
	cp	LF
	ret	z
	cp	TAB
	ret	z
	cp	BS
	ret	z
	cp	DEL
	ret	z
	cp	32
	ret

Q_CON_OUT:

/* This  is  the  main  output routine, which is called form several of the */
/* other routines in this module.  It does a console status check  by  calling */
/* "CN_ST"  and  then writes the character to the standard output file handle, */
/* or directly to the console if the standard output is not  redirected.  TABs */
/* are  expanded to 8 character positions and CUR_COL is adjusted according to */
/* the character.  This is done here to ensure that it is  correct  regardless */
/* of what device the output is actually going to. */

/* Entry:        A: The character to be printed. */
/* Corrupts:     AF,BC,DE,HL */

	push	af	/* Check keyboard for special */
	call	Q_CN_ST	/* control characters. */
	pop	af

Q_CON_OUT_1:
	cp	TAB
	jr	nz,con_out_2	/* Loop to expand TABs until the */
tab_out_loop:
	ld	a,32	/* cursor column is a multiple */
	call	con_out_2	/* of 8 characters. */
	ld	a,(CUR_COL)
	and	0x7
	jr	nz,tab_out_loop
	ret

con_out_2:
	ld	hl,(CUR_COL)	/* Adjust cursor column for */
	call	UPDATE_COLUMN	/* this character. */
	ld	(CUR_COL),hl

	bit	1,(iy+IY_IO_RDR)	/* If the standard output is not */
	jp	z,CHAR_OUT	/* redirected then send the */
	ld	c,0xFF	/* character to the screen. */
	jp	CON_OUT_REDIR	/* Else use the file handle */
/* in ASCII mode. */

Q_CN_ST:

/* This routine checks whether there is  a  keyboard  character  ready  for */
/* input  or  not,  and  also  checks  for the special control characters.  It */
/* always does a call to the  BIOS  console  status  routine  first,  so  that */
/* ctrl-STOP  will be checked.  However if there is already a character in the */
/* buffer then it ignores the  result  and  just  returns  A=FFh  to  indicate */
/* character ready. */

/* If  there  is  no  character  in  the buffer then the result of the BIOS */
/* status call is checked and if it said that a character was ready, then  the */
/* character  is  read  from  the  keyboard with the BIOS "CHR_IN" routine and */
/* "INPUT_CHECK" is called to handle the special control characters.  If  this */
/* returns  zero  this routine returns "no character ready", otherwise it puts */
/* the character in the buffer and returns "character ready". */

/* Returns:     A = 00h (and Z-flag set) if no character ready */
/* = FFh (and Z-flag clear) if character is ready. */
/* Corrupts:   AF,BC,DE,HL */

	call	Q_CHR_ST	/* Check real status (will */
	ld	b,a	/* abort if ctrl-STOP). */

	ld	a,(CHAR_BUF)	/* If there is a character in */
	or	a	/* the buffer then jump to */
	jr	nz,char_waiting	/* return "character ready" */

	ld	a,b	/* If no character in buffer */
	or	a	/* then see whether BIOS said */
	ret	z	/* there was character ready */
	call	Q_CHR_IN	/* & return if not, or read */
/* the character if so. */

	call	INPUT_CHECK	/* Check for special control */
	or	a	/* characters and ignore if it */
	ret	z	/* was one of them (or null). */

	ld	(CHAR_BUF),a	/* Record new character in buffer */
char_waiting:
	xor	a
	dec	a	/* Return with A=FFh, and NZ. */
	ret

Q_CN_IN:

/* This routine does a low level "ASCII mode"  character  input  operation. */
/* This  involves  checking  the  single  character  buffer and returning that */
/* character if there is one.  Otherwise a character is read from the BIOS  by */
/* calling  "CHR_IN"  and  then  "INPUT_CHECK" is called to handle the special */
/* control characters.  The resultant character is then returned, or if it was */
/* gobbled  by  "INPUT_CHECK"  then  "CHR_IN"  is called again to read another */
/* character. */

/* Returns:      A = Character from device */
/* Corrupts:     AF */

	ld	a,(CHAR_BUF)	/* If there is a character in */
	ld	(iy+IY_CHAR_BUF),0	/* the buffer then remove */
	or	a	/* it and return it to the */
	ret	nz	/* user. */

cn_in_loop:
	call	Q_CHR_IN	/* If not then get a character */
	call	INPUT_CHECK	/* from the BIOS and handle */
	or	a	/* special control characters. */
	jr	z,cn_in_loop
	ret	/* Return when we have a char. */

INPUT_CHECK:

/* This  routine checks a character in A for the special control characters */
/* Ctrl-C, Ctrl-P, Ctrl-N and Ctrl-S.  If it is not one  of  these  characters */
/* then  it  returns  the  character  in  A,  otherwise  it  returns A=0 after */
/* processing the special character.  Ctrl-C will re-boot, Ctrl-P will  enable */
/* printer  echo,  Ctrl-N  will  disable  printer echo and Ctrl-S will hang up */
/* waiting for another character which will be ignored unless it is Ctrl-C  in */
/* which case it will re-boot. */

/* Entry:     A = Character to be tested */
/* Returns:   A = Unchanged if not a special character */
/* Zero if special character was processed */
/* Corrupts:  AF */

	cp	CTRL_P	/* Ctrl-P enables printer echo */
	jr	z,ctrl_p_in

	cp	CTRL_N	/* Ctrl-N disables printer echo */
	jr	z,ctrl_n_in

	cp	CTRL_C	/* Ctrl-C aborts the program */
	jr	z,ctrl_c_in

	cp	CTRL_S	/* Ctrl-S stops screen output */
	ret	nz	/* Return if bot special char */

	call	Q_CHR_IN	/* Ctrl-S, so wait for another */
	cp	CTRL_C	/* character from the BIOS. */
	ld	a,0
	ret	nz	/* Fall to ctrl-C if typed. */

ctrl_c_in:
	ld	a,E_CTRLC	/* Ctrl-C so abort the program */
	ld	b,0	/* with a ".CTRLC" error and */
	call	Q_GO_ABORT	/* zero secondary error. */
	jr	.

ctrl_p_in:
	ld	a,0xFF	/* Ctrl-P enables printer echo */
	.db	0xFE	/* and Ctrl-N disables it. */
ctrl_n_in:
	xor	a
	ld	(PR_ECHO),a
	xor	a
	ret

Q_CN_OUT:

/* This  is the low level console output routine.  Output from file handles */
/* or FCBs goes through "CN_OUT" and will have TABs expanded  and  the  cursor */
/* column  adjusted.   Output  from  CP/M character functions goes through the */
/* CHAR_OUT entry point and will not do this.  In both cases the character  is */
/* echoed to the printer if printer echo is enabled. */

/* Entry:        A: The character to be printed. */
/* Corrupts:     AF,BC,DE,HL */

	cp	TAB
	jr	nz,cn_out_2	/* Loop to expand TABs until the */
tab_loop:
	ld	a,32	/* cursor column is a multiple */
	call	cn_out_2	/* of 8 characters. */
	ld	a,(CUR_COL)
	and	0x7
	jr	nz,tab_loop
	ret

cn_out_2:
	ld	hl,(CUR_COL)	/* Adjust cursor column for */
	call	UPDATE_COLUMN	/* this character. */
	ld	(CUR_COL),hl

CHAR_OUT:
	call	Q_CHR_OUT	/* Print the char to the screen. */
	ld	hl,PR_ECHO
	bit	0,(hl)	/* If printer echo is enabled */
	ret	z	/* then echo the character */
	ld	e,a	/* to the printer file handle */
	jp	Q_F_LSTOUT	/* by calling the BDOS function. */

Q_F_STROUT:

/* STROUT routine, prints a string until a "$" character is found. */
/* Note that this code is reached only when the fast STROUT has been */
/* enabled with the FOUT function. */

	ld	de,(D_SECBUF)

stro_init__1:
	ld	a,(de)
	inc	de
	cp	ESC
	jr	nz,STROU2__1

	call	ST10__1
	ld	a,(de)
	inc	de
	cp	89
	jr	nz,STROU2__1

	call	ST10__1
	ld	a,(de)
	inc	de
	call	ST10__1
	ld	a,(de)
	inc	de
	call	ST10__1

	jr	stro_init__1

STROU2__1:
	cp	36
	ret	z
	call	ST10__1
	jr	stro_init__1

ST10__1:
	push	de

	call	Q_CON_OUT
	pop	de

	ret

Q_F_ZSTROUT:

/* ZSTROUT routine, prints a string until a 0 byte is found. */
/* Note that this code is reached only when the fast STROUT has been */
/* enabled with the FOUT function. */

	ld	de,(D_SECBUF)
zstr_loop:
	ld	a,(de)
	inc	de
	or	a
	ret	z
	push	de
	call	Q_CON_OUT
	pop	de
	jr	zstr_loop

UPDATE_COLUMN:

/* This  routine  is  used to update the cursor column count according to a */
/* character which is being output.  It checks the character  that  is  to  be */
/* output, and then updates the 16-bit column count accordingly. */

/* Entry:         A = The character (must not be TAB). */
/* HL = Current cursor column */
/* Corrupts:     BC,HL */

	inc	hl	/* If it is a printable character */
	cp	DEL	/* then increment column number */
	jr	z,no_inc_col
	cp	32
	ret	nc

no_inc_col:
	dec	hl	/* If column number is already */
	ld	b,a	/* zero then leave it at zero. */
	ld	a,h
	or	l
	ld	a,b
	ret	z

	dec	hl	/* If character is Ctrl-H or */
	cp	BS	/* DEL (7Fh) then decrement */
	ret	z	/* column number by one. */
	cp	DEL
	ret	z

	inc	hl	/* CR sets column number to zero */
	cp	CR	/* any other control code */
	ret	nz	/* leaves it unaltered. */

	ld	hl,0
	ret
__endasm;
