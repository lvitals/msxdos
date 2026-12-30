#include "tools.h"

__asm
	.text
/* FIXDISK - Update an MSX-DOS 1 (or other non-MSX-DOS 2) disk to an */
/* MSX-DOS 2 disk, rebuilding the boot sector disk parameters and */
/* optionally (/S, /B) writing a complete boot sector with a volume id, */
/* which enables undeletion. The files on the disk are preserved. */

/* This is a port of the original MSX-DOS 2 FIXDISK program by ASCII */
/* Corporation (which lived in source/command/fixdisk in older revisions of */
/* this repository), adapted to the msxdos 3 tools convention (one */
/* self-contained source file with both message languages, Kanji mode */
/* probed once at startup). All the heavy lifting is done by the kernel */
/* through the special choices of the _FORMAT function: */

/* - Default:  choice FEh = rebuild the disk parameters ONLY; the rest */
/* of the boot sector is preserved. No volume id is */
/* written, so the default run does NOT enable undeletion: */
/* use /S or /B for that. (Verified against the kernel */
/* code and real runs, 2026-08-21; this mimics the */
/* original tool, whose own documentation overpromised.) */
/* - /S:       choice FFh = write a full MSX-DOS 2 boot sector: the */
/* MSX-DOS 2 boot code plus the VOL_ID block with a */
/* volume id (this enables undeletion). */
/* - /B (new): choice FDh = write a standard (non MSX-specific) boot */
/* sector: an extended block with a volume id (this also */
/* enables undeletion), preserving the disk parameters and */
/* anything past the extended block. Since FDh requires */
/* the disk to already have valid FAT12/FAT16 boot */
/* parameters, a genuine MSX-DOS 1 disk (which reports */
/* "Not a DOS disk") is handled by doing an FEh call first */
/* and then retrying FDh. This choice exists in msxdos 3 */
/* only. */

/* The drive letter is mandatory (deliberate change from the original */
/* program, which operated on the current drive by default; same */
/* convention as CHKDSK). */

/* The program works only when one of the following is true (checked in */
/* CHECK_TARGET): */

/* - The operating system is a plain MSX-DOS 2 (the original program's */
/* scope; the drive must accept the _FORMAT "choice string" probe, */
/* as in the original program). */
/* - The operating system is msxdos and the target drive is mapped to */
/* an MSX-DOS driver (same probe). */
/* - The operating system is msxdos 3 or later and the target drive is */
/* mapped to a device flagged as a floppy disk drive by its msxdos */
/* driver (or to a ghost drive, whose main drive is always such a */
/* device). */
/* - The operating system is msxdos 3 or later and a file (a disk */
/* image) is mounted in the target drive. As on floppy disk drives */
/* of msxdos drivers, the kernel accepts the FEh and FFh choices */
/* (default and /S) only on FAT12 disks that already have valid disk */
/* parameters ("Not a DOS disk" otherwise), which are preserved as */
/* they are: msxdos drivers can't provide disk parameters for a */
/* media ID. FAT16 disks get "Cannot format this drive". /B works */
/* on any FAT12 or FAT16 disk. */

/* On any other drive (hard disk partitions on msxdos devices, the RAM */
/* disk) the operation is refused: those boot sectors are managed by */
/* msxdos and rebuilding them from the media ID would destroy the real */
/* disk parameters. */

/* NOTE: KMODE and FIXDISK deliberately duplicate their startup, drive */
/* gate and message machinery (as CHKDSK and UNDEL do). Sharing the */
/* common routines as linkable modules would be an improvement */
/* opportunity. */

	jp	START

/* ------------------------------------------------------- */

	.db	13
	.ascii	"FIXDISK v1.2 - Rebuild the MSX-DOS 2 disk parameters of a disk"
	.db	13, 10
	.db	13, 10
	.ascii	"Rewrites the boot sector of a disk so that it has valid MSX-DOS 2"
	.db	13, 10
	.ascii	"disk parameters. The /S and /B options write a complete boot sector"
	.db	13, 10
	.ascii	"instead, including a volume id, which enables undeletion. The files"
	.db	13, 10
	.ascii	"on the disk are preserved."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: FIXDISK d: [/S|/B]"
	.db	13, 10
	.db	13, 10
	.ascii	"       /S: write a full MSX-DOS 2 boot sector (boot code + volume id)"
	.db	13, 10
	.ascii	"       /B: write a standard boot sector (requires MSXDOS 3)"
	.db	13, 10
	.db	13, 10
	.ascii	"Works on drives handled by MSX-DOS drivers and, under MSXDOS 3 or"
	.db	13, 10
	.ascii	"later, on floppy disk drives and on drives with a mounted disk image"
	.db	13, 10
	.ascii	"file (FAT12 only, except for /B)."
	.db	13, 10
	.db	0x1A

/* ------------------------------------------------------- */

/* ASCII control characters */

TAB = 0x9
LF = 0xA
CR = 0xD

/* EXTBIO = 0xFFCA: in the headers */
KNJID = 0x11	/* Extended BIOS device number of the Kanji driver */

START:
	call	D2TOP	/* Stack at the top of the TPA (page 3): the */
/* Kanji driver answers EXTBIO calls with */
/* inter-slot calls that switch pages 0-2 */
/* out, so the stack must not live in the */
/* program area. */

	ld	sp,hl
	ld	hl,d2format	/* on a DOS 1 kernel, lib/dos2fmt.c */
	ld	(d2hook),hl

	call	INIT	/* Kanji probe, version check. */

	call	PARSE	/* Decode the command line. */

	call	CHECK_TARGET	/* The OS/drive gate (see above). */

	ld	a,(CHOICE)	/* The /B option needs the FDh */
	cp	0xFD	/* format choice, which exists */
	jr	nz,choice_ok	/* in msxdos 3 only. */
	ld	a,(MSXDOS_VER)
	cp	3
	jr	nc,choice_ok
	ld	a,__NB3_MSG
	call	WR_MSG
	ld	a,3
	jp	EXIT
choice_ok:

	ld	a,__DISK_MSG	/* Print the "Disk in drive X: */
	call	WR_MSG	/* will only be able to boot */
	ld	a,(DRIVE)	/* MSX-DOS" warning (or the */
	add	a,65-1	/* "standard boot sector" variant */
	call	WR_CHAR	/* for /B) and wait for a key */
	ld	a,(CHOICE)	/* press. */
	cp	0xFD
	ld	a,__ONLY_MSG
	jr	nz,prompt_msg_ok
	ld	a,__ONLYB_MSG
prompt_msg_ok:
	call	WR_MSG
	call	WR_CRLF
	ld	a,__PRAK_MSG
	call	WR_MSG
	call	INCH
	call	WR_CRLF

	ld	a,(CHOICE)	/* Do the operation. Any error */
	cp	0xFD	/* code is returned to MSX-DOS, */
	jr	z,do_std_boot	/* which prints the message. */
	call	DO_FORMAT	/* A = choice (FEh or FFh). */
	jp	EXIT

do_std_boot:
	ld	a,0xFD	/* /B: try the "standard boot */
	call	DO_FORMAT	/* sector" choice directly first. */
	or	a
	jp	z,EXIT
	cp	E_NDOS	/* "Not a DOS disk" = no valid */
	jp	nz,EXIT	/* FAT12/16 boot parameters (a */
	ld	a,0xFE	/* genuine MSX-DOS 1 disk): build */
	call	DO_FORMAT	/* the parameters first, then */
	or	a	/* retry the standard boot */
	jp	nz,EXIT	/* sector. */
	ld	a,0xFD
	call	DO_FORMAT
	jp	EXIT

DO_FORMAT:
	push	af	/* A = choice number */
	ld	a,(DRIVE)
	ld	b,a	/* B = drive number */
	pop	af
	ld	c,_FORMAT
	jp	D2CALL

INIT:

/* This routine is called once only when the program starts  up  to  do  any */
/* initialisation which the program requires.  Its functions are as follows: */

/* 1.  Find out whether the Kanji screen mode is active (in which case */
/* all messages will be printed in Japanese). */

/* 2.  Check that the system is MSX-DOS 2 or better, and find out */
/* whether it is msxdos (and which major version) for the */
/* CHECK_TARGET gate. */

	xor	a	/* Ask the Kanji driver (if present) for the */
	ld	d,KNJID	/* current screen mode, via EXTBIO. If there */
	ld	e,0	/* is no Kanji driver A stays 0 (ANK mode). */
	call	CALL_EXTBIO
	ld	(KANJI_FLAG),a	/* Non-zero => print Japanese messages. */

	ld	b,0x5A	/* Find out the MSX-DOS version number, */
	ld	hl,0x1234	/* passing the magic numbers that make */
	ld	de,0xABCD	/* msxdos return its own version number */
	ld	ix,0	/* in IX/IY. */
	ld	c,_DOSVER
	call	D2CALL
	or	a
	jr	nz,WRONG_VER
	ld	a,b	/* Reject MSX-DOS kernel versions */
	cp	2	/* below 2. */
	jr	c,WRONG_VER

	push	ix
	pop	bc	/* B = IXh (1 if msxdos), C = IXl (major) */
	ld	a,b
	dec	a	/* Plain MSX-DOS 2: MSXDOS_VER */
	ret	nz	/* keeps its initial zero. */
	ld	a,c
	ld	(MSXDOS_VER),a	/* msxdos: store the major version. */
	ret

WRONG_VER:
	ld	a,__WVER_MSG	/* Print "Wrong version of MSX-DOS" */
	call	WR_MSG	/* and exit with error code 1 (the */
	ld	a,1	/* message is printed here because */
	jp	EXIT	/* MSX-DOS 1 ignores error codes). */

PARSE:

/* Decodes the command line: FIXDISK d: [/S|/B].  Sets the DRIVE and */
/* CHOICE variables.  The drive letter is mandatory: with no arguments (or */
/* with just a switch) the usage text is displayed and the program exits with */
/* no error. */

	ld	hl,0x81	/* Look at the command line. */
	call	GETCH
	jr	z,SHOW_USAGE	/* No arguments at all. */
	cp	47
	jr	z,SHOW_USAGE	/* A switch without a drive. */

	sub	65	/* The drive letter... */
	jr	c,IPARM_EXIT
	cp	90-65+1
	jr	nc,IPARM_EXIT
	inc	a	/* 1 = A: etc. */
	ld	(DRIVE),a
	inc	hl
	ld	a,(hl)	/* ...must be followed by a colon. */
	cp	58
	jr	nz,IPARM_EXIT
	inc	hl

	call	GETCH	/* Optional switch: /S or /B. */
	ret	z	/* (The default choice is FEh.) */
	cp	47
	jr	nz,IPARM_EXIT
	inc	hl
	ld	a,(hl)
	call	UC0
	cp	83
	jr	nz,parse_not_s
	ld	a,0xFF	/* /S = full MSX-DOS 2 boot sector. */
	jr	parse_choice
parse_not_s:
	cp	66
	jr	nz,IPARM_EXIT
	ld	a,0xFD	/* /B = standard boot sector. */
parse_choice:
	ld	(CHOICE),a
	inc	hl

	call	GETCH	/* Nothing else may follow. */
	ret	z
	ld	a,E_INP	/* "Too many parameters" */
	jp	EXIT

SHOW_USAGE:
	ld	a,__USAG_MSG	/* Print the usage text and exit */
	call	WR_MSG	/* successfully. */
	xor	a
	jp	EXIT

IPARM_EXIT:
	ld	a,E_IPARM	/* "Invalid parameter" */
	jp	EXIT

CHECK_TARGET:

/* Checks that the operation is possible on the drive in the DRIVE */
/* variable, per the rules in the header comment: */

/* - Plain MSX-DOS 2, or msxdos with the drive mapped to an MSX-DOS */
/* driver: the drive must accept the _FORMAT "get choice string" probe */
/* (choice 0), as in the original program. */
/* - msxdos 3 or later with the drive mapped to a msxdos driver: the */
/* device must be flagged as a floppy disk drive (DEV_QUERY */
/* "get device parameters", flags bit 2). Ghost drives are accepted */
/* directly (their main drive is always a floppy disk device). */
/* - msxdos 3 or later with a file mounted in the drive. */

/* Returns only if the drive is acceptable; otherwise the program exits */
/* with an error message or a DOS error code. */

	ld	a,(MSXDOS_VER)
	or	a
	jr	nz,ct_msxdos
ct_probe:
	ld	a,(DRIVE)	/* "Get choice string" probe: an */
	ld	b,a	/* error (e.g. "Can't format this */
	xor	a	/* drive") means the drive does */
	ld	c,_FORMAT	/* not support the operation. */
	call	D2CALL
	or	a
	ret	z
	jp	EXIT	/* Propagate the DOS error code. */

ct_msxdos:
	ld	a,(DRIVE)	/* Ask msxdos about the drive */
	dec	a	/* letter. */
	ld	hl,GDLI_BUF
	ld	c,_GDLI
	call	D2CALL
	or	a
	jp	nz,EXIT	/* e.g. "Invalid drive". */

	ld	a,(GDLI_BUF)	/* Drive status: */
	cp	5	/* 5 = ghost drive, whose main */
	ret	z	/* drive is always a floppy */
/* disk device: acceptable. */
	cp	3	/* 3 = mounted file (a disk */
	jr	nz,ct_not_mounted	/* image): acceptable on msxdos */
	ld	a,(MSXDOS_VER)	/* 3 or later (the kernel */
	cp	3	/* itself refuses the FEh/FFh */
	ret	nc	/* choices on FAT16 disks). */
	jr	ct_unsup
ct_not_mounted:
	cp	1	/* Anything but "assigned to a */
	jr	nz,ct_unsup	/* storage device" (unassigned, */
/* RAM disk): no. */

	ld	a,(GDLI_BUF+3)	/* Relative drive number: FFh for */
	inc	a	/* msxdos drivers, a real number */
	jr	nz,ct_probe	/* for MSX-DOS drivers, which are */
/* acceptable on any msxdos (with */
/* the MSX-DOS 2 probe). */

	ld	a,(MSXDOS_VER)	/* Drives on msxdos drivers are */
	cp	3	/* only acceptable on msxdos 3 */
	jr	c,ct_unsup	/* or later... */

	ld	a,DEVICE_QUERY_GET_PARAMS
	ld	(REG_BUF+1),a	/* ...and only when the device is */
	ld	a,(GDLI_BUF+4)	/* flagged as a floppy disk */
	ld	(REG_BUF+2),a	/* drive. Ask the driver for the */
	ld	hl,DEV_BUF	/* device parameters (the CDRVR */
	ld	(REG_BUF+6),hl	/* register buffer layout is */
/* F,A,C,B,E,D,L,H: A = query */
/* code, C = device index, */
/* HL = parameters buffer). */
	ld	a,(GDLI_BUF+2)	/* Driver segment (FFh = ROM). */
	ld	b,a
	ld	a,(GDLI_BUF+1)	/* Driver slot; bits 6-4 must be */
	or	16	/* 001 (msxdos 3 driver structure */
/* awareness flag). */
	ld	de,DRIVER_DEVICE_QUERY_ENTRY
	ld	hl,REG_BUF
	ld	c,_CDRVR
	call	D2CALL
	or	a
	jr	nz,ct_unsup
	push	ix	/* A := the A returned by the */
	pop	af	/* driver routine. Any result */
	or	a	/* other than OK (including "not */
	jr	nz,ct_unsup	/* implemented", which stands for */
/* default parameters with no */
/* flags) means "not a floppy". */
	ld	a,(DEV_BUF+7)	/* Device flags, bit 2: the device */
	and	4	/* is a floppy disk drive. */
	ret	nz

ct_unsup:
	ld	a,__NSUP1_MSG	/* "This operation is not */
	call	WR_MSG	/* supported on drive X:", */
	ld	a,(DRIVE)	/* exit with error code 2. */
	add	a,65-1
	call	WR_CHAR
	ld	a,__NSUP2_MSG
	call	WR_MSG
	ld	a,2
	jp	EXIT

CALL_EXTBIO:

/* Calls the extended BIOS entry point with D = device, E = function and */
/* A = argument, protecting the alternate and index registers.  Returns the */
/* A output of the call; corrupts F, BC, DE, HL. */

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

	call	EXTBIO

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
	ret

EXIT:
	ld	b,a	/* Terminate with the error code */
	ld	c,_TERM	/* passed in A. */
	call	D2CALL
	rst	0	/* Should never get here! */

/* Command line helper routines (from the original program): */
/* GETCH returns in A the next non-separator character (upper cased), */
/* with HL pointing at it, and Z set if the end of the line was reached. */
/* UC0 upper cases the character in A. */

GCH0:
	inc	hl
GETCH:
	ld	a,(hl)	/* Get character. */
	call	SEP_CHK
	jr	nc,GCH0	/* Skip if a valid separator character. */
	call	UC0
	or	a
	ret	/* Else return with Z if end of line. */

UC0:
	cp	97
	ret	c
	cp	122+1
	ret	nc
	and	+(~ (97-65))&0xFF	/* Make it upper cased. */
	ret

SEP_CHK:
	cp	44	/* Comma is OK. */
	ret	z
	cp	59	/* Semi-colon is OK. */
	ret	z
	cp	61	/* Equals is OK. */
	ret	z
	cp	32	/* Space is OK. */
	ret	z
	cp	TAB	/* Tab is OK. */
	ret	z
	or	a	/* Null (end of line) is OK, nothing else is. */
	scf
	ret

INCH:

/* Waits for a fresh key press (gobbling up any pending one first), with no */
/* echo. */

	ld	c,_CONST	/* See if a key is pressed. */
	call	D2CALL
	or	a
	jr	z,inch_wait
	ld	c,_INNOE	/* Gobble up the pending key */
	call	D2CALL	/* and look again. */
	jr	INCH
inch_wait:
	ld	c,_INNOE	/* Wait for a fresh key press */
	jp	D2CALL	/* (no echo). */

/* Message output (same scheme as CHKDSK/UNDEL): WR_MSG prints the */
/* message whose number is passed in A, from the English or the */
/* Japanese table depending on the Kanji mode detected at startup. */

WR_MSG:
	call	GET_MSG_ADR	/* Find absolute address of text. */
/* Fall through to WR_STRING. */
WR_STRING:
	ld	a,(hl)	/* Loop to write characters */
	or	a	/* from the string until a */
	ret	z	/* zero is reached. */
	inc	hl
	call	WR_CHAR
	jr	WR_STRING

WR_CRLF:
	ld	a,CR	/* Send a CR-LF sequence to */
	call	WR_CHAR	/* the default channel. */
	ld	a,LF

WR_CHAR:
	push	hl
	push	de
	push	bc
	ld	e,a
	ld	c,_CONOUT
	call	D2CALL
	pop	bc
	pop	de
	pop	hl
	ret

GET_MSG_ADR:

/* ENTRY:    A  = message number. */
/* EXIT:     HL = absolute address of text message. */
/* CORRUPTS: A & HL only. */

	push	bc
	ld	b,a	/* Save message number. */
	ld	a,(KANJI_FLAG)	/* Select the table for the */
	or	a	/* language detected at startup. */
	ld	hl,MSG_TABLE
	jr	z,got_msg_table
	ld	hl,JMSG_TABLE
got_msg_table:
	ld	a,b
	or	a	/* If first message then found. */
	jr	z,got_msg_adr

	ld	b,a	/* Message number. */
lop_pass_msg:
	ld	a,(hl)	/* Bypass this message. */
	inc	hl
	or	a	/* Each message is terminated */
	jr	nz,lop_pass_msg	/* by a zero. */
	djnz	lop_pass_msg

got_msg_adr:
	pop	bc
	ret

/* THE TEXT MESSAGES */

/* The Japanese table below MUST define exactly the same number of messages */
/* in exactly the same order as the English one, since messages are identified */
/* by their ordinal position in the table. */

MSG_TABLE:

__WVER_MSG = 0
	.db	CR, LF
	.ascii	"*** Wrong version of MSX-DOS"
	.db	CR, LF, 0
__NSUP1_MSG = 1
	.db	CR, LF
	.ascii	"*** This operation is not supported on drive "
	.db	0
__NSUP2_MSG = 2
	.db	58, CR, LF, 0
__NB3_MSG = 3
	.db	CR, LF
	.ascii	"*** The /B option requires MSXDOS 3 or later"
	.db	CR, LF, 0
__DISK_MSG = 4
	.ascii	"Disk in drive "
	.db	0
__ONLY_MSG = 5
	.ascii	": will only be able to boot MSX-DOS"
	.db	0
__ONLYB_MSG = 6
	.ascii	": will get a standard boot sector"
	.db	0
__PRAK_MSG = 7
	.ascii	"Press any key to continue... "
	.db	0
__USAG_MSG = 8
	.ascii	"Usage: FIXDISK d: [/S|/B]"
	.db	CR, LF, CR, LF
	.ascii	"Rebuilds the MSX-DOS 2 disk parameters of the disk in the given drive."
	.db	CR, LF
	.ascii	"The files on the disk are preserved."
	.db	CR, LF, CR, LF
	.ascii	"/S: write a full MSX-DOS 2 boot sector instead (boot code plus a"
	.db	CR, LF
	.ascii	" volume id, which enables undeletion)"
	.db	CR, LF
	.ascii	"/B: write a standard boot sector instead (also with a volume id;"
	.db	CR, LF
	.ascii	" requires MSXDOS 3 or later)"
	.db	CR, LF, CR, LF
	.ascii	"TYPE FIXDISK.COM for more details"
	.db	CR, LF, 0

/* The Japanese message table.  One entry per MSG of the English table */
/* above, in the same order (the message number is the ordinal position in */
/* the table).  The strings are converted to Shift-JIS at assembly time. */

JMSG_TABLE:

	.db	0xD, 0xA, 42, 42, 42, 32, 77, 83, 88, 45, 68, 79, 83, 130, 204, 131, 111, 129, 91, 131, 87, 131, 135, 131, 147, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183, 0xD, 0xA, 0
	.db	0xD, 0xA, 42, 42, 42, 32, 131, 104, 131, 137, 131, 67, 131, 117, 0
	.db	58, 32, 130, 197, 130, 205, 130, 177, 130, 204, 145, 128, 141, 236, 130, 205, 143, 111, 151, 136, 130, 220, 130, 185, 130, 241, 0xD, 0xA, 0
	.db	0xD, 0xA, 42, 42, 42, 32, 47, 66, 131, 73, 131, 118, 131, 86, 131, 135, 131, 147, 130, 205, 78, 101, 120, 116, 111, 114, 32, 51, 136, 200, 141, 126, 130, 170, 149, 75, 151, 118, 130, 197, 130, 183, 0xD, 0xA, 0
	.db	131, 104, 131, 137, 131, 67, 131, 117, 0
	.db	58, 32, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 205, 77, 83, 88, 45, 68, 79, 83, 130, 181, 130, 169, 151, 167, 130, 191, 143, 227, 130, 176, 130, 233, 130, 177, 130, 198, 130, 170, 143, 111, 151, 136, 130, 200, 130, 173, 130, 200, 130, 232, 130, 220, 130, 183, 0
	.db	58, 32, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 204, 131, 117, 129, 91, 131, 103, 131, 90, 131, 78, 131, 94, 130, 205, 149, 87, 143, 128, 140, 96, 142, 174, 130, 201, 130, 200, 130, 232, 130, 220, 130, 183, 0
	.db	137, 189, 130, 169, 131, 76, 129, 91, 130, 240, 137, 159, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 32, 0
	.db	142, 103, 130, 162, 149, 251, 58, 32, 70, 73, 88, 68, 73, 83, 75, 32, 100, 58, 32, 91, 47, 83, 124, 47, 66, 93, 0xD, 0xA, 0xD, 0xA
	.db	142, 119, 146, 232, 131, 104, 131, 137, 131, 67, 131, 117, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 204, 77, 83, 88, 45, 68, 79, 83, 32, 50, 131, 102, 131, 66, 131, 88, 131, 78, 131, 112, 131, 137, 131, 129, 129, 91, 131, 94, 130, 240, 141, 196, 141, 92, 146, 122, 130, 181, 130, 220, 130, 183, 129, 66, 0xD, 0xA
	.db	131, 102, 131, 66, 131, 88, 131, 78, 143, 227, 130, 204, 131, 116, 131, 64, 131, 67, 131, 139, 130, 205, 149, 219, 145, 182, 130, 179, 130, 234, 130, 220, 130, 183, 0xD, 0xA, 0xD, 0xA
	.db	47, 83, 58, 32, 138, 174, 145, 83, 130, 200, 77, 83, 88, 45, 68, 79, 83, 32, 50, 131, 117, 129, 91, 131, 103, 131, 90, 131, 78, 131, 94, 130, 240, 143, 145, 130, 171, 141, 158, 130, 221, 130, 220, 130, 183, 32, 40, 131, 117, 129, 91, 131, 103, 131, 82, 129, 91, 131, 104, 130, 198, 129, 65, 0xD, 0xA
	.db	32, 32, 32, 32, 131, 116, 131, 64, 131, 67, 131, 139, 130, 204, 149, 156, 138, 136, 130, 240, 137, 194, 148, 92, 130, 201, 130, 183, 130, 233, 131, 123, 131, 138, 131, 133, 129, 91, 131, 128, 73, 68, 41, 0xD, 0xA
	.db	47, 66, 58, 32, 149, 87, 143, 128, 131, 117, 129, 91, 131, 103, 131, 90, 131, 78, 131, 94, 130, 240, 143, 145, 130, 171, 141, 158, 130, 221, 130, 220, 130, 183, 32, 40, 131, 123, 131, 138, 131, 133, 129, 91, 131, 128, 73, 68, 130, 224, 143, 145, 130, 171, 141, 158, 130, 220, 130, 234, 130, 220, 130, 183, 129, 66, 0xD, 0xA
	.db	32, 32, 32, 32, 78, 101, 120, 116, 111, 114, 32, 51, 136, 200, 141, 126, 130, 170, 149, 75, 151, 118, 41, 0xD, 0xA, 0xD, 0xA
	.db	143, 218, 141, 215, 130, 205, 32, 84, 89, 80, 69, 32, 70, 73, 88, 68, 73, 83, 75, 46, 67, 79, 77, 32, 130, 197, 149, 92, 142, 166, 130, 197, 130, 171, 130, 220, 130, 183, 0xD, 0xA, 0

/* THE VARIABLES */

KANJI_FLAG:
	.db	0	/* Non-zero => print Japanese messages */
MSXDOS_VER:
	.db	0	/* 0 => plain MSX-DOS 2, else the msxdos major version */
DRIVE:
	.db	0	/* Target drive (1 = A: etc) */
CHOICE:
	.db	0xFE	/* _FORMAT choice: FEh default, FFh for /S, FDh for /B */

REG_BUF:
	.db	0, 0, 0, 0, 0, 0, 0, 0	/* Register buffer for _CDRVR (F,A,C,B,E,D,L,H) */

GDLI_BUF:
	.ds	64	/* Buffer for _GDLI */
DEV_BUF:
	.ds	12	/* Buffer for the DEV_QUERY device parameters */
__endasm;
