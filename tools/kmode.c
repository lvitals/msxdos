#include "tools.h"

__asm
	.text
/* KMODE - Set the Kanji screen mode, optionally saving it in the boot */
/* sector of a disk so that it is set at boot time. */

/* This is a port of the original MSX-DOS 2 KMODE program by ASCII */
/* Corporation (which lived in source/command/kmode in older revisions of */
/* this repository), adapted to the msxdos 3 tools convention (one */
/* self-contained source file with both message languages, Kanji mode */
/* probed once at startup). */

/* Without /S the program just switches the screen mode through the Kanji */
/* driver extended BIOS (device 11h). This works on any MSX-DOS 2 or */
/* msxdos system and involves no disk access at all. */

/* With /S the boot sector of the target disk is patched (read/modify/ */
/* write of sector 0) so that the boot code sets the screen mode: the */
/* injected code feeds "CALL KANJI" statements to Disk BASIC (see the */
/* boot code comments below). This overwrites whatever boot code the */
/* disk had. The /S option is only allowed when one of the following */
/* is true (checked in CHECK_TARGET): */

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
/* image) is mounted in the target drive. */

/* On any other drive (hard disk partitions on msxdos devices, the RAM */
/* disk) the boot-sector patch is refused: those boot sectors are managed */
/* by msxdos and may live inside partitioned media. */

/* Disks with a standard (non MSX) boot sector are also refused (see */
/* CHECK_STDBOOT): such disks boot MSX-DOS through the kernel without */
/* running any boot sector code, and the patch would downgrade them to */
/* the "DOS 1 disk" boot classification, leaving a disk that can only */
/* boot Disk BASIC. FIXDISK /S converts them to an MSX-DOS 2 boot */
/* sector, which KMODE accepts (and whose classification survives the */
/* patch, so the disk keeps booting MSX-DOS with the mode set). */

/* The boot sector I/O uses _RDABS/_WRABS: although those functions are */
/* deprecated in msxdos, they are the only ones available on plain */
/* MSX-DOS 2, which this tool must support; the sector involved is always */
/* the boot sector (sector 0), so their 16 bit sector number is not a */
/* limitation. */

/* NOTE: KMODE and FIXDISK deliberately duplicate their startup, drive */
/* gate and message machinery (as CHKDSK and UNDEL do). Sharing the */
/* common routines as linkable modules would be an improvement */
/* opportunity. */

	jp	START

/* ------------------------------------------------------- */

	.db	13
	.ascii	"KMODE v1.2 - Set the Kanji screen mode"
	.db	13, 10
	.db	13, 10
	.ascii	"Sets the Kanji screen mode of the computer (requires a Kanji driver,"
	.db	13, 10
	.ascii	"built in Japanese MSX computers), and optionally saves it in the"
	.db	13, 10
	.ascii	"boot sector of a disk so that it is set at boot time."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: KMODE [mode] [/S [d:]]"
	.db	13, 10
	.db	13, 10
	.ascii	"       mode: OFF for the ANK (normal) screen, 0 to 3 for KANJI0 to KANJI3"
	.db	13, 10
	.ascii	"       /S: save the mode in the boot sector of the given drive (default:"
	.db	13, 10
	.ascii	"           the current drive), overwriting its boot code. If the mode is"
	.db	13, 10
	.ascii	"           omitted, the currently active mode is saved."
	.db	13, 10
	.db	13, 10
	.ascii	"/S works on drives handled by MSX-DOS drivers and, under MSXDOS 3 or"
	.db	13, 10
	.ascii	"later, on floppy disk drives and on drives with a mounted disk image"
	.db	13, 10
	.ascii	"file. Disks with a standard (non MSX) boot sector are refused: run"
	.db	13, 10
	.ascii	"FIXDISK /S on them first."
	.db	13, 10
	.db	0x1A

/* ------------------------------------------------------- */

MSX_DOS = 5

/* ASCII control characters */

TAB = 0x9
LF = 0xA
CR = 0xD

/* EXTBIO = 0xFFCA: in the headers */
KNJID = 0x11	/* Extended BIOS device number of the Kanji driver */

START:
	ld	sp,(0x6)	/* Stack at the top of the TPA (page 3), as */
/* in the original program: the Kanji driver */
/* answers EXTBIO calls (and switches screen */
/* modes) with inter-slot calls that switch */
/* pages 0-2 out, so the stack must not live */
/* in the program area. */

	call	INIT	/* Kanji probe, version check. */

	call	PARSE	/* Decode the command line. */

	ld	a,(SFLAG)	/* No /S: just switch the screen */
	or	a	/* mode and exit. */
	jr	nz,DO_SAVE

	call	KNJ_CHK	/* Z (message already printed) if */
	jr	z,mode_set_done	/* there is no Kanji driver: this */
	ld	a,(MODE)	/* is not an error. Otherwise set */
	ld	d,KNJID	/* the screen mode with function 1 */
	ld	e,1	/* of the Kanji driver (A = 0 for */
	call	CALL_EXTBIO	/* ANK, 1...4 for KANJI0...KANJI3). */
mode_set_done:
	xor	a
	jp	EXIT

/* The /S option: patch the boot sector of the target disk. */

DO_SAVE:
	call	CHECK_TARGET	/* The OS/drive gate (see above). */

	ld	de,SECBUF	/* Read the boot sector of the */
	ld	c,_SETDTA	/* target drive into SECBUF. */
	call	MSX_DOS
	ld	c,_RDABS
	call	BOOT_RW
	or	a
	jp	nz,EXIT	/* Give up on any disk error. */

	call	CHECK_STDBOOT	/* Refuse standard boot sectors */
/* (see the routine). */

	ld	a,(MODE_EXP)	/* If no mode was given in the */
	or	a	/* command line then save the */
	jr	nz,save_mode_ok	/* currently active mode, asking */
	xor	a	/* the Kanji driver with function */
	ld	d,KNJID	/* 0 (returns the mode in A; no */
	ld	e,0	/* driver leaves A = 0 = ANK). */
	call	CALL_EXTBIO
	ld	(MODE),a
save_mode_ok:

	ld	a,(MODE)	/* For ANK mode the boot code */
	or	a	/* template is already right (it */
	jr	z,mode_text_ok	/* ends with a "CALL ANK"). */
	cp	0x7F	/* 7Fh = no Kanji driver installed: */
	jr	z,mode_text_ok	/* keep the ANK text too. */
	add	a,48-1	/* For a KANJI mode, overwrite the */
	ld	hl,MODE_PATCH	/* "CALL ANK" tail of the template */
	ld	(hl),a	/* with the mode digit (making */
	inc	hl	/* "CALL KANJIn") followed by an */
	ld	(hl),58	/* ERROR statement (anything that */
	inc	hl	/* causes an error will do, see */
	ld	(hl),TK_ERROR	/* the boot code comments). */
	inc	hl
	ld	(hl),0
mode_text_ok:

	ld	a,__DISK_MSG	/* Print the "Disk in drive X: */
	call	WR_MSG	/* will only be able to boot */
	ld	a,(DRIVE)	/* MSX-DOS 2" warning and wait */
	add	a,65-1	/* for a key press. */
	call	WR_CHAR
	ld	a,__ONLY_MSG
	call	WR_MSG
	call	WR_CRLF
	ld	a,__PRAK_MSG
	call	WR_MSG
	call	INCH
	call	WR_CRLF

	ld	hl,0x1018	/* "JR $+18h": makes the boot entry */
	ld	(SECBUF+0x1E),hl	/* point (offset 1Eh) jump to the */
/* new boot code at offset 30h. */
	ld	hl,BOOTCODE	/* Overwrite the boot code with */
	ld	de,SECBUF+0x30	/* the new one. */
	ld	bc,BOOTLEN
	ldir

	ld	c,_WRABS	/* Write the boot sector back. */
	call	BOOT_RW
	jp	EXIT	/* A = error code (0 if none). */

BOOT_RW:
	ld	a,(DRIVE)	/* L := drive number (0 = A:), */
	dec	a	/* DE := sector 0 (the boot */
	ld	l,a	/* sector), */
	ld	de,0	/* H := one sector. */
	ld	h,1
	jp	MSX_DOS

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
	call	MSX_DOS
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

/* Decodes the command line: KMODE [mode] [/S [d:]] where mode is OFF or a */
/* digit 0...3.  Sets the MODE, MODE_EXP, SFLAG and DRIVE variables.  With no */
/* arguments at all the usage text is displayed and the program exits with no */
/* error (deliberate change from the original program, which returned a */
/* "Missing parameter" error; same convention as CHKDSK and UNDEL). */

	ld	hl,0x81	/* Look at the command line. */
	call	GETCH
	jr	z,SHOW_USAGE	/* No arguments at all. */
	cp	47
	jr	z,parse_switch	/* No mode given: must be "/S ...". */

	cp	79	/* "OFF" = the ANK (normal) */
	jr	nz,parse_digit	/* screen, mode value 0. */
	inc	hl
	ld	a,(hl)
	call	UC0
	cp	70
	jr	nz,IPARM_EXIT
	inc	hl
	ld	a,(hl)
	call	UC0
	cp	70
	jr	nz,IPARM_EXIT
	inc	hl
	xor	a
	jr	got_mode

parse_digit:
	sub	48	/* Digits 0...3 = KANJI0...KANJI3, */
	jr	c,IPARM_EXIT	/* stored as mode values 1...4. */
	cp	3+1
	jr	nc,IPARM_EXIT
	inc	a
	inc	hl
got_mode:
	ld	(MODE),a
	ld	a,1
	ld	(MODE_EXP),a

	call	GETCH	/* After the mode: end of line */
	ret	z	/* or the /S switch. */
	cp	47
	jr	nz,IPARM_EXIT

parse_switch:
	inc	hl	/* Skip the '/'. */
	ld	a,(hl)
	call	UC0
	cp	83	/* 'S' is the only switch. */
	jr	nz,IPARM_EXIT
	inc	hl
	ld	a,1
	ld	(SFLAG),a

	call	GETCH	/* Optional drive letter; the */
	jr	nz,parse_drive	/* default is the current drive. */
	push	hl
	ld	c,_CURDRV
	call	MSX_DOS
	pop	hl
	inc	a	/* 1 = A: etc. */
	ld	(DRIVE),a
	ret

parse_drive:
	sub	65	/* Drive letters A to P, as in */
	jr	c,IDRV_EXIT	/* the original program. */
	cp	80-65+1
	jr	nc,IDRV_EXIT
	inc	a	/* 1 = A: etc. */
	ld	(DRIVE),a
	inc	hl
	ld	a,(hl)	/* Skip an optional colon. */
	cp	58
	jr	nz,parse_tail
	inc	hl
parse_tail:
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

IDRV_EXIT:
	ld	a,E_IDRV	/* "Invalid drive" */
	jp	EXIT

CHECK_TARGET:

/* Checks that the boot sector of the drive in the DRIVE variable may be */
/* patched, per the rules in the header comment: */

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
	call	MSX_DOS
	or	a
	ret	z
	jp	EXIT	/* Propagate the DOS error code. */

ct_msxdos:
	ld	a,(DRIVE)	/* Ask msxdos about the drive */
	dec	a	/* letter. */
	ld	hl,GDLI_BUF
	ld	c,_GDLI
	call	MSX_DOS
	or	a
	jp	nz,EXIT	/* e.g. "Invalid drive". */

	ld	a,(GDLI_BUF)	/* Drive status: */
	cp	5	/* 5 = ghost drive, whose main */
	ret	z	/* drive is always a floppy */
/* disk device: acceptable. */
	cp	3	/* 3 = mounted file (a disk */
	jr	nz,ct_not_mounted	/* image): acceptable on msxdos */
	ld	a,(MSXDOS_VER)	/* 3 or later. */
	cp	3
	ret	nc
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
	call	MSX_DOS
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

CHECK_STDBOOT:

/* Refuses to patch a disk whose boot sector (already read into SECBUF) */
/* is a standard (non MSX) one, using the same classification test as the */
/* msxdos kernel boot process (BSEC_TYPE in the kernel's init code): a */
/* 16-bit total sector count of zero, or the extended boot signature (bits */
/* 3 and 5 of the byte at 26h) together with the "FAT1" filesystem mark at */
/* 36h. Such disks boot MSX-DOS directly through the kernel, without */
/* running any boot sector code; the patch would both be useless and */
/* downgrade them to the "DOS 1 disk" classification (it overwrites the */
/* filesystem mark), leaving a disk that can only boot Disk BASIC. */

/* An MSX-DOS 2 style (VOL_ID) boot sector can never match either test */
/* (its byte at 26h is the dirty flag, 0 or 1), and a disk already patched */
/* by KMODE no longer has the filesystem mark, so re-running KMODE on it */
/* to change the saved mode still works. */

/* Returns only if the disk is acceptable; otherwise the program exits */
/* with an error message and code 4. */

	ld	hl,(SECBUF+0x13)	/* A zero 16-bit total sector count */
	ld	a,h	/* means a huge disk, which always */
	or	l	/* has a standard boot sector. */
	jr	z,cs_standard
	ld	a,(SECBUF+0x26)	/* Extended boot signature */
	and	0x28	/* present? */
	cp	0x28
	ret	nz
	ld	hl,SECBUF+0x36	/* And the "FAT1" filesystem */
	ld	a,(hl)	/* mark too? */
	cp	70
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	65
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	84
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	49
	ret	nz
cs_standard:
	ld	a,__NSTD1_MSG	/* "The disk in drive X: has a */
	call	WR_MSG	/* standard boot sector and would */
	ld	a,(DRIVE)	/* no longer boot": exit with */
	add	a,65-1	/* error code 4. */
	call	WR_CHAR
	ld	a,__NSTD2_MSG
	call	WR_MSG
	ld	a,4
	jp	EXIT

KNJ_CHK:

/* Checks whether the Kanji driver is installed.  Returns NZ if it is; */
/* otherwise prints an explanation (not an error) and returns Z. */

	ld	a,0xFF	/* If there is no Kanji driver the */
	ld	d,KNJID	/* EXTBIO call returns A unchanged */
	ld	e,0	/* (FFh); a driver returns the */
	call	CALL_EXTBIO	/* current mode (0...4) instead. */
	inc	a
	ret	nz	/* NZ => driver present. */
	ld	a,__NODRV_MSG	/* "Kanji driver is not installed, */
	call	WR_MSG	/* use CALL KANJI under BASIC". */
	xor	a	/* Z => no driver. */
	ret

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
	call	MSX_DOS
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
	call	MSX_DOS
	or	a
	jr	z,inch_wait
	ld	c,_INNOE	/* Gobble up the pending key */
	call	MSX_DOS	/* and look again. */
	jr	INCH
inch_wait:
	ld	c,_INNOE	/* Wait for a fresh key press */
	jp	MSX_DOS	/* (no echo). */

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
	call	MSX_DOS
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

/* The boot code written to the target disk by the /S option */
/* (from the original program). */

/* This is a boot code of 'Nihongo' MSX-DOS,  which is overwritten to the */
/* current MSX-DOS boot code when /S option was specified.   This boot code has */
/* number of dirty tricks to fake out MSX disk system and disk BASIC.  First it */
/* attempts to install Kanji driver by feeding a 'CALL KANJI' statement to disk */
/* BASIC.  If desired screen mode is 'ANK', this is followed by a 'CALL ANK' to */
/* restore the screen mode to normal.  There  must  always  be  a  'CALL KANJI' */
/* because Kanji driver's work RAM space is not allocated until 'CALL KANJI' is */
/* invoked.  After the boot it is VERY difficult or memory wasting to  allocate */
/* working space below HIMEM.  So it is here even for 'ANK' mode. */

/* If 'CALL' statements ever gets error (i.e. Kanji driver does not exist */
/* or so) the boot code get control over again through H.ERRO hook and, setting */
/* DOSFLG to non-zero value to avoid 'Illegal function call' on MSX-DOS1, feeds */
/* 'CALL SYSTEM' to start up false reboot sequence.  However, anyway, an 'error */
/* statement' next to it gets error to start over the same sequence.  Otherwise */
/* nobody will restore the H.ERRO hook. */

/* there is nothing to do with the booting of MSX-DOS 2.  It starts up by */
/* itself without the help of boot code.  However, if 'MSXDOS2.SYS' file is not */
/* found or the media is booted on a MSX-DOS 1 system, the boot code is entered */
/* again to load 'MSXDOS.SYS' file.  In that case, because there are none spare */
/* for loading code,  disk BASIC is jumped to, setting DOSFLG to zero to reject */
/* later 'CALL SYSTEM' on MSX-DOS 1.  MSX-DOS 2 doesn't care the DOSFLG. */

TK_CALL = 0xCA	/* BASIC token of CALL */
TK_ERROR = 0xA6	/* BASIC token of ERROR */

/* CALBAS = 0x159: in the headers */
/* NEWSTT = 0x4601: in the headers */
BASIC = 0x4022	/* Disk BASIC entry in the DiskROM */

DOSFLG = 0xF346	/* Zero => Disk BASIC, non-zero => MSX-DOS */
STKTOP = 0xF674
HERRO = 0xFFB1	/* H.ERRO hook */

/* The code is copied to offset 30h of the boot sector, and boot */
/* sectors are loaded and run at 0C000h. */

BOOTCODE:
	.phase 0xC030

	ccf
	sbc	a,a
	ld	(DOSFLG),a	/* May get control under DOS1 */
	jp	nc,BASIC	/* If I was called to boot MSXDOS.SYS */

	ld	hl,HERRO	/* Hook H.ERRO with a jump to */
	ld	(hl),0xC3	/* BOOT_ERR ("JP" opcode). */
	inc	hl
	ld	(hl),+(BOOT_ERR)&0xFF
	inc	hl
	ld	(hl),+(BOOT_ERR)>>8

	ld	hl,BOOT_TEXT
	jr	BOOT_GO

BOOT_ERR:
	ld	a,0xC9	/* Restore the H.ERRO hook */
	ld	(HERRO),a	/* ("RET" opcode). */
	ld	hl,BOOT_SYSTEM

BOOT_GO:
	ld	sp,(STKTOP)
	ld	ix,NEWSTT
	jp	CALBAS

BOOT_TEXT:
	.db	58, TK_CALL
	.ascii	"KANJI"

	.dephase	/* Define MODE_PATCH at its address within this */
MODE_PATCH:	/* program, so that the code of the /S option */
/* can patch the template before copying it. */
	.phase 0xC030+MODE_PATCH-BOOTCODE

	.db	58, TK_CALL
	.ascii	"ANK"
	.db	58, TK_ERROR, 0
/* overlaid with <mode digit>,":",TK_ERROR,0 for a KANJI screen mode. */

BOOT_SYSTEM:
	.db	58, TK_CALL
	.ascii	"SYSTEM"
	.db	0

	.dephase

BOOTLEN = .-BOOTCODE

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
__NODRV_MSG = 3
	.db	CR, LF
	.ascii	"*** Kanji driver is not installed"
	.db	CR, LF
	.ascii	"*** use "
	.db	0x22
	.ascii	"CALL KANJI"
	.db	0x22
	.ascii	" under BASIC."
	.db	CR, LF, 0
__DISK_MSG = 4
	.ascii	"Disk in drive "
	.db	0
__ONLY_MSG = 5
	.ascii	": will only be able to boot MSX-DOS 2"
	.db	0
__PRAK_MSG = 6
	.ascii	"Press any key to continue... "
	.db	0
__USAG_MSG = 7
	.ascii	"Usage: KMODE [mode] [/S [d:]]"
	.db	CR, LF, CR, LF
	.ascii	"mode: OFF for the ANK (normal) screen, 0 to 3 for KANJI0 to KANJI3"
	.db	CR, LF, CR, LF
	.ascii	"/S: save the mode in the boot sector of the given drive (default: the"
	.db	CR, LF
	.ascii	" current drive), so that it is set at boot time. If the mode is"
	.db	CR, LF
	.ascii	" omitted, the currently active mode is saved."
	.db	CR, LF, CR, LF
	.ascii	"TYPE KMODE.COM for more details"
	.db	CR, LF, 0
__NSTD1_MSG = 8
	.db	CR, LF
	.ascii	"*** The disk in drive "
	.db	0
__NSTD2_MSG = 9
	.ascii	": has a standard boot sector and would"
	.db	CR, LF
	.ascii	"*** no longer boot. Run FIXDISK /S on it first."
	.db	CR, LF, 0

/* The Japanese message table.  One entry per MSG of the English table */
/* above, in the same order (the message number is the ordinal position in */
/* the table).  The strings are converted to Shift-JIS at assembly time. */

JMSG_TABLE:

	.db	0xD, 0xA, 42, 42, 42, 32, 77, 83, 88, 45, 68, 79, 83, 130, 204, 131, 111, 129, 91, 131, 87, 131, 135, 131, 147, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183, 0xD, 0xA, 0
	.db	0xD, 0xA, 42, 42, 42, 32, 131, 104, 131, 137, 131, 67, 131, 117, 0
	.db	58, 32, 130, 197, 130, 205, 130, 177, 130, 204, 145, 128, 141, 236, 130, 205, 143, 111, 151, 136, 130, 220, 130, 185, 130, 241, 0xD, 0xA, 0
	.db	0xD, 0xA, 42, 42, 42, 32, 138, 191, 142, 154, 131, 104, 131, 137, 131, 67, 131, 111, 130, 170, 145, 103, 130, 221, 141, 158, 130, 220, 130, 234, 130, 196, 130, 162, 130, 220, 130, 185, 130, 241, 0xD, 0xA, 42, 42, 42, 32, 66, 65, 83, 73, 67, 130, 197, 32, 67, 65, 76, 76, 32, 75, 65, 78, 74, 73, 32, 130, 240, 142, 192, 141, 115, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 0xD, 0xA, 0
	.db	131, 104, 131, 137, 131, 67, 131, 117, 32, 0
	.db	58, 32, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 205, 147, 250, 150, 123, 140, 234, 32, 77, 83, 88, 45, 68, 79, 83, 50, 32, 130, 181, 130, 169, 151, 167, 130, 191, 143, 227, 130, 176, 130, 231, 130, 234, 130, 200, 130, 173, 130, 200, 130, 232, 130, 220, 130, 183, 0
	.db	137, 189, 130, 169, 131, 76, 129, 91, 130, 240, 137, 159, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 32, 0
	.db	142, 103, 130, 162, 149, 251, 58, 32, 75, 77, 79, 68, 69, 32, 91, 131, 130, 129, 91, 131, 104, 93, 32, 91, 47, 83, 32, 91, 100, 58, 93, 93, 0xD, 0xA, 0xD, 0xA
	.db	131, 130, 129, 91, 131, 104, 58, 32, 79, 70, 70, 130, 205, 65, 78, 75, 40, 146, 202, 143, 237, 41, 137, 230, 150, 202, 129, 65, 48, 130, 169, 130, 231, 51, 130, 205, 75, 65, 78, 74, 73, 48, 130, 169, 130, 231, 75, 65, 78, 74, 73, 51, 0xD, 0xA, 0xD, 0xA
	.db	47, 83, 58, 32, 131, 102, 131, 66, 131, 88, 131, 78, 130, 204, 131, 117, 129, 91, 131, 103, 131, 90, 131, 78, 131, 94, 130, 201, 131, 130, 129, 91, 131, 104, 130, 240, 149, 219, 145, 182, 130, 181, 129, 65, 139, 78, 147, 174, 142, 158, 130, 201, 144, 221, 146, 232, 130, 179, 130, 234, 130, 233, 0xD, 0xA
	.db	32, 32, 32, 32, 130, 230, 130, 164, 130, 201, 130, 181, 130, 220, 130, 183, 32, 40, 131, 104, 131, 137, 131, 67, 131, 117, 143, 200, 151, 170, 142, 158, 130, 205, 131, 74, 131, 140, 131, 147, 131, 103, 131, 104, 131, 137, 131, 67, 131, 117, 41, 129, 66, 0xD, 0xA
	.db	32, 32, 32, 32, 131, 130, 129, 91, 131, 104, 130, 240, 143, 200, 151, 170, 130, 183, 130, 233, 130, 198, 140, 187, 141, 221, 130, 204, 131, 130, 129, 91, 131, 104, 130, 170, 149, 219, 145, 182, 130, 179, 130, 234, 130, 220, 130, 183, 0xD, 0xA, 0xD, 0xA
	.db	143, 218, 141, 215, 130, 205, 32, 84, 89, 80, 69, 32, 75, 77, 79, 68, 69, 46, 67, 79, 77, 32, 130, 197, 149, 92, 142, 166, 130, 197, 130, 171, 130, 220, 130, 183, 0xD, 0xA, 0
	.db	0xD, 0xA, 42, 42, 42, 32, 131, 104, 131, 137, 131, 67, 131, 117, 0
	.db	58, 32, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 205, 149, 87, 143, 128, 131, 117, 129, 91, 131, 103, 131, 90, 131, 78, 131, 94, 130, 200, 130, 204, 130, 197, 129, 65, 149, 207, 141, 88, 130, 183, 130, 233, 130, 198, 139, 78, 147, 174, 0xD, 0xA
	.db	42, 42, 42, 32, 130, 197, 130, 171, 130, 200, 130, 173, 130, 200, 130, 232, 130, 220, 130, 183, 129, 66, 144, 230, 130, 201, 32, 70, 73, 88, 68, 73, 83, 75, 32, 47, 83, 32, 130, 240, 142, 192, 141, 115, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 0xD, 0xA, 0

/* THE VARIABLES */

KANJI_FLAG:
	.db	0	/* Non-zero => print Japanese messages */
MSXDOS_VER:
	.db	0	/* 0 => plain MSX-DOS 2, else the msxdos major version */
DRIVE:
	.db	0	/* Target drive for /S (1 = A: etc) */
MODE:
	.db	0	/* Screen mode (0 = ANK, 1...4 = KANJI0...KANJI3) */
MODE_EXP:
	.db	0	/* Non-zero => the mode was given in the command line */
SFLAG:
	.db	0	/* Non-zero => the /S option was given */

REG_BUF:
	.db	0, 0, 0, 0, 0, 0, 0, 0	/* Register buffer for _CDRVR (F,A,C,B,E,D,L,H) */

GDLI_BUF:
	.ds	64	/* Buffer for _GDLI */
DEV_BUF:
	.ds	12	/* Buffer for the DEV_QUERY device parameters */

SECBUF:
	.ds	512	/* Buffer for the boot sector */
__endasm;
