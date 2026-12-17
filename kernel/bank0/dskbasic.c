#include "kernel.h"

__asm
	.globl	D__BASIC, STATEMENT, BASDEV_CHK, HK_SYSTEM, HK_CFORMAT
	.globl	HK_CHDIR, HK_MKDIR, HK_RMDIR, HK_RAMDISK, FDISK, HK_FDISK
	.globl	HK_MAPDRV, HK_MAPDRVL, HK_GETPTR, HK_NOFOR, HK_NULOPN, HK_INDSKC
	.globl	HK_BAKUPT, HK_FILOU1, HK_NTFL0, HK_BINSAV, HK_BINLOD, BSAVE
	.globl	BLOAD, HK_DSKI_, HK_DSKO_, DAC2LONG, HK_DGET, HK_FIELD
	.globl	HK_RSET, HK_LSET, HK_MKI_, HK_MKS_, HK_MKD_, HK_CVI
	.globl	HK_CVS, HK_CVD, HK_EOF, HK_FILES, HK_KILL, HK_NAME
	.globl	HK_LOF, HK_LOC, HK_DSKF, HK_DKCOPY, BDOSE, DBERR
	.globl	DBABORT, GETERR, HK_PARDEV, HK_NODEV, HK_ERRPRT, SHELL_CALL, SHELL_END
	.text
start:
/* Conditional assembly switches */

OFF = 0
ON = ~ OFF

/* Revision history: */
/* 89/05/08	Fix to LOC function, version 2.01 */
/* (returned byte offset instead of record number). */

/* To make version BEFORE above fixes are applied, define label */
/* "VERyymmdd" where yy/mm/dd is the date of fix. */

DEBUG = OFF	/* check for internal error */

/* Disk BASIC version */

/* MACRO */

/* MSX-DOS file attributes */

/* ATM_RO = 1: in the headers */
/* ATM_HID = 2: in the headers */
/* ATM_SYS = 4: in the headers */
/* ATM_VOL = 8: in the headers */
/* ATM_DIR = 16: in the headers */

/* External variables of disk system */

/* External routines of disk system */

/* MSX specific constants */

MD_SQI = 1	/* input only */
MD_SQO = 2	/* output only */
MD_FIL = 4	/* file */
MD_APP = 8	/* append */
MD_BIN = 0x80	/* binary save/load */

/* Usage of FCB (for BASIC) */

/* (PTRFIL) ->	open mode		1 byte */
/* file handle		1 byte */
/* record size		1 byte */
/* back up character	1 byte */
/* drive number		1 byte */
/* internal use		1 byte */
/* pointer to buffer	1 byte */
/* flag			1 byte */
/* pseudo head position	1 byte */
/* BUFFER			256 bytes */

FL_BPS = 6	/* byte position in buffer */
FL_FLG = 7
FL_BUF = 9

EXPSTK = 8	/* additional stack depth for expanded slot */

D_LEN = 0x92	/* token for 'LEN' */
D_TO = 0xD9	/* token for 'TO' */
EQULTK = 0xEF	/* token for '=' */

/* MSX BASIC error codes */

ERRSN = 2	/* 'syntax error' */
ERRFC = 5	/* 'illegal function call' */
ERROM = 7	/* 'out of memory' */
ERRTM = 13	/* 'type mismatch' */
ERRST = 16	/* 'formula too complex' */
/* Predefined file errors. */
ERRFOV = 50	/* 'field overflow' */
ERRIER = 51	/* 'internal error' */
ERRIFN = 52	/* 'bad file number' */
ERRFNF = 53	/* 'file not found' */
ERRFAO = 54	/* 'file already open' */
ERRRPE = 55	/* 'input past end' */
ERRBFN = 56	/* 'bad file name' */
ERRFNO = 59	/* 'file not open' */
/* Start of error codes unique to us. */
DERFST = 60

LDIRMV = 0x59
LDIRVM = 0x5C
ERAFNK = 0xCC	/* erase function key display */
TOTEXT = 0xD2	/* force screen to text mode */
PHYDIO = 0x144	/* physical disk I/O */

DECSUB = 0x268C	/* DAC = DAC - ARG */
DECADD = 0x269A	/* DAC = DAC + ARG */
DECDIV = 0x289F	/* DAC = DAC / ARG */
VMOVE = 0x2EF3
VMOVFM = 0x2F08
VMOVMF = 0x2F10
MAKINT = 0x2F99
CONDS = 0x3042	/* force single precision to double */
VINT = 0x30CF
FMULT = 0x325C	/* DAC = DAC * [CBED] */
INTXT = 0x3FD2

ERROR = 0x406F	/* 'xxxx error' */
READYR = 0x409B	/* Warm start of BASIC */
LINKER = 0x4253	/* fix text links */
FLTLIN = 0x46FF	/* JP INEG2 */
INTID2 = 0x4756
FINPRT = 0x4AFF	/* finish up with printing */
FRMEQL = 0x4C5F
DOCNVF = 0x517A
GETIN2 = 0x520F
GTBYTC = 0x521B
CONINT = 0x521F
FOUT = 0x537B	/* where 'JP FOUT' is! */
SCCPTR = 0x54F7
GETYPR = 0x5597
STRINI = 0x6627
GETSPA = 0x668E
FINBCK = 0x6825
NAMSCN = 0x6A0E
RGETPTR = 0x6A6D	/* get file pointer */
RNULOPN = 0x6AFA	/* open a file */
CLSFIL = 0x6B24	/* close a file */
CLSALL = 0x6C1C	/* close all open files */
NOSKCR = 0x6E41	/* trailing procedure for BACKUP */
RBSAVE = 0x6E92	/* BSAVE routine in ROM */
RBLOAD = 0x6EC6	/* BLOAD routine in ROM */
ADRGET = 0x6F0B
CRDONZ = 0x7323	/* force cursor to the top of line */
CRDO = 0x7328	/* finish up with a line */

RETURN = 0xF38B	/* where a 'RET' instruction is stored */
/* LINLEN = 0xF3B0: in the headers */
LPTPOS = 0xF415	/* printer head position (0 based) */
PRTFLG = 0xF416	/* printer flag */
TTYPOS = 0xF661	/* cursor x position (0 based) */
STKTOP = 0xF674
TXTTAB = 0xF676
TEMPPT = 0xF678
DSCTMP = 0xF698
DSCPTR = 0xF699
FRETOP = 0xF69B
VARTAB = 0xF6C2
STREND = 0xF6C6
FACLO = 0xF7F8
ARG = 0xF847
MAXFIL = 0xF85F
FILTAB = 0xF860
NULBUF = 0xF862
PTRFIL = 0xF864
FILNAM = 0xF866
RUNFLG = FILNAM
SAVEND = 0xF87D
RUNBNF = 0xFCBE
SAVENT = 0xFCBF

/* temporary work area */

TEMP = BUF+10

FIB = TEMP	/* 64 bytes */
FIB_DST = FIB+64	/* 64 bytes (for COPY) */
SRC_HANDLE = FIB_DST+64	/* for COPY */
DST_HANDLE = SRC_HANDLE+1	/* for COPY */
SRC_DATE = DST_HANDLE+1	/* for COPY */
SAVE = TEMP	/* temp for FLTINT */
MSGTMP = TEMP	/* temp for ERRPRT */
TEMPA = TEMP	/* temp for FIELD */
TEMPB = TEMPA+2	/* temp for FIELD */
CMDTMP = TEMP	/* temp for BINLOD/SYSTEM */
DSKTMP = TEMP	/* 32 bytes temp for DSKI$/DSKO$ */

/* MACRO's */

D__BASIC:

NULSTR:
	.dw	0	/* Null string (SETHOOKS is in bank 1 now) */

STATEMENT:
	ei	/* make sure interrupts are enabled */

	ld	a,(MFLAGS)	/* A kernel loaded into RAM has no */
	bit	NODRV,a	/* driver bank. */
	jr	nz,STATEMENT_NODRV
	ld	a,DV_BANK	/* Call statement handler in disk driver first */
	ld	ix,DRIVER_BASSTAT_ENTRY
	call	CALBNK
	ret	nc
STATEMENT_NODRV:

	ld	a,(0xFFA7)	/* get hook at PHYDIO */
	cp	0xC9	/* hook set? */
	scf	/* assume not */
	ret	z	/* good assumption, disk system is disabled */
	push	hl	/* save text pointer */
	call	GSLOT1	/* get my slot address */
	call	IS_MASTER	/* am I the master? */
	jr	nz,ABORT	/* no, I am not allowed to proceed */

	pop	hl	/* Try RAM-loaded drivers (master only) */
	ex	af,af
	ld	a,4
	ld	ix,COEM_RAM
	call	CALBNK
	ret	nc
	call	FIND_CMD	/* Search the CALL commands table (bank 1, */
	ret	c	/* vector in bank.inc): DE = handler address */

/* Check high byte of address for bank dispatch (before CHRGOT, */
/* so the Z flag from CHRGOT is preserved for bank 0 handlers). */

/* D=C1h: bank 6 */
/* D=41h: bank 4 */
/* Other: direct call in bank 0 */

	ld	a,d
	cp	0xC1
	jr	z,JPDE_B6
	cp	0x41
	jr	z,JPDE_B4
	call	CHRGOT
	call	JPDE	/* Direct bank 0 call */
	and	a
	ret
JPDE:
	push	de
	ret
JPDE_B4:
	push	de
	pop	ix
	ld	a,4
	jr	JPDE_CALB
JPDE_B6:
	res	7,d
	push	de
	pop	ix
	ld	a,6
JPDE_CALB:
	call	CALBNK
	and	a
	ret

/* Here when not a disk command */

ABORT:
	pop	hl	/* restore text pointer */
	scf
	ret	/* command not in this cartridge */

/* BASDEV check: route BASIC extension device to ROM driver only (slave) */
/* or ROM driver + RAM drivers (master). */

BASDEV_CHK:
	push	af
	push	hl
	call	GSLOT1	/* A = my slot address */
	call	IS_MASTER
	pop	hl
	ld	ix,CBAS_DRV	/* Default: Slave (ROM driver only) */
	jr	nz,BASDEV_GO
	ld	ix,CBAS_ALL	/* Master: ROM driver + RAM drivers */
BASDEV_GO:
	pop	af
	ex	af,af
	ld	a,4
	jp	CALBNK

/* Z when slot A is MASTER_SLOT, whose tag (bit 6, a kernel loaded into
 * RAM) no slot address has.  Corrupts HL. */
IS_MASTER:
	push	bc
	ld	b,a
	ld	a,(MASTER_SLOT)
	and	0xBF
	cp	b
	ld	a,b
	pop	bc
	ret

/* _SYSTEM[("<command_string>")] */

SYSTEM:
HK_SYSTEM:	/* For the CALL commands table in bank 1 */
	ld	de,CMDTMP	/* assume end of statement */
	call	nz,GET_CMD	/* not so: the command */
	ret	nz	/* something follows, error */
	xor	a	/* make ASCIZ */
	ld	(de),a
SYSTEM_CMD:	/* _FDISK comes here with its command */

/* If the given command is of type "X:", first change to the drive */

	ld	a,(CMDTMP+2)
	or	a
	jr	nz,DO_SYSTEM
	ld	a,(CMDTMP+1)
	cp	58
	jr	nz,DO_SYSTEM
	ld	a,(CMDTMP)

	and	0xDF	/* force upper */
	sub	65	/* make it zero based */
/* 0 -> A: */
/* 1 -> B: */
/* 7 -> H: */
	cp	7+1
	jp	nc,JDERBDN	/* bad drive name */
	inc	a
	call	VAL_DRV	/* validate the drive */
	dec	a	/* make it zero based (A=0,B=1,etc.) */
	ld	e,a
	ld	c,_SELDSK
	call	BDOS

	xor	a
	ld	(CMDTMP),a

DO_SYSTEM:
	ld	hl,CH_COUNT	/* After a CALL of the shell, IO.SYS */
	ld	a,(hl)	/* does not say "Starting MSX-DOS" */
	call	SHELL_END	/* (CH_COUNT bit 2: sys/reloc.c). */
	rrca
	jr	nc,DO_SYSTEM_GO
	ld	a,SHELL_BACK
	ld	(CH_COUNT),a
DO_SYSTEM_GO:
	ld	ix,CLSALL	/* close all files */
	call	DO_CALBAS
	call	TOTEXT	/* force screen to text mode */
	call	ERAFNK	/* erase function key display */
	ld	a,(CH_COUNT)	/* A clear screen for the shell, as for */
	cp	SHELL_BACK	/* BASIC; after a CALL of the shell, */
	jr	z,DO_SYSTEM_KEEP	/* the screen as it is. */
	ld	a,12
	rst	0x18
DO_SYSTEM_KEEP:

	ld	hl,CMDTMP
	jp	REBOOT	/* re-boot the MSXDOS */

/* A CALL statement of the shell (the CALL command of COMMAND.COM, or */
/* INSTALL.COM's CALL FDISK; init.c, NOT_BLANK): BASIC goes back to DOS */
/* after it, as CALL SYSTEM does, at the "Ok" that follows it, also when */
/* it fails, through H.READ. CH_COUNT: bit 0, the statement runs; bit 1, */
/* H.READ is ours (only when nothing else has it); SHELL_BACK (no bits */
/* 0 and 1, and a value that RAM is not likely to hold at power on, when */
/* IO.SYS reads it before anything sets it), for IO.SYS: the system */
/* starts again after such a statement. SHELL_END takes them all */
/* away, on every way back to DOS and at every entry to BASIC, so that */
/* BASIC never finds them later (which would send it back to DOS). */

H_READ = 0xFF07
SHELL_BACK = 0x5C	/* also in sys/reloc.c */

SHELL_CALL:
	ld	a,1
	ld	(CH_COUNT),a
	ld	a,(H_READ)
	cp	0xC9
	ret	nz
	ld	hl,H_READ
	ld	(hl),0xF7	/* RST 30H */
	inc	hl
	ld	a,(MASTER_SLOT)
	ld	(hl),a
	inc	hl
	ld	de,HK_READ
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),0xC9
	ld	hl,CH_COUNT
	set	1,(hl)
	ret

SHELL_END:
	ld	hl,CH_COUNT
	bit	1,(hl)
	ld	(hl),0
	ret	z
	ld	hl,H_READ
	ld	b,5
SHELL_END_RET:
	ld	(hl),0xC9
	inc	hl
	djnz	SHELL_END_RET
	ret

HK_READ:
	ld	a,(CH_COUNT)
	rrca
	ret	nc
	ld	a,(CSRX)	/* The line of an error message ends */
	dec	a	/* before DOS goes on. */
	jr	z,HK_READ_SYS
	ld	a,13
	rst	0x18
	ld	a,10
	rst	0x18
HK_READ_SYS:
	xor	a	/* CALL SYSTEM with no command */
	ld	(CMDTMP),a
	jp	DO_SYSTEM

/* The ("<command_string>") of _SYSTEM and _FDISK, from the text pointer */
/* HL, to CMDTMP; DE after it.  Z if the statement ends there. */

GET_CMD:
	call	SYNCHR
	.db	40
	ld	de,CMDTMP
	call	GET_STR
	call	SYNCHR
	.db	41
	ret

/* A string expression from the text pointer HL to DE, DE after it */

GET_STR:
	push	de
	ld	ix,FRMEVL	/* evaluate string */
	call	DO_CALBAS
	ex	(sp),hl	/* save text pointer */
	push	hl
	ld	ix,FRESTR	/* get the string */
	call	DO_CALBAS
	ld	c,(hl)	/* get length of string */
	inc	hl
	ld	a,(hl)	/* get pointer to string */
	inc	hl
	ld	h,(hl)
	ld	l,a
	pop	de	/* where command string be copied */
	inc	c	/* null string given? */
	dec	c
	jr	z,CMD_END	/* yes */
	ld	b,0
	ldir
CMD_END:
	pop	hl	/* restore text pointer */
	jp	CHRGOT

/* _FORMAT */

FORMAT:
HK_CFORMAT:	/* For the CALL commands table in bank 1 */
	ret	nz
	push	hl	/* save text pointer */
	call	HOKFMT
	pop	hl	/* restore text pointer */
	ret

/* _CHDRV("<new drive>") or _CHDRV(<new drive number>) */

/* example: */
/* _CHDRV("H:") or _CHDRV(8) */

VAL_DRV:
	push	af
	ld	c,_LOGIN	/* get login vector into [HL] */
	call	BDOS
	pop	af
	push	af
FIND_DRV:
	srl	h	/* move "drive exists" bit into carry */
	rr	l
	dec	a
	jr	nz,FIND_DRV
	jp	nc,JDERBDN	/* bad drive name */
	pop	af
	ret

/* _CHDIR("<new directory>") */

CHDIR:
HK_CHDIR:	/* For the CALL commands table in bank 1 */
	call	CHK_CALL_NAMSCN
	call	SYNCHR
	.db	41
	push	hl	/* save text pointer */
	ld	c,_CHDIR	/* change directory */
	call	PATH_BDOSE
	pop	hl	/* restore text pointer */
	ret

/* _MKDIR("<new directory>") */

MKDIR:
HK_MKDIR:	/* For the CALL commands table in bank 1 */
	call	CHK_CALL_NAMSCN
	call	SYNCHR
	.db	41
	push	hl	/* save text pointer */
	ld	b,ATM_DIR
	ld	c,_CREATE	/* create new directory */
	call	PATH_BDOSE
	call	DOS_FLUSH
	pop	hl	/* restore text pointer */
	ret

/* _RMDIR("<directory>") */

RMDIR:
HK_RMDIR:	/* For the CALL commands table in bank 1 */
	call	CHK_CALL_NAMSCN
	call	SYNCHR
	.db	41
	ret	nz	/* no, let NEWSTT generate 'syntax error' */
	push	hl	/* save text pointer */
	ld	b,ATM_DIR
	call	SRCFST_DO
	xor	a	/* clear carry to indicate nothing deleted */
	push	af
RMDIR_LOOP:
	ld	a,(FIB+14)	/* get attribute of a found file */
	and	ATM_DIR	/* is it directory? */
	jr	z,RMDIR_NOT_DIR	/* no */
	ld	de,FIB	/* delete it */
	ld	c,_DELETE
	call	BDOSE
	pop	af	/* indicate something deleted */
	scf
	push	af
RMDIR_NOT_DIR:
	call	SRCNXT	/* search for next file/directory */
	jr	nc,RMDIR_LOOP
	pop	af	/* anything deleted? */
	ld	a,E_NODIR	/* assume nothing deleted */
	jp	nc,DOS_ERROR	/* good assumption */
	call	DOS_FLUSH
	pop	hl	/* restore text pointer */
	ret

/* _RAMDISK([<new_size>][,<numeric_variable>]) */

RAMDISK:
HK_RAMDISK:	/* For the CALL commands table in bank 1 */
	call	SYNCHR
	.db	40
	cp	44	/* <new_size> specified? */
	ld	a,0xFF	/* assume not */
	jr	z,HAVE_SIZE	/* good assumption, inquire ramdisk */
	ld	ix,GETIN2	/* get new size (0..32767) */
	call	DO_CALBAS
	inc	d	/* negative value? */
	dec	d
	jp	m,JFCERR	/* yes, error */
	ld	b,4
DIV16_LOOP:
	srl	d	/* divide by 16, rounding up to next 16 */
	rr	e
	jr	nc,NO_ROUNDUP
	inc	de
NO_ROUNDUP:
	djnz	DIV16_LOOP
	ld	a,e
	inc	d	/* greater than a byte? */
	dec	d
	jr	nz,SET_0FEH	/* yes, set maximum */
	cp	0xFF
	jr	nz,HAVE_SIZE	/* within proper range, pass it to BDOS */
SET_0FEH:
	ld	a,0xFE	/* set to maximum */
HAVE_SIZE:
	push	af	/* save requested size (or 0ffh) */
	ld	a,(hl)	/* should return a value? */
	cp	44
	ld	de,0	/* assume not */
	jr	nz,RETURN_NOSIZE
/* good assumption */
	call	CHRGET	/* skip ',' */
	ld	ix,PTRGET
	call	DO_CALBAS
RETURN_NOSIZE:
	pop	bc	/* restore specified size (or 0ffh) in B */
	call	SYNCHR
	.db	41
	ret	nz	/* no */
	ld	a,(VALTYP)	/* numeric variable? */
	cp	3
	jp	z,JTMERR	/* no, error */
	push	hl	/* save text pointer */
	push	de	/* save pointer to variable */
	push	af	/* save type of variable */
	ld	c,_RAMD
	call	BDOSE
	ld	l,b
	ld	h,0
	add	hl,hl	/* multiply by 16 */
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	(DAC+2),hl
	pop	af	/* restore type of variable */
	ld	(VALTYP),a
	pop	de	/* restore pointer to variable */
	ld	a,e	/* return variable specified? */
	or	d
	call	nz,SET_NUMBER	/* yes, set it */
	pop	hl	/* restore text pointer */
	ret

/* Return value to variable specified */

SET_NUMBER:
	push	de	/* save pointer to variable */
	ld	hl,VALTYP	/* get variable type */
	ld	a,(hl)
	ld	c,a
	ld	(hl),2	/* set integer type */
	ld	hl,DAC+2	/* assume integer */
	cp	2	/* is it integer ? */
	jr	z,NUMINT
	cp	4	/* is it single real ? */
	jr	z,NUMFLT
	cp	8	/* is it double real ? */
	jp	nz,JTMERR	/* no it was string. an error occurred */
NUMFLT:
	push	bc
	ld	ix,DOCNVF
	call	DO_CALBAS
	pop	bc	/* set amount to transfer */
	ld	hl,DAC	/* transfer value to variable */
NUMINT:
	ld	b,0
	pop	de	/* restore pointer to variable */
	ldir	/* store to variable */
	ret

/* _FDISK[("<command_string>"[,<slot>,<segment>,<device>])]: with a */
/* command, FDISK is followed by what _SYSTEM does with it; with a device */
/* (of a driver), FDISK shows that one, and ends when it is left. */
/* INSTALL.COM runs FDISK and comes back so. FDISK gets in HL the request, */
/* CMDTMP as it is then: slot, segment, device (0: none), the command. */

FDISK_CMDLEN = 64

FDISK:
HK_FDISK:	/* For the CALL commands table in bank 1 */
	ld	de,CMDTMP+3	/* assume no command */
	ld	a,0	/* (Z: the end of the statement) */
	ld	(de),a
	ld	(CMDTMP+2),a	/* and no device */
	jr	z,FDISK_GO
	call	SYNCHR
	.db	40
	call	GET_STR
	xor	a
	ld	(de),a
	ld	a,(hl)
	cp	44
	jr	nz,FDISK_CLOSE
	ld	de,CMDTMP	/* the device */
	ld	b,3
FDISK_DEVICE:
	push	bc
	push	de
	call	SYNCHR
	.db	44
	ld	ix,GETBYT
	call	DO_CALBAS
	pop	de
	ld	(de),a
	inc	de
	pop	bc
	djnz	FDISK_DEVICE
FDISK_CLOSE:
	call	SYNCHR
	.db	41
	ret	nz	/* something follows, error */
FDISK_GO:
	push	hl

	call	CHK_FDISK	/* Z if there's no BASIC program, else the */
	jr	z,DO_FDISK_OK	/* warning was printed (bank 1) */
	pop	hl
	ei
	scf	/* Tell DO_FDISK (DOS 1 mode) to not do NEW */
	ret

DO_FDISK_OK:
	ld	hl,-FDISK_CMDLEN	/* The command on the stack while FDISK */
	add	hl,sp	/* runs: the DOS calls may use CMDTMP */
	ld	sp,hl
	ex	de,hl
	ld	hl,CMDTMP
	ld	bc,FDISK_CMDLEN
	ldir
	ld	hl,0	/* HL: the request */
	add	hl,sp
	ld	a,5
	ld	ix,KJUMP
	call	CALBNK
	ld	hl,3	/* the command back, to CMDTMP */
	add	hl,sp
	ld	de,CMDTMP
	ld	bc,FDISK_CMDLEN-3
	ldir
	ld	sp,hl
	dec	de	/* cut a longer one */
	xor	a
	ld	(de),a
	pop	hl
	ld	a,(CMDTMP)
	or	a
	jp	nz,SYSTEM_CMD

	ld	a,(MAIN_BANK)
	or	a
	ret	nz

	ld	hl,NEWTXT
	ld	de,0x9000
	ld	bc,3
	ldir
	ld	hl,0x9000
	ld	ix,NEWSTT
	jp	DO_CALBAS

NEWTXT:
	.db	0x3A, 0x94, 0	/* ":NEW" */

/* _MAPDRV(L) */

MAPDRV:
HK_MAPDRV:	/* For the CALL commands table in bank 1 */
	xor	a
	jr	MAPDRV_DO
MAPDRVL:
HK_MAPDRVL:	/* For the CALL commands table in bank 1 */
	ld	a,1

MAPDRV_DO:
	ex	af,af
	ld	ix,CMAPDRV
	jr	CALB4

CALB4:
	ld	a,4
	jp	CALBNK

/* Checks if file specified by PATHNAM is opened elsewhere */
/* and generate a 'file already open' error is so. */
/* PATHNAM must be unambiguous. */

CHKOPN:
	push	hl	/* save environments */
	push	de
	push	bc
	xor	a	/* say FIB is not yet valid */
	ld	(FIB),a
	ld	hl,(FILTAB)
	ld	a,(MAXFIL)	/* initialize loop counter */
CKOPNL:
	push	af	/* save loop counter */
	ld	e,(hl)	/* get FCB for BASIC */
	inc	hl
	ld	d,(hl)
	inc	hl
	push	hl
	ex	de,hl
	ld	a,(hl)
	and	a	/* open? */
	jr	z,CKOPN2	/* no */
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	cp	8+1	/* disk? */
	jr	nc,CKOPN2	/* no */
	ld	a,(FIB)	/* if FIB valid? */
	and	a
	jr	nz,FIB_VALID	/* yes */
	push	hl
	ld	de,(PATHNAM)
	ld	b,ATM_HID+ATM_SYS
	ld	ix,FIB	/* search for files/hidden files/system files */
	ld	c,_FFIRST
	call	BDOS_NOFIL
	pop	hl
	jr	c,CKOPN3	/* no file, can't be same then */
FIB_VALID:
	dec	hl
	dec	hl
	dec	hl
	ld	b,(hl)	/* get handle */
	ld	de,FIB
	ld	c,_HTEST
	call	BDOSE
	ld	a,b	/* are they identical? */
	and	a
	jp	nz,JDERFAO	/* yes */
CKOPN2:
	pop	hl	/* restore pointer to BASIC's FCB */
	pop	af	/* restore MAXFIL */
	dec	a	/* more to check? */
	jp	p,CKOPNL	/* yes */
	jp	PBDHRT	/* file not opened elsewhere */

CKOPN3:
	pop	hl
	pop	hl
	jp	PBDHRT

/* Search for the first occurence of file/directory specified by PATHNAM. */

/* Entry:  A = attribute to search for */

/* If not found, generate an error. */
/* If found */
/* if PATHNAM is unambiguous and found item is a directory, */
/* the content of a directory is searched for. */
/* if PATHNAM is ambiguous or found item is a file, */
/* its FIB is returned. */
/* C returns the logical drive number of PATHNAM. */

SRCFST_DIR:
	push	af	/* save attribute */
	ld	b,0
	ld	c,_PARSE
	call	PATH_BDOSE
	pop	af	/* restore attribute */
	push	bc	/* save parse flags and logical drive number */
	push	de	/* save pointer to termination character */
	push	hl	/* save pointer to last item */
	push	af	/* save attribute */
	ld	b,a
	call	SRCFST_DO
	pop	af	/* restore attribute */
	pop	hl	/* restore pointer to last item */
	pop	de	/* restore pointer to termination character */
	pop	bc	/* restore parse flags and logical drive number */
	bit	5,b	/* is PATHNAM ambiguous? */
	ret	nz	/* ambiguous */
	ld	d,a	/* save attribute */
	ld	a,(FIB+14)	/* where the file attribute is stored */
	and	ATM_DIR	/* directory? */
	ret	z	/* no */
	ld	a,l	/* any 'last item' specified */
	cp	e
	ret	z	/* no, path name ends with '\' */
	push	bc	/* save drive number */
	ld	b,d	/* set attribute */
	ld	de,FIB	/* do the first search on the same FIB */
	push	de
	pop	ix
	ld	hl,NULSTR	/* pass file name portion in HL (null string) */
	ld	c,_FFIRST
	call	BDOSE
	pop	bc	/* restore drive number */
	ret

/* Search for the first occurrence of file specified by PATHNAM. */
/* If not found, generate an error. */
/* If found, FIB will be set up correctly. */

SRCFST:
	ld	b,0	/* search for normal files only */
SRCFST_DO:
	ld	c,_FFIRST
	jp	FIB_PATH_BDOSE

/* Search for the next occurrence of file/directory specified by FIB */
/* If found, return with carry flag reset. */
/* If not found, return with carry flag set. */

SRCNXT:
	ld	ix,FIB
	ld	c,_FNEXT
BDOS_NOFIL:
	call	BDOS
	ret	z	/* no error, return with carry reset */
	cp	E_NOFIL	/* file not found? */
	scf	/* assume so */
	ret	z	/* good assumption, return with carry set */
	jp	DOS_ERROR

/* utility macro to swap stack contents */

/* Many thanks to Sam Furukawa */

SWAP_ROUTINE:
	ei	/* make sure interrupt is enabled */
	push	hl	/* save environments */
	push	de
	push	bc
	push	af
	ld	a,(MASTER_SLOT)
	add	a,a
	ld	hl,16
	jr	nc,NOEXP1
	ld	l,16+EXPSTK
NOEXP1:
	add	hl,sp
	push	ix
	pop	bc	/* get new return address in [BC] */
	ld	(hl),c	/* substitute return address */
	inc	hl
	ld	(hl),b
	ld	hl,10
	add	hl,sp
	ex	de,hl
	jr	SWAPGO

SWPCNT:
	push	iy
	pop	bc	/* get item count in [B] */
SWPLOP:
	ld	c,(hl)	/* swap items */
	ld	a,(de)
	ld	(hl),a
	ld	a,c
	ld	(de),a
	inc	hl
	inc	de
	djnz	SWPLOP
SWAPGO:
	ld	a,(MASTER_SLOT)
	add	a,a
	ld	hl,18	/* assume not expanded */
	jr	nc,NOEXP2	/* good assumption */
	ld	l,18+EXPSTK	/* add extra offset for secondary slot */
NOEXP2:
	add	hl,sp
	ld	a,e
	sub	l
	ld	a,d
	sbc	a,h
	jr	c,SWPCNT
POPALL:
	pop	af	/* restore environments */
PBDHRT:
	pop	bc
	pop	de
	pop	hl
	ret

/* stack contents */

/* address of the caller of GETPTR */
/* PTRFIL */
/* return address into GETPTR */
/* XXX */
/* XXX */
/* (SP) ->	XXX */

GETPTR:
HK_GETPTR:
	ld	ix,RETURN
	ld	iy,2*256*1
	call	SWAP_ROUTINE
	pop	hl	/* restore PTRFIL */
	ld	a,(hl)	/* see if it's open and reset carry to */
	and	a	/* indicate not special device */
	ret

/* get specified file size */

NOFOR:
HK_NOFOR:
	ei
	ld	bc,256	/* set up default record size */
	ld	(RECSIZE),bc
	call	CHRGOT
	ld	a,e	/* re-get file number */
	ret	z	/* end of statement */
	push	af	/* save file number */
	push	hl	/* save text pointer */
	ld	a,(MASTER_SLOT)
	add	a,a
	ld	hl,12
	jr	nc,NOFORP	/* slot not expanded */
	ld	l,12+EXPSTK
NOFORP:
	add	hl,sp
	ld	a,(hl)	/* get open mode */
	cp	MD_FIL	/* random mode? */
	jp	nz,JSNERR	/* no */
	inc	hl
	ld	a,(hl)
	cp	8+1	/* disk? */
	jp	nc,JSNERR	/* no */
	pop	hl	/* restore text pointer */
	call	SYNCHR
	.db	0xFF
	call	SYNCHR
	.db	D_LEN
	call	SYNCHR
	.db	EQULTK
	ld	ix,INTID2	/* get integer in [DE] */
	call	DO_CALBAS
	dec	de	/* between 1..256? */
	inc	d
	dec	d
	jp	nz,JFCERR	/* no, illegal record size */
	inc	de
	ld	(RECSIZE),de
	pop	af	/* restore file number */
	ret

/* open possible disk file */

/* [D]  = drive number */
/* [E]  = open mode */
/* [HL] = file pointer */

/* stack contents */

/* address of the caller of NULOPN */
/* text pointer */
/* file # */
/* return address into NULOPN */
/* XXX */
/* XXX */
/* (SP) ->	XXX */

NULOPN:
HK_NULOPN:
	ei
	ret	nc	/* not disk */
	ld	ix,RETURN
	ld	iy,2*256*2
	call	SWAP_ROUTINE
	call	CHKOPN	/* make sure not open */
	ld	(PTRFIL),hl	/* set up PTRFIL */
	inc	hl
	inc	hl
#ifndef VER890508
	xor	a
	ld	(hl),a	/* set default logical record length (=1) */
	inc	hl
#else
	inc	hl
	xor	a
#endif
	ld	(hl),a	/* say no character being backed-up */
	inc	hl
	ld	(hl),d	/* set drive # */
	inc	hl
	inc	hl	/* point to FL.BPS */
	ld	(hl),a	/* say nothing in buffer */
	ld	a,e	/* get open mode */
	push	af	/* save this */
	and	MD_BIN+MD_SQO	/* binary save or sequential output? */
	jr	z,NOT_CREATE	/* no, try other modes */

/* create a new file for read/write */

CRFILE:
	xor	a	/* mode is read/write */
	ld	b,a	/* file attribute is normal */
	ld	c,_CREATE	/* create file handle */
	call	PATH_BDOSE
OPEN_OK:
	pop	af	/* restore open mode */
	ld	hl,(PTRFIL)
	ld	(hl),a	/* set open mode */
	inc	hl
	ld	(hl),b	/* set file handle */
OPNEND:
	pop	af	/* restore file # */
	pop	hl	/* restore text pointer */
	ret

NOT_CREATE:
	ld	a,e	/* get open mode */
	cp	MD_FIL	/* random? */
	jr	nz,NOT_RANDOM

/* opening a ramdon access file */

	ld	hl,(PTRFIL)	/* point to record size field */
	inc	hl
	inc	hl
	ld	a,(RECSIZE)	/* recsize is 1..256 */
	dec	a	/* make it 0..255 */
	ld	(hl),a
	ld	de,(PATHNAM)	/* see if file exists */
	xor	a
	ld	c,_OPEN
	call	BDOS_NOFIL
	jr	c,CRFILE	/* no file, create it */
	jr	OPEN_OK	/* it exists */

NOT_RANDOM:
	cp	MD_SQI
	jr	nz,OPEN_APPEND

/* opening a file for sequential input */

	xor	a
	ld	c,_OPEN
	call	PATH_BDOSE
	ld	hl,FLBMEM	/* opened by BSAVE? */
	xor	a
	cp	(hl)
	ld	(hl),a	/* clear this since seen */
	jr	nz,OPEN_OK	/* yes */

/* pre-fetch first byte of a file to determine if it is binary */
/* (SAVEd BASIC text) or not. */

	pop	af	/* a = MD.SQI */
	ld	hl,(PTRFIL)	/* set these because INPDSK needs them */
	ld	(hl),a
	inc	hl
	ld	(hl),b	/* set file handle */
	dec	hl
	ex	de,hl
	ld	hl,FL_BPS
	add	hl,de
	ld	(hl),0xFF
	push	hl
	ex	de,hl
	call	INPDSK
	pop	hl
	dec	hl
	dec	hl
	dec	hl
	ld	(hl),a	/* back up this character */
	inc	a	/* looks like binary saved BASIC text? */
	jr	nz,NOT_BINARY	/* no */
	inc	hl	/* point to fl.flg */
	inc	hl
	inc	hl
	inc	hl
	ld	(hl),MD_BIN
NOT_BINARY:
	pop	af	/* restore file # */
	pop	hl	/* restore text pointer */
	ret

/* opening a file for append */

OPEN_APPEND:
	xor	a
	ld	c,_OPEN
	call	PATH_BDOSE
	pop	af	/* discard open mode */
	ld	hl,(PTRFIL)	/* set these because INPDSK needs them */
	ld	(hl),MD_SQI
	inc	hl
	ld	(hl),b	/* set file handle */
	dec	hl
	ex	de,hl	/* DE = PTRFIL */
	ld	hl,FL_BPS
	add	hl,de
	ld	(hl),0xFF	/* say input buffer empty */
	ex	de,hl	/* HL = PTRFIL */
	ld	bc,0	/* DE:BC is a character counter */
	ld	e,c
	ld	d,b
CALC_CHARS:
	push	hl	/* save PTRFIL */
	push	de	/* save character count */
	push	bc
	call	INPDSK	/* read from file */
	pop	bc	/* restore character count */
	pop	de
	pop	hl
	jr	c,HAS_COUNT	/* EOF reached, DE:BC has a character count */
	inc	bc	/* bump character count */
	ld	a,c
	or	b
	jr	nz,CALC_CHARS	/* no carry */
	inc	de	/* propagate carry */
	jr	CALC_CHARS

HAS_COUNT:
	push	bc	/* save lower word of count */
	ld	(hl),MD_SQO	/* fake sequential output from now */
	inc	hl
	ld	b,(hl)	/* get file handle */
	inc	hl	/* point to FL.BPS */
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	xor	a
	ld	(hl),a	/* fake buffer empty */
	pop	hl	/* move lower word of count to [HL] */
	ld	c,_SEEK
	call	BDOS
	pop	af	/* restore file # */
	pop	hl	/* restore text pointer */
	ret

INDSKC:
HK_INDSKC:
	ld	ix,RETURN
	ld	iy,2*256*3
	call	SWAP_ROUTINE
	call	INPDSK
	jp	PBDHRT	/* restore environments and return */

/* get a character from disk */

/* [HL] = PTRFIL */

/* Carry means EOF detected */

INPDSK:
	push	hl	/* save PTRFIL */
	ld	a,(hl)	/* get open mode */
	cp	MD_SQI	/* sequential input? */
	jp	nz,JDERBFM	/* no, bad mode */
	ld	e,l	/* move PTRFIL to [DE] */
	ld	d,h
	inc	hl	/* point to back up character area */
	inc	hl
	inc	hl
	ld	a,(hl)	/* get possible backed up character */
	and	a	/* anything backed up? */
	jr	nz,RETBAK	/* yes */
	inc	hl	/* point to byte position */
	inc	hl
	inc	hl
	inc	(hl)
	ld	a,(hl)	/* anything buffered? */
	inc	hl	/* make [HL] point to the start of buffer */
	inc	hl
	inc	hl
	jr	nz,INDBUF	/* yes, simply get from there */

/* Buffer is empty, read from a file */

	push	hl	/* save pointer to start of buffer */
	ex	de,hl	/* move PTRFIL to HL */
/* move buffer pointer to DE */
	inc	hl
	ld	b,(hl)	/* get file handle */
	ld	hl,256	/* read 256 records (256 bytes) */
	ld	c,_READ
	call	BDOS
	jr	z,INPDSK_OK	/* no errors reported */
	cp	E_EOF	/* already at or beyond EOF? */
	jp	nz,DOS_ERROR	/* no */
	pop	hl	/* restore pointer to buffer */
	ld	(hl),0x1A
	jr	INDBUF_1

INPDSK_OK:
	ld	c,l	/* copy number of records actually read */
	ld	b,h
	dec	h
	ld	a,l	/* got all 256 bytes? */
	or	h
	pop	hl	/* restore pointer to start of buffer */
	jr	z,INDBUF	/* yes */

/* Move buffer content to the end of buffer, to cope with partial */
/* reads from devices. */

	push	hl
	ld	e,l	/* DE = buffer+255 (end of buffer) */
	ld	d,h
	inc	d
	dec	de
	add	hl,bc	/* HL = pointer to last byte read */
	ld	a,c
	dec	hl
	lddr	/* move it up */
	dec	hl	/* point to offset into buffer */
	dec	hl
	neg
	ld	(hl),a
	pop	hl
INDBUF:
	ld	c,a	/* get offset into buffer */
	ld	b,0
	add	hl,bc	/* make target address */
INDBUF_1:
	ld	a,(hl)	/* get from buffer */
RETBAK:
	sub	0x1A	/* set carry only if 1AH is in [A] */
	sub	1
	ld	a,(hl)	/* re-get character */
	pop	hl	/* restore PTRFIL */
	inc	hl	/* point to backup character area */
	inc	hl
	inc	hl
	ld	(hl),0	/* say nothing is backed up */
	ret	nc	/* not EOF */
	ld	(hl),a	/* we reached EOF, return only EOF from */
	ret	/* now on */

BAKUPT:
HK_BAKUPT:
	ei
	push	hl
	ld	a,(MASTER_SLOT)
	add	a,a	/* in expanded slot? */
	ld	hl,8	/* assume not */
	jr	nc,BAKPRM	/* good assumption */
	ld	l,8+EXPSTK
BAKPRM:
	add	hl,sp	/* point to where the return address of */
/* hook is stored */
	ld	(hl),+(NOSKCR)&0xFF
	inc	hl
	ld	(hl),+(NOSKCR)>>8
	pop	hl
	inc	hl	/* point to back up character area */
	inc	hl
	inc	hl
	ld	(hl),c	/* store back up character */
	ret

FILOU1:
HK_FILOU1:
	ld	ix,RETURN
	ld	iy,2*256*4
	call	SWAP_ROUTINE
	ld	a,(hl)	/* get open mode */
	cp	MD_SQO	/* sequential output? */
	jp	nz,JDERBFM	/* no, error */
	pop	af	/* restore character to output */
	push	af	/* re-save it */
	call	OUTDSK
	jp	POPALL	/* restore environments and return */

NTFL0:
HK_NTFL0:
	ld	ix,RETURN
	ld	iy,2*256*2
	call	SWAP_ROUTINE
	pop	hl	/* restore PTRFIL */
	ld	a,(hl)	/* get open mode */
	sub	MD_SQO	/* sequential output? */
	jr	nz,CLOSEF	/* no */
	push	hl
	ld	hl,FLBMEM
	cp	(hl)	/* memory image file? */
	ld	(hl),a	/* clear this since seen */
	pop	hl
	jr	nz,CLOSEF	/* yes, no need for ^Z */
	ld	(hl),MD_FIL	/* fake random I/O in case close failed */
	ld	a,0x1A	/* end of file character */
	call	OUTDSK
	call	nz,FLUSH	/* not yet flushed, flush now */
CLOSEF:
	xor	a
	cp	(hl)	/* affect zero flag (zero if not open) */
	ld	(hl),a	/* close it now */
	push	af
	inc	hl
	ld	b,(hl)	/* get file handle */
	ld	de,FL_FLG-1
	add	hl,de
	ld	(hl),a	/* clear FL.FLG */
	ld	l,a	/* clear PTRFIL */
	ld	h,a
	ld	(PTRFIL),hl
	ld	c,_CLOSE
	call	BDOSE
	pop	af	/* get back zero flag (zero if not open) */
	pop	hl	/* restore possible text pointer */
	ret

/* output a character to file */

/* returns NZ if buffer not yet flushed by this call */
/* Z if buffer flushed */

OUTDSK:
	push	hl	/* save address of FCB */
	ld	bc,FL_BPS
	add	hl,bc
	ld	c,(hl)	/* get position in buffer */
	inc	(hl)	/* advance it, set zero flag if full */
	inc	hl
	inc	hl
	inc	hl	/* point to the start of buffer */
	add	hl,bc
	ld	(hl),a	/* store in buffer */
	pop	hl	/* restore address of FCB */
	ret	nz	/* buffer not yet full */

/* flush the target file */

/* [HL] = address of the FCB (for BASIC) */

FLUSH:
	push	hl
	inc	hl	/* get file handle */
	ld	b,(hl)
	ld	de,FL_BPS-1
	add	hl,de
	ld	a,(hl)	/* get the length to write */
	inc	hl	/* point to the FL.BUF field */
	inc	hl
	inc	hl
	ex	de,hl	/* de = pointer to target */
	dec	a	/* load length to write (0 => 256) */
	ld	l,a
	ld	h,0
	inc	hl
	ld	c,_WRITE
	call	BDOSE
	pop	hl	/* restore address of FCB */
	ret	/* return with zero flag set */

BINSAV:
HK_BINSAV:
	call	REMHOK
	push	hl	/* save text pointer */
	ld	ix,SCCPTR	/* get rid of pointers */
	call	DO_CALBAS
	ld	a,0xFF	/* ID byte for BASIC text file */
	call	PUT1BYTE
	ld	de,(TXTTAB)	/* set transfer address to the top */
	ld	hl,(VARTAB)
	and	a	/* clear carry */
	sbc	hl,de	/* get length of program */
	call	BLKWRT_0
	ld	(NLONLY),a	/* clear NLONLY */
	pop	hl	/* restore text pointer */
	ld	ix,CLSFIL
	jp	DO_CALBAS	/* close file #0 */

BINLOD:
HK_BINLOD:
	ld	ix,0x739A
	ld	iy,2*256*1
	call	SWAP_ROUTINE
	pop	af	/* restore MERGE flag */
	jp	z,JDERBFM	/* cannot merge binary */
	ld	ix,CLSALL	/* close all files unless ',R' */
	call	DO_CALBAS
	ld	hl,-199	/* calculate maximum length we can load */
	add	hl,sp	/* hl = sp-199 */
	ld	de,(TXTTAB)
	sbc	hl,de	/* hl = sp-199-(txttab) */
	jp	c,JOMERR	/* apparantly, no room */
	push	hl	/* save maximum length */
	call	GET_HANDLE_0	/* load file handle for file #0 */
	push	bc	/* save file handle */
	xor	a	/* seek to 2nd byte */
	ld	de,0
	ld	hl,1
	ld	c,_SEEK
	call	BDOSE
	pop	bc	/* restore file handle */
	ld	de,(TXTTAB)	/* set destination */
	pop	hl	/* restore maximum length */
	push	hl	/* save maximum length */
	ld	c,_READ
	call	BDOSE
	pop	de	/* restore maximum length */
	push	hl
	and	a
	sbc	hl,de
	pop	hl
	jp	nc,JOMERR	/* same with maximum or greater */
	ld	de,(TXTTAB)
	add	hl,de
	ld	(VARTAB),hl	/* Set end of program */
	ld	ix,LINKER
	call	DO_CALBAS	/* Fix links */
	ld	a,(RUNFLG)	/* should run? */
	and	a
	ret	nz	/* yes, leave it to the ROM program */
	ld	(NLONLY),a
	ld	hl,CLRCMD
	ld	de,CMDTMP
	ld	bc,5
	push	de
	ldir
	pop	hl
	ld	ix,NEWSTT
	jp	DO_CALBAS

CLRCMD:
	.db	58, 0x92, 0, 0, 0	/* clear statement */

/* BSAVE <file_name>,<start_address>,<end_address> */
/* [,<execution_address>|S] */

BSAVE:
	push	de	/* save drive number */
	call	CHK_ADRGET	/* get start address */
	ld	(SAVENT),de	/* default entry point */
	push	de	/* save start address */
	call	CHK_ADRGET	/* get end address */
	ld	(SAVEND),de
	ex	(sp),hl	/* save text pointer, get start address */
	ex	de,hl
	rst	0x20
	jp	c,JFCERR	/* end is less than start */
	ex	de,hl
	ex	(sp),hl	/* save start address, get text pointer */
	call	CHRGOT
	scf	/* assume end of statement */
	jr	z,BSAV0	/* good assumption */
	call	SYNCHR
	.db	44
	cp	83	/* screen save? */
	jr	nz,NOT_SCRSAV	/* no */
	call	CHRGET	/* skip 'S' */
	and	a	/* clear carry to indicate screen save */
	jr	BSAV0

NOT_SCRSAV:
	call	CALLADRGET
	ld	(SAVENT),de	/* execution address */
	scf	/* say not screen save */
BSAV0:
	pop	bc	/* BC = start */
	jr	nc,SCRSAV	/* screen save */
	inc	b	/* first 32K specified? */
	dec	b
	jp	p,JFCERR	/* yes */
SCRSAV:
	pop	de	/* D  = drive number */
	push	hl	/* save text pointer */
	push	bc	/* save start address */
	push	af	/* save screen flag */
	xor	a	/* open file 0 for output */
	ld	e,MD_SQO	/* will get 'syntax error' if not end of */
	ld	ix,RNULOPN	/* statement */
	call	DO_CALBAS
	ld	a,0xFE	/* ID byte for memory image file */
	call	PUT1BYTE
	pop	af	/* save screen flag */
	pop	hl	/* get start address */
	push	hl	/* re-save start address */
	push	af	/* re-save screen flag */
	call	PUT1WORD	/* output start address */
	ld	hl,(SAVEND)	/* output end address */
	call	PUT1WORD
	ld	hl,(SAVENT)	/* output execution address */
	call	PUT1WORD
	pop	af	/* restore screen flag */
	pop	bc	/* get start address */
	push	af	/* re-save screen flag */
	ld	hl,(SAVEND)
	and	a
	sbc	hl,bc	/* calculate total length in HL */
	inc	hl
	pop	af	/* restore screen flag */
	jr	nc,SCREEN_SAVE	/* ',S' specified */
	ld	e,c	/* set start address to DE */
	ld	d,b
	call	BLKWRT_0
BSAVE_END:
	ld	a,0xFF
	ld	(FLBMEM),a
	xor	a
	ld	ix,CLSFIL
	call	DO_CALBAS
	jp	JFINPRT	/* restore text pointer and clear PTRFIL */

SCREEN_SAVE:
	call	GETBUF_0	/* set transfer address, get buffer size */
SCR_SAV_LOOP:
	push	hl	/* save buffer size */
	ld	de,(SAVENT)	/* get remaining bytes to transfer */
	rst	0x20
	push	af	/* save carry flag */
	push	bc	/* save buffer address */
	ld	c,l	/* move buffer size to BC */
	ld	b,h
	ld	hl,(SAVEND)	/* load start of VRAM */
	push	hl
	add	hl,bc	/* update source address */
	ld	(SAVEND),hl
	pop	hl
	pop	de	/* **2.00 load start of buffer */
	push	de	/* **2.00 save buffer address */
	call	LDIRMV
	pop	bc	/* **2.00 restore buffer address */
	pop	af	/* restore carry flag */
	jr	nc,SCR_SAV_END	/* the last transfer */
	pop	hl	/* restore buffer size */
	push	hl	/* re-save buffer size */
	push	bc	/* **2.00 save buffer address */
	ld	e,c
	ld	d,b
	call	BLKWRT_0
	pop	bc	/* **2.00 restore buffer address */
	pop	de	/* get buffer size */
	ld	hl,(SAVENT)	/* get remaining bytes to transfer */
	and	a
	sbc	hl,de	/* update remaining bytes to transfer */
	ld	(SAVENT),hl
	ex	de,hl	/* move buffer size to HL */
	jr	SCR_SAV_LOOP

SCR_SAV_END:
	pop	hl	/* discard buffer size */
	ld	hl,(SAVENT)	/* get remaining bytes to transfer */
	ld	e,c
	ld	d,b
	call	BLKWRT_0
	jr	BSAVE_END

/* BLOAD - load memory image from disk */

/* BLOAD <file name>[,<R|S>][,offset] */

BLOAD:
	push	de	/* save drive number */
	xor	a
	ld	(RUNBNF),a	/* clear run flag */
	ld	c,a	/* assume end of statement */
	ld	b,a
	call	CHRGOT	/* end of statement? */
	jr	z,BLOD1	/* yes, no offset, not run */
	call	SYNCHR
	.db	44
	cp	82	/* 'R' option? */
	jr	z,BLOAD_OPTION	/* yes */
	cp	83	/* 'S' option? */
	jr	nz,BLOD0	/* only offset specified */
BLOAD_OPTION:
	ld	(RUNBNF),a	/* set flag for options */
	call	CHRGET	/* skip over option */
	jr	z,BLOD1	/* only 'R' or 'S' specified */
	call	SYNCHR
	.db	44
BLOD0:
	call	CALLADRGET	/* get offset in [DE] */
	ld	b,d
	ld	c,e
BLOD1:
	pop	de	/* [D]=drive, [BC]=offset */
	push	hl	/* save text pointer */
	push	bc	/* save offset */
	ld	a,0xFF	/* say binary image file to prevent */
	ld	(FLBMEM),a	/* pre-loading at NULOPN */
	xor	a	/* open file 0 for input */
	ld	e,MD_SQI	/* will get 'syntax error' if not end of */
	ld	ix,RNULOPN	/* statement */
	call	DO_CALBAS
	call	GET1BYTE	/* grab header byte */
	cp	0xFE
	jp	nz,JDERBFM	/* must be a memory image file */
	pop	bc	/* re-get offset */
	call	GETADR
	push	hl	/* save start */
	call	GETADR
	push	hl	/* save end */
	call	GETADR
	ld	(SAVENT),hl	/* save entry point */
	pop	hl	/* restore end address */
	pop	bc	/* re-get start address */
	and	a
	sbc	hl,bc	/* calculate total length */
	inc	hl
	ld	a,(RUNBNF)
	cp	83	/* 'S' option specified? */
	jr	z,SCREEN_LOAD	/* yes */
	ld	e,c
	ld	d,b
	call	GET_HANDLE_0
	ld	c,_READ
	call	BDOSE
BLOAD_END:
	ld	ix,FINPRT
	call	DO_CALBAS
	pop	hl	/* restore text pointer */
	ret

SCREEN_LOAD:
	call	GETBUF_0	/* set transfer address, get buffer size */
SCR_LOAD_LOOP:
	push	hl	/* save buffer size */
	push	bc	/* **2.00 */
	ld	de,(SAVENT)	/* get remaining bytes to transfer */
	rst	0x20
	push	af	/* save carry flag */
	ld	e,c
	ld	d,b
	call	GET_HANDLE_0
	ld	c,_READ
	call	BDOS
	pop	af
	pop	hl	/* **2.00 */
	pop	bc	/* restore buffer size */
	push	bc	/* re-save buffer size */
	push	hl	/* **2.00 */
	push	af
	ld	hl,(SAVEND)	/* load start of VRAM */
	push	hl
	add	hl,bc	/* update source address */
	ld	(SAVEND),hl
	pop	de	/* restore target address of VRAM */
	pop	af	/* restore carry flag */
	pop	hl	/* **2.00 DMAADD */
	jr	nc,SCR_LOAD_END	/* the last transfer */
	push	hl	/* **2.00 */
	call	LDIRVM
	pop	bc	/* **2.00 */
	pop	de	/* restore buffer size */
	ld	hl,(SAVENT)	/* get remaining bytes to transfer */
	and	a
	sbc	hl,de	/* update remaining bytes to transfer */
	ld	(SAVENT),hl
	ex	de,hl	/* move buffer size to HL */
	jr	SCR_LOAD_LOOP

SCR_LOAD_END:
	pop	bc	/* discard buffer size */
	ld	bc,(SAVENT)	/* get remaining bytes to transfer */
	call	LDIRVM
	xor	a
	ld	(RUNBNF),a
	jr	BLOAD_END	/* fake no option */

GETADR:
	push	bc	/* save offset */
	call	GET1BYTE
	push	af
	call	GET1BYTE
	ld	h,a
	pop	af
	ld	l,a
	pop	bc	/* restore offset */
	add	hl,bc	/* add offset */
	ret

CHK_ADRGET:
	call	SYNCHR
	.db	44

/* CALLADRGET - return 16 bit number in [DE] */

CALLADRGET:
	ld	ix,ADRGET
	jp	DO_CALBAS

PUT1WORD:
	push	hl
	ld	a,l	/* output lower byte */
	call	PUT1BYTE
	pop	af	/* output higher byte */

/* put a byte to a file #0 */

PUT1BYTE:
	ld	c,_WRITE
	.db	0x21	/* 'LD HL,...' instruction (skip next 2 bytes) */

/* get a byte from a file #0 */

GET1BYTE:
	ld	c,_READ
GT1B:
	call	GET_HANDLE_0
	push	af	/* dummy push */
	ld	hl,1
	add	hl,sp
	ex	de,hl
	ld	hl,1
	push	bc	/* save file handle */
	call	BDOSE
	pop	bc	/* restore file handle */
	pop	af	/* get returned value from function call */
	ret

/* write to a file #0 */

BLKWRT_0:
	call	GET_HANDLE_0
	ld	c,_WRITE
	jp	BDOSE

/* get a file handle for file #0 */

GET_HANDLE_0:
	push	hl
	ld	hl,(FILTAB)	/* get FCB for file #0 */
	ld	b,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,b
	inc	hl	/* point to file handle field */
	ld	b,(hl)	/* get it */
	pop	hl
	ret

CHECK_KILLDSKIO:
	ld	a,(MFLAGS)
	and	16	/* KILLD */
	jp	nz,JSNERR
	ret

/* DSKI$(<drive_number>,<sector_number>) */
/* DSKO$ <drive_number>,<sector_number> */

DSKI_:
HK_DSKI_:
	call	CHECK_KILLDSKIO
	call	REMHOK	/* remove hook return */
	call	CHRGET	/* skip over current token */
	call	SYNCHR
	.db	40
	call	GET_PARAM	/* get drive and sector */
	or	a
	jp	nz,GO_ERROR_A
	call	SYNCHR
	.db	41
	push	hl	/* save text pointer */
	ld	hl,INTXT+4	/* return null string */
	ld	(FACLO),hl
	ld	a,3
	ld	(VALTYP),a
	ld	l,_RDDRV
	jr	DSKO_1	/* perform disk input */

DSKO_:
HK_DSKO_:
	call	CHECK_KILLDSKIO
	call	REMHOK	/* remove hook return */
	call	GET_PARAM	/* get drive and sector */
	call	CHRGOT	/* end of statement? */
	ret	nz	/* no */
	push	hl	/* save text pointer */
	ld	l,_WRDRV
DSKO_1:
	push	hl	/* save read/write function number */
	push	de	/* save logical sector number */
	push	bc	/* save logical drive number (i.e., 0 = default) */

/* Ask DOS to validate disk */

	ld	de,DSKTMP	/* temp for new DPB */
	ld	l,c	/* move drive number to [L] */
	ld	c,_DPARM	/* validate possible new media */
	call	BDOSE

/* Set transfer address, and read/write */

	ld	de,(D_DIRBUF)
	ld	c,_SETDTA
	call	BDOS
	pop	hl	/* restore logical drive number in L */
	dec	l	/* make it zero based (FF => default) */
	ld	c,_CURDRV
	call	m,BDOS	/* default (0) was specified, get default drive */
	pop	de	/* restore logical sector number */
	pop	bc	/* C = read/write function number */
	ld	b,1	/* read only 1 sector */

	ld	a,l
	ld	hl,(BUF)	/* retore sector number (high 16 bits) */

	call	BDOSE
	pop	hl	/* restore text pointer */
	ret

GET_PARAM:
	ld	ix,GETBYT	/* get drive number */
	call	DO_CALBAS
	push	de	/* save drive number ( 1='A:' ) */
	call	SYNCHR
	.db	44
	ld	ix,FRMEVL	/* get logical sector number */
	call	DO_CALBAS
	push	hl
	call	DAC2LONG
	ld	(BUF),hl
	pop	hl
	pop	bc	/* restore drive number in [C] */
	ret

/* Convert the sector number in DAC to 32 bit integer in HLDE */
/* Returns error code in A: */
/* 0: Ok */
/* 13 (Type mismatch): DAC does not contain a number */
/* 69 (Disk I/O error): Negative number */
/* 6 (Overflow): Number larger than 32 bits, or precission loss */

DAC2LONG:
	ld	a,(VALTYP)
	ld	b,a

/* --- Error if not a number */

	cp	3
	ld	a,13
	ret	z

/* --- If int number, return it directly */
/* (accept negative numbers in this case for compatibilidty) */

	ld	a,b
	cp	2
	jr	nz,D2L_NOTINT

	ld	de,(DAC+2)
	ld	hl,0
	xor	a
	ret

D2L_NOTINT:

/* --- If mantissa is >=80h, error (negative number) */

	ld	a,(DAC)
	ld	c,a
	and	0x80
	ld	a,69
	ret	nz

/* --- If mantissa is >=46h (single) or 4Ah (double), error */
/* (overflow for double, precission loss for single) */

	ld	a,0x42
	add	a,b	/* Now A=Maximum value for DAC */
	cp	c
	ld	a,6
	ret	c

/* --- If mantissa is <41h, number is <1, so return 0 */

	ld	a,c
	cp	0x41
	ld	hl,0
	ld	de,0
	ld	a,0
	ret	c

/* --- Now compose the number in HLDE */

	ld	ix,DAC+1
	ld	a,c
	and	0xF
	ld	b,a	/* B = Number of digits */
	ld	hl,0
	ld	de,0
	jr	D2L_LOOP2

D2L_LOOP1:
	call	HLDEX10
	ld	a,6
	ret	c

D2L_LOOP2:
	ld	a,(ix)
	rrca
	rrca
	rrca
	rrca
	and	0xF

	push	bc
	ld	c,a
	ld	b,0
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	bc,0
	adc	hl,bc
	pop	bc
	ld	a,6
	ret	c
	dec	b
	jr	z,D2L_DONE

	call	HLDEX10
	ld	a,6
	ret	c

D2L_LOOP3:
	ld	a,(ix)
	and	0xF

	push	bc
	ld	c,a
	ld	b,0
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	bc,0
	adc	hl,bc
	pop	bc
	ld	a,6
	ret	c

	inc	ix
	djnz	D2L_LOOP1

/* --- Done */

D2L_DONE:
	xor	a
	ret

/* Multiply HLDE by 10, return Cy on overflow */

HLDEX10:
	push	bc
	push	hl
	exx
	pop	de
	ld	bc,0
	exx
	ld	bc,10
	call	MUL32
	ex	de,hl
	exx
	push	hl
	exx
	pop	hl
	pop	bc
	ret

/* MULTIPLY ROUTINE 32*32BIT=32BIT */
/* H'L'HL = B'C'BC * D'E'DE */
/* NEEDS REGISTER A, CHANGES FLAGS */

MUL32:
	and	a	/* RESET CARRY FLAG */
	sbc	hl,hl	/* LOWER RESULT = 0 */
	exx
	sbc	hl,hl	/* HIGHER RESULT = 0 */
	ld	a,b	/* MPR IS AC'BC */
	ld	b,32	/* INITIALIZE LOOP COUNTER */
MUL32LOOP:
	sra	a	/* RIGHT SHIFT MPR */
	rr	c
	exx
	rr	b
	rr	c	/* LOWEST BIT INTO CARRY */
	jr	nc,MUL32NOADD
	add	hl,de	/* RESULT += MPD */
	exx
	adc	hl,de
	exx
	ret	c
MUL32NOADD:
	sla	e	/* LEFT SHIFT MPD */
	rl	d
	exx
	rl	e
	rl	d
	djnz	MUL32LOOP
	exx

/* RESULT IN H'L'HL */
	or	a
	ret

/* PUT <file-number>[,<record-number>] */
/* GET <file-number>[,<record-number>] */

DGET:
HK_DGET:
	ld	ix,RETURN
	ld	iy,2*256*2
	call	SWAP_ROUTINE
	ld	a,(hl)	/* get open mode */
	cp	MD_FIL	/* random mode? */
	jp	nz,JDERBFM	/* no, bad file mode */
	ex	(sp),hl	/* save FCB pointer, get text pointer */
	call	CHRGOT
	jr	z,GETCUR	/* end of statement, act on current record */
	call	SYNCHR
	.db	44
	ld	ix,FRMEVL	/* evaluate formula */
	call	DO_CALBAS
	push	hl	/* save text pointer */
	call	FLTINT	/* get record number in [HL:BC] */
	ld	a,c	/* record 0 specified? */
	or	b
	or	l
	or	h
	jp	z,JFCERR	/* 1 is the minimum value */
	ld	a,c
	or	b
	dec	bc	/* make record number 0 based */
	jr	nz,NOBORROW
	dec	hl
NOBORROW:
	ex	de,hl	/* move record number to [DE:BC] */
	pop	hl	/* restore text pointer */
	ex	(sp),hl	/* save text pointer, re-get FCB address */
	push	hl	/* save FCB pointer */
	push	de	/* save high word of record number */
	inc	hl
	inc	hl
	ld	e,(hl)	/* get record size */
	ld	d,0
	inc	de	/* adjust it */
	call	MUL16	/* HL:BC = (low word of record) * record size */
	pop	ix	/* restore high word */
	push	bc	/* save low word of byte position */
	push	ix	/* BC = high word of record position */
	pop	bc
	call	MULADD	/* calculate high word of byte position */
	ld	a,l	/* too large? */
	or	h
	jp	nz,JFCERR	/* yes */
	ld	e,c	/* set high word of byte position to DE */
	ld	d,b
	pop	hl	/* set low word of byte position to HL */
	pop	bc	/* restore FCB pointer */
	push	bc	/* save it soon */
	inc	bc
	ld	a,(bc)	/* get file handle */
	ld	b,a	/* set file handle */
	xor	a	/* method is relative to the beginning */
	ld	c,_SEEK
	call	BDOS
	pop	hl	/* restore FCB pointer */
	ex	(sp),hl	/* save FCB pointer, get text pointer */
GETCUR:
	ex	(sp),hl	/* save text pointer, get FCB pointer */
	inc	hl
	ld	b,(hl)	/* get file handle */
	inc	hl
	ld	e,(hl)	/* get record size */
	ld	d,0
	inc	de	/* make correct record size */
	inc	hl	/* point to buffer */
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ex	de,hl	/* hl = record size */
/* de = pointer to buffer */
	pop	ix	/* restore text pointer */
	pop	af	/* restore PUT/GET flag */
	push	ix	/* save text pointer */
	and	a	/* PUT or GET? */
	ld	c,_READ	/* assume GET */
	jr	z,DGET1	/* good assumption */
	ld	c,_WRITE	/* PUT */
DGET1:
	call	BDOSE
	jp	JFINPRT	/* restore text pointer and clear PTRFIL */

FIELD:
HK_FIELD:
	call	REMHOK
	cp	35
	call	z,CHRGET	/* eat possible '#' */
	ld	ix,GETBYT
	call	DO_CALBAS
	jp	z,JSNERR	/* end of statement encountered */
	push	hl	/* save text pointer */
	ld	ix,RGETPTR	/* get address of FCB to [HL] */
	call	DO_CALBAS
	ld	e,l	/* copy it also to [DE] */
	ld	d,h
	jp	z,JDERFNO	/* file not open */
	jp	c,JFCERR	/* special device */
	ld	a,(hl)	/* get open mode */
	cp	MD_FIL	/* random access mode? */
	jp	nz,JDERBFM	/* no */
	inc	hl
	inc	hl
	ld	l,(hl)	/* get record size */
	ld	h,0
	inc	hl
	ld	(TEMPA),hl	/* store max allowed */
	ld	hl,0	/* zero max # of chars */
	ld	(TEMPB),hl
	ld	bc,FL_BUF
	pop	hl	/* get back text pointer */
LOPFLD:
	ex	de,hl	/* save text pointer in [DE] */
	add	hl,bc	/* add on data pointer so [HL] now points */
/* at the start of the data */
	ex	de,hl	/* text pointer back into [HL] */
/* [DE]=pointer into data area */
	ld	a,(hl)	/* more "as"s to scan? */
	cp	44	/* comma starts the clause */
	ret	nz	/* back to NEWSTT if not */
	push	de	/* save the pointer into the data block */
	ld	ix,GTBYTC	/* read number into [a] from text */
	call	DO_CALBAS
	push	af	/* save this number */
	call	SYNCHR
	.db	65
	call	SYNCHR
	.db	83
	ld	ix,PTRGET	/* get a pointer at the string descriptor */
	call	DO_CALBAS	/* into [DE] */
	ld	ix,GETYPR	/* make sure it's a string */
	call	DO_CALBAS
	jp	nz,JTMERR
	pop	af	/* get the number of characters */
	ex	(sp),hl	/* save the text pointer and */
/* [HL]=pointer into data block */
	push	de	/* save pointer to string descriptor */
	push	hl	/* save pointer to data block */
	ld	hl,(TEMPB)	/* get total so far */
	ld	c,a	/* save # of characters in [C] */
	ld	b,0	/* accumulate count */
	add	hl,bc	/* add in current field size */
	ld	(TEMPB),hl	/* save total again */
	ex	de,hl	/* total to [DE] */
	ld	hl,(TEMPA)	/* get max allowed */
	rst	0x20
	jp	c,JDERFOV	/* no, give error */
	pop	de	/* restore pointer to data block */
	pop	hl	/* restore pointer to string descriptor */
	ld	(hl),c	/* store the length */
	inc	hl
	ld	(hl),e	/* store the pointer into the data block */
	inc	hl
	ld	(hl),d
	ld	b,0	/* [BC] = length of character */
	pop	hl	/* get back the text pointer */
	jr	LOPFLD	/* continue scanning "as" clauses if more */

/* LSET/RSET stringvar = stringexp */

/* If stringvar points to an I/O buffer, use  the  string  size  to */
/* justify string.   If  stringvar  is a literal, make new var with */
/* length of literal.  If stringvar points  to  string  space,  use */
/* it.  If  the  length  of  the  variable is zero, return the null */
/* string.   If  a  copy  must  be  created,  and  stringexp  is  a */
/* temporary, use  this  space over unless length stringvar greater */
/* than stringexp. */

RSET:
HK_RSET:
	.db	0xF6	/* OR <STC> */

LSET:
HK_LSET:
	scf	/* set carry if LSET */
	call	REMHOK	/* remove hook return */
	push	af	/* save LSET/RSET flag */
	ld	ix,PTRGET	/* get pointer to stringvar */
	call	DO_CALBAS
	ld	ix,GETYPR	/* make sure it's a string */
	call	DO_CALBAS
	jp	nz,JTMERR
	push	de	/* save pointer to descriptor */
	ld	ix,FRMEQL	/* eat "=" and evaluate stringexp */
	call	DO_CALBAS
	pop	bc	/* [BC] = pointer to descriptor */
	ex	(sp),hl	/* text pointer on bottom of stack */
	push	hl	/* LSET/RSET flag next */
	push	bc	/* put descriptor pointer back on */
	ld	ix,FRESTR	/* error if not string, free temp if string */
	call	DO_CALBAS
	ld	b,(hl)	/* get length of stringexp */
	ex	(sp),hl	/* [HL] = descriptor of var, save other */
	ld	a,(hl)	/* get length of stringvar */
	ld	c,a	/* save in [C] */
	push	bc	/* save lengths of both */
	push	hl	/* save descriptor pointer */
	push	af	/* PSW zero if was temp */
	inc	hl
	ld	e,(hl)	/* get point to stringvar text */
	inc	hl
	ld	d,(hl)
	or	a	/* stringvar null? */
	jr	z,RETCUR	/* yes, don't change */
	ld	hl,(NULBUF)
	dec	hl
	rst	0x20
	jr	c,OLDSTR	/* yes, use it */
	ld	hl,(VARTAB)
	rst	0x20
	jr	c,OLDSTR	/* no, in string space so use it */

/* Need to  make  new  string  for result since stringvar points to */
/* a literal.  If stringexp was a temporary,  it  has  been  freed. */
/* If the  length  of  stringexp  is  greater  than or equal to the */
/* length of  stringvar,  GETSPA  can  be  called  and  no  garbage */
/* collection can  occur  so  temp.   can  be reused.  If stringvar */
/* is greater, must get a temp.  to point to stringexp  if  it  was */
/* a temp.   ,  then  call  GETSPA  which  in this case can garbage */
/* collect. */

	ld	e,c
	ld	d,0	/* # bytes to allocate for result */
	ld	hl,(STKTOP)
	add	hl,de
	ex	de,hl
	ld	hl,(FRETOP)
	rst	0x20
	jr	c,MAKDSC	/* yes, better have stringexp temp. */
	pop	af	/* get rid of temp indicator */
MADESC:
	ld	a,c	/* get length of stringvar */
	ld	ix,GETSPA	/* get space for result */
	call	DO_CALBAS
	pop	hl	/* get stringvar descriptor */
	pop	bc	/* get lengths off stack */
	ex	(sp),hl	/* get what we wanted, stringexp descriptor */
	push	de
	push	bc
	ld	ix,FRESTR	/* free temp if any */
	call	DO_CALBAS
	pop	bc
	pop	de
	ex	(sp),hl
	push	bc	/* restore stack to previous state */
	push	hl
	inc	hl
	push	af
	ld	(hl),e	/* set pointer to stringvar copy */
	inc	hl
	ld	(hl),d
OLDSTR:
	pop	af
	pop	hl	/* get stringvar descriptor */
	inc	hl
	ld	e,(hl)	/* get pointer to text area */
	inc	hl
	ld	d,(hl)
	pop	bc	/* get lengths off stack */
	pop	hl	/* get pointer to stringexp descriptor */
	inc	hl	/* point to address part */
	ld	a,(hl)	/* get pointer to stringexp text */
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	a,c	/* get length of field(stringvar) */
	cp	b
	jr	nc,FILDOK	/* jump if field large enough for result */
	ld	b,a	/* save # of bytes to copy */
FILDOK:
	sub	b
	ld	c,a	/* [C] = # blanks to fill */
	pop	af	/* get LSET/RSET flag */
	call	nc,BLKFIL	/* fill leading if RSET */
	inc	b	/* in case zero */
COPLOP:
	dec	b	/* decrement number to copy */
	jr	z,LRSTDN	/* done when all copied */
	ld	a,(hl)	/* get byte from stringexp */
	ld	(de),a	/* copy to stringvar */
	inc	hl
	inc	de
	jr	COPLOP

RETCUR:
	pop	bc	/* get garbage off stack */
	pop	bc
	pop	bc
	pop	bc
	pop	bc
LRSTDN:
	call	c,BLKFIL	/* fill trailing if LSET */
	pop	hl	/* restore text pointer */
	ret

BLKFIL:
	ld	a,32	/* fill with spaces */
	inc	c	/* in case zero */
BLKFL1:
	dec	c	/* decrement number to fill */
	ret	z	/* return when done */
	ld	(de),a	/* store space */
	inc	de
	jr	BLKFL1

/* If stringexp  was  a  temporary, create a new temporary to point */
/* to stringexp since old one was freed.  This must be  done  since */
/* GETSPA will  be  called  and garbage collection might occur.  If */
/* stringexp is not a temporary, return. */

MAKDSC:
	pop	af	/* get temp flag */
	pop	hl
	pop	bc
	ex	(sp),hl	/* dig down to stringexp descriptor */
	ex	de,hl	/* FRETMS wants [DE] */
	jr	nz,MAKDS1	/* not a temp, don't reallocate */
	push	bc
	ld	a,b
	ld	ix,STRINI	/* make a temp point to stringexp */
	call	DO_CALBAS
	call	MOVE_STR
	pop	bc
MAKDS1:
	ex	(sp),hl
	push	bc
	push	hl	/* restore stack to previous state */
	jp	MADESC

MKI_:
HK_MKI_:
	ld	a,2	/* integer */
	.db	1	/* skip next 2 bytes */

MKS_:
HK_MKS_:
	ld	a,4	/* single precision */
	.db	1	/* skip next 2 bytes */

MKD_:
HK_MKD_:
	ld	a,8	/* double precision */
	call	REMHOK	/* remove hook return */
	push	af	/* save # of bytes */
	ld	ix,DOCNVF	/* convert FAC to type */
	call	DO_CALBAS
	pop	af	/* get length back */
	ld	ix,STRINI	/* make a string of proper length */
	call	DO_CALBAS
	ld	hl,(DSCPTR)	/* get place to store string */
	call	VMOVMF	/* move to string */
MOVE_STR:
	ld	de,DSCTMP
	ld	hl,(TEMPPT)
	ld	(FACLO),hl
	ld	a,3
	ld	(VALTYP),a
	call	VMOVE
	ld	de,FRETOP
	rst	0x20
	ld	(TEMPPT),hl
	jp	z,JSTERR
	ret

CVI:
HK_CVI:
	ld	a,1	/* integer - 1 */
	.db	1	/* skip next 2 bytes */

CVS:
HK_CVS:
	ld	a,3	/* single - 1 */
	.db	1	/* skip next 2 bytes */

CVD:
HK_CVD:
	ld	a,7	/* double - 1 */
	call	REMHOK	/* remove hook return */
	push	af	/* save length - 1 */
	ld	ix,FRESTR	/* make sure a string */
	call	DO_CALBAS
	pop	af	/* get length - 1 back */
	cp	(hl)	/* see if string long enough */
	jp	nc,JFCERR	/* error if not long enough */
	inc	a	/* [A] = VALTYP */
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,c	/* [H,L] = pointer to string */
	ld	(VALTYP),a	/* store type of FAC */
	jp	VMOVFM	/* move to string */

/* change possible float number to unsigned integer */

/* outputs: [HL:BC] */

FLTINT:
	ld	ix,GETYPR	/* get type of formula */
	call	DO_CALBAS
	jp	m,FLTINT_INT	/* already integer */
	jp	z,JTMERR	/* string, 'type mismatch' */
	ld	hl,DAC	/* save original DAC */
	ld	a,(hl)	/* negative float? */
	and	a
	jp	m,JFCERR	/* yes, illegal value */
	ld	de,SAVE
	ld	bc,8
	ldir
	ld	hl,C65536
	ld	de,ARG
	ld	c,8
	ldir
	call	DECDIV	/* DAC = DAC / ARG */
	and	a
	call	VINT+2	/* discard fraction */
	ld	ix,FRMQNT+3	/* convert to unsigned integer in [HL] */
	call	DO_CALBAS
	push	de	/* save higher word */
	ex	de,hl
	ld	ix,FLTLIN	/* force unsigned [HL] to single precision */
	call	DO_CALBAS
	call	CONDS	/* force to double */
	ld	bc,0x6545	/* multiply by 65536 */
	ld	de,0x6053
	call	FMULT	/* DAC = DAC * 65536 */
	ld	hl,DAC	/* move INT(value/65536)*65536 to ARG */
	push	hl
	ld	de,ARG
	ld	bc,8
	ldir
	ld	hl,SAVE	/* move original value to DAC */
	pop	de
	ld	c,8
	ldir
	call	DECSUB	/* get value mod 65536 */
	ld	ix,FRMQNT+3	/* convert to unsigned integer in [HL] */
	call	DO_CALBAS
	ld	c,e	/* set lower word */
	ld	b,d
	pop	hl	/* restore higher word */
	ret

FLTINT_INT:
	ld	bc,(DAC+2)
	inc	b	/* negative integer? */
	dec	b
	jp	m,JFCERR	/* yes, illegal value */
	ld	hl,0
	ret

C65536:
	.db	0x45
	.db	0x65, 0x53, 0x60, 0, 0, 0, 0

EOF:
HK_EOF:
	call	REMHOK
	push	hl	/* save PTRFIL */
	call	INPDSK
	ld	hl,0	/* assume not end of file */
	jr	nc,NOTEOF	/* good assumption */
	dec	hl
NOTEOF:
	push	af
	call	MAKINT
	pop	af
	pop	hl
	inc	hl
	inc	hl
	inc	hl
	ld	(hl),a
	ret

/* FILES [<filespec>] command */

/* it  prints  the  files  which  match  the  <filespec>   wildcard */
/* specifier.  if  <filespec>  is  omitted,  all  the  files on the */
/* currently selected drive are listed */

FILES:
HK_FILES:
	call	REMHOK	/* remove hook */
	call	CHRGOT
	jr	z,FILES_ALL	/* no file name specified */
	cp	44	/* file name omitted? */
	jr	z,FILES_ALL	/* yes */
	call	CALL_NAMSCN
	jr	FILES_FIRST

FILES_ALL:
	xor	a	/* make PATHNAM null string */
	ld	de,(PATHNAM)
	ld	(de),a
FILES_FIRST:
	call	CHRGOT
	scf	/* assume end of statement, so short format */
	jr	z,FILES_SHORT	/* short format */
	call	SYNCHR
	.db	44
	call	SYNCHR
	.db	76
	and	a	/* clear carry to indicate long format */
FILES_SHORT:
	push	hl	/* save text pointer */
	ld	a,(PRTFLG)
	inc	a	/* NZ if going to printer */
	dec	a
	push	af	/* save as a flag on stack */
	ld	ix,CRDONZ	/* force cursor to the top of line */
	call	DO_CALBAS
	pop	af
	push	af
	ld	a,ATM_DIR+ATM_HID+ATM_SYS
/* assume long format */
/* files + directory + hidden + system */
	jr	nc,SEARCH_LONG	/* good assumption */
	ld	a,ATM_DIR	/* short format */
/* files + directory */
SEARCH_LONG:
	call	SRCFST_DIR
	ld	a,c	/* get drive number (1=A:) */
	add	a,64	/* make ASCII code */
	rst	0x18
	ld	a,58
	rst	0x18
	ld	a,92
	rst	0x18
	ld	de,FIB_DST+1	/* use as temp (see below why '+1') */
	push	de
	ld	c,_WPATH	/* get the whole path */
	call	BDOSE
	ld	(hl),a	/* this will make a null string if */
/* listing a root directory */
	dec	hl
	ld	(hl),a	/* this will put a 0 at '\' if listing */
/* subdirectory. if listing a root directory, */
/* this will put a 0 at fib_dst */
	pop	hl
	call	PRINT_HL
	ld	ix,CRDO
	call	DO_CALBAS

/* keep printing file names while there */
/* top of the stack contains the flag as shown below */
/* Z	if going to screen */
/* NZ	if going to printer */
/* C	if printing in short format */
/* NC	if printing in long format */

FILNXT:
	pop	af
	push	af
	call	PRINT_ENTRY	/* print the entry found */
	call	CKCNTC

/* done with  printing  a  file  name.  check if there is space for */
/* next file name. */

	pop	af	/* get printer switch */
	push	af	/* re-save flag */
	jr	nc,NWFILN	/* long format, always CRLF */
	ld	a,(LINLEN)	/* assume console is the destination */
	ld	b,a	/* get line width to [B] */
	ld	a,(TTYPOS)	/* get current cursor position */
	jr	z,POSTTY	/* good assumption */
	ld	b,80	/* get printer width to [B] */
	ld	a,(LPTPOS)	/* get current printer head position */
POSTTY:
	and	a	/* are we at the top of line? */
	jr	z,NOCRLF	/* yes, neither space nor CRLF required */
	add	a,8+3+1+1
	cp	b	/* compare to current posit */
	jr	nc,NWFILN	/* need to force CRLF */
	ld	a,32	/* one space between file names */
	rst	0x18
	jr	NOCRLF

NWFILN:
	ld	ix,CRDO
	call	DO_CALBAS	/* type CRLF */
NOCRLF:
	ld	ix,FIB
	ld	c,_FNEXT
	call	BDOS
	jr	z,FILNXT	/* found next */
	pop	af	/* pop off printer switch */
JFINPRT:
	pop	hl	/* restore text pointer */
	ld	ix,FINPRT
	jp	DO_CALBAS	/* finish printing */

/* routine to print an entry */

PRINT_ENTRY:
	jr	nc,PRINT_LONG	/* print in long format */
PRINT_FILENAME:
	ld	de,FIB+1	/* point to where file name is */
	ld	hl,(PATHNAM)	/* convert file name to fixed format */
	ld	c,_PFILE
	call	BDOSE
	ld	b,8	/* print file name portion */
	call	PRINT_HL_B
	ld	a,(hl)	/* get first character of file extension */
	cp	32	/* blank? */
	jr	z,EXT_BLANK	/* yes */
	ld	a,46
EXT_BLANK:
	rst	0x18
	ld	b,3	/* print file extension portion */
PRINT_HL_B:
	ld	a,(hl)
	rst	0x18
	inc	hl
	djnz	PRINT_HL_B
	ret

/* list the directory with long format */

PRINT_LONG:
	call	PRINT_FILENAME	/* print the file name and extension */
	ld	a,32	/* print a separator */
	rst	0x18
	ld	a,(FIB+14)	/* where the file attribute is stored */
	ld	c,a
	bit	4,c	/* check if directory */
	ld	a,100
	call	PRINT_ATTR
	bit	0,c	/* check if read only */
	ld	a,114
	call	PRINT_ATTR
	bit	1,c	/* check if hidden */
	ld	a,104
	call	PRINT_ATTR
	bit	2,c	/* check if system */
	ld	a,115
	call	PRINT_ATTR
	bit	5,c	/* check if archive */
	ld	a,97
	call	PRINT_ATTR
	ld	bc,(FIB+21)	/* get file size in HL:BC */
	ld	hl,(FIB+23)
	call	TO_FLOAT	/* set this as float in DAC */
	ld	ix,FOUT	/* convert to ASCII string */
	call	DO_CALBAS
	inc	hl	/* skip blank at the beginning */
	push	hl
	ld	b,12	/* count how many digits we have */
COUNT_DIGITS:
	ld	a,(hl)
	inc	hl
	dec	b
	and	a
	jr	nz,COUNT_DIGITS
	ld	a,32	/* pad spaces to align to right */
PAD_SPACE:
	rst	0x18
	djnz	PAD_SPACE
	pop	hl	/* restore pointer to ASCII string */
	call	PRINT_HL	/* put it out */

#if 1
	ret
#else
	ld	hl,(FIB+17)	/* get date */
	ld	a,l	/* time stamp set? */
	or	h
	ret	z	/* no, suppress output */
	ld	a,32
	rst	0x18
	call	PRINT_DATE	/* output date */
	ld	a,32
	rst	0x18
	ld	hl,(FIB+15)
	call	PRINT_TIME	/* output time */
	ret

/* print the date passed via HL register */

/* format is yyyyyyymmmmddddd */

PRINT_DATE:
	push	hl	/* save date */
	call	DATE_FORMAT	/* get date format in Acc */
	pop	hl
	rlca
	rlca
	push	af
	call	DATE_ITEM
	ld	a,45
	rst	0x18
	pop	af
	rlca
	rlca
	push	af
	call	DATE_ITEM
	ld	a,45
	rst	0x18
	pop	af
	rlca
	rlca
DATE_ITEM:
	and	3
	jr	z,DATE_DAY
	dec	a
	jr	z,DATE_MONTH
	ld	a,h	/* extract year */
	srl	a
	add	a,80	/* add offset */
	cp	100
	jr	c,OUT_ITEM
	sub	100
	jr	OUT_ITEM

DATE_DAY:
	ld	a,l
	and	31
	jr	OUT_ITEM

DATE_MONTH:
	ld	a,h
	rra
	ld	a,l
	rra
	rra
	rra
	rra
	rra
	and	15
OUT_ITEM:
	ld	b,-1
FIND_DIG:
	inc	b
	sub	10
	jr	nc,FIND_DIG
	push	af
	ld	a,b
	add	a,48
	rst	0x18
	pop	af
	add	a,48+10
	rst	0x18
	ret

/* print the time passed via HL register */

/* format is hhhhhmmmmmmsssss */

PRINT_TIME:
	push	hl	/* save time */
	call	TIME_FORMAT	/* get time format in Acc */
	pop	hl
	jr	z,PRINT_24
	ld	a,h
	rra
	rra
	rra
	and	31
	cp	12	/* am? */
	ld	b,97	/* assume so */
	jr	c,PRINT_AM	/* good assumption */
	sub	12	/* pm */
	ld	b,112
PRINT_AM:
	and	a	/* 0? */
	jr	nz,PRINT_DATE1	/* no */
	ld	a,12	/* convert to 12 */
	jr	PRINT_DATE1

PRINT_24:
	ld	a,h
	rra
	rra
	rra
	and	31
	ld	b,0
PRINT_DATE1:
	push	bc	/* save what should follow the time */
	call	OUT_ITEM	/* output hour */
	ld	a,58
	rst	0x18
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ld	a,h
	and	63
	call	OUT_ITEM
	pop	af
	and	a
	ret	z	/* 24 format */
	rst	0x18
	ret

/* find out in what format the date should be displayed */

/* FFSSTTxx */
/* |||||| */
/* ||||++-- the 3rd item */
/* ||++---- the 2nd item */
/* ++------ the 1st item */

/* 00 = day */
/* 01 = month */
/* 10 = year */

DATE_FORMAT:
	ld	a,144	/* currently YY-MM-DD format */
	ret

/* find out in what format the time should be displayed */

/* Z  -> 24 */
/* NZ -> 12 */

/* the check should be made by comparing the TIME variable with '24'. */
/* Other values than '24' should select 12 format. */

TIME_FORMAT:
	xor	a	/* currently 12 format */
	inc	a
	ret

#endif

PRINT_ATTR:
	jr	nz,ATTR_SET	/* specified attribute is set */
	ld	a,45
ATTR_SET:
	rst	0x18
	ret

PRINT_HL:
	ld	a,(hl)	/* get character */
	and	a	/* end of string? */
	inc	hl
	ret	z	/* yes */
	rst	0x18
	jr	PRINT_HL

/* KILL <file name> */

KILL:
HK_KILL:
	call	REMHOK	/* remove hook return */
	call	CALL_NAMSCN	/* scan file name */
	call	CHRGOT	/* end of statement? */
	ret	nz	/* no, let NEWSTT generate 'syntax error' */
	push	hl	/* save text pointer */
	call	SRCFST	/* search for first occurence of file */
/* and set FIB */
	ld	c,_DELETE
	jr	NAME_LOOP

/* NAME <old file> AS <new file> */

NAME:
HK_NAME:
	call	REMHOK	/* remove hook */
	call	CALL_NAMSCN	/* parse file name */
	push	hl	/* save text pointer */
	call	SRCFST	/* set up FIB */
	pop	hl	/* restore text pointer */
	call	SYNCHR
	.db	65
	call	SYNCHR
	.db	83
	call	CALL_NAMSCN	/* scan new name */
	push	hl
	ld	c,_RENAME
NAME_LOOP:
	push	bc	/* save function number */
	ld	de,FIB	/* fib for the existing file */
	ld	hl,(PATHNAM)	/* new name for _rename (ignored for _delete) */
	call	BDOSE
	call	SRCNXT
	pop	bc	/* restore function number */
	jr	nc,NAME_LOOP	/* more to rename or delete */
	call	DOS_FLUSH	/* flush dirty buffers */
	pop	hl
	ret

DOS_FLUSH:
	ld	b,0xFF	/* flush all drives */
	ld	d,0	/* flush only */
	ld	c,_FLUSH
	jp	BDOSE

CHK_CALL_NAMSCN:
	call	SYNCHR
	.db	40
CALL_NAMSCN:
	ld	ix,NAMSCN	/* parse file name */
	call	DO_CALBAS
	ld	a,d
	cp	8+1	/* disk? */
	ret	c	/* yes */
	jp	JDERBDN

LOF:
HK_LOF:
	ld	a,2	/* load method code (relative to end of file) */
	.db	0x11	/* 'LD DE' instruction */

LOC:
HK_LOC:
	ld	a,1	/* load method code (relative to current) */
	call	REMHOK
	push	af	/* save method */
	ld	ix,CONINT	/* get file number in [A] */
	call	DO_CALBAS
	ld	ix,RGETPTR	/* get address of FCB to [HL] */
	call	DO_CALBAS
	jp	c,JFCERR	/* special device */
	jp	z,JDERFNO	/* file is not open */
	inc	hl
	ld	b,(hl)	/* get file handle */
#ifndef VER890508
	inc	hl
	ld	c,(hl)	/* get logical record length - 1 */
#endif
	ld	a,1	/* get current position */
	ld	de,0
	ld	hl,0
#ifndef VER890508
	push	bc	/* save file handle */
	ld	c,_SEEK
#else
	ld	c,_SEEK
	push	bc	/* save file handle */
#endif
	call	BDOSE
	pop	bc	/* restore file handle */
	pop	af	/* restore method */
	dec	a	/* LOC function? */
#ifndef VER890508
	jr	nz,RET_LOF	/* no, must return file size */
	push	bc	/* save file handle */
	call	GET_LOC	/* get LOC value */
	pop	bc	/* restore file handle */
	jr	RET_LOC
RET_LOF:
#else
	jr	z,RET_LOC	/* yes */
#endif
	push	hl	/* save current position */
	push	de
	ld	a,2	/* get end of file position */
	ld	de,0
	ld	hl,0
#ifndef VER890508
	ld	c,_SEEK
#endif
	push	bc	/* save file handle */
	call	BDOSE
	pop	bc	/* restore file handle */
	pop	ix	/* restore current position (high) */
	ex	(sp),hl	/* save end of file position (low) */
/* and get current position (low) */
	push	de	/* save end of file position (high) */
	push	ix	/* get current position (high) */
	pop	de
	xor	a
	call	BDOSE
	pop	de	/* restore end of file position (high) */
	pop	hl	/* restore end of file position (low) */
RET_LOC:
	ld	c,l	/* set low word */
	ld	b,h
	ex	de,hl	/* set high word */

/* change 4 byte unsigned integer to float */

/* inputs: [HL:BC] */

TO_FLOAT:
	push	bc	/* save lower word */
	ld	ix,FLTLIN	/* convert unsigned 16 bit to single in DAC */
	call	DO_CALBAS
	ld	bc,0x6545	/* multiply by 65536 */
	ld	de,0x6053
	call	FMULT	/* DAC = DAC * 65536 */
	ld	hl,DAC	/* save it in ARG */
	ld	de,ARG
	ld	bc,8
	ldir
	pop	hl	/* get lower word */
	ld	ix,FLTLIN	/* convert unsigned 16 bit to single */
	call	DO_CALBAS
	call	CONDS	/* force to double */
	jp	DECADD	/* DAC = DAC + ARG */

#ifndef VER890508

/* [DE:HL] = ([DE:HL] + [C]) / ([C] + 1) */

GET_LOC:
	inc	c	/* Get logical record length */
	jr	nz,DO_DIVIDE	/* less than 256, actually divide. */

	ld	a,l	/* Handle record size = 256 separately. */
	ld	l,h	/* [DE:HL] = [DE:HL] / 256 */
	ld	h,e	/* remainder in [A]. */
	ld	e,d
	ld	d,0
	jr	DO_PARTIAL	/* Fall into rest of the process */

DO_DIVIDE:
	xor	a
	ld	b,33
DIV32LOP:
	adc	a,a
	jr	c,QUOTBIG	/* Quotient has 9 bits */
	cp	c
	ccf
	jr	nc,DIVNEXT
QUOTBIG:
	sub	c
	scf
DIVNEXT:
	adc	hl,hl
	ex	de,hl
	adc	hl,hl
	ex	de,hl
	djnz	DIV32LOP

/* Count partial record as a whole record. */

DO_PARTIAL:
	or	a	/* Partial record at EOF? */
	ret	z	/* No, done */
	inc	l	/* Else increment [DE:HL] by 1 */
	ret	nz
	inc	h
	ret	nz
	inc	e
	ret	nz
	inc	d

	ret
#endif

/* returns the number of  free  clusters  on  the  specified  drive */

DSKF:
HK_DSKF:

/* Return free Ks instead of free clusters (reduced allocation info mode does NOT apply) */

	call	REMHOK	/* remove hook */
	ld	ix,CONINT	/* convert to integer in [A] */
	call	DO_CALBAS
	and	a	/* default drive? */
	call	nz,VAL_DRV	/* validate drive number if not */
	ld	e,a
	ld	c,_DSPACE
	xor	a
	call	BDOS
	push	de
	pop	bc
	jp	TO_FLOAT

/* COPY <source_filespec> [TO <destination_filespec>] */

DKCOPY:
HK_DKCOPY:
	call	REMHOK	/* remove hook return */
	call	CALL_NAMSCN	/* set up PATHNAM */
	push	hl	/* save text pointer */
	call	SRCFST	/* set up FIB */
	pop	hl	/* restore text pointer */
	call	CHRGOT	/* destination omitted? */
	ld	a,0	/* assume so */
	push	hl
	ld	hl,(PATHNAM)
	ld	(hl),a
	pop	hl
	jr	z,DKCOP1	/* good assumption */
	call	SYNCHR
	.db	D_TO
	call	CALL_NAMSCN	/* set up PATHNAM */
	call	CHRGOT	/* end of statement? */
	ret	nz	/* no, will cause 'syntax error' at NEWSTT */
DKCOP1:
	push	hl	/* save text pointer */
DKCLOP:
	call	CKCNTC	/* check STOP and control-STOP */

/* open source */

	ld	de,FIB	/* open source */
	xor	a
	ld	c,_OPEN
	call	BDOSE
	ld	a,b
	ld	(SRC_HANDLE),a
	xor	a	/* get time/date of source */
	ld	c,_HFTIME
	call	BDOSE
	ld	(SRC_DATE),de
	ld	(SRC_DATE+2),hl
	ld	a,0xFF	/* say destination not open yet */
	ld	(DST_HANDLE),a
	ld	hl,CPABORT
	ld	(BREAKVECT),hl

/* Determine what should be used as a temporary buffer for */
/* copy process. */

	call	GETBUF	/* get memory for buffering */
	ld	e,c	/* set buffer pointer */
	ld	d,b
COPYBL:
	push	hl	/* save buffer size */
	push	de	/* save buffer pointer */
COPYL:
	ld	a,l	/* 0 = buffer full */
	or	h
	jr	z,READ_OK
	push	hl
	push	de
	ld	a,(SRC_HANDLE)
	ld	b,a
	ld	c,_READ
	call	BDOS
	jr	z,SRC_OK
	cp	E_EOF	/* EOF is OK */
SRC_OK:
	jp	nz,ABORT_COPY	/* any other error, terminate copy */
	ex	de,hl	/* DE = bytes read */
	pop	hl
	add	hl,de	/* HL -> next free buffer (no carry) */
	ex	(sp),hl
	sbc	hl,de	/* HL = size left */
	ld	a,e
	or	d	/* 0 = EOF */
	pop	de	/* DE -> buffer, HL = buffer size */
	jr	nz,COPYL
READ_OK:
	ex	de,hl	/* HL -> next free byte */
	pop	de	/* DE -> buffer pointer */
	push	de
	sbc	hl,de	/* HL = number of byte read so far */

/* See if destination file handle created */

	ld	a,(DST_HANDLE)	/* did we open destination file? */
	inc	a
	jr	nz,DST_OPEN	/* yes */

/* create destination using template */

	push	hl	/* save number of bytes actually read */
	ld	hl,FIB+1	/* set template for destination */
	ld	de,FIB_DST+1
	ld	bc,8+1+3+1
	ldir
	ld	de,(PATHNAM)
	ld	b,0
	ld	ix,FIB_DST
	ld	c,_FNEW
	call	COPY_BDOS

/* open destination */

	ld	de,FIB_DST	/* create destination */
	xor	a
	ld	c,_OPEN
	call	COPY_BDOS
	ld	a,b
	ld	(DST_HANDLE),a
	pop	hl	/* restore number of bytes actually read */
DST_OPEN:
	pop	de	/* restore pointer to buffer */
	ld	a,(DST_HANDLE)
	ld	b,a
	push	de
	ld	c,_WRITE
	call	COPY_BDOS
	pop	de
	pop	bc	/* restore buffer size */
	sbc	hl,bc	/* fully read? */
/* carry is clear after a BDOS call */
	ld	l,c	/* HL = size of buffer */
	ld	h,b
	jr	nc,COPYBL	/* yes, continue */
/* was a partial read, end of copy */

/* copy date and time from source file to destination file */

	ld	a,(DST_HANDLE)
	ld	b,a
	ld	a,1
	ld	ix,(SRC_DATE)
	ld	hl,(SRC_DATE+2)
	ld	c,_HFTIME
	call	COPY_BDOS

/* close both files */

	ld	a,(SRC_HANDLE)
	ld	b,a
	ld	c,_CLOSE
	call	COPY_BDOS
	ld	a,(DST_HANDLE)
	ld	b,a
	ld	c,_CLOSE
	call	COPY_BDOS
	ld	hl,DBABORT
	ld	(BREAKVECT),hl
	call	SRCNXT
	jp	nc,DKCLOP
	pop	hl	/* restore text pointer */
	ret

GETBUF_0:
	ld	(SAVENT),hl	/* use SAVENT as the VRAM length */
	ld	(SAVEND),bc	/* use SAVEND as the VRAM address */

/* Set the disk transfer address and return the buffer size in HL */
/* and pointer to buffer in BC */

GETBUF:
	ld	hl,-512
	add	hl,sp	/* [HL] = [SP] - 512 */
	jr	nc,NOBUF	/* for fail safe, use NULBUF (this is not */
/* likely to happen) */
	ld	bc,(STREND)	/* get end of valid data */
	and	a	/* calculate available buffer memory in */
/* [HL] */
	sbc	hl,bc
	jr	c,NOBUF	/* not enough room left, use NULBUF */
	ld	a,h
	and	a	/* more than 256 bytes left? */
	ret	nz	/* yes, use this */
NOBUF:
	ld	bc,(NULBUF)	/* not enough room left, use NULBUF */
	ld	hl,256	/* set record count to transfer ( 256 bytes ) */
	ret

CPABORT:
	.dw	CPABORT_ROUTINE

COPY_BDOS:
	call	BDOS
	ret	z
ABORT_COPY:
	push	af	/* save error code */
	ld	hl,DBABORT
	ld	(BREAKVECT),hl
	ld	a,(SRC_HANDLE)	/* always close source */
	ld	b,a
	ld	c,_CLOSE
	call	BDOS
	ld	a,(DST_HANDLE)
	ld	b,a
	inc	a	/* is destination open? */
	ld	c,_CLOSE
	call	nz,BDOS	/* yes, close it */
	pop	af
	jr	DOS_ERROR

FIB_PATH_BDOSE:
	ld	ix,FIB
PATH_BDOSE:
	ld	de,(PATHNAM)
BDOSE:
	call	BDOS
	ret	z	/* no errors */
JDOS_ERROR:
	jr	DOS_ERROR

/* Disk error handler for Disk BASIC. */
/* Always aborts disk errors. */

DBERR:
	.dw	DBERR_ROUTINE
DBERR_ROUTINE:
	ld	c,2
	ret

/* Disk BASIC abort handler. */
/* Jumps to READYR if terminate with no error. */
/* Reports other errors to the caller of BDOS. */

DBABORT:
	.dw	DBABORT_ROUTINE

CPABORT_ROUTINE:
	cp	E_ABORT
	jr	nz,not_abort	/* If we have an aborted disk error then */
	ld	a,b	/* get the original error code in A. */
not_abort:
	or	a
	ret

DBABORT_ROUTINE:
	call	CPABORT_ROUTINE
	jr	nz,DOS_ERROR
	ld	ix,READYR
	jp	DO_CALBAS

/* Analyze errors returned from BDOS call */

E_FRSTER = 0xAF	/* lowest MSXDOS2 error code supported */

DERR_TAB:

	.db	ERRINI
	.db	ERRICL
	.db	ERRBFS
	.db	ERRFIM

	.db	ERRPUS
	.db	ERRIPA
	.db	ERRIDV
	.db	ERRIDR

	.db	183
	.db	184
	.db	185

	.db	186
	.db	DERBDN
	.db	DERRAE
	.db	189
	.db	190
	.db	191

	.db	192
	.db	193
	.db	194
	.db	195
	.db	196
	.db	197
	.db	198
	.db	ERRRPE
	.db	DERBAT
	.db	201
	.db	DERFSO
	.db	DERFAE
	.db	DERDAE
	.db	DERFAE
	.db	ERRBFN
	.db	207
	.db	DERFAE
	.db	DERFWR
	.db	210
	.db	DERFAE
	.db	DERFUL
	.db	DERTMF
	.db	DERDNF
	.db	ERRFNF

	.db	ERRBFN
	.db	ERRBFN
	.db	ERRBFN
	.db	DERBDN

	.db	220
	.db	221
	.db	222
	.db	223
/* Disk errors. */
	.db	224
	.db	225
	.db	226
	.db	227
	.db	228
	.db	229
	.db	230
	.db	231
	.db	232
	.db	233
	.db	234
	.db	235
	.db	236
	.db	237
	.db	238
	.db	239
	.db	240
	.db	241
	.db	DERBAT
	.db	DERIOE
	.db	DERIOE
	.db	DERIOE
	.db	DERIOE
	.db	DERIOE
	.db	DERFWP
	.db	DERIOE
	.db	DERIOE
	.db	DERIOE
	.db	DEROFF
	.db	DERIOE
	.db	DERIOE
	.db	DERIOE

#if 256 != 256
#if 0
#endif
#endif

DOS_ERROR:
	push	af	/* Save error code */
	call	DOS_FLUSH	/* Always flush in case of error */
	pop	af	/* Restore error code */

	cp	E_STOP	/* Ctrl-STOP pressed */
	jr	z,was_break
	cp	E_CTRLC	/* Ctrl-C pressed */
was_break:
	ld	ix,READYR	/* Go to READYR without any indication of error */
	jp	z,DO_CALBAS	/* (must be a better way). */

/* This entry point allows to convert a DOS error code */
/* into a BASIC error code in DOS 1 mode */
/* (needed for CALL MAPDRV et al) */
/* Input: A = DOS error, Output: E = BASIC error */
GETERR:
	ld	e,a
	cp	E_FRSTER	/* Errors known to us? */
	jr	c,DOS_UNKNOWN	/* no way to translate, use DOS error code */
	ld	c,a
	ld	b,0
	ld	hl,DERR_TAB-E_FRSTER
	add	hl,bc
	ld	a,(hl)
	ld	e,a
	cp	DERFST	/* Error codes known to MSX BASIC? */
	jr	c,GO_ERROR	/* yes, file #0 will be closed by MSX-BASIC. */
DOS_UNKNOWN:

/* DERMAK only defines the error code; the "J&ERRNAM: ld e,ERRNAM" */
/* entry points (chained with 'LD BC' skip instructions) are written */
/* below only for the errors that are actually raised that way. */

/* Disk-BASIC errors */

DERBAT = 60
DERBFM = 61
DERBDN = 62
DERBTS = 63
DERFSO = 64
DERFAE = 65
DERFUL = 66
DERTMF = 67
DERFWP = 68
DERIOE = 69
DEROFF = 70
DERRAD = 71
DERFWR = 72
DERDAE = 73
DERDNF = 74
DERRAE = 75

ERRIDR = 76
ERRIDV = 77
ERRIPA = 78
ERRPUS = 79

ERRFIM = 80
ERRBFS = 81
ERRICL = 82
ERRINI = 83

DERLST = 84-1

	.db	1	/* 'LD BC' instruction (skip next 2 bytes) */
JDERBFM:
	ld	e,DERBFM
	.db	1	/* 'LD BC' instruction (skip next 2 bytes) */
JDERBDN:
	ld	e,DERBDN

	xor	a	/* clear NLONLY so that file #0 is closed */
	ld	(NLONLY),a
	push	de	/* save error code */
	ld	ix,CLSFIL
	call	DO_CALBAS	/* close file #0 */
	pop	de
	jr	GO_ERROR

/* MSX BASIC errors */

GO_ERROR_A:
	ld	e,a
GO_ERROR:
	.db	1
JSTERR:
	ld	e,ERRST
	.db	1	/* skip 2 bytes */
JTMERR:
	ld	e,ERRTM
	.db	1	/* skip 2 bytes */
JOMERR:
	ld	e,ERROM
	.db	1	/* skip 2 bytes */
JFCERR:
	ld	e,ERRFC
	.db	1	/* skip 2 bytes */
JSNERR:
	ld	e,ERRSN
	.db	1	/* skip 2 bytes */

JDERFOV:
	ld	e,ERRFOV
	.db	1	/* skip 2 bytes */
#if DEBUG
JDERIER:
	ld	e,ERRIER
	.db	1	/* skip 2 bytes */
#endif
JDERFAO:
	ld	e,ERRFAO
	.db	1	/* skip 2 bytes */
JDERBFN:
	ld	e,ERRBFN
	.db	1	/* skip 2 bytes */
JDERFNO:
	ld	e,ERRFNO

	ld	a,(DOS_VER)
	or	a
	ret	z	/* Return if this is called via GETERR in DOS 1 mode */

	xor	a	/* always clear binary mode flag */
	ld	(FLBMEM),a
	ld	ix,ERROR
DO_CALBAS:
	call	CALBAS
	ei	/* make sure interrupt is enabled */
	ret

/* make sure of a proper token */

SYNCHR:
	call	CHRGOT
	ex	(sp),hl
	cp	(hl)	/* same with specified character? */
	jr	nz,JSNERR	/* no, syntax error */
	inc	hl	/* update return address */
	ex	(sp),hl
	inc	hl

/* re-get current token */

CHRGOT:
	dec	hl

/* get next token */

CHRGET:
	ld	ix,CHRGTR
	jr	DO_CALBAS

/* H.PARDEV */

/* This hook is to intercept the interpretation of a file name. */
/* This routine is entered as shown below. */

/* NAMSCN: */
/* | */
/* push	hl */
/* | */
/* call	PARDEV */
/* | */
/* ret */

/* PARDEV: */
/* call	H.PARD */
/* | */
/* ret */

/* H.PARD: */
/* CALLF	PARDEV (this routine) */
/* ret */

/* E register holds the length of a file specifier, and HL is a pointer */
/* to it. E register is guaranteed to be non-zero. */

/* STRATEGY: */

/* If a ':' is found and it is not 2nd character of the string, */
/* we know the string specifies a built-in or add-on */
/* device, so directly returns to the caller of this hook. */

/* Otherwise, we know the string specifies a disk drive. */
/* The caller of NAMSCN is checked to see if it is called from */
/* BLOAD or BSAVE. If so, the return address into the caller of */
/* NAMSCN (i.e., BLOAD or BSAVE) is changed by an appropriate */
/* RAM routine which calls disk BASIC 2's special BLOAD/BSAVE */
/* routine. */
/* In order to allow disk BASIC 2 to use a full path name in its */
/* file specification, the whole string is copied to PATHNAM. */
/* This is not the end. Some existing applications call NAMSCN */
/* and/or PARDEV to parse file/device name. In order to allow */
/* such programs to work properly, FILNAM and drive name must */
/* also be set. This is done by returning into NAMSCN with proper */
/* string pointer and character count. Care must be taken not to */
/* pass illegal characters (such as '\') to NAMSCN so that */
/* 'Bad file name' error does not occur. */

PARDEV:
HK_PARDEV:
	ei
	ld	a,58
	cp	(hl)	/* is first character colon? */
	jr	z,JDERBFN	/* yes, give bad file name error to fix */
/* the ROM BASIC's bug */
	push	hl	/* save pointer to file specifier */
	push	de
	ld	a,e
	cp	63+1	/* too long? */
	jr	nc,JDERBFN	/* yes */
	ld	c,e	/* set length */
	ld	b,0
	ld	de,(PATHNAM)	/* set destination */
	push	bc
	push	de
	ldir	/* store in PATHNAM */
	xor	a	/* make it ASCIZ */
	ld	(de),a

	pop	hl	/* insure nul characters are not included */
	pop	bc	/* for later processing */
	cpir
	jr	z,JDERBFN

	ld	c,_PARSE
	call	PATH_BDOSE
	ld	a,(de)
	cp	58	/* terminated with a colon? */
	jr	nz,IS_DISK_FILE
	pop	de	/* not a disk file name, let ROM handle it */
	pop	hl
	ret

IS_DISK_FILE:
	bit	2,b	/* drive name specified? */
	jr	nz,HAVE_DRIVE
	ld	c,0	/* default drive if none parsed */
HAVE_DRIVE:
	ld	a,b
	and	194	/* are directory path, "." or ".." parsed? */
	jr	z,OLD_FORMAT	/* none, an old file name format */

	ld	a,(de)	/* error if the file name is not nul terminated. */
	or	a
	jr	nz,JDERBFN
	pop	de
	ld	e,a
	push	de	/* fake none left */
	push	bc	/* save drive */
	jr	RET_ASIS

OLD_FORMAT:

/* Now we know the file name is in OLD (DOS1) format. */
/* We have to check if a file name is longer than 8 characters */
/* without a period. If so, a period must be inserted. */

/* ex.	"ABCDEFGHIJK" -> "ABCDEFGH.IJK" */

	pop	de
	pop	hl
	ld	ix,(PATHNAM)
	bit	2,b	/* drive name specified? */
	jr	z,NO_DRIVE	/* jump with A=0 if not */
	inc	hl	/* skip drive name */
	inc	hl
	dec	e
	dec	e
	inc	ix
	inc	ix
NO_DRIVE:
	push	hl
	push	de
	push	bc	/* save drive number */

	inc	e
	dec	e
	jr	z,RET_ASIS	/* skip if drive only */

	ld	c,e
	ld	a,(hl)	/* get first letter of a field */
	cp	32	/* space? */
	jp	z,JDERBFN	/* yes, illegal name */
	ld	b,8	/* maximum length for a main file name */
	call	DO_FIELD
	jr	z,MODIFY_END

	bit	1,d	/* if the last character parsed was the first */
	jr	z,NOT_DBCS	/* byte of DBCS, back up the character */
	dec	ix	/* to keep compatibility with NAMSCN. */
NOT_DBCS:
	ld	a,46
	ld	(ix),a	/* insert '.' */
	inc	ix
	cp	(hl)
	jr	nz,NOT_DOT
	inc	hl
	dec	c
	jr	z,MODIFY_END
NOT_DOT:
	ld	b,3	/* parse the extension of the file name */
	call	DO_FIELD
	jr	z,MODIFY_END	/* done if parsed to the end */
	ld	a,(hl)	/* otherwise, allow only space character as a */
	cp	32	/* terminator and ignore garbage after that */
	jp	nz,JDERBFN
	ld	c,0

MODIFY_END:
	ld	(ix),c	/* make it ASCIZ */
RET_ASIS:
	ld	a,(MASTER_SLOT)
	add	a,a
	ld	hl,12	/* assume not expanded */
	jr	nc,PNOEXT	/* good assumption */
	ld	l,12+EXPSTK
PNOEXT:
	add	hl,sp

/* now, HL points to a stack entry shown below */

/* caller of NAMSCN */
/* text pointer */
/* caller of PARDEV	(i.e., NAMSCN) */
/* HL ->	caller of H.PARD	(i.e., PARDEV) */

	ld	de,RETURN
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	inc	hl

/* see if NAMSCN is called by BLOAD/BSAVE, if so modify return address */
/* into the caller of NAMSCN */

	ld	e,(hl)	/* get caller of NAMSCN */
	inc	hl
	ld	d,(hl)
	push	hl	/* save pointer to stack */
	ld	hl,RBSAVE+3
	rst	0x20
	ld	bc,(BSVCHK)	/* assume so */
	jr	z,BSVENT	/* yes */
	ld	hl,RBLOAD+3
	rst	0x20
	ld	bc,(BLDCHK)	/* assume so */
	jr	z,BSVENT	/* yes */
	ld	c,e
	ld	b,d
BSVENT:
	pop	hl
	ld	(hl),b	/* re-write return address */
	dec	hl
	ld	(hl),c

/* return modified file name to the caller */

	pop	bc	/* restore drive number (0 => default) */
	ld	a,c
	or	a	/* set default flag */
	call	nz,VAL_DRV	/* generate 'bad drive' error if it is the case */
	pop	de	/* restore length of file name */
	pop	hl	/* restore pointer to file name */
	ret

DO_FIELD:
	ld	d,1	/* b0=1 => suppress upper casing */
IN_FIELD:
	push	hl
	push	bc
	ld	e,(hl)
	ld	c,_CHKCHR	/* check the character in anticipation */
	call	BDOSE
	pop	bc
	pop	hl
	ld	a,e
	bit	4,d	/* valid file name character? */
	jr	nz,SPACE_CHK
	ld	(ix),a
	inc	ix
	inc	hl
	dec	c	/* end of path name? */
	ret	z
	djnz	IN_FIELD
	ret	/* NZ => something follows */

SPACE_LOOP:
	ld	a,(hl)
SPACE_CHK:
	cp	32	/* space? */
	ret	nz	/* NZ => something follows (maybe '.') */
	inc	hl
	dec	c	/* end of path name? */
	ret	z	/* Z => field terminated normally */
	djnz	SPACE_LOOP
	ret	/* NZ => something follows (maybe '.') */

NODEV:
HK_NODEV:
	ei
	ld	a,0	/* default is currently selected drive */
	ret

ERRPRT:
HK_ERRPRT:
	ei	/* make sure interrupts not inhibited */
	ld	a,e	/* get error code */
	sub	DERFST	/* disk error? */
	ret	c	/* no */
	cp	DERLST-DERFST+1	/* disk error? */
	ret	nc	/* no */
	inc	a	/* start with 1 for DJNZ */
	ld	b,a	/* B = message number */
	ld	de,MSGTMP	/* copy string to system area */
	jp	DSKERRMSG	/* In bank 1 (vector in bank.inc) */

/* Remove hook return */

REMHOK:
	ei
	push	hl
	push	af
	ld	a,(MASTER_SLOT)
	add	a,a	/* in expanded slot? */
	ld	hl,12	/* assume not */
	jr	nc,REMPRM	/* good assumption */
	ld	l,12+EXPSTK
REMPRM:
	add	hl,sp	/* point to where the return address of */
/* hook is stored */
	push	de
	ld	de,RETURN
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	de
	pop	af
	pop	hl
	ret

/* MUL16        [BC]=[BC]*[DE].       Preserves DE, IX, IY. */
/* MULADD    [HL:BC]=[BC]*[DE]+[HL].  Preserves DE, IX, IY. */

/* public	MUL16,MULADD */
MUL16:
/* call	H.MUL16 */
	ld	hl,0
MULADD:
	ld	a,17
SHFMUL:
	rr	b
	rr	c
	dec	a
	ret	z
	jr	nc,NOADD
	add	hl,de
NOADD:
	rr	h
	rr	l
	jr	SHFMUL

#if 0
#endif
__endasm;
