#include "sys.h"

__asm
	.globl	SYS_END, MSGS, RD_FEED
	.text
/* This is a sample messages file for MSX2-DOS.SYS. It contains messages */
/* and text in English in the format required by the MSX2-DOS .REL files. */

/* Care  should be taken when changing this file that spaces within each */
/* message  are preserved. Any of the messages may be changed to a null string, */
/* and indeed in the standard English messages given  here  some  messages  are */
/* already null. */

/* These  messages  are  used  by  MSX-DOS.SYS  by looking for the 'n'th */
/* string, where n is the number corresponding to the string required.  In  all */
/* cases, the actual value of 'n' is defined by a label defined as external  in */
/* this module, so the messages can be in any order. The strings themselves are */
/* ordinary ASCII strings terminated by a null (0). */

/* A macro MSG is used here to  define  the  strings  and  the  external */
/* lables.  It is used in the form: 1) MSG NAME,<STRING> or 2) MSG NAME. In the */
/* former case, an external lable of the for __NAME with an  appropriate  value */
/* is  declared, and the string is defined with DEFBs with the null on the end. */
/* In the latter case, the label is still defined but no text is defined.  This */
/* allows  following  DEFBs  to  define the text, which may be on more than one */
/* line. Don't forget a DEFB 0 at the end though !. */

/* Some useful constants. */

/* CTRL_C = 3: in the headers */
/* LF = 0xA: in the headers */
/* CR = 0xD: in the headers */

MSGS:
	.dw	END_MSG-MSGS

/* The first three messages are not actually printed at all, but contain */
/* the  valid  responses  to  the 'Abort, Retry, Ignore' disk error prompts. No */
/* upper casing is performed by the disk error routine, so both the  upper  and */
/* the lower case versions of the characters must be included in these strings. */

	.ascii	"Aa"	/* Abort characters. */
	.db	CTRL_C, 0

	.ascii	"Rr"
	.db	0

	.ascii	"Ii"
	.db	0

/* Disk  error  prompts  ('Abort,  Retry'  messages)  are printed in two */
/* lines. The first line is printed in the following form: */

/* Not ready reading drive A: */
/* \/\       /\      /\     / \/ */
/* a   --b--    --c-    -e-   f */

/* Not ready writing drive A: */
/* \/\       /\      /\     / \/ */
/* a   --b--    --d-    -e-   f */

/* Part (b) is an error message returned by the BDOS, and is not part of */
/* this messages file. Part (a)  is  null  in  the  English  versions,  but  is */
/* included  for greater flexibility in providing messages for other languages. */
/* Part (f) is printed immediately after the drive letter, and is just a  colon */
/* (:)  in  English. For other languages it could be replaced by a longer piece */
/* of text. At the end of the message, a CR, LF is printed by  the  disk  error */
/* routine. */

	.db	0	/* (null in English) */

	.ascii	" reading"
	.db	0

	.ascii	" writing"
	.db	0

	.ascii	" drive "
	.db	0

	.db	58, 0

/* The  second  line  of  the disk error message has two forms, the form */
/* actually printed depending on whether 'ignore' is considered  dangerous.  In */
/* the English messages, if 'ignore'  is  not  recommended  then  the  'ignore' */
/* option is not printed, although it will still be accepted as a response. The */
/* messages are straight forward, and are not split into different sections. */

	.ascii	"Abort or Retry (A/R)? "	/* One trailing space. */
	.db	0

	.ascii	"Abort, Retry or Ignore (A/R/I)? "	/* One trailing space. */
	.db	0

/* When  COMMAND.COM  is  loaded by MSX-DOS.SYS (ie.  before it has been */
/* loaded for the first time) a prompt will be printed if COMMAND.COM cannot be */
/* found  on  disk or if an error occurs. If an error does occur, then an error */
/* message will be printed before the prompt. */

/* The error message takes the form: */

/* *** Disk operation aborted */
/* \  /\                    /\/ */
/* a    --------b---------  c */

/* The actual prompt is printed in two lines and takes the form: */

/* Insert COMMAND.COM disk in drive A: */
/* \                               /\/ */
/* --------------d--------------  e */

/* Press any key to continue... */
/* \                           / */
/* ------------f------------ */

/* Part  (c) is null in English, but is included for greater flexibility */
/* in converting  the  messages  to  other  languages.   Part  (e)  is  printed */
/* immediately after the drive letter, and in English is just a colon (:),  but */
/* could  be a longer text message. Part (b) is not defined in this module, but */
/* is the message returned by the BDOS in the MSX-DOS.SYS. Part (f) is  similar */
/* to the message printed by the 'PAUSE' command in COMMAND.COM. After both the */
/* messages above, a CR, LF is printed by MSX-DOS.SYS. */

/* Note that COMMAND.COM itself  prints  similar  messages  when  it  is */
/* trying  to  re-load  itself  from  disk  after  running a program, and it is */
/* desirable that the messages here and in COMMAND.COM are similar. */

	.ascii	"*** "
	.db	0
/* trailing space. */

	.db	0	/* (null in English). */

/* This message is printed at startup if the kernel that loaded */
/* MSX-DOS.SYS is not msxdos 3 or later (e.g. it is msxdos 2 or a plain */
/* MSX-DOS 2). After printing it, MSX-DOS.SYS waits for a key press and */
/* then jumps to disk BASIC. */

	.db	CR, LF
	.ascii	"This version of MSXDOS.SYS requires"
	.db	1
	.ascii	"a MSXDOS 3 kernel."
	.db	CR, LF, CR, LF
	.ascii	"Press any key... "
	.db	0

END_MSG:

/* The first read of COMMAND.COM (sys.c, RDCMD: B = its handle, DE =
 * 0100h), up to the page below the BDOS jump, as the transient program area
 * allows, and with A = 0 (RAM_LOAD_BANK) a step of the loading feedback.
 * The feedback itself is not resident: the installer of IO.SYS (overlay.c,
 * RD_IMAGE) puts it at the top of the TPA and RD_CODE on it, and it takes
 * RD_CODE back to 0 once COMMAND.COM is read; till then it reads that by
 * pieces and turns the spinner between them.  It is here, at the word at
 * the start of the messages from them, because the code of sys.c has no
 * room: so it does not depend on where it is (HL = itself as it is
 * entered).  Keeps BC.  Z, or NZ and A = the error, as _READ. */
RD_FEED:
	jr	RD_GO
RD_CODE:	/* (sys.h, RDS_CODE) */
	.dw	0
RD_GO:
	push	hl
	pop	ix
	push	af
	ld	l,(ix+RDS_CODE)
	ld	h,(ix+RDS_CODE+1)
	ld	a,h
	or	l
	jr	z,RD_PLAIN
	pop	af
	jp	(hl)	/* (overlay.c, RD_IMAGE) */
RD_PLAIN:
	pop	af
	or	a
	ret	z
	ld	a,(7)	/* The page of the BDOS jump. */
	dec	a
	ld	h,a
	ld	l,0
	ld	c,_READ
	jp	5
SYS_END:
__endasm;
