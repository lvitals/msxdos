/* RAMDISK.DRV: an example RAM-loadable driver (by Zetaman), in C for
 * alefc: a 14 KB RAM
 * disk in the driver's own segment, a timer hook that blinks CAPS, a
 * CALL PRINT("text") command and a small UNAPI API on EXTBIO.  Linked at
 * 4100h (--org) and loaded by DEVICE= in CONFIG.SYS or by DRVROP.COM.
 * The driver SDK constants it uses are inlined below. */


__asm
	.text

/*============================================================================= */

/* Example of RAM loadable driver. */

/* Demonstrates the features that can be implemented by drivers loaded in RAM: */

/* - Implements a small (14K) RAM disk using the driver's own segment space. */
/* - Hooks to the timer interrupt to make the CAPS LOCK led blink. */
/* - Implements a CALL PRINT("string") command that just prints the passed string. */
/* - Hooks to EXTBIO and provides a hook to implement a simple UNAPI API */
/*   (specification identifier: SIMPLE_MATH) with three functions: */
/*   get API info, add, and multiply. */
/* - If additional data is supplied at install time, the first byte is returned */
/*   as part of the driver name (1 to 9 are supported only); otherwise 0 is used. */

/* Not implemented: BASIC devices handler (aka OPEN "XYZ:"), */
/* the implementation would be similar to the OEMSTAT handler. */

/* This driver is designed to be loaded into a mapped RAM segment */
/* via CALL IDRIVER or DRVROP.COM. */

/* To build: N80 driver.mac RAMDRIVR.DRV */

/* To install and automatically map a drive letter to the RAM disk use one of: */

/* CALL IDRIVER("RAMDRIVR.DRV", 1) */
/* DRVROP.COM i RAMDRIVR.DRV /m */

/*============================================================================= */


/*--- Constants */

/* --- driver_result_codes.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Result codes returned by the DRIVER/DEVICE_QUERY driver routines (in register A). */

/*----------------------------------------------------------------------------- */


RESULT_OK = 0	/*Subfunction completed successfully */
RESULT_TRUNCATED_STRING = 1	/*Returned string was truncated */
RESULT_INVALID_DEVICE = 2	/*Specified device is invalid */
RESULT_INIT_ERROR = 3	/*Driver initialization failed */
RESULT_NOT_IMPLEMENTED = 0xFF	/*Subfunction not implemented */
/* (treated as success with default values) */

/* --- end of driver_result_codes.inc --- */

DATA_START = 0x4800	/*Start of data area in segment */
TOTAL_SECTORS = 28	/*Total sectors in the disk */
SECTOR_SIZE = 512
MEDIA_BYTE = 0xF0	/*Media descriptor for unpartitioned media */

_IDEVN = 0xB5	/*Invalid device number error */
_DISK = 0xF0	/*General disk error */

ARG = 0xF847

/* --- driver_workarea.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Page 3 work area addresses that drivers are allowed (and sometimes need) */
/* to read or write directly. Standard MSX BIOS work area addresses are NOT */
/* included here, see msx_workarea.inc for those. */

/*----------------------------------------------------------------------------- */


/*----------------------------------------------------------------------------- */

/* Kernel-specific work area */


/*Address of routine to be called via CALDRV / C4PBK. */
BK4_ADD = 0xF1D0

/*Temporary storage of IX/IY around CALLB0_IX_IY calls. */
TMP_IX = 0xF1D2
TMP_IY = 0xF1D4

/*Kernel version number (e.g. 30h for 3.0). */
NXT_VER = 0xF318

/*Will be 0 in DOS 2 mode or 3 in DOS 1 mode. */
MAIN_BANK = 0xF319

/*----------------------------------------------------------------------------- */

/* Work area inherited from MSX-DOS */


/*Table of disk driver slots. */
DRVTBL = 0xFB21

/*DOS version number (high nibble = major, low nibble = minor). */
/*0 for MSX-DOS 1. */
DOS_VER = 0xF313

/*Disk-BASIC / DOS state flag. */
DOSFLG = 0xF346

/*Slot of the master driver currently being addressed. */
MASTER_SLOT = 0xF348



/* --- end of driver_workarea.inc --- */
/* --- msx_bios.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* MSX BIOS entry points commonly used by drivers. */

/* Reference: MSX2 Technical Handbook, Appendix 1 ("BIOS listing") */
/* https://github.com/Zetaman/MSX2-Technical-Handbook/blob/master/md/Appendix1.md */

/*----------------------------------------------------------------------------- */

/*Inter-slot read: A = slot, HL = addr -> A = byte */
RDSLT = 0x0C

/*Compare HL with DE (sets Z if equal, C if HL < DE) */
DCOMPR = 0x20

/*Inter-slot write: A = slot, HL = addr, E = byte */
WRSLT = 0x14

/*Inter-slot call: address in IYh:IX */
CALSLT = 0x1C

/*Enable a slot permanently */
ENASLT = 0x24

/*Console input (returns char in A) */
CHGET = 0x9F

/*Console output (A = char) */
CHPUT = 0xA2

/*Check Control-STOP key (returns Z=1 if pressed) */
CKCNTC = 0xBD

/*Call a routine in the BASIC interpreter ROM (address in IX) */
CALBAS = 0x159

/*Extended BIOS entry point. */
/*Call with D = device number, E = function number; other registers as required. */
EXTBIO = 0xFFCA

/* --- end of msx_bios.inc --- */
/* --- msx_workarea.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Standard MSX system work area addresses commonly accessed by drivers. */

/* Reference: MSX2 Technical Handbook, Appendix 4 ("Work area listing") */
/* https://github.com/Zetaman/MSX2-Technical-Handbook/blob/master/md/Appendix4.md */

/*----------------------------------------------------------------------------- */

/*Screen width for SCREEN 0 (1 byte). */
LINL40 = 0xF3AE

/*Screen width for SCREEN 1 (1 byte). */
LINL32 = 0xF3AF

/*Current screen width in characters (1 byte). */
LINLEN = 0xF3B0

/*Number of rows on current screen (1 byte). */
CRTCNT = 0xF3B1

/*Current cursor Y position (1-based). */
CSRY = 0xF3DC

/*Current cursor X position (1-based). */
CSRX = 0xF3DD

/*Function-key display flag (0 = hidden). */
CNSDFG = 0xF3DE

/*BASIC line tokenization ("crunch") buffer (318 bytes). */
KBUF = 0xF41F

/*BASIC line input buffer; commonly reused as scratch space. */
BUF = 0xF55E

/*Type of the most recent expression evaluated by FRMEVL. */
/*Values: 2=integer, 3=string, 4=single-precision, 8=double-precision. */
VALTYP = 0xF663

/*Result accumulator used by the BASIC numeric routines (FRMEVL, FRESTR, ...). */
DAC = 0xF7F6

/*BASIC "newline only" flag (set during program load to suppress output). */
NLONLY = 0xF87C

/*BASIC "string mode" flag for the line buffer. */
FLBMEM = 0xFCAE

/*Current screen mode (0..8). */
SCRMOD = 0xFCAF

/*Expanded slot flags (one byte per main slot). */
EXPTBL = 0xFCC1

/*Attributes for each slot. */
SLTATR = 0xFCC9

/*Work area address for each slot (4 bytes per slot). */
SLTWRK = 0xFD09

/*Name of the BASIC procedure being parsed by a CALL command (16 bytes). */
PROCNM = 0xFD89

/*CHPUT extension hook. */
H_CHPH = 0xFDA4

/*Extended BIOS hook validity flags. Bit 0 set => EXTBIO has been initialised */
/*and the mapper support routines are available. */
HOKVLD = 0xFB20

/* --- end of msx_workarea.inc --- */
/* --- msx_basic.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* MSX BASIC interpreter ROM routines that are useful when implementing */
/* new BASIC CALL commands. All addresses are in the BASIC interpreter ROM */
/* (page 1, "MAIN" slot); they must be invoked via CALBAS (BIOS, 0159h) */
/* so that the interpreter ROM is paged in correctly. */

/* Reference: MSX2 Technical Handbook, Chapter 2 section 4.4 */
/* ("Expansion of CMD command"). */
/* https://github.com/Zetaman/MSX2-Technical-Handbook/blob/master/md/Chapter2.md#44-expansion-of-cmd-command */

/*----------------------------------------------------------------------------- */

/*Execute one BASIC text statement */
NEWSTT = 0x4601

/*Extract one character from BASIC text (skipping spaces) */
CHRGTR = 0x4666

/*Evaluate an expression in BASIC text */
FRMEVL = 0x4C64

/*Evaluate an expression as a 1-byte integer (0..255) */
GETBYT = 0x521C

/*Evaluate an expression as a 2-byte integer */
FRMQNT = 0x542F

/*Look up a variable in the symbol table (allocating it if missing) */
PTRGET = 0x5EA4

/*Register a string value (used together with FRMEVL when evaluating strings) */
FRESTR = 0x67D0

/* --- end of msx_basic.inc --- */
/* --- rom_bank_header.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Fixed-address entry points and data items in the kernel ROM bank header */
/* (the 4000h-40FFh area, identical in every kernel bank) plus the bank */
/* switching routine. ROM drivers may use these as they see fit. */

/*----------------------------------------------------------------------------- */


/*----------------------------------------------------------------------------- */

/* * GSLOT1 - Get in A the current slot for page 1. Corrupts F. */
/*   Must be called by using CALBNK to bank 0: */
/*   xor a */
/*   ld ix,GSLOT1 */
/*   call CALBNK */

GSLOT1 = 0x402D


/*----------------------------------------------------------------------------- */

/* * RDBANK - Read a byte from another bank. */
/*   Must be called by using CALBNK to the desired bank, passing the */
/*   address to be read in HL: */
/*   ld a,bank */
/*   ld hl,address */
/*   ld ix,RDBANK */
/*   call CALBNK */

RDBANK = 0x403C


/*----------------------------------------------------------------------------- */

/* * CALLB0 - Switch to the kernel main bank (bank 0 in DOS 2 mode, bank 3 */
/*   in DOS 1 mode), call the routine whose address is in BK4_ADD, then */
/*   restore the original bank. */

/*   ROM drivers can use this directly. RAM drivers should use CALLB0_IX_IY */
/*   instead, since CALLB0 expects IX to already hold the right value */
/*   (it is loaded from BK4_ADD before the call). */

/*   Input:  (BK4_ADD) = routine address */
/*           AF, BC, DE, HL, IY passed to the routine */

CALLB0 = 0x403F


/*----------------------------------------------------------------------------- */

/* * CALBNK - Call a routine in another bank. */
/*   Must be used if the driver spans more than one bank. */
/*   Input: A = bank */
/*          IX = routine address */
/*          AF' = AF for the routine */
/*          BC, DE, HL, IY = input for the routine */

CALBNK = 0x4042


/*----------------------------------------------------------------------------- */

/* * GWORK - Get in IX the address of the SLTWRK entry for the slot in A, */
/*   which contains a pointer to the allocated page-3 work area for that */
/*   slot (0 if no work area was allocated). */
/*   If A=0, uses the slot currently switched in page 1; returns A = current */
/*   slot for page 1. Corrupts F. */
/*   Must be called by using CALBNK to bank 0: */
/*   ld a,slot */
/*   ex af,af' */
/*   xor a */
/*   ld ix,GWORK */
/*   call CALBNK */

GWORK = 0x4045


/*----------------------------------------------------------------------------- */

/* * CALLB0_IX_IY - Same as CALLB0, but takes IX and IY from page 3 RAM */
/*   (TMP_IX and TMP_IY) so that the caller can pass them through CALSLT */
/*   without losing them. Required for RAM drivers, since the interslot */
/*   call corrupts IX/IY on the way in. */

/*   Input:  (BK4_ADD) = routine address */
/*           AF, BC, DE, HL passed to the routine */
/*           (TMP_IX) = IX for the routine */
/*           (TMP_IY) = IY for the routine */

CALLB0_IX_IY = 0x404B


/*----------------------------------------------------------------------------- */

/* * K_SIZE - Address of a one-byte field that tells how many banks form */
/*   the kernel (also the first bank number of the driver). */

K_SIZE = 0x40FE


/*----------------------------------------------------------------------------- */

/* * CUR_BANK - Address of a one-byte field that holds the current bank */
/*   number paged in at page 1. */

CUR_BANK = 0x40FF


/*----------------------------------------------------------------------------- */

/* * CHGBNK - Bank switching routine, located at the end of the driver */
/*   bank (7FD0h). Selects the bank whose number is in A. */

CHGBNK = 0x7FD0


/*----------------------------------------------------------------------------- */

/* * DRIVER_EXTRA_AREA - Start of the free area at the end of the kernel */
/*   main banks (0 and 3), right before CHGBNK, that mknexrom fills with */
/*   the contents of the file passed with the /e: option. The area is */
/*   DRIVER_EXTRA_AREA_SIZE bytes long. */

DRIVER_EXTRA_AREA = 0x7ED0
DRIVER_EXTRA_AREA_SIZE = 0x100

/* --- end of rom_bank_header.inc --- */


/********************** */
/****  DRIVER CODE  *** */
/********************** */

/* (org 0x4100: the --org of the link) */

DRIVER_START:

/*--- Driver signature */

	.ascii	"MSXDOSv3_DRIVER"
	.db	0

/*--- Jump table */
/*The DIRECT_0..4 entries are omitted: they only apply to ROM drivers. */

	jp	TIMER_INT
	jp	OEMSTAT
	jp	BASDEV
	jp	DO_EXTBIO
	jp	DRIVER_QUERY
	jp	DEVICE_QUERY
	jp	CUSTOM_DRIVER_QUERY
	jp	CUSTOM_DEVICE_QUERY
	jp	READ_WRITE


/*============================================================================= */
/*  OEM statements handler (aka "BASIC CALL commands") */
/*  Implements a simple CALL PRINT("string") command that prints the passed string */
/*============================================================================= */

OEMSTAT:
/*Check if the command is "PRINT" */
	ld	de,PROCNM
	push	hl
	ld	hl,OEMSTAT_CMD
OEMSTAT_CHK:
	ld	a,(de)
	cp	(hl)
	jr	nz,OEMSTAT_NOP
	inc	de
	inc	hl
	or	a
	jr	nz,OEMSTAT_CHK
	pop	hl

/*Parse: CALL PRINT("string") */
	ld	a,(hl)
	cp	'('
	jr	nz,THROW_SYNTAX_ERROR
	inc	hl

/*Evaluate string expression */
	ld	ix,FRMEVL
	call	DRV_BASIC_ROUT

	ld	a,(VALTYP)
	cp	3	/*String? */
	jp	nz,THROW_SYNTAX_ERROR

/*Free temp string, get descriptor (save BASIC text ptr first) */
	push	hl
	ld	ix,FRESTR
	call	DRV_BASIC_ROUT	/*HL = descriptor ptr */
	ld	a,(hl)	/*String length */
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)	/*DE = string data address */
	ld	b,a	/*B = length */
	pop	hl	/*Restore BASIC text pointer */

/*Check for closing parenthesis */
	ld	a,(hl)
	cp	')'
	jr	nz,THROW_SYNTAX_ERROR
	inc	hl

/*Print the string (B=length, DE=data) */
	ld	a,b
	or	a
	jr	z,OEMSTAT_DONE
OEMSTAT_PRT:
	ld	a,(de)
	rst	0x18
	inc	de
	djnz	OEMSTAT_PRT
OEMSTAT_DONE:
	or	a	/*Clear carry (command handled) */
	ret

OEMSTAT_NOP:
	pop	hl	/*Restore BASIC text pointer */
	scf
	ret

OEMSTAT_CMD:
	.ascii	"PRINT"
	.db	0

/*--- Call a BASIC ROM routine from a RAM driver. */
/*    Input: IX = BASIC routine address. */

/*    Uses CALLB0_IX_IY (404Bh) in the kernel ROM, which loads */
/*    IX and IY from page 3 (TMP_IX/TMP_IY) then falls into CALLB0. */
/*    CALSLT to 404Bh avoids the IX conflict (CALSLT uses IX as */
/*    target address, but CALLB0_IX_IY restores it from TMP_IX). */

DRV_BASIC_ROUT:
	ld	(TMP_IX),ix
	ld	(TMP_IY),iy
	ld	ix,CALBAS
	ld	(BK4_ADD),ix
	ld	iy,(MASTER_SLOT-1)
	ld	ix,CALLB0_IX_IY
	call	CALSLT
	ei
	ret

/*--- Throw a "Syntax error" */

THROW_SYNTAX_ERROR:
/*Put the BASIC program ":error 2" in memory: */
/*3a = ":" */
/*a6 = "error" */
/*20 = " " */
/*13 = "2" (code for Syntax error) */
/*0 = end of program */
	ld	de,0
	push	de
	ld	de,0x1320
	push	de
	ld	de,0xA63A
	push	de
	ld	hl,0
	add	hl,sp

/*...and execute it. */
	ld	ix,NEWSTT
	jp	DRV_BASIC_ROUT


/*============================================================================= */
/*  BASIC devices statements handler (not implemented) */
/*============================================================================= */

BASDEV:
	scf
	ret


/*============================================================================= */
/*  DRIVER QUERY HANDLER */
/*============================================================================= */

DRIVER_QUERY:
	dec	a
	jp	z,DO_DRVQ_GET_VERSION
	dec	a
	jp	z,DO_DRVQ_GET_STRING
	dec	a
	jr	z,DQ_NOT_IMPL	/*GET_INIT_PARAMS_ROM query: not used for RAM drivers */
	dec	a
	jr	z,DQ_NOT_IMPL	/*INIT_ROM query: not used for RAM drivers */
	dec	a
	jp	z,DO_DRVQ_GET_MAX_DEVICE
	dec	a
	jp	z,DO_DRVQ_INIT_RAM
	dec	a
	jp	z,DO_DRVQ_SHUTDOWN_RAM
DQ_NOT_IMPL:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*--- Get driver version */

DO_DRVQ_GET_VERSION:
	ld	bc,0x100	/*B=major=1, C=minor=0 */
	ld	d,0	/*D=revision=0 */
	xor	a
	ret


/*--- Get driver string */

DO_DRVQ_GET_STRING:
	ld	a,b
	ld	b,d	/*B = max length */
	ex	de,hl	/*DE = dest buffer */
	dec	a
	ld	hl,STR_DRV_NAME
	jp	z,OUTPUT_STRING
	dec	a
	ld	hl,STR_DRV_AUTHOR
	jp	z,OUTPUT_STRING
	dec	a
	ld	hl,STR_HW_NAME
	jp	z,OUTPUT_STRING
	dec	a
	ld	hl,STR_HW_AUTHOR
	jp	z,OUTPUT_STRING
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*--- Get max device number */

DO_DRVQ_GET_MAX_DEVICE:
	ld	b,1	/*1 device */
	xor	a
	ret


/*--- Initialize the driver */
/*    Input: DE = print routine address */
/*           B  = RAM slot number where the driver is located */
/*           C  = RAM segment number where the driver is located */
/*   Output: A = RESULT_OK or RESULT_INIT_ERROR */
/*           B = flags (bit 0 = timer hook requested, bit 2 = EXTBIO hook requested) */

MY_SEGMENT = 0x40FE
MY_SLOT = 0x40FF

DO_DRVQ_INIT_RAM:
	ld	(MY_SEGMENT),bc

	push	de	/*Save pointer to print routine for later */

	ld	a,(0x4000)
	or	a
	jr	z,INDEX_OK
	ld	a,(0x4001)
	add	a,'0'
	ld	(INDEX),a
INDEX_OK:

/*--- Print init message */

	ld	hl,INIT_MSG
	call	PRINT_WITH_DE

/*--- Zero data area (4800h-7FFFh) */

	ld	hl,DATA_START
	ld	de,DATA_START+1
	ld	bc,0x7FFF-DATA_START	/*14335 bytes */
	ld	(hl),0
	ldir

/*--- Write boot sector at DATA_START (sector 0) */

	ld	hl,BPB_DATA
	ld	de,DATA_START
	ld	bc,BPB_DATA_END-BPB_DATA
	ldir

/*Boot signature at offset 510-511 */
	ld	hl,DATA_START+510
	ld	(hl),0x55
	inc	hl
	ld	(hl),0xAA

/*--- Initialize FAT 1 (sector 1) and FAT 2 (sector 2) */
/*    FAT12 entries 0-1: F0 FF FF */

	ld	hl,DATA_START+SECTOR_SIZE	/*FAT 1 start */
	ld	(hl),MEDIA_BYTE
	inc	hl
	ld	(hl),0xFF
	inc	hl
	ld	(hl),0xFF

	ld	hl,DATA_START+(SECTOR_SIZE*2)	/*FAT 2 start */
	ld	(hl),MEDIA_BYTE
	inc	hl
	ld	(hl),0xFF
	inc	hl
	ld	(hl),0xFF

/*Root directory (sector 3) is already zeroed. */

/*--- Print ready message and return OK */

	pop	de	/*Restore pointer to print routine */
	ld	hl,STR_READY
	call	PRINT_WITH_DE
	ld	a,1
	ld	(TIMER_CNT),a
	xor	a	/*RESULT_OK */
	ld	(TIMER_STAT),a
	ld	b,3	/*Request timer interrupt + EXTBIO handling */
	ret


/*--- Shut down driver: nothing to clean up */

DO_DRVQ_SHUTDOWN_RAM:
	ld	hl,STR_SHUTDOWN
	call	PRINT_WITH_DE
	xor	a	/*RESULT_OK */
	ret


/*============================================================================= */
/*  Timer routine: make the CAPS LOCK led blink */
/*============================================================================= */

TIMER_INTERTVAL = 30	/* Half of the blink rate (50 or 60 = 1s) */

TIMER_INT:
	ld	a,(TIMER_CNT)
	dec	a
	ld	(TIMER_CNT),a
	ret	nz

	ld	a,TIMER_INTERTVAL
	ld	(TIMER_CNT),a
	ld	a,(TIMER_STAT)
	cpl
	ld	(TIMER_STAT),a
	or	a
	jp	z,CAPSOFF
	jp	CAPSON

TIMER_CNT:
	.db	0
TIMER_STAT:
	.db	0


/*============================================================================= */
/*  Extended BIOS handler (used for UNAPI) */
/*============================================================================= */

DO_EXTBIO:
	exx
	ld	d,1
	exx
	call	_DO_EXTBIO
	exx
	ld	e,d
	push	de
	pop	iy
	exx
	ret

_DO_EXTBIO:
	push	hl
	push	bc
	push	af
	ld	a,d
	cp	0x22
	jr	nz,JUMP_OLD
	cp	e
	jr	nz,JUMP_OLD

/*Check API ID */

	ld	hl,UNAPI_ID
	ld	de,ARG
LOOP:
	ld	a,(de)
	call	TOUPPER
	cp	(hl)
	jr	nz,JUMP_OLD2
	inc	hl
	inc	de
	or	a
	jr	nz,LOOP

/*A=255: Jump to old hook */

	pop	af
	push	af
	inc	a
	jr	z,JUMP_OLD2

/*A=0: B=B+1 and jump to old hook */

	pop	af
	pop	bc
	or	a
	jr	nz,DO_EXTBIO2
	inc	b
	pop	hl
	ld	de,0x2222
	ret
DO_EXTBIO2:

/*A=1: Return A=Slot, B=Segment, HL=UNAPI entry address */

	dec	a
	jr	nz,DO_EXTBIO3
	pop	hl
	ld	a,(MY_SEGMENT)
	ld	b,a
	ld	a,(MY_SLOT)
	ld	hl,UNAPI_ENTRY
	ld	de,0x2222
	exx
	res	0,d	/*Tell the kernel to stop processing the EXTBIO call */
	exx
	ret

/*A>1: A=A-1, and jump to old hook */

DO_EXTBIO3:	/*A=A-1 already done */
	pop	hl
	ld	de,0x2222
	ret


/*--- Jump here to execute old EXTBIO code */

JUMP_OLD2:
	ld	de,0x2222
JUMP_OLD:	/*Assumes "push hl,bc,af" done */
	pop	af
	pop	bc
	pop	hl
	ret

/*--- Specification identifier (up to 15 chars) */

UNAPI_ID:
	.ascii	"SIMPLE_MATH"
	.db	0

/*--- Implementation name (up to 63 chars and zero terminated) */

APIINFO:
	.ascii	"Zetaman's RAM implementation of SIMPLE_MATH UNAPI"
	.db	0


/*============================================================================= */
/*  UNAPI entry point */
/*============================================================================= */

UNAPI_ENTRY:
	push	hl
	push	af
	ld	hl,FN_TABLE
	bit	7,a
	jr	nz,UNDEFINED

	cp	MAX_FN
	jr	z,OK_FNUM
	jr	nc,UNDEFINED

OK_FNUM:
	add	a,a
	push	de
	ld	e,a
	ld	d,0
	add	hl,de
	pop	de

	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a

	pop	af
	ex	(sp),hl
	ret

/*--- Undefined function: return with registers unmodified */

UNDEFINED:
	pop	af
	pop	hl
	ret


FN_TABLE:
FN_0:
	.dw	FN_INFO
FN_1:
	.dw	FN_ADD
FN_2:
	.dw	FN_MULT
MAX_FN = 2


/*--- Mandatory routine 0: return API information */
/*    Input:  A  = 0 */
/*    Output: HL = Descriptive string for this implementation, on this slot, zero terminated */
/*            DE = API version supported, D.E */
/*            BC = This implementation version, B.C. */
/*            A  = 0 and Cy = 0 */

FN_INFO:
	ld	bc,0x100
	ld	de,0x100
	ld	hl,APIINFO
	xor	a
	ret

/*TODO: Replace the FN_* routines below with the appropriate routines for your implementation */

/*--- Sample routine 1: adds two 8-bit numbers */
/*    Input: E, L = Numbers to add */
/*    Output: HL = Result */

FN_ADD:
	ld	h,0
	ld	d,0
	add	hl,de
	ret


/*--- Sample routine 2: multiplies two 8-bit numbers */
/*    Input: E, L = Numbers to multiply */
/*    Output: HL = Result */

FN_MULT:
	ld	hl,0
	ld	a,e
	or	a
	ret	z	/*E=0 â result is 0 (avoids DJNZ wrap to 256) */
	ld	b,e
	ld	e,l
	ld	d,0
MULT_LOOP:
	add	hl,de
	djnz	MULT_LOOP
	ret


/*============================================================================= */
/*  DEVICE QUERY HANDLER */
/*============================================================================= */

DEVICE_QUERY:
	dec	a
	jp	z,DO_DEVQ_GET_STRING
	dec	a
	jp	z,DO_DEVQ_GET_PARAMS
	dec	a
	jp	z,DO_DEVQ_GET_STATUS
	dec	a
	jp	z,DO_DEVQ_GET_AVAILABILITY
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*--- Check device number: must be 1 */
/*    Input: C = device number (1-based) */
/*    Output: A = 0 and Z if valid, A = RESULT_INVALID_DEVICE and NZ if not */

CHECK_DEVICE:
	ld	a,c
	dec	a
	ld	a,RESULT_INVALID_DEVICE
	ret	nz
	xor	a
	ret


/*--- Get device string */

DO_DEVQ_GET_STRING:
	call	CHECK_DEVICE
	ret	nz
	ld	a,b
	ld	b,d	/*B = max length */
	ex	de,hl	/*DE = dest buffer */
	cp	2	/*Medium name */
	ld	hl,STR_DEV_NAME
	jp	z,OUTPUT_STRING
	cp	4	/*Device name */
	jp	z,OUTPUT_STRING
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*--- Get device parameters */

DO_DEVQ_GET_PARAMS:
	call	CHECK_DEVICE
	ret	nz
	ld	a,h
	or	l
	jr	z,DEVP_NOINFO
	ld	(hl),0	/*+0: block device */
	inc	hl
	ld	(hl),0	/*+1: sector size low = 0 */
	inc	hl
	ld	(hl),2	/*+2: sector size high = 2 (512) */
	inc	hl
	ld	(hl),TOTAL_SECTORS	/*+3: total sectors byte 0 */
	inc	hl
	ld	(hl),0	/*+4: total sectors byte 1 */
	inc	hl
	ld	(hl),0	/*+5: total sectors byte 2 */
	inc	hl
	ld	(hl),0	/*+6: total sectors byte 3 */
	inc	hl
	ld	(hl),0	/*+7: flags = 0 (non-removable, non-floppy) */
	inc	hl
	ld	(hl),TOTAL_SECTORS	/*+8: cylinders low */
	inc	hl
	ld	(hl),0	/*+9: cylinders high */
	inc	hl
	ld	(hl),1	/*+10: heads = 1 */
	inc	hl
	ld	(hl),1	/*+11: sectors per track = 1 */
DEVP_NOINFO:
	xor	a
	ret


/*--- Get device status: always "available + not changed" */

DO_DEVQ_GET_STATUS:
	call	CHECK_DEVICE
	ret	nz
	ld	b,1	/*Status: available, not changed */
	xor	a
	ret


/*--- Get device availability: always available */

DO_DEVQ_GET_AVAILABILITY:
	call	CHECK_DEVICE
	ret	nz
	ld	b,1	/*Available */
	xor	a
	ret


/*============================================================================= */
/* CUSTOM DRIVER/DEVICE QUERY (not implemented) */
/*============================================================================= */

CUSTOM_DRIVER_QUERY:
CUSTOM_DEVICE_QUERY:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*============================================================================= */
/*  READ / WRITE SECTORS */
/*============================================================================= */
/*  Input:  Cy = 0 to read, 1 to write */
/*          A = Device number (1-based) */
/*          B = Number of sectors to read or write */
/*          C = Media descriptor byte */
/*          HL = Source or destination memory address (DTA) */
/*          DE = Address where the 4-byte sector number is stored */
/*  Output: A = Error code (0 = OK) */
/*          B = Sectors successfully transferred */

READ_WRITE:

/*--- Store direction flag (Cy: 0=read, 1=write) before anything clobbers it */

	push	af	/*Save A=device number */
	ld	a,0
	jr	nc,RW_ISRD
	ld	a,1
RW_ISRD:
	ld	(RW_DIR),a
	pop	af	/*Restore A=device number */

/*--- Validate device number (must be 1) */

	cp	1
	jr	nz,RW_BADDEV

/*--- Read 4-byte sector number from (DE) */

	push	bc	/*Save B=count */
	push	hl	/*Save buffer */

	ex	de,hl	/*HL = sector number pointer */
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	or	(hl)	/*Check bytes 2-3 */
	or	d	/*Check byte 1 */
	jr	nz,RW_BADSEC	/*Sector number >= 256 */

	ld	a,e	/*A = sector number (low byte) */
	cp	TOTAL_SECTORS
	jr	nc,RW_BADSEC

	pop	hl	/*HL = buffer */
	pop	bc	/*B = count */

/*--- Transfer loop */
/*    Registers: HL=buffer, E=sector, D=transferred, B=remaining */

	ld	d,0	/*D = sectors successfully transferred */
	ld	e,a	/*E = current sector number */

RW_LOOP:
	ld	a,b
	or	a
	jr	z,RW_DONE	/*All requested sectors done */

	ld	a,e
	cp	TOTAL_SECTORS
	jr	nc,RW_DONE	/*Past end of disk */

/*--- Calculate data address: DATA_START + sector * 512 */

	push	bc	/*Save B=remaining */
	push	de	/*Save D=transferred, E=sector */
	push	hl	/*Save buffer */

	ld	h,e
	ld	l,0	/*HL = sector * 256 */
	add	hl,hl	/*HL = sector * 512 */
	ld	bc,DATA_START
	add	hl,bc	/*HL = data address in segment */
	ex	de,hl	/*DE = data address */

	pop	hl	/*HL = buffer */

/*--- Copy 512 bytes in the right direction */

	ld	a,(RW_DIR)
	or	a
	jr	nz,RW_WR

/*Read: segment â buffer. HL=buffer(dest), DE=segment(src) */
	ex	de,hl	/*HL = segment, DE = buffer */
	ld	bc,SECTOR_SIZE
	ldir
	ex	de,hl	/*HL = updated buffer pointer */
	jr	RW_NEXT

RW_WR:
/*Write: buffer â segment. HL=buffer(src), DE=segment(dest) */
	ld	bc,SECTOR_SIZE
	ldir	/*HL = updated buffer pointer */

RW_NEXT:
	pop	de	/*D=transferred, E=sector */
	pop	bc	/*B=remaining */
	inc	e	/*Next sector */
	inc	d	/*One more transferred */
	dec	b	/*One less remaining */
	jr	RW_LOOP

RW_DONE:
	ld	b,d	/*B = sectors transferred */
	xor	a	/*A = 0 (no error) */
	ret

RW_BADDEV:
	ld	a,_IDEVN
	ld	b,0
	ret

RW_BADSEC:
	pop	hl
	pop	bc
	ld	a,_DISK
	ld	b,0
	ret

RW_DIR:
	.db	0	/*0 = read, 1 = write */


/*============================================================================= */
/*  HELPERS */
/*============================================================================= */

/* --- output_string.asm (driver SDK) --- */

/*----------------------------------------------------------------------------- */

/* Copy a zero-terminated string to a destination buffer with a length limit. */
/* The terminator zero is included in the maximum length; if the source string */
/* does not fit, the destination is truncated and zero-terminated. */

/* Input:  HL = Source string (zero-terminated) */
/*         DE = Destination buffer */
/*         B  = Maximum length including the terminator */
/* Output: A  = RESULT_OK or RESULT_TRUNCATED_STRING */
/*         DE = Pointer to the terminator zero in the destination */
/*              (undefined when B=0 since no terminator could be written) */
/* Modifies: AF, B, DE, HL */

#if 0
#endif

OUTPUT_STRING:
	ld	a,b
	or	a
	jr	nz,OUTPUT_STRING_LOOP
	ld	a,RESULT_TRUNCATED_STRING
	ret

OUTPUT_STRING_LOOP:
	ld	a,(hl)
	or	a
	ld	(de),a
	ret	z	/*A=0=RESULT_OK */

	inc	hl
	inc	de
	djnz	OUTPUT_STRING_LOOP

	dec	de
	xor	a
	ld	(de),a
	ld	a,RESULT_TRUNCATED_STRING
	ret

/* --- end of output_string.asm --- */


/*--- Print zero-terminated string via character output routine */
/*    Input: HL = string, DE = character output address */
/*    Trashes: AF, HL, IX */

PRINT_WITH_DE:
	push	de
	ld	de,0xC300	/*JP opcode + 00 */
	push	de
	ld	ix,1
	add	ix,sp	/*IX -> JP <charout> trampoline on stack */
	call	PRINT_HL
	pop	de
	pop	de
	ret


/*--- Print zero-terminated string */
/*    IX must point to a JP <charout> trampoline */

PRINT_HL:
	ld	a,(hl)
	or	a
	ret	z
	call	JP_IX
	inc	hl
	jr	PRINT_HL

JP_IX:
	jp	(ix)


/*--- Turn the CAPS LOCK led on or off */

CAPSON:
	in	a,(0xAA)
	and	191
	out	(0xAA),a
	ret

CAPSOFF:
	push	af
	in	a,(0xAA)
	or	64
	out	(0xAA),a
	pop	af
	ret

/*--- Convert a character to upper-case if it is a lower-case letter */

TOUPPER:
	cp	'a'
	ret	c
	cp	'z'+1
	ret	nc
	and	0xDF
	ret

/*============================================================================= */
/*  DATA */
/*============================================================================= */


STR_DRV_NAME:
	.ascii	"Simple RAM disk driver #"
INDEX:
	.db	"0", 0
STR_DRV_AUTHOR:
	.ascii	"Zetaman"
	.db	0
STR_HW_NAME:
	.ascii	"RAM disk"
	.db	0
STR_HW_AUTHOR:
	.ascii	"N/A"
	.db	0
STR_DEV_NAME:
	.ascii	"RAM disk"
	.db	0

INIT_MSG:
	.db	13, 10
	.ascii	"MSXDOS RAM disk driver v1.0"
	.db	13, 10
	.ascii	"by Zetaman"
	.db	13, 10, 0

STR_READY:
	.ascii	"12KB RAM disk ready"
	.db	13, 10, 0

STR_SHUTDOWN:
	.ascii	"RAM disk driver unloaded"
	.db	13, 10, 0

/*--- Boot sector data for the RAM disk */

BPB_DATA:
	.db	0xEB, 0xFE, 0x90	/*+0: JMP $, NOP (boot jump) */
	.ascii	"NXTRDISK"	/*+3: OEM name (8 bytes) */
	.dw	SECTOR_SIZE	/*+11: bytes per sector */
	.db	1	/*+13: sectors per cluster */
	.dw	1	/*+14: reserved sectors (boot) */
	.db	2	/*+16: number of FATs */
	.dw	16	/*+17: root directory entries */
	.dw	TOTAL_SECTORS	/*+19: total sectors */
	.db	MEDIA_BYTE	/*+21: media descriptor */
	.dw	1	/*+22: sectors per FAT */
	.dw	1	/*+24: sectors per track (dummy) */
	.dw	1	/*+26: heads (dummy) */
	.dw	0,0	/*+28: hidden sectors (32-bit) */
	.dw	0,0	/*+32: total sectors large (32-bit, 0=use 16-bit) */
BPB_DATA_END:

/*============================================================================= */


__endasm;
