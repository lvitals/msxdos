

__asm
	.text
/* Driver for the Sunrise IDE interface */

/* Version 0.1.8 */
/* By Zetaman */
/* By Piter Punk */
/* By FRS */

/*MASTER_ONLY constant must be defined externally to generate the master-only variant. */

/* (org 0x4000 in a ROM; a .DRV is linked at 4100h) */
DRV_START:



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

/* --- driver_driver_queries.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Subfunction codes for the DRIVER_QUERY driver routine. */

/* Includers should wrap this file in `module DRIVER_QUERY ... endmod` so the */
/* constants are accessed externally as `DRIVER_QUERY.NAME` (avoiding */
/* collisions with the device-level query codes that share short names like */
/* GET_STRING). */

/*----------------------------------------------------------------------------- */


GET_VERSION = 1	/*Get driver version */
GET_STRING = 2	/*Get driver string */
GET_INIT_PARAMS_ROM = 3	/*Get ROM driver initialization parameters */
INIT_ROM = 4	/*Initialize a ROM-loaded driver */
GET_MAX_DEVICE = 5	/*Get maximum device number */
INIT_RAM = 6	/*Initialize a RAM-loaded driver */
SHUTDOWN_RAM = 7	/*Shut down a RAM-loaded driver */

/*Sub-string codes for the GET_STRING query (in register B). */

STR_DRIVER_NAME = 1	/*Driver name string */
STR_DRIVER_AUTHOR = 2	/*Driver author name */
STR_HARDWARE_NAME = 3	/*Hardware name */
STR_HARDWARE_AUTHOR = 4	/*Hardware author name */
STR_SERIAL_NUMBER = 5	/*Serial number */

/*----------------------------------------------------------------------------- */

/* Input flags for GET_INIT_PARAMS_ROM and INIT_ROM (in register C). */
/* Both queries receive the same flag set; the kernel passes the user's boot */
/* choices through to the driver so it can adapt its initialization. */


/*Bit 5: set if the user is requesting a reduced drive count (e.g. by holding */
/*the 5 key during boot). */
INFLAG_REDUCED_DRIVES = 5
INFLAGM_REDUCED_DRIVES = 1 << INFLAG_REDUCED_DRIVES

/*----------------------------------------------------------------------------- */

/* Output flags from GET_INIT_PARAMS_ROM (returned in register B). */
/* The driver tells the kernel which system hooks it wants installed. */


/*Bit 0: set if the kernel should call the driver's TIMI entry on every timer */
/*interrupt. */
OUTFLAG_HOOK_TIMER = 0
OUTFLAGM_HOOK_TIMER = 1 << OUTFLAG_HOOK_TIMER

/*Bit 1: set if the kernel should chain the driver into the EXTBIO hook. */
OUTFLAG_HOOK_EXTBIO = 1
OUTFLAGM_HOOK_EXTBIO = 1 << OUTFLAG_HOOK_EXTBIO

/* --- end of driver_driver_queries.inc --- */

/* --- driver_device_queries.inc (driver SDK) --- */
/*----------------------------------------------------------------------------- */

/* Subfunction codes for the DEVICE_QUERY driver routine. */

/* Includers should wrap this file in `module DEVICE_QUERY ... endmod` so the */
/* constants are accessed externally as `DEVICE_QUERY.NAME` (avoiding */
/* collisions with the driver-level query codes that share short names like */
/* GET_STRING). */

/*----------------------------------------------------------------------------- */


GET_STRING = 1	/*Get device information string */
GET_PARAMS = 2	/*Get device parameters */
GET_STATUS = 3	/*Get device status */
GET_AVAILABILITY = 4	/*Get device availability */
GET_FORMAT_CHOICES = 5	/*Get format choices */
DO_FORMAT = 6	/*Format the device */
STOP_MOTOR = 7	/*Stop the device motor */
READ_BEFORE_INIT = 8	/*Read device sectors before the driver is initialized */

/*Bits of the flags byte (at +7) returned by the GET_PARAMS query. */

PARAMF_REMOVABLE = 0	/*The device is removable */
PARAMF_READ_ONLY = 1	/*The device is read only */
PARAMF_FLOPPY = 2	/*The device is a floppy disk drive */
PARAMF_NO_AUTOMAP = 3	/*Don't use the device for partition automapping */
PARAMF_NO_PSTOR = 4	/*Don't use the device for persistent storage */

/*Sub-string codes for the GET_STRING query (in register B). */

STR_MANUFACTURER = 1	/*Manufacturer name */
STR_MEDIUM_NAME = 2	/*Medium name (obtained from the medium itself) */
STR_SERIAL_NUMBER = 3	/*Serial number */
STR_DEVICE_NAME = 4	/*Device name (provided by the driver) */

/* --- end of driver_device_queries.inc --- */

TESTADD = 0xF3F5

/*A few Panasonic FS machines uses the area around C000-C400 at boot time, */
/*so better to not use C000; C400 will do. */
TEMP_WORK = WRKTEMP_AREA	/* (MSXDOS: in the segment) */

/*----------------------------------------------------------------------------- */

/* Driver configuration constants */


/*Driver version */

VER_MAIN = 0
VER_SEC = 1
VER_REV = 8


/*Miscellaneous configuration */
PIOMODE3 = 0xFFFF	/* Configure devices to work on PIO MODE 3 */


/*This is a very barebones driver. It has important limitations: */
/*- CHS mode not supported, disks must support LBA mode. */
/*- 48 bit addresses are not supported */
/*  (do the Sunrise IDE hardware support them anyway?) */
/*- ATAPI devices not supported, only ATA disks. */


/*----------------------------------------------------------------------------- */

/* IDE registers and bit definitions */

IDE_BANK = 0x4104	/*bit 0: enable (1) or disable (0) IDE registers */
/*bits 5-7: select 16K ROM bank */
IDE_DATA = 0x7C00	/*Data registers, this is a 512 byte area */
IDE_ERROR = 0x7E01	/*Error register */
IDE_FEAT = 0x7E01	/*Feature register */
IDE_SECCNT = 0x7E02	/*Sector count */
IDE_SECNUM = 0x7E03	/*Sector number (CHS mode) */
IDE_LBALOW = 0x7E03	/*Logical sector low (LBA mode) */
IDE_CYLOW = 0x7E04	/*Cylinder low (CHS mode) */
IDE_LBAMID = 0x7E04	/*Logical sector mid (LBA mode) */
IDE_CYHIGH = 0x7E05	/*Cylinder high (CHS mode) */
IDE_LBAHIGH = 0x7E05	/*Logical sector high (LBA mode) */
IDE_HEAD = 0x7E06	/*bits 0-3: Head (CHS mode), logical sector higher (LBA mode) */
IDE_STATUS = 0x7E07	/*Status register */
IDE_CMD = 0x7E07	/*Command register */
IDE_DEVCTRL = 0x7E0E	/*Device control register */

/* Bits in the error register */

UNC = 6	/*Uncorrectable Data Error */
WP = 6	/*Write protected */
MC = 5	/*Media Changed */
IDNF = 4	/*ID Not Found */
MCR = 3	/*Media Change Requested */
ABRT = 2	/*Aborted Command */
NM = 1	/*No media */

M_ABRT = 4	/*(1 SHL ABRT) */

/* Bits in the head register */

DEV = 4	/*Device select: 0=master, 1=slave */
LBA = 6	/*0=use CHS mode, 1=use LBA mode */

M_DEV = 16	/*(1 SHL DEV) */
M_LBA = 64	/*(1 SHL LBA) */

/* Bits in the status register */

BSY = 7	/*Busy */
DRDY = 6	/*Device ready */
DF = 5	/*Device fault */
DRQ = 3	/*Data request */
ERR = 0	/*Error */

M_BSY = 128	/*(1 SHL BSY) */
M_DRDY = 64	/*(1 SHL DRDY) */
M_DF = 32	/*(1 SHL DF) */
M_DRQ = 8	/*(1 SHL DRQ) */
M_ERR = 1	/*(1 SHL ERR) */

/* Bits in the device control register register */

nIEN = 1	/*Disable interrupts */
SRST = 2	/*Software reset */

M_nIEN = 2	/*(1 SHL nIEN) */
M_SRST = 4	/*(1 SHL SRST) */

/* IDE commands */

ATACMD_PRDSECTRT = 0x20
ATACMD_PWRSECTRT = 0x30
ATACMD_DEVDIAG = 0x90
ATACMD_IDENTIFY = 0xEC
ATACMD_SETFEATURES = 0xEF

ATAPICMD_RESET = 0x08
ATAPICMD_PACKET = 0xA0
ATAPICMD_IDENTPACKET = 0xA1

PACKETCMD_RQSENSE = 0x03
PACKETCMD_RDCAPACITY = 0x25	/* Read the media capacity */
PACKETCMD_READ10 = 0x28	/* Read sectors (16bit) */
PACKETCMD_READ12 = 0xA8	/* Read sectors (32bit) */
PACKETCMD_WRITE10 = 0x2A	/* Write sectors (16bit) */
PACKETCMD_WRITE12 = 0xAA	/* Write sectors (32bit) */
PACKETCMD_GTMEDIASTAT = 0xDA	/* Get media status */


/*----------------------------------------------------------------------------- */

/* Standard BIOS entries */
CALSLT = 0x001C
DCOMPR = 0x0020	/* Compare register pairs HL and DE */
INITXT = 0x006C
CHSNS = 0x009C	/* Sense keyboard buffer for character */
CHGET = 0x009F	/* Get character from keyboard buffer */
BREAKX = 0x00B7	/* Check CTRL-STOP key directly */
CLS = 0x00C3	/* Chamar com A=0 */
ERAFNK = 0x00CC	/* Erase function key display */
SNSMAT = 0x0141	/* Read row of keyboard matrix */
KILBUF = 0x0156	/* Clear keyboard buffer */
EXTROM = 0x015F
CHGCPU = 0x0180
GETCPU = 0x0183

/* subROM functions */
SDFSCR = 0x0185
REDCLK = 0x01F5

/* System variables */
MSXVER = 0x002D
LINL40 = 0xF3AE	/* Width */
LINLEN = 0xF3B0
BDRCLR = 0xF3EB
BASROM = 0xFBB1
INTFLG = 0xFC9B
JIFFY = 0xFC9E
SCRMOD = 0xFCAF
EXPTBL = 0xFCC1


/*----------------------------------------------------------------------------- */

/* Work area definition */

/*+0: Device and logical units types for master device */
/*    bits 0,1: Device type */
/*              00: No device connected */
/*              01: ATA hard disk, CHS only */
/*              10: ATA hard disk, LBA supported */
/*              11: ATAPI device */
/*    bits 2,3: Device type for LUN 1 on master device */
/*              00: Block device, non-removable */
/*              01: Block device, removable */
/*              10: Other, non removable */
/*              11: CD-ROM */
/*    bits 4,5: Device type for LUN 2 on master device */
/*    bits 6,7: Device type for LUN 3 on master device */
/*    Inside DRV_INIT only: b7=1 error detected on diagnostics */
/*                   b6~b0: reported error code */

/*+1: Logical unit types for master device */
/*    bits 0,1: Device type for LUN 4 on master device */
/*    bits 2,3: Device type for LUN 5 on master device */
/*    bits 4,5: Device type for LUN 6 on master device */
/*    bits 6,7: Device type for LUN 7 on master device */

/*+2,3: Reserved for CHS data for the master device (to be implemented) */

/*+4..+7: Same as +0..+3, for the slave device */

/* Note: Actually, due to driver limitations, currently only the */
/* "device type" bits are used, and with possible values 00 and 10 only. */
/* LUN type bits are always 00. */


/*--- These macros allow defining a struct with fields of a given size, */
/*    a constant will be generated for each field with the format "structname.fieldname". */
/*    They will also have a BASE, FIELD and _SIZE fields. */

/** Macro start */


/** Macro end */


/** Macro field */



DEVINFO_BASE = 0
DEVINFO_t321D = 0
DEVINFO_t7654 = 1
/*CHSRESERVED	ds 2	; Disabled to save space. 2 bytes won't be enough anyway */
DEVINFO_SECTSIZE = 2	/* Sector size for this device */
DEVINFO_pBASEWRK = 4	/* Cache pointer to go back to the base of the work area */
DEVINFO_END = 6
DEVINFO__SIZE = 6


WRKAREA_BASE = 0
WRKAREA_BLKLEN = 0	/* Size of the block to be copied. ***Must be */
/* \the first element of the WRKAREA */
WRKAREA_PCTBUFF = 2	/* Buffer to send ATAPI PACKET commands */
WRKAREA_LDIRHLPR = 18	/* LDIR data transter helper routine. This is */
/* in RAM to speed up the R800 copy a lot. */
WRKAREA_MASTER = 26	/* Offset to the MASTER data structure */
WRKAREA_SLAVE = 32	/* Offset to the SLAVE data structure */
/* \*** It must follow the MASTER DEVINFO */
WRKAREA_STRBUFF = 38	/* Scratch buffer used by the DEVICE_QUERY GET_STRING */
/* compatibility wrapper (64 bytes of string content */
/* plus a trailing terminator). */
WRKAREA_END = 103
WRKAREA__SIZE = 103


WRKTEMP_BASE = 0
WRKTEMP_pDEVMSG = 0	/* Pointer to the text "Master:" or "Slave:" */
WRKTEMP_BUFFER = 2	/* Buffer for the IDENTIFY info */
WRKTEMP_END = 514
WRKTEMP__SIZE = 514

/* ATAPI/SCSI packet structures */
PCTRW10_BASE = 0
PCTRW10_OPCODE = 0
PCTRW10_OPTIONS = 1
PCTRW10_LBA = 2
PCTRW10_GROUP = 6
PCTRW10_LENGHT = 7
PCTRW10_CONTROL = 9
PCTRW10_END = 10
PCTRW10__SIZE = 10

PCTRW12_BASE = 0
PCTRW12_OPCODE = 0
PCTRW12_OPTIONS = 1
PCTRW12_LBA = 2
PCTRW12_LENGHT = 6
PCTRW12_GROUP = 10
PCTRW12_CONTROL = 11
PCTRW12_END = 12
PCTRW12__SIZE = 12




/*----------------------------------------------------------------------------- */

/* Error codes for DEV_RW and DEV_FORMAT */


_NCOMP = 0xFF
_WRERR = 0xFE
_DISK = 0xFD
_NRDY = 0xFC
_DATA = 0xFA
_RNF = 0xF9
_WPROT = 0xF8
_UFORM = 0xF7
_SEEK = 0xF3
_IFORM = 0xF0
_IDEVL = 0xB5
_IPARM = 0x8B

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
/*          af = AF for the routine */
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
/*   ex af,af */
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


/** Set the current bank */
/* Must be used exclusively by the MSXBOOT routine */
SETBNK = 0x7FD0


/*----------------------------------------------------------------------------- */

/* Built-in format choice strings */


NULL_MSG = 0x741F	/*Null string (disk can't be formatted) */
SING_DBL = 0x7420	/*"1-Single side / 2-Double side" */


/*----------------------------------------------------------------------------- */

/*Driver signature */

	.ascii	"MSXDOSv3_DRIVER"
	.db	0

/*Jump table */

	jp	DRV_TIMI	/*TIMER_INT */
	jp	DRV_BASSTAT	/*OEMSTAT */
	jp	DRV_BASDEV	/*BASDEV */
	jp	DRV_EXTBIO	/*EXTBIO */
	jp	DRIVER_QUERY
	jp	DEVICE_QUERY
	jp	CUSTOM_DRIVER_QUERY
	jp	CUSTOM_DEVICE_QUERY
	jp	READ_WRITE

/* 3 reserved entries + 5 direct call entries */
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret

DRV_NAME:
	.ascii	"Sunrise IDE"
	.db	0


/*----------------------------------------------------------------------------- */

/* Compatibility layer for translating v2 driver routines */
/* to the v3 driver structure */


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


/*--- Driver query */
/*    Input:  A = Query index */
/*            F, BC, DE, HL = Depends on the query */
/*    Output: A = Error code: */
/*                RESULT_OK: success */
/*                RESULT_NOT_IMPLEMENTED: query not implemented */
/*                Others: depends on the query */
/*            F, BC, DE, HL = Depends on the query */

DRIVER_QUERY:
	dec	a
	jr	z,DO_DRVQ_GET_VERSION
	dec	a
	jr	z,DO_DRVQ_GET_STRING
	dec	a
	jr	z,DO_DRVQ_GET_INIT_PARAMS
	dec	a
	jr	z,DO_DRVQ_INIT
	dec	a
	jr	z,DO_DRVQ_GET_MAX_DEVICE
	dec	a
	jp	z,DO_DRVQ_INIT_RAM
	dec	a
	jp	z,DO_DRVQ_SHUTDOWN_RAM
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

DO_DRVQ_GET_VERSION:
	call	DRV2_DRV_VERSION
	ld	d,c
	ld	c,b
	ld	b,a
	xor	a
	ret

DO_DRVQ_GET_STRING:
	ld	a,b	/*String index */
	ld	b,d	/*Buffer size */
	ex	de,hl
	dec	a
	ld	hl,DRV_NAME
	jp	z,OUTPUT_STRING
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

DO_DRVQ_GET_INIT_PARAMS:
	push	de
	pop	iy
	xor	a
	call	DRV2_DRV_INIT
	ld	b,0
	rl	b
	xor	a
	ret

DO_DRVQ_INIT:
	push	de
	pop	iy
	ld	a,1
	call	DRV2_DRV_INIT
	xor	a
	ret

DO_DRVQ_GET_MAX_DEVICE:
#ifdef MASTER_ONLY
	ld	b,1
#else
	ld	b,2
#endif

	xor	a
	ret

CHPUT:
	jp	(iy)


/*--- Device query */
/*    Input:  A = Query index */
/*            C = Device number */
/*            F, B, DE, HL = Depends on the query */
/*    Output: A = Error code: */
/*                RESULT_OK: success */
/*                RESULT_INVALID_DEVICE: Invalid device number */
/*                RESULT_NOT_IMPLEMENTED: query not implemented */
/*                Others: depends on the query */
/*            F, BC, DE, HL = Depends on the query */

DEVICE_QUERY:
	push	af
	ld	a,c
	or	a
	jr	z,INVALID_DEVICE

#ifdef MASTER_ONLY
	dec	a
	jr	nz,INVALID_DEVICE
#else
	cp	3
	jr	nc,INVALID_DEVICE
#endif

	pop	af
	dec	a
	jr	z,DO_DEVQ_GET_STRING
	dec	a
	jp	z,DO_DEVQ_GET_PARAMS
	dec	a
	jp	z,DO_DEVQ_GET_STATUS
	dec	a
	jp	z,DO_DEVQ_GET_AVAILABILITY
	cp	8-4
	jp	z,DO_DEVQ_READ_BEFORE_INIT
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

INVALID_DEVICE:
	pop	af
	ld	a,RESULT_INVALID_DEVICE
	ret

DO_DEVQ_GET_STRING:
	ld	a,b
	or	a
	jp	z,RETURN_NOT_IMP

	cp	4
	jp	z,DO_DEVQ_GET_DEV_NAME

/*Note: Buffer sizes 0 and 1 are handled by OUTPUT_STRING. */

DO_DEVQ_GET_STRING_2:
/*HL=user buf, D=user size, B=substring code, C=device number */

/*Sunrise IDE DRV2_DEV_INFO ignores the user buffer size and always */
/*writes a fixed-layout 64-byte image to its HL argument: */

/*   substring 2 (device name): 20 chars at offsets  0..19, then spaces */
/*   substring 3 (serial)     : spaces, 10 chars at offsets 44..53, then spaces */

/*The wrapper therefore points it at a scratch buffer in WRKAREA, then */
/*writes a zero terminator at the end of the actual content and copies */
/*the substring into the user buffer with OUTPUT_STRING (which handles */
/*the truncation / RESULT_TRUNCATED_STRING accounting against D). */

	push	hl	/*[SP+4] user buffer */
	push	de	/*[SP+2] user size (D=size) */
	push	bc	/*[SP+0] B=substring, C=device */

	xor	a
	call	MY_GWORK	/*IX = WRKAREA base, preserves BC/DE/HL */

	push	ix
	pop	hl
	ld	bc,WRKAREA_STRBUFF
	add	hl,bc	/*HL = STRBUFF base */

	pop	bc	/*Restore B=substring, C=device */
	push	bc	/*Re-save for after DRV2_DEV_INFO */
	push	hl	/*Save STRBUFF for after DRV2_DEV_INFO */

	ld	a,c	/*A = device number for DRV2_DEV_INFO */
	call	DRV2_DEV_INFO	/*A = result code */

	pop	hl	/*HL = STRBUFF */
	pop	bc	/*B = substring, C = device */

	or	a
	jr	nz,DO_DEVQ_GET_STRING_FAIL

/*Success. Place a 0 at the end of the actual content so OUTPUT_STRING */
/*can detect the real string length: */
/*  substring 2 (device name): terminator at STRBUFF+20 */
/*  substring 3 (serial)     : terminator at STRBUFF+54 */
	push	hl
	ld	de,20
	ld	a,b
	cp	3
	jr	nz,DO_DEVQ_GET_STRING_TERM
	ld	de,54
DO_DEVQ_GET_STRING_TERM:
	add	hl,de
	ld	(hl),0
	pop	hl	/*HL = STRBUFF */

/*For the serial number, point the source past the 44 bytes of left */
/*padding sunride.asm writes before the content. */
	ld	a,b
	cp	3
	jr	nz,DO_DEVQ_GET_STRING_SRC
	ld	de,44
	add	hl,de	/*HL = STRBUFF + 44 */
DO_DEVQ_GET_STRING_SRC:

/*Stack: [user_size, user_buf]. HL is the zero-terminated source. */
	pop	de	/*D = user size */
	ld	b,d	/*B = max length for OUTPUT_STRING */
	pop	de	/*DE = user buffer (destination) */
	jp	OUTPUT_STRING

DO_DEVQ_GET_STRING_FAIL:
/*Stack: [user_size, user_buf] */
	pop	de	/*Discard saved user size */
	pop	hl	/*Discard saved user buffer */
	jp	RETURN_NOT_IMP

DO_DEVQ_GET_DEV_NAME:
	ex	de,hl
	ld	b,h	/*B = user buffer size (was D) */

#ifdef MASTER_ONLY

	ld	hl,MASTER_DEV_S
	jp	OUTPUT_STRING

#else

	ld	a,c
	dec	a
	ld	hl,MASTER_DEV_S
	jp	z,OUTPUT_STRING
	ld	hl,SLAVE_DEV_S
	jp	OUTPUT_STRING

#endif

DO_DEVQ_GET_PARAMS:
	ld	a,h
	or	l
	ret	z	/*No buffer: just return no error (device id is ok) */

	ld	a,c
	ld	b,1
	call	DRV2_LUN_INFO
	or	a
	ret	z

/*Assume error is "device not available" (we checked the device id first), */
/*then return default parameters but with removable bit set */
	push	hl
	pop	ix
	xor	a
	ld	(ix),a
	ld	(ix+1),a
	ld	(ix+2),2	/*Sector size, high byte */
	ld	(ix+3),a
	ld	(ix+4),a
	ld	(ix+5),a
	ld	(ix+6),a
	ld	(ix+7),1	/*Removable flag */
	ld	(ix+8),a
	ld	(ix+9),a
	ld	(ix+10),a
	ld	(ix+11),a
	xor	a
	ret

DO_DEVQ_GET_STATUS:
DO_DEVQ_GET_AVAILABILITY:
	ld	a,c
	ld	b,1
	call	DRV2_DEV_STATUS
	ld	b,a
/*Assume A=0 means "device not available" and not "invalid device id" */
/*(we checked the device id first) */
	xor	a
	ret

CUSTOM_DRIVER_QUERY:
CUSTOM_DEVICE_QUERY:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

READ_WRITE:
	push	af	/*Save Cy (0 = read, 1 = write) and device number */
	or	a	/*Device number 0 never exists */
	jr	z,RW_BADDEV
#ifdef MASTER_ONLY
	cp	2	/*Only device 1 exists */
#else
	cp	3	/*Only devices 1 and 2 exist */
#endif
	jr	nc,RW_BADDEV
	pop	af
	ld	c,1
	call	DRV2_DEV_RW
	cp	_IDEVL	/*The device number is valid, so an "invalid device" */
	ret	nz	/*error from the old driver code actually means */
	ld	a,_NRDY	/*"device currently absent": return "not ready", */
	ret	/*as the v3 driver interface requires */
RW_BADDEV:
	pop	af
	ld	a,_IDEVL
	ld	b,0
	ret

RETURN_NOT_IMP:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

/*--- Device query 8: read device sectors before initialization. */

/*    The kernel uses this at boot time to read its persistent storage file */
/*    before the driver has been initialized. Therefore no work area */
/*    exists yet, nothing is known about the devices, and nothing must be */
/*    printed. The device is assumed to be an ATA one: an ATAPI device will */
/*    just reject the read command, and that's reported as "not ready" so */
/*    that the kernel tries the next device. */

/*    Input:  C  = Device number (already validated) */
/*            B  = Number of sectors to read */
/*            HL = Destination address */
/*            DE = Address of the 4 byte sector number */
/*    Output: A  = Error code, as in READ_WRITE */

DO_DEVQ_READ_BEFORE_INIT:
	ld	a,b
	or	a
	ret	z	/*Nothing to read */

	push	de
	pop	iy
	ld	a,(iy+3)
	and	240
	ld	a,_RNF
	ret	nz	/*Only 28 bit sector numbers supported */

	call	IDE_ON

	ld	a,c
	dec	a
	jr	z,DO_DEVQ_READ_BEFORE_INIT_devok
	ld	a,M_DEV
DO_DEVQ_READ_BEFORE_INIT_devok:
	or	M_LBA
	or	(iy+3)
	call	SELDEV	/*This waits for BSY to clear first */
	jr	c,DO_DEVQ_READ_BEFORE_INIT_notready

	ld	a,(iy)
	call	WR_LBALOW
	ld	e,(iy+1)
	ld	d,(iy+2)
	call	WR_LBAMID_DE
	ld	a,b
	call	WR_SECCNT

	ex	de,hl	/*DE = Destination address */
	ld	a,ATACMD_PRDSECTRT
	call	PIO_CMD	/*This waits for DRQ too */
	jr	c,DO_DEVQ_READ_BEFORE_INIT_notready

DO_DEVQ_READ_BEFORE_INIT_loop:
	ld	hl,IDE_DATA
	push	bc	/*LDI changes BC */
	ld	bc,512
	call	IDE_LDIR
	pop	bc
	dec	b
	jr	z,DO_DEVQ_READ_BEFORE_INIT_done
	call	WAIT_DRQ
	jr	nc,DO_DEVQ_READ_BEFORE_INIT_loop

	call	IDE_OFF
	ld	a,_DISK
	ret

DO_DEVQ_READ_BEFORE_INIT_done:
	call	CHK_RW_FAULT
	push	af
	call	IDE_OFF
	pop	af
	ld	a,_DISK
	ret	c
	xor	a
	ret

DO_DEVQ_READ_BEFORE_INIT_notready:
	call	IDE_OFF
	ld	a,_NRDY
	ret

MASTER_DEV_S:
	.ascii	"IDE master device"
	.db	0
#ifndef MASTER_ONLY
SLAVE_DEV_S:
	.ascii	"IDE slave device"
	.db	0
#endif


/*----------------------------------------------------------------------------- */

/* Timer interrupt routine, it will be called on each timer interrupt */
/* (at 50 or 60Hz), but only if DRV_INIT returns Cy=1 on its first execution. */

DRV_TIMI:
	ret


/*----------------------------------------------------------------------------- */

/* Driver initialization, it is called twice: */

/* 1) First execution, for information gathering. */
/*    Input: */
/*      A = 0 */
/*      B = number of available drives (drive-based drivers only) */
/*      HL = maximum size of allocatable work area in page 3 */
/*    Output: */
/*      A = number of required drives (for drive-based driver only) */
/*      HL = size of required work area in page 3 */
/*      Cy = 1 if DRV_TIMI must be hooked to the timer interrupt, 0 otherwise */

/* 2) Second execution, for work area and hardware initialization. */
/*    Input: */
/*      A = 1 */
/*      B = number of allocated drives for this controller */
/*          (255 if device-based driver, unless 4 is pressed at boot) */

/*    The work area address can be obtained by using GWORK. */

/*    If first execution requests more work area than available, */
/*    second execution will not be done and DRV_TIMI will not be hooked */
/*    to the timer interrupt. */

/*    If first execution requests more drives than available, */
/*    as many drives as possible will be allocated, and the initialization */
/*    procedure will continue the normal way */
/*    (for drive-based drivers only. Device-based drivers always */
/*     get two allocated drives.) */

DRV2_DRV_INIT:
	ld	hl,WRKAREA__SIZE	/* size of work area */
	or	a	/* Clear Cy */
	ret	z

/* 2nd call: */
/* (MSXDOS: a driver in RAM neither switches the CPU of a turbo R nor */
/* sets the screen up, and prints only through the routine it gets) */
DRV2_DRV_INIT_call2ini:

	ld	de,INFO_S
	call	PRINT

	xor	a	/* Request the WorkArea base pointer */
	call	MY_GWORK
	call	INIWORK	/* Initialize the work area */
	call	IDE_ON

DRV2_DRV_INIT_init:
	ld	(ix+WRKAREA_MASTER+DEVINFO_t321D),0xFE	/* error: No master detected yet */
	ld	de,INIT_S	/* Print "Initializing: " */
	call	PRINT
	ld	a,M_DEV	/* Select SLAVE */
	call	WAIT_BSY	/* Is the it alive? */
	jr	c,DRV2_DRV_INIT_reset	/* No, reset everyone */
	xor	a	/* select MASTER */
	call	SELDEV
	call	WAIT_BSY	/* Is the it alive? */
	jr	nc,DRV2_DRV_INIT_diag	/* Yes, skip */
DRV2_DRV_INIT_reset:
	call	RESET_ALL
DRV2_DRV_INIT_diag:
	ld	a,(INTFLG)
	cp	3	/* CTRL+STOP pressed? */
	jp	z,INIT_ABORTED
	ld	a,ATACMD_DEVDIAG	/* Both drives will execute diagnostics */
	call	WR_CMD
	call	WAIT_RST	/* Wait for the diagnostics to end */
	ld	a,(INTFLG)
	cp	3	/* CTRL+STOP pressed? */
	jp	z,INIT_ABORTED
	call	RD_STATUS
	and	M_ERR	/* Error bit set? */
	jr	nz,DRV2_DRV_INIT_diagchk	/* on error, skip to diagnostics */
	ld	(ix+WRKAREA_MASTER+DEVINFO_t321D),0	/* Clear undetected master error */

DRV2_DRV_INIT_diagchk:
/* Check the diagnostics and print the results */
	call	CHKDIAG
	push	af
	ld	de,INIT_S	/* Print "Initializing: " */
	call	PRINT
	pop	af
	ld	de,OK_S
	call	nc,PRINT
	ld	de,ERROR_S
	call	c,PRINT

DRV2_DRV_INIT_chkmaster:
	ld	de,MASTER_S
	ld	(TEMP_WORK+WRKTEMP_pDEVMSG),de
	call	PRINT

/* Check for DIAGNOSTICS errors */
	ld	a,(ix+WRKAREA_MASTER+DEVINFO_t321D)
	ld	c,a
	bit	7,a	/* Any error detected by DIAGNOSE? */
	jr	z,DRV2_DRV_INIT_detinit	/* No, skip */
	call	DIAGERRPRT	/* Print the diagnostic error */
	ld	(ix+WRKAREA_MASTER+DEVINFO_t321D),0	/* This device isn't available */
/* Errors 0 and 5 are critical and cannot proceed */
	ld	a,c
	and	0x7F	/* Crop erro code */
	jr	z,DRV2_DRV_INIT_critical
	cp	5	/* Microcontroller error on master? */
	jp	nz,DRV2_DRV_INIT_chkslave	/* No: slave can still be used safely */
DRV2_DRV_INIT_critical:
	ld	(ix+WRKAREA_SLAVE+DEVINFO_t321D),0	/* No master = no slave */
	jp	DRV_INIT_END	/* Finish DEV_INIT */

DRV2_DRV_INIT_detinit:
	ld	a,M_DEV	/* Select SLAVE */
	call	SELDEV
	call	WAIT_RST	/* wait until ready */
	jr	nc,DRV2_DRV_INIT_detmaster
	ld	(ix+WRKAREA_SLAVE+DEVINFO_t321D),0x80	/* Slave has an error */

DRV2_DRV_INIT_detmaster:
	call	RESET_ALL_ataonly
	push	ix
	ld	de,WRKAREA_MASTER
	add	ix,de	/* Point ix to the MASTER work area */
	xor	a	/* Select MASTER */
	call	DETDEV
	pop	ix
	ld	a,(ix+WRKAREA_MASTER+DEVINFO_t321D)
	and	3	/* There can't be a slave without a master */
	jr	z,INIT_MASTERFAIL	/* Finish DEV_INIT */

DRV2_DRV_INIT_chkslave:
#ifndef MASTER_ONLY

	ld	de,SLAVE_S
	ld	(TEMP_WORK+WRKTEMP_pDEVMSG),de
	call	PRINT

/* Check for DIAGNOSTICS errors */
	ld	a,(ix+WRKAREA_SLAVE+DEVINFO_t321D)
	bit	7,a	/* Any error detected by DIAGNOSE? */
	jr	z,DRV2_DRV_INIT_detslave	/* No, skip to detection */

	call	DIAGERRPRT	/* Print the diagnostic error */
	ld	(ix+WRKAREA_SLAVE+DEVINFO_t321D),0	/* This device isn't available */
	jp	DRV_INIT_END

DRV2_DRV_INIT_detslave:
	push	ix
	ld	de,WRKAREA_SLAVE+DEVINFO_BASE
	add	ix,de	/* Point ix to the SLAVE work area */
	ld	a,M_DEV	/* Select SLAVE */
	call	DETDEV
	pop	ix

#endif

/* Reset all devices to finish */
END_DETECT:
	call	RESET_ALL

/*--- End of the initialization procedure */
DRV_INIT_END:
	call	IDE_OFF
	call	INICHKSTOP
	ld	de,CRLF_S	/* Skip a line for the next driver */
	call	PRINT

/* ***Workaround for a kernel freeze if */
/* CTRL+STOP was pressed on boot */
	ld	a,(INTFLG)
	cp	3	/* Is CTRL+STOP still signaled? */
	jr	nz,DRV_INIT_END_restCPU	/* no, skip */
	xor	a
	ld	(INTFLG),a	/* Clear CTRL+STOP otherwise the kernel will freeze */

DRV_INIT_END_restCPU:
	ret


INIT_ABORTED:
	ld	de,ABORTED_S	/* Print "<aborted>" */
	jr	INIT_MASTERFAIL_end

INIT_MASTERFAIL:
	ld	de,DIAGS_S_nomaster	/* Print "failed"> */
	call	PRINT
INIT_MASTERFAIL_end:
	ld	(ix+WRKAREA_MASTER+DEVINFO_t321D),0
	ld	(ix+WRKAREA_SLAVE+DEVINFO_t321D),0
	jr	DRV_INIT_END




/*--- Subroutines for the INIT procedure */

/* Input: A=target device */
/*        (TEMP_WORK+WRKTEMP.pDEVMSG): Pointer to the "Master" or "Slave" text */
DETDEV:
	ld	c,a	/* c=target device */
	ld	de,DETECT_S	/* Print "detecting" */
	call	PRINT

	ld	a,(INTFLG)
	cp	3	/* Was CTRL+STOP signaled? */
	jp	z,DETDEV_aborted	/* Yes, skip */

	ld	a,c	/* Select device */
	call	SELDEV
	call	WAIT_BSY	/* wait until ready */
	jp	c,DETDEV_nodev
	call	DISDEVINT	/* Disable interrupts */
	jp	c,DETDEV_nodev

	ld	a,'.'	/* Print the FIRST dot */
	call	CHPUT
/*--- Get the device type */
	call	GETDEVTYPE	/* Get the device type */
	ei
	ld	(ix+DEVINFO_t321D),a
	jp	c,DETDEV_nodev
	cp	0xFF
	jp	z,DETDEV_unknown

/*---Configure the PIO transfer mode */
#ifdef PIOMODE3
	ld	a,3	/* Set transfer mode */
	call	WR_FEAT

	ld	a,0x8+0x3	/* PIO flow control, mode 3, so */
/* IORDY becomes functional */
	call	WR_SECCNT

	ld	a,ATACMD_SETFEATURES
	call	WR_CMD
	call	WAIT_BSY
	jr	c,DETDEV_unsupported	/* No PIO3? This device is too old */
#endif

/*--- Get the name of the device */
/*(IDENTIFY device data on TEMP_WORK+WRKTEMP.BUFFER) */
DETDEV_getinfo:
	ld	de,(TEMP_WORK+WRKTEMP_pDEVMSG)
	call	PRINT

/*Print the device name. */
	ld	hl,TEMP_WORK+WRKTEMP_BUFFER+27*2
	ld	b,20
	call	DETDEV_prtword

/* Print the firmware version */
	ld	hl,TEMP_WORK+WRKTEMP_BUFFER+23*2
	ld	b,4
	call	DETDEV_prtword

/* Print the device characteristics */
	ld	de,DETECT_S_oparenthesis
	call	PRINT
	ld	a,(ix+DEVINFO_t321D)
	and	3	/* Crop devtype */
	ld	de,DETECT_S_chs
	dec	a
	jr	z,DETDEV_printdevtype
	ld	de,DETECT_S_lba
	dec	a
	jr	z,DETDEV_printdevtype
	ld	de,DETECT_S_atapi
DETDEV_printdevtype:
	call	PRINT

	ld	a,')'
	call	CHPUT
	ld	de,CRLF_S
	jp	PRINT





/* --- Print an word string */
/* input: HL=string ponter */
/*         B=Number of words to print */
DETDEV_prtword:
	ld	c,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	call	CHPUT
	ld	a,c
	call	CHPUT
	djnz	DETDEV_prtword
	ret

/*--- Unknown device */
DETDEV_unknown:
	ld	(ix+DEVINFO_t321D),a
	ld	de,DETECT_S_unknown
	call	PRINT
	ld	a,h
	call	PRINTHEXBYTE
	ld	a,l
	call	PRINTHEXBYTE
	ld	a,'h'
	call	CHPUT
	ld	de,CRLF_S
	jp	PRINT

/*--- Unsupported device (either too old or too new) */
DETDEV_unsupported:
	ld	de,DETECT_S_unsupported
	jr	DETDEV_nodevreason

/*--- No device was found */
DETDEV_nodev:
	ld	de,NODEVS_S

/*--- Prints the reason why there will be no device reported here */
DETDEV_nodevreason:
	ld	(ix+DEVINFO_t321D),0
	push	de
	ld	de,(TEMP_WORK+WRKTEMP_pDEVMSG)
	call	PRINT	/* Clear previous label message */
	pop	de
	jp	PRINT

/*--- Dectection aborted by the user */
DETDEV_aborted:
	ld	de,ABORTED_S
	jr	DETDEV_nodevreason

/*----------------------------------------------------------- */
WAIT_RST:
/* Wait for the BSY flat to be reset for the selected device */
/* Output: Cy set= timeout */
/*         (INTFLG)=3 if the user pressed CTRL+STOP */
/* Note: This routine is intended to wait BSY for long periods, as required */
/* by soft-reset and DIAGNOSTICS. */

/* Step-1: Fast reset */
/* Will catch devices that reset quicly, like CFs and HDDs that are already spinning */

	ld	de,5*60	/* Wait for up to 5s */
WAIT_RST_wait1:
	ld	a,e
	and	127	/* Is it the time to print a dot? */
	ld	a,'.'
	call	z,CHPUT	/*Yes, print dots while waiting */
	call	B_BREAKX
	ret	c
	ld	bc,0x0505	/*5 fast retries for 5 short pauses */
WAIT_RST_wait2:
	ld	a,(INTFLG)
	cp	3	/* was CTRL+STOP still signaled? */
	ret	z
	call	RD_STATUS
	and	M_BSY
	ret	z	/* This ATA device has finished its reset */
	djnz	WAIT_RST_wait2
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	dec	c
	jr	nz,WAIT_RST_wait2
	dec	de
	ld	a,e
	or	d
	call	HALT_W	/*Give the device some time to breath */
	jr	nz,WAIT_RST_wait1
	scf
	ret

/*Check that a device is present and usable. */
/*Input:  DIAGNOSTICS issued successfully. */
/*Output: A=devtype. 0=nodev, 1=CHS, 2=LBA, 3=ATAPI */
/*	 Cy=0 for device ok, 1 for no device or not usable. */
/*        If device ok, 50 first bytes of IDENTIFY device copied to TEMP_WORK+WRKTEMP. */

GETDEVTYPE:
/* Input: none */
/* Output: A=devtype. 0=none, 1=CHS, 2=LBA, 3=ATAPI */
/*         Cy on if the device is undetected or unknown */
/*         When Cy=on, HL will contain the signature of the unknown device */

/* Notes: */
/* Device Signatures are checked according to the ATA/ATAPI Command Set-3 */
/* (ACS-3) revision-5 document, page-347. */

/*	 	PATA	PATAPI	SATA	SATAPI */
/* COUNT    :	01h	01h	01h	01h */
/* LBA 23-16:	00h	EBh	C3h	96h */
/* LBA  8-15:	00h	14h	3Ch	69h */
/* LBA   0-7:	01h	01h	01h	01h */

/* This signatures are output by the following commands: */
/* - DEVICE RESET	(08h) */
/* - DEVICE DIAGNOSTIC	(90h) */
/* - IDENTIFY DEVICE	(ECh) */
/* - READ SECTOR(S)	(20h) */

/* Note by Piter: Not all devices respect this. One of my CompactFlash */
/* cards never have  Sector Count = 01 after reset. */
/*call	RD_SECCNT */
/*cp	1 */
/*jr	nz,INIT_CHECK_NODEV */

	call	RD_LBAMID_HL
	ld	de,0xEB14	/* PATAPI signature? */
	call	DCOMPR_R
	ld	a,3	/* devtype=ATAPI */
	jr	z,GETDEVTYPE_identify

	ld	de,0x9669	/* SATAPI signature? */
	call	DCOMPR_R
	ld	a,3	/* devtype=ATAPI */
	jr	z,GETDEVTYPE_identify

	ld	de,0x0000	/* PATA signature? */
	call	DCOMPR_R
	ld	a,1	/* devtype=CHS */
	jr	z,GETDEVTYPE_identify

	ld	de,0xC33C	/* SATA signature? */
	call	DCOMPR_R
	ld	a,2	/* devtype=LBA */
	jr	z,GETDEVTYPE_identify

	ld	de,0x7F7F	/* Unconnected signature? */
	call	DCOMPR_R
	scf
	ret	z	/* Yes, quit with Cy */

	ld	de,0xFFFF	/* Unconnected signature? */
	call	DCOMPR_R
	scf
	ret	z	/* Yes, quit with Cy */

GETDEVTYPE_unkdev:	/* Unknown device */
	ld	a,0xFF
	or	a
	ret

GETDEVTYPE_identify:
	ld	b,a	/* b=devtype */
	cp	3	/* ATAPI? */
	ld	a,ATACMD_IDENTIFY	/*Send IDENTIFY commad */
	jr	c,GETDEVTYPE_identify2
	ld	a,ATAPICMD_IDENTPACKET	/*Send IDENTIFY PACKET commad */
GETDEVTYPE_identify2:
	di
	call	PIO_CMD
	ld	a,0	/* Return 0 on error */
	ret	c
	ld	a,b	/* a=devtype */
	ld	hl,IDE_DATA
	ld	de,TEMP_WORK+WRKTEMP_BUFFER
	ld	bc,512	/*Read the IDENTIFY packet */
	call	IDE_LDIR
	ei
	cp	2	/* SATA or ATAPI? */
	ret	nc	/* Yes, return */

GETDEVTYPE_chkLBA:
	ld	a,(TEMP_WORK+WRKTEMP_BUFFER+49*2+1)
	and	2	/* LBA supported? */
	ld	a,1	/* devtype=CHS */
	ret	z	/* No, return */
	inc	a	/* devtype=LBA */
	ret




/*----------------------------------------------------------------------------- */

/* Obtain driver version */

/* Input:  - */
/* Output: A = Main version number */
/*         B = Secondary version number */
/*         C = Revision number */

DRV2_DRV_VERSION:
	ld	a,VER_MAIN
	ld	b,VER_SEC
	ld	c,VER_REV
	ret


/*----------------------------------------------------------------------------- */

/* BASIC expanded statement ("CALL") handler. */
/* Works the expected way, except that CALBAS in kernel page 0 */
/* must be called instead of CALBAS in MSX BIOS. */

DRV_BASSTAT:
	scf
	ret


/*----------------------------------------------------------------------------- */

/* BASIC expanded device handler. */
/* Works the expected way, except that CALBAS in kernel page 0 */
/* must be called instead of CALBAS in MSX BIOS. */

DRV_BASDEV:
	scf
	ret


/*----------------------------------------------------------------------------- */

/* Extended BIOS hook. */
/* Works the expected way, except that it must return */
/* D'=1 if the old hook must be called, D'=0 otherwise. */
/* It is entered with D'=1. */

DRV_EXTBIO:
	ret


/*===== */
/*=====  BEGIN of DEVICE-BASED specific routines */
/*===== */

/*----------------------------------------------------------------------------- */

/* Read or write logical sectors from/to a logical unit */

/*Input:    Cy=0 to read, 1 to write */
/*          A = Device number, 1 to 7 */
/*          B = Number of sectors to read or write */
/*          C = Logical unit number, 1 to 7 */
/*          HL = Source or destination memory address for the transfer */
/*          DE = Address where the 4 byte sector number is stored */
/*Output:   A = Error code (the same codes of MSX-DOS are used): */
/*              0: Ok */
/*              _IDEVL: Invalid device or LUN */
/*              _NRDY: Not ready */
/*              _DISK: General unknown disk error */
/*              _DATA: CRC error when reading */
/*              _RNF: Sector not found */
/*              _UFORM: Unformatted disk */
/*              _WPROT: Write protected media, or read-only logical unit */
/*              _WRERR: Write error */
/*              _NCOMP: Incompatible disk */
/*              _SEEK: Seek error */
/*          B = Number of sectors actually read/written */

DRV2_DEV_RW:
	push	af
	call	MY_GWORK	/* ix=Work area pointer for this device */

	push	bc
	ld	b,c	/*b=LUN */
	call	CHECK_DEV_LUN
	pop	bc
	jp	c,DEV_RW_NODEV

	dec	a
	jr	z,DEV_RW2
	ld	a,M_DEV
DEV_RW2:
	ld	c,a	/*c=dev# in IDE format */

	ld	a,b
	or	a
	jr	nz,DEV_RW_NO0SEC
	pop	af	/*Discard the device number that was on stack */
	xor	a
	ld	b,0
	ret
DEV_RW_NO0SEC:
	ld	iyl,e
	ld	iyh,d
	ld	a,(iy+3)
	and	240
	jp	nz,DEV_RW_NOSEC	/*Only 28 bit sector numbers supported */

	call	IDE_ON

	ld	a,(ix+DEVINFO_t321D)
	and	3	/* Crop devtype */
	cp	3	/* ATAPI? */
	jp	z,DEV_ATAPI_RW

DEV_ATA_RW:
	ld	a,(iy+3)
	or	M_LBA
	or	c	/* Mix with dev# in IDE format */
	call	SELDEV	/* IDE_HEAD must be written first, */
	ld	a,(iy)	/* or the other IDE_LBAxxx and IDE_SECCNT */
	call	WR_LBALOW	/* registers will not get a correct value */
	ld	e,(iy+1)	/* (blueMSX issue?) */
	ld	d,(iy+2)
	call	WR_LBAMID_DE
	ld	a,b
	call	WR_SECCNT

	pop	af	/* a=device number in kernel format */
	jp	c,DEV_ATA_WR

/*--- */
/*---  ATA READ */
/*--- */
DEV_ATA_RD:
	ld	a,ATACMD_PRDSECTRT	/* PIO read sector with retry */
	call	PIO_CMD
	jp	c,DEV_RW_ERR

	call	CHK_RW_FAULT
	ret	c
	ld	iyl,b	/* iyl=number of blocks */
	ex	de,hl	/* de=destination address */

	ld	bc,512	/* block size  ***Hardcoded. Ignores (BLKLEN) */
	call	READ_DATA
	jp	c,DEV_RW_ERR
	call	IDE_OFF
	xor	a	/* A=0: No error. */
	ret

/*--- */
/*---  ATA WRITE */
/*--- */
DEV_ATA_WR:
	ld	a,ATACMD_PWRSECTRT	/* PIO write sector with retry */
	call	PIO_CMD
	jp	c,DEV_RW_ERR
	ld	iyl,b	/* iyl=number of blocks */

	ld	bc,512	/* block size  ***Hardcoded. Ignores (BLKLEN) */
	call	WRITE_DATA
	jp	c,DEV_RW_ERR
	call	IDE_OFF
	xor	a	/* A=0: No error. */
	ret


DEV_ATAPI_RW:
	ld	a,c	/*Get devnum in IDE format */
	call	SELDEV

/* Fill the READ10/WRITE10 packet structure */
	push	de
	ld	e,(ix+DEVINFO_pBASEWRK)	/* hl=pointer to WorkArea */
	ld	d,(ix+DEVINFO_pBASEWRK+1)
	ld	iyl,e	/* iy=WRKAREA pointer */
	ld	iyh,d
	pop	de

/* Set the block size */
	ld	a,(ix+DEVINFO_SECTSIZE)
	ld	(iy+WRKAREA_BLKLEN),a
	ld	a,(ix+DEVINFO_SECTSIZE+1)
	ld	(iy+WRKAREA_BLKLEN+1),a

	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LENGHT),0
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LENGHT+1),b
	ld	a,(de)
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LBA+3),a
	inc	de
	ld	a,(de)
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LBA+2),a
	inc	de
	ld	a,(de)
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LBA+1),a
	inc	de
	ld	a,(de)
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_LBA+0),a
/* Set the fields that we don't need to 0 */
	xor	a
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_OPTIONS),a
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_GROUP),a
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_CONTROL),a
	ld	(iy+WRKAREA_PCTBUFF+PCTRW12_GROUP),a
	ld	(iy+WRKAREA_PCTBUFF+PCTRW12_CONTROL),a

	ld	de,512	/*Set the buffer size to the 512 bytes */
	call	WR_LBAMID_DE


	pop	af	/* a=device number in kernel format, f=r/w flag */
	jp	c,DEV_ATAPI_WR


DEV_ATAPI_RD:
	ld	a,PACKETCMD_READ12
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_OPCODE),a
	ld	a,ATAPICMD_PACKET	/* PIO send PACKET command */
	call	PIO_CMD
	jp	c,DEV_RW_ERR
	push	bc
	push	hl
	push	iy
	ld	iyl,1	/* 1 block */
	ld	hl,WRKAREA_PCTBUFF
	ld	bc,PCTRW10__SIZE	/* block size=10 bytes */
	call	WRITE_DATA	/* Send the packet to the device */

#ifdef BAD_POPS

	pop	bc
	pop	hl
	pop	iy

#else

	pop	iy
	pop	hl
	pop	bc

#endif

	jp	c,DEV_RW_ERR

DEV_ATAPI_RD_init1:	/* Set the sector size and number of blocks */
/* sizes bigger than 512 must be a multiple of 512 */
	ld	a,(ix+DEVINFO_SECTSIZE+1)
	srl	a	/* SECTSIZE=SECTSIZE/512 (the IDE buffer can */
/* transfer only 512 bytes per time) */
	ld	de,512	/* block size=512 */
	jr	nz,DEV_ATAPI_RD_init2	/* Skip if the boundary check is ok */
	inc	a	/* Keep the block count to at least 1 */
	ld	e,(ix+DEVINFO_SECTSIZE)
	ld	d,(ix+DEVINFO_SECTSIZE+1)

DEV_ATAPI_RD_init2:
	ld	c,a	/* c=number of 512-byte blocks per sector */

	push	bc
	ld	b,d
	ld	c,e	/* bc=block size */
	call	SETLDIRHLPR	/* hl'=Pointer to LDIR helper in RAM */
	pop	bc
	ex	de,hl	/* de=destination address */
DEV_ATAPI_RD_loopsector:
	push	bc
	ld	iyl,c	/* get the number of blocks per sector */
DEV_ATAPI_RD_loopblock:
	call	WAIT_DRQ
	jr	c,DEV_ATAPI_RD_rderr
	ld	hl,IDE_DATA
	call	RUN_HLPR
	dec	iyl
	jr	nz,DEV_ATAPI_RD_loopblock
	pop	bc
	djnz	DEV_ATAPI_RD_loopsector

	call	IDE_OFF
	xor	a
	ret

DEV_ATAPI_RD_rderr:	/* Allows the read loop to run faster with a jr */
	jp	DEV_RW_ERR


DEV_ATAPI_WR:
	ld	a,PACKETCMD_WRITE10
	ld	(iy+WRKAREA_PCTBUFF+PCTRW10_OPCODE),a
	ld	a,ATAPICMD_PACKET	/* PIO send PACKET command */
	call	PIO_CMD
	jp	c,DEV_RW_ERR
	push	bc
	push	hl
	push	iy
	ld	iyl,1	/* 1 block */
	ld	hl,WRKAREA_PCTBUFF
	ld	bc,PCTRW10__SIZE	/* block size=10 bytes */
	call	WRITE_DATA	/* Send the packet to the device */

#ifdef BAD_POPS

	pop	bc
	pop	hl
	pop	iy

#else

	pop	iy
	pop	hl
	pop	bc

#endif

	jp	c,DEV_RW_ERR

DEV_ATAPI_WR_init1:	/* Set the sector size and number of blocks */
/* sizes bigger than 512 must be a multiple of 512 */
	ld	a,(ix+DEVINFO_SECTSIZE+1)
	srl	a	/* SECTSIZE=SECTSIZE/512 (the IDE buffer can */
/* transfer only 512 bytes per time) */
	ld	de,512	/* block size=512 */
	jr	nz,DEV_ATAPI_WR_init2	/* Skip if the boundary check is ok */
	inc	a	/* Keep the block count to at least 1 */
	ld	e,(ix+DEVINFO_SECTSIZE)
	ld	d,(ix+DEVINFO_SECTSIZE+1)

DEV_ATAPI_WR_init2:
	ld	c,a	/* c=number of 512-byte blocks per sector */

	push	bc
	ld	b,d
	ld	c,e	/* bc=block size */
	call	SETLDIRHLPR	/* hl'=Pointer to LDIR helper in RAM */
	pop	bc
DEV_ATAPI_WR_loopsector:
	push	bc
	ld	iyl,c	/* get the number of blocks per sector */
DEV_ATAPI_WR_loopblock:
	call	WAIT_DRQ
	jr	c,DEV_ATAPI_WR_rderr
	ld	de,IDE_DATA
	call	RUN_HLPR
	call	CHK_RW_FAULT
	jr	c,DEV_ATAPI_WR_rderr
	dec	iyl
	jp	nz,DEV_ATAPI_WR_loopblock
	pop	bc
	djnz	DEV_ATAPI_WR_loopsector

	call	IDE_OFF
	xor	a
	ret

DEV_ATAPI_WR_rderr:	/* Allows the read loop to run faster with a jr */
/*	jp	DEV_RW_ERR */


/*--- */
/*---  ERROR ON READ/WRITE */
/*--- */

DEV_RW_ERR:
	call	RD_ERROR
	ld	b,a	/* b=IDE_ERROR */
	call	IDE_OFF
	bit	NM,b	/*Not ready */
	jr	nz,DEV_R_ERR1
	ld	a,_NRDY
	ld	b,0
	ret
DEV_R_ERR1:
	bit	IDNF,b	/*Sector not found */
	jr	nz,DEV_R_ERR2
	ld	a,_RNF
	ld	b,0
	ret
DEV_R_ERR2:
	bit	WP,b	/*Write protected */
	jr	nz,DEV_R_ERR3
	ld	a,_WPROT
	ld	b,0
	ret
DEV_R_ERR3:
	ld	a,_DISK	/*Other error */
	ld	b,0
	ret

/*--- Termination points */

DEV_RW_NOSEC:
	call	IDE_OFF
	pop	af
	ld	a,_RNF
	ld	b,0
	ret

DEV_RW_NODEV:
	call	IDE_OFF
	pop	af
	ld	a,_IDEVL
	ld	b,0
	ret


/*----------------------------------------------------------------------------- */

/* Device information gathering */

/*Input:   A = Device index, 1 to 7 */
/*         B = Information to return: */
/*             0: Basic information */
/*             1: Manufacturer name string */
/*             2: Device name string */
/*             3: Serial number string */
/*         HL = Pointer to a buffer in RAM */
/*Output:  A = Error code: */
/*             0: Ok */
/*             1: Device not available or invalid device index */
/*             2: Information not available, or invalid information index */
/*         When basic information is requested, */
/*         buffer filled with the following information: */

/*+0 (1): Numer of logical units, from 1 to 8. 1 if the device has no logical */
/*        drives (which is functionally equivalent to having only one). */
/*+1 (1): Flags, always zero */

/* The strings must be printable ASCII string (ASCII codes 32 to 126), */
/* left justified and padded with spaces. All the strings are optional, */
/* if not available, an error must be returned. */
/* If a string is provided by the device in binary format, it must be reported */
/* as an hexadecimal, upper-cased string, preceded by the prefix "0x". */
/* The maximum length for a string is 64 characters; */
/* if the string is actually longer, the leftmost 64 characters */
/* should be provided. */

/* In the case of the serial number string, the same rules for the strings */
/* apply, except that it must be provided right-justified, */
/* and if it is too long, the rightmost characters must be */
/* provided, not the leftmost. */

DRV2_DEV_INFO:
/*Check device index boundaries */
	or	a
	jp	z,DRV2_DEV_INFO_error1
	cp	3
	jp	nc,DRV2_DEV_INFO_error1

	call	MY_GWORK

	ld	c,a
	ld	a,b
	or	a
	jr	nz,DRV2_DEV_INFO_strings

/*--- Obtain basic information */

	ld	a,(ix+DEVINFO_t321D)	/* Get current device type */
	and	3	/*Device available? */
	jr	z,DRV2_DEV_INFO_error1

	ld	(hl),1	/*One single LUN */
	inc	hl
	ld	(hl),0	/*Always zero */
	xor	a
	ret

/*--- Obtain string information */
DRV2_DEV_INFO_strings:
	call	IDE_ON

	ld	a,c
	dec	a
	jr	z,DRV2_DEV_INFO_swcase
	ld	a,M_DEV

DRV2_DEV_INFO_swcase:
	call	SELDEV

	ld	a,b
	dec	a	/* A=1? (Manufacturer name) */
	jr	z,DRV2_DEV_INFO_error2	/* Yes, quit. IDE doesn't have it. */

	dec	a	/* A=2? (Device name) */
	jr	z,DRV2_DEV_INFO_devname

	dec	a	/* A=3? (Serial number) */
	jr	nz,DRV2_DEV_INFO_error2	/* No, quit with error */
	jr	DRV2_DEV_INFO_devserial	/* Skip to serial number routine */

/*--- Device name */
DRV2_DEV_INFO_devname:
/*	push	hl */
	call	DEV_STRING_CLR
	ld	bc,0x1B14	/* Device name word on IDENTIFY */
	call	DEV_STRING_DIGEST
/*	pop	hl */
	jr	c,DRV2_DEV_INFO_error1
/*	ld	bc,#1708 */
/*	ld	de,21 */
/*	add	hl,de */
/*	call	DEV_STRING_DIGEST	; Get the device version */
/*	jr	c,.error1 */

	call	IDE_OFF
	xor	a
	ret


/*--- Serial number */
DRV2_DEV_INFO_devserial:
	call	DEV_STRING_CLR
	ld	bc,0x0A0A
	ld	de,44
	add	hl,de	/*Since the string is 20 chars long */
	call	DEV_STRING_DIGEST
	jr	c,DRV2_DEV_INFO_error1
	call	IDE_OFF
	xor	a
	ret


/*--- Termination with error */
DRV2_DEV_INFO_error1:
	call	IDE_OFF
	ld	a,1
	scf
	ret

DRV2_DEV_INFO_error2:
	call	IDE_OFF
	ld	a,2
	ret


/*--- Clear the destination buffer */
/* Input   : HL = 64 bytes string buffer */
/* Modifies: AF, BC */
DEV_STRING_CLR:
	push	hl
	ld	a,' '
	ld	b,64
DEV_STRING_CLR_loopclr:
	ld	(hl),a
	inc	hl
	djnz	DEV_STRING_CLR_loopclr
	pop	hl
	ret





/*Common processing for obtaining a device information string */
/*Input   :  B = Offset of the string in the device information (words) */
/*           C = Size of the string to be copied to the buffer (bytes) */
/*          HL = Destination address for the string */
/*Modifies: AF, BC, DE, HL */
DEV_STRING_GET:
	push	hl
/* Calculate the number of bytes that will remain */
	ld	a,c
	srl	a	/* a=number of words in the string */
	add	a,b	/* a=number of words to be consumed */
	ld	e,a
	ld	d,0
	ld	hl,256
	or	a
	sbc	hl,de
	ld	h,l	/* h=number of remaining words */
	ex	(sp),hl	/* (sp)=number of remaining words */

	ld	a,(ix+DEVINFO_t321D)
	and	3
	cp	3	/* ATAPI? */
	ld	a,ATACMD_IDENTIFY	/* Send IDENTIFY commad */
	jr	c,DEV_STRING_GET_identify
	ld	a,ATAPICMD_IDENTPACKET	/*Send IDENTIFY PACKET commad */
DEV_STRING_GET_identify:
	call	PIO_CMD
	jr	c,DEV_STRING_GET_errorpop

	ex	de,hl	/* de=string buffer */
DEV_STRING_GET_skip:
	call	RD_DATA_HL	/*Skip device data until the desired string */
	djnz	DEV_STRING_GET_skip

/* Transfer all bytes to the buffer. String processing must be done */
/* later because some devices don't like when the transfer is too slow */
/*	ld	b,0 */
	ld	hl,IDE_DATA
	call	IDE_LDIR

	pop	bc	/* b=number of remaining words */
DEV_STRING_GET_flushloop:	/* Flush the rest of the data */
	call	RD_DATA_HL
	djnz	DEV_STRING_GET_flushloop

	or	a	/* Clear Cy */
	ret

DEV_STRING_GET_errorpop:
	pop	de	/* Discard stack data */
	ret


/* Digest a string from the device and place it on the buffer */
/* Input   : IY=Pointer to the text buffer */
/*   	     B=Size of the string */
/* Modifies: AF, BC */

DEV_STRING_DIGEST:
	push	bc
	push	hl
	call	DEV_STRING_GET
	pop	iy
	pop	bc
	ret	c
	ld	b,c

/* --- Digest an ATA string into a text string */
DEV_STRING_DIGEST_stringloop:
	ld	a,(iy+1)
	ld	c,(iy)
	call	DEV_STRING_DIGEST_validatechar
	ld	(iy),a
	ld	a,c
	call	DEV_STRING_DIGEST_validatechar
	ld	(iy+1),a
	inc	iy
	inc	iy
	djnz	DEV_STRING_DIGEST_stringloop
	or	a	/* Clear Cy */
	ret

DEV_STRING_DIGEST_validatechar:
	cp	32
	jr	c,DEV_STRING_DIGEST_invalidchar
	cp	127
	ret	c
DEV_STRING_DIGEST_invalidchar:
	ld	a,'_'
	ret




/*----------------------------------------------------------------------------- */

/* Obtain device status */

/*Input:   A = Device index, 1 to 7 */
/*         B = Logical unit number, 1 to 7. */
/*             0 to return the status of the device itself. */
/*Output:  A = Status for the specified logical unit, */
/*             or for the whole device if 0 was specified: */
/*                0: The device or logical unit is not available, or the */
/*                   device or logical unit number supplied is invalid. */
/*                1: The device or logical unit is available and has not */
/*                   changed since the last status request. */
/*                2: The device or logical unit is available and has changed */
/*                   since the last status request */
/*                   (for devices, the device has been unplugged and a */
/*                    different device has been plugged which has been */
/*                    assigned the same device index; for logical units, */
/*                    the media has been changed). */
/*                3: The device or logical unit is available, but it is not */
/*                   possible to determine whether it has been changed */
/*                   or not since the last status request. */

/* Devices not supporting hot-plugging must always return status value 1. */
/* Non removable logical units may return values 0 and 1. */

DRV2_DEV_STATUS:
	set	0,b	/*So that CHECK_DEV_LUN admits B=0 */

	call	CHECK_DEV_LUN
	ld	e,a
	ld	a,0
	ret	c

	ld	a,1	/*Never changed */
	ret

/*ld	a,1 */
/*ret */

	ld	a,e
	cp	2
	ld	a,1
	ret	nz

	ld	a,e
	dec	a	/*FOR TESTING: */
	ld	a,2	/*Return "Unchanged" for device 1, "Unknown" for device 2 */
	ret	z
	ld	a,3
	ret


/*----------------------------------------------------------------------------- */

/* Obtain logical unit information */

/*Input:   A  = Device index, 1 to 7. */
/*         B  = Logical unit number, 1 to 7. */
/*         HL = Pointer to buffer in RAM. */
/*Output:  A = 0: Ok, buffer filled with information. */
/*             1: Error, device or logical unit not available, */
/*                or device index or logical unit number invalid. */
/*         On success, buffer filled with the following information: */

/*+0 (1): Medium type: */
/*        0: Block device */
/*        1: CD or DVD reader or recorder */
/*        2-254: Unused. Additional codes may be defined in the future. */
/*        255: Other */
/*+1 (2): Sector size, 0 if this information does not apply or is */
/*        not available. */
/*+3 (4): Total number of available sectors. */
/*        0 if this information does not apply or is not available. */
/*+7 (1): Flags: */
/*        bit 0: 1 if the medium is removable. */
/*        bit 1: 1 if the medium is read only. A medium that can dinamically */
/*               be write protected or write enabled is not considered */
/*               to be read-only. */
/*        bit 2: 1 if the LUN is a floppy disk drive. */
/*+8 (2): Number of cylinders (0, if not a hard disk) */
/*+10 (1): Number of heads (0, if not a hard disk) */
/*+11 (1): Number of sectors per track (0, if not a hard disk) */

DRV2_LUN_INFO:
	call	CHECK_DEV_LUN
	jp	c,LUN_INFO_ERROR

	call	MY_GWORK	/* ix=workarea for this device */

	ld	b,a
	call	IDE_ON
	ld	a,b

	push	hl
	pop	iy
	dec	a
	jr	z,LUN_INFO2
	ld	a,M_DEV
LUN_INFO2:

	ld	e,a
	call	WAIT_DRDY
	jp	c,LUN_INFO_ERROR
	ld	a,e

	call	SELDEV

	ld	a,(ix+DEVINFO_t321D)
	and	3
	cp	3	/* ATAPI? */
	jp	z,LUN_NFO_ATAPI	/* Yes, skip */

	ld	a,ATACMD_IDENTIFY	/* Send IDENTIFY commad */
	call	PIO_CMD
	jp	c,LUN_INFO_ERROR

/*========== Device properties ========== */

/*---Set the device type */
	ld	(iy),0	/*set device type */
	ld	(iy+7),0	/*Not removable, nor floppy */

	call	RD_DATA_HL	/*Skip word 0 */
/*Set cylinders, heads, and sectors/track */
	call	RD_DATA_HL
	ld	(iy+8),l	/*Word 1: Cylinders */
	ld	(iy+9),h
	call	RD_DATA_HL	/*Skip word 2 */
	call	RD_DATA_HL
	ld	(iy+10),l	/*Word 3: Heads */
	call	RD_DATA_HL
	call	RD_DATA_HL	/*Skip words 4,5 */
	call	RD_DATA_HL
	ld	(iy+11),l	/*Word 6: Sectors/track */

/*Set maximum sector number */
	ld	b,60-7	/*Skip until word 60 */
LUN_INFO2_skip1:
	call	RD_DATA_DE
	djnz	LUN_INFO2_skip1

	call	RD_DATA_DE	/*DE = Low word */
	call	RD_DATA_HL	/*HL = High word */

	ld	(iy+3),e
	ld	(iy+4),d
	ld	(iy+5),l
	ld	(iy+6),h

/*Set sector size */
	ld	b,117-62	/*Skip until word 117 */
LUN_INFO2_skip2:
	call	RD_DATA_DE
	djnz	LUN_INFO2_skip2

	call	RD_DATA_DE	/*DE = Low word */
	call	RD_DATA_HL	/*HL = High word */

	ld	a,h	/*If high word not zero, set zero (info not available) */
	or	l
	ld	hl,0
	ex	de,hl
	jr	nz,LUN_INFO2_info_ssize

	ex	de,hl
	ld	a,d
	or	e
	jr	nz,LUN_INFO2_info_ssize
	ld	de,512	/*If low word is zero, assume 512 bytes */
LUN_INFO2_info_ssize:
	ld	(iy+1),e
	ld	(iy+2),d
	ld	(ix+DEVINFO_SECTSIZE),e
	ld	(ix+DEVINFO_SECTSIZE+1),d

/*Flush the rest of the data */
	ld	b,256-118
LUN_INFO2_skip3:
	call	RD_DATA_DE
	djnz	LUN_INFO2_skip3

/* Finish */
	call	IDE_OFF
	xor	a
	ret

LUN_NFO_ATAPI:
	ld	a,ATAPICMD_IDENTPACKET	/*Send IDENTIFY PACKET commad */
	call	PIO_CMD
	jp	c,LUN_INFO_ERROR

	call	RD_DATA_HL	/*Read word 0 */
/* Get the ATAPI device type */
	xor	a
	sla	l	/*Get the removable-device flag */
	adc	a,a	/*Inject it in A */
	ld	(iy+7),a
	ld	a,h
	and	0x1F	/*Crop command packet set */
	ld	d,a	/*d=0: block device */
	jr	z,LUN_NFO_ATAPI_setdevtype	/*Direct-access device */
	dec	d	/*d=255: other */
	cp	5	/*CD-ROM? */
	jr	nz,LUN_NFO_ATAPI_setdevtype	/*Yes, skip */
	ld	d,1	/*d=1: CD-ROM */
	ld	a,2	/*read-only media */
	or	(iy+7)
LUN_NFO_ATAPI_setdevtype:
	ld	(iy+7),a
	ld	(iy),d	/*set device type */

	ld	b,255	/*Flush the rest of the data */
LUN_NFO_ATAPI_skip1:
	call	RD_DATA_HL
	djnz	LUN_NFO_ATAPI_skip1


	ld	hl,512	/*Set the buffer size to 512 bytes */
	call	WR_LBAMID_HL
	ld	l,(ix+DEVINFO_pBASEWRK)	/* hl=WorkArea */
	ld	h,(ix+DEVINFO_pBASEWRK+1)
	ld	de,WRKAREA_PCTBUFF
	add	hl,de
	push	hl
	ld	(hl),PACKETCMD_RDCAPACITY
	inc	hl
	ld	b,11
LUN_NFO_ATAPI_zloop:
	ld	(hl),0	/* Clear the rest of the package */
	inc	hl
	djnz	LUN_NFO_ATAPI_zloop

	ld	a,ATAPICMD_PACKET	/* PIO send PACKET command */
	call	PIO_CMD
	jp	c,LUN_NFO_ATAPI_errorpop

	pop	hl
	push	hl	/* Source=PCTBUF */
	ld	bc,12	/* 12 byte packet */
	push	iy
	ld	iyl,1
	call	WRITE_DATA	/* Send the packet to the device */
	pop	iy
	jr	nc,LUN_NFO_ATAPI_rdmediapropr	/* No error? Then read media proprieties */

/* Guess the sector size based on the device type */
	pop	de	/* Discard the destination buffer address */
	ld	a,(iy)	/* Get device type */
	ld	de,2048	/* CD-ROM sector size */
	cp	1	/* CD-ROM? */
	jr	z,LUN_NFO_ATAPI_info_ssizeatapi
	ld	de,512	/* Otherwise assume a 512 byte sector */
	jr	LUN_NFO_ATAPI_info_ssizeatapi

LUN_NFO_ATAPI_rdmediapropr:
	pop	de	/* Destination=PCTBUFF */
	ld	bc,8	/* 8 byte response */
	push	iy
	ld	iyl,1
	call	READ_DATA
	pop	iy
	jr	c,LUN_INFO_ERROR

	ld	h,(ix+WRKAREA_PCTBUFF+0)	/* Get the number of sectors */
	ld	l,(ix+WRKAREA_PCTBUFF+1)
	ld	d,(ix+WRKAREA_PCTBUFF+2)
	ld	e,(ix+WRKAREA_PCTBUFF+3)
	ld	(iy+3),e	/* Set the number of sectors */
	ld	(iy+4),d
	ld	(iy+5),l
	ld	(iy+6),h

	ld	h,(ix+WRKAREA_PCTBUFF+4)	/* Get the sector size */
	ld	l,(ix+WRKAREA_PCTBUFF+5)
	ld	d,(ix+WRKAREA_PCTBUFF+6)
	ld	e,(ix+WRKAREA_PCTBUFF+7)

	ld	a,h	/*If high word not zero, set zero (info not available) */
	or	l
	ld	hl,0
	ex	de,hl
	jr	nz,LUN_NFO_ATAPI_info_ssizeatapi

	ex	de,hl
	ld	a,d
	or	e
	jr	nz,LUN_NFO_ATAPI_info_ssizeatapi
	ld	de,512	/*If low word is zero, assume 512 bytes */
LUN_NFO_ATAPI_info_ssizeatapi:
	ld	(iy+1),e	/* Set the sector size */
	ld	(iy+2),d
	ld	(ix+DEVINFO_SECTSIZE),e
	ld	(ix+DEVINFO_SECTSIZE+1),d

	call	IDE_OFF
	xor	a
	ret

LUN_NFO_ATAPI_errorpop:
	pop	hl

LUN_INFO_ERROR:
	call	IDE_OFF
	ld	a,1
	ret


/*===== */
/*=====  END of DEVICE-BASED specific routines */
/*===== */


/*======================= */
/* Subroutines */
/*======================= */

/*----------------------------------------------------------------------------- */

/* Enable or disable the IDE registers */

/*Note that bank 7 (the driver code bank) must be kept switched */

IDE_ON:
	ld	a,1+7*32
	call	WR_BANK
	ret

IDE_OFF:
	ld	a,7*32
	call	WR_BANK
	ret

/*----------------------------------------------------------------------------- */
/* Wait the BSY flag to clear */
/* Note: This version has a short timeout and is intended for the normal r/w */
/* operations. It's not adequate to be used for slower commands like soft-reset */
/* or DIAGNOSTICS. */

/* Input:  Nothing */
/* Output: Cy=1 if timeout */
/*	  A = Contents of the status register */

WAIT_BSY:
	out	(0xE6),a	/* Reset System-timer */
	in	a,(0xE7)
	or	a	/* Is the timer present? */
	jr	z,WAIT_BSY_hasTimer

	push	bc
	ld	bc,0x0090	/* 256 fast retries, 48 slow retries */
WAIT_BSY_wait1:
	call	RD_STATUS
	and	M_BSY	/* Still busy? */
	jr	z,WAIT_BSY_end	/* No, skip */
	ex	(sp),hl
	ex	(sp),hl
	djnz	WAIT_BSY_wait1	/* fast retry */
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	dec	c
	jr	nz,WAIT_BSY_wait1	/* slow retry */
	scf	/* Timeout: quit with Cy=on */
WAIT_BSY_end:
	pop	bc
	ret

WAIT_BSY_hasTimer:
	push	bc
	ld	b,1*4	/* 1s */
WAIT_BSY_twait1:
	call	RD_STATUS
	and	M_BSY
	jr	z,WAIT_BSY_tend	/* Yes, quit */
	in	a,(0xE7)
	cp	250	/* 250ms */
	jr	c,WAIT_BSY_twait1
	out	(0xE6),a	/* Reset the timer again */
	djnz	WAIT_BSY_twait1
	scf	/* Timeout: quit with Cy=on */
WAIT_BSY_tend:
	call	RD_STATUS	/* Clear the INTRQ */
	pop	bc
	ret





/*----------------------------------------------------------------------------- */
/* Wait the BSY flag to clear and RDY flag to be set */
/* if we wait for more than 30s, send a soft reset to IDE BUS */
/* if the soft reset didn't work after 30s return with error */

/* Input:  Nothing */
/* Output: Cy=1 if timeout after soft reset */
/*	  A = Contents of the status register */

WAIT_DRDY:
	out	(0xE6),a	/* Reset System-timer */
	in	a,(0xE7)
	or	a	/* Is the timer present? */
	jr	z,WAIT_DRDY_hasTimer

	push	bc
	ld	bc,0x0000	/* 256 fast retries, 256 slow retries */
WAIT_DRDY_wait1:
	call	RD_STATUS
	and	M_BSY+M_DRDY
	cp	M_DRDY	/* BSY=0 and DRDY=1? */
	jr	z,WAIT_DRDY_end	/* Yes, quit */
	ex	(sp),hl
	ex	(sp),hl
	djnz	WAIT_DRDY_wait1	/* fast retry */
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	dec	c
	jr	nz,WAIT_DRDY_wait1	/* slow retry */
	scf
WAIT_DRDY_end:
	pop	bc
	call	RD_STATUS	/* Clear the INTRQ */
	ret

WAIT_DRDY_hasTimer:
	push	bc
	ld	b,10*4	/* 10s */
WAIT_DRDY_twait1:
	call	RD_STATUS
	and	M_BSY+M_DRDY
	cp	M_DRDY	/* BSY=0 and DRDY=1? */
	jr	z,WAIT_DRDY_tend	/* Yes, quit */
	in	a,(0xE7)
	cp	250	/* 250ms */
	jr	c,WAIT_DRDY_twait1
	out	(0xE6),a	/* Reset the timer again */
	djnz	WAIT_DRDY_twait1
	scf	/* Timeout: quit with Cy=on */
WAIT_DRDY_tend:
	call	RD_STATUS
	pop	bc
	ret

/*----------------------------------------------------------------------------- */
/*--- Check for device fault or error */
/*    Output: Cy=on and A=_DISK on fault */

CHK_RW_FAULT:
	call	WAIT_BSY	/* wait until the flags are valid */
/*	jr	c,.error		; quit on timeout */
	ret	c	/* quit on timeout */

	call	RD_STATUS
	and	M_DF+M_ERR	/* Device fault or error? */
	ret	z	/* No, quit wit Cy off */
/*.error: */
/*	call	IDE_OFF */
/*	ld	a,_DISK */
/*	ld	b,0 */
	scf
	ret

/*----------------------------------------------------------------------------- */
/* Check for ERROR */

CHK_ERR:
	call	WAIT_BSY	/* wait until the flags are valid */
	ret	c
	bit	ERR,a	/* error? */
	ret	z	/* No, quit */
	scf
	ret


/*----------------------------------------------------------------------------- */
/* Execute a PIO command */

/* Input:  A = Command code */
/*         Other command registers appropriately set */
/* Output: Cy=1 if ERR bit in status register set */
/*	  A = Contents of the status register */

PIO_CMD:
	push	bc
	ld	c,a
	call	WAIT_BSY	/* wait until the flags are valid */
	ld	a,c
	pop	bc
	ret	c
	call	WR_CMD
/* Must wait 400ns */
	nop	/* 1400ns@3.57MHz */

/*----------------------------------------------------------------------------- */

WAIT_DRQ:
	call	WAIT_BSY	/* wait until the flags are valid */
	ret	c	/* quit on timeout */

	out	(0xE6),a	/* Reset System-timer */
	in	a,(0xE7)
	or	a	/* Is the timer present? */
	jr	z,WAIT_DRQ_hasTimer

	push	bc
	ld	bc,0x0090	/* 256 fast retries, 144 slow retries */
WAIT_DRQ_wait1:
	call	RD_STATUS
	rrca	/* ERR=1? */
	jr	c,WAIT_DRQ_end2	/* Yes, abort with error */
	and	+(M_DRQ >> 1)	/* DRQ=1? */
	jr	nz,WAIT_DRQ_end	/* Yes, quit */
	ex	(sp),hl
	ex	(sp),hl
	djnz	WAIT_DRQ_wait1	/* fast retry */
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	ex	(sp),hl
	dec	c
	jr	nz,WAIT_DRQ_wait1	/* slow retry */
	scf	/* Cy = timeout */
WAIT_DRQ_end:
/*	ex	(sp),hl			; Blind wait for the INTRQ, since */
/*	ex	(sp),hl			; this IDE interface doesn't allow */
/*	ex	(sp),hl			; us to know when the interrupt would */
/*	ex	(sp),hl			; be triggered. */
WAIT_DRQ_end2:
	pop	bc
	call	RD_STATUS
	ret

WAIT_DRQ_hasTimer:
	push	bc
	ld	b,5*4	/* 5s */
WAIT_DRQ_twait1:
	call	RD_STATUS
	rrca	/* error? */
	jr	c,WAIT_DRQ_tend2	/* Yes, abort with Cy=on */
	and	+(M_DRQ >> 1)	/* DRQ=1? */
	jr	nz,WAIT_DRQ_tend	/* Yes, quit */
	in	a,(0xE7)
	cp	250	/* 250ms */
	jr	c,WAIT_DRQ_twait1
	out	(0xE6),a	/* Reset the timer again */
	djnz	WAIT_DRQ_twait1
	scf	/* Timeout: quit with Cy=on */
	jr	WAIT_DRQ_tend2
WAIT_DRQ_tend:
	out	(0xE6),a	/* Reset the timer */
WAIT_DRQ_tblindwait:	/* Blind wait for the INTRQ, since */
	in	a,(0xE6)	/* this IDE interface doesn't allow */
/* us to know when the interrupt would */
/* be triggered. Duh! */
	cp	3	/* 3*4us */
	jr	c,WAIT_DRQ_tblindwait
WAIT_DRQ_tend2:
	pop	bc
	call	RD_STATUS	/* Clear the INTRQ */
	ret





/*----------------------------------------------------------------------------- */
/* Select a device */

/* This operation seems to require a delay, otherwise the devices may behave */
/* erratically */
SELDEV:
	ex	af,af
	call	WAIT_BSY
	ret	c
	ex	af,af
	call	WR_HEAD
/* Detect the system timer */
	out	(0xE6),a
	in	a,(0xE7)
	or	a
	jr	z,SELDEV_twait1
	ex	(sp),hl
	ex	(sp),hl
	ret
SELDEV_twait1:
	in	a,(0xE6)
	cp	3	/* 3*4us */
	jr	c,SELDEV_twait1
	ret

/*----------------------------------------------------------------------------- */
/* Disable the interrupts for the current device */

/* This operation seems to require a delay, otherwise the devices may behave */
/* erratically */
DISDEVINT:
	ld	a,M_nIEN	/* Disable interrupts */
	call	WR_DEVCTRL
/* Detect the system timer */
	out	(0xE6),a
	in	a,(0xE7)
	or	a
	jr	z,DISDEVINT_twait1
	ex	(sp),hl
	ex	(sp),hl
	ret
DISDEVINT_twait1:
	in	a,(0xE6)
	cp	3	/* 3*4us */
	jr	c,DISDEVINT_twait1
	ret

	call	RD_STATUS
	rrca	/* ERR=1? */
	ccf
	ret	nc	/* Yes, quit */
	jp	WAIT_BSY


/*----------------------------------------------------------------------------- */

/* Do a soft reset on the IDE devices */

/* Input   : none */
/* Output  : Cy if timed out */
/*           (INTFLG)=3 if the user pressed CTRL+STOP */

RESET_ALL:
	ld	a,M_DEV	/* Select SLAVE */
	call	SELDEV
	call	WAIT_BSY
	xor	a	/* Select MASTER */
	call	SELDEV
	call	WAIT_BSY

	call	RESET_ALL_atapirst

RESET_ALL_ataonly:
	xor	a	/* Select MASTER */
	call	SELDEV
	call	WAIT_BSY

	out	(0xE6),a
	in	a,(0xE7)
	or	a	/* Is the system-timer present? */
	jr	z,RESET_ALL_hasSystimer	/* Yes, use it */

RESET_ALL_noSystimer:
	ld	a,M_SRST+M_nIEN	/* Do a software reset */
	call	WR_DEVCTRL
	call	HALT_W
	call	HALT_W	/* 16.6ms (spec: 5us) */
	ld	a,M_nIEN	/* stop reset */
	call	WR_DEVCTRL
	call	HALT_W	/* 16.6ms (spec: 2ms) */
	call	WAIT_RST	/* Wait for the resets to finish */
	ret	c
	call	HALT_W
	call	HALT_W
	ret

RESET_ALL_hasSystimer:
RESET_ALL_twait1:
	in	a,(0xE6)
	cp	2	/* 2*4us (spec: > 5us) */
	jr	c,RESET_ALL_twait1

	ld	a,M_nIEN	/* stop reset */
	call	WR_DEVCTRL
	out	(0xE6),a
RESET_ALL_twait2:
	in	a,(0xE7)
	cp	3	/* 3ms (spec: > 2ms) */
	jr	c,RESET_ALL_twait2
	call	WAIT_RST	/* Wait for the resets to finish */
	ret	c
	call	HALT_W
	call	HALT_W
	ret

RESET_ALL_atapirst:
/* Reset a slave ATAPI */
	ld	a,M_DEV	/* Select SLAVE */
	call	SELDEV
	ld	a,ATAPICMD_RESET
	call	WR_CMD
/* Reset a master ATAPI */
	xor	a	/* Select MASTER */
	call	SELDEV
	ld	a,ATAPICMD_RESET
	call	WR_CMD
	ret


/*----------------------------------------------------------------------------- */
/* Checks for a diagnostic error and set a warning flag accordingly */
/* Input : none */
/* Output: WRKAREA.MASTER.t321D and WRKAREA.SLAVE.t321D: */
/*	  0=no error */
/*         bit7=1: error.  b6~b0: reported error code */
/* Modifies: B */


CHKDIAG:
	ld	a,(ix+WRKAREA_MASTER+DEVINFO_t321D)
	inc	a	/* Undetected master? */
	scf
	ret	z	/* Yes, quit with error */
	call	RD_ERROR
	ld	b,a	/* b=DIAG status */
	and	0x7F	/* Crop the master error code */
	cp	1	/* Any error? */
	jr	z,CHKDIAG_chkslave	/* No, skip */
CHKDIAG_saveerrms:	/* Save the error code from the master */
	or	0x80
	ld	(ix+WRKAREA_MASTER+DEVINFO_t321D),a
	bit	7,b	/* Error on slave? */
	scf
	ret	z	/* No, quit */
CHKDIAG_chkslave:
	bit	7,b	/* Error on slave? */
	ret	z	/* No, quit */
	ld	a,M_DEV	/* Select the slave */
	call	SELDEV
	call	RD_ERROR
	and	0x7F	/* Crop the slave error code */
	cp	1	/* Any error? */
	ret	z	/* No, quit */
CHKDIAG_saveerrsl:	/* Save the error code from the slave */
	or	0x80
	ld	(ix+WRKAREA_SLAVE+DEVINFO_t321D),a
	ld	a,b
	cp	1	/* Any error reported? */
	ret	z	/* No, quit with Cy=off */
	scf	/* Cy=on if there was any error */
	ret

/*----------------------------------------------------------------------------- */
/* Prints an explanation message for a diagnostic error */
/* Input: A=Diagnostic error */

DIAGERRPRT:
	cp	0xFE	/* Undetected master? */
	ld	de,DIAGS_S_nomaster
	jr	z,DIAGERRPRT_print	/* Yes, print */
	and	0x7F	/* Crop the error code */
	jr	z,DIAGERRPRT_print	/* 0=Undetected master: print */
	ld	b,a
	dec	b	/* adjust for the switch case */
	djnz	DIAGERRPRT_buff
	ld	de,DIAGS_S_formatter	/* ERR=2 */
	jr	DIAGERRPRT_print
DIAGERRPRT_buff:
	djnz	DIAGERRPRT_ecc
	ld	de,DIAGS_S_buffer	/* ERR=3 */
	jr	DIAGERRPRT_print
DIAGERRPRT_ecc:
	djnz	DIAGERRPRT_mcu
	ld	de,DIAGS_S_ECC	/* ERR=4 */
	jr	DIAGERRPRT_print
DIAGERRPRT_mcu:
	djnz	DIAGERRPRT_unkn
	ld	de,DIAGS_S_microcontroller	/* ERR=5 */
DIAGERRPRT_print:
	jp	PRINT
DIAGERRPRT_unkn:
	ld	de,DIAGS_S_unknown
	push	af
	call	PRINT
	pop	af
	call	PRINTHEXBYTE
	ld	a,'>'
	call	CHPUT
	ld	de,CRLF_S
	jr	DIAGERRPRT_print

/*----------------------------------------------------------------------------- */
/* Subroutine to read blocks of arbitrary size on the IDE */
/* Input: DE =Data destination */
/*	 BC =block size */
/*        IYL=Number of blocks */
READ_DATA:
	call	SETLDIRHLPR	/* hl'=Pointer to data transfer helper */
READ_DATA_loop:
	call	WAIT_DRQ
	ret	c
	ld	hl,IDE_DATA
	call	RUN_HLPR
	dec	iyl
	jp	nz,READ_DATA_loop
	ret


/*----------------------------------------------------------------------------- */
/* Subroutine to write blocks of arbitrary size on the IDE */
/* Input: HL =Data source */
/*        BC =block size */
/*        IYL=Number of blocks */
WRITE_DATA:
	call	SETLDIRHLPR	/* hl'=Pointer to LDIR helper in RAM */
WRITE_DATA_loop:
	call	WAIT_DRQ
	ret	c
	ld	de,IDE_DATA
	call	RUN_HLPR
	call	CHK_RW_FAULT
	ret	c
	dec	iyl
	jp	nz,WRITE_DATA_loop
	ret

LDI512:	/* Z80 optimized 512 byte transfer */
	exx
LDI512_direct:	/* Entry for callers that have HL and DE already in place */
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi
	ldi

	ret



/*----------------------------------------------------------------------------- */

/* Print a zero-terminated string on screen */
/* Input: DE = String address */

PRINT:
	ld	a,(de)
	or	a
	ret	z
	call	CHPUT
	inc	de
	jr	PRINT


/*----------------------------------------------------------------------------- */

/* Obtain the work area address for the driver or the device */
/* Input: A=Selects where to point inside the work area */
/*	   0: base work area */
/*	   1: work area for the master */
/*	   2: work area for the slave */
/* Output: IX=Pointer to the selected work area */
/* Modifies: disables the IDE registers */

MY_GWORK:	/* (MSXDOS: the work area is in the segment of the driver) */
	push	de
	ld	ix,WRKBASE
	or	a
	jr	z,MY_GWORK_end
	cp	1
	ld	ix,WRKBASE+WRKAREA_MASTER+DEVINFO_BASE
	jr	z,MY_GWORK_end
	ld	ix,WRKBASE+WRKAREA_SLAVE+DEVINFO_BASE
MY_GWORK_end:
	pop	de
	ret

/*----------------------------------------------------------------------------- */

/* Check the device index and LUN */
/* Input:  A = device index, B = lun */
/* Output: Cy=0 if OK, 1 if device or LUN invalid */
/*         IX = Work area for the device */
/* Modifies F, C */

CHECK_DEV_LUN:
	or	a	/*Check device index */
	scf
	ret	z	/*Return with error if devindex=0 */
	cp	3
	ccf
	ret	c	/*Return with error if devindex>2 */

	ld	c,a	/* c=device index */



	ld	a,b	/* Check LUN number */
	cp	1
	ld	a,c
	scf
	ret	nz

	push	hl
	push	de
	call	MY_GWORK
	pop	de
	pop	hl
	ld	c,a
	ld	a,(ix+DEVINFO_t321D)
	and	3
	jr	z,CHECK_DEV_LUN_nodev
	cp	1	/* TODO: Implement CHS support */
	jr	z,CHECK_DEV_LUN_nodev	/* For now, CHS devices are unsupported */
	ld	a,c
	or	a
	ret

CHECK_DEV_LUN_nodev:
	ld	a,c
	scf
	ret



/* ------------------------------------------------ */
/* Jumps to a helper routine, usually in RAM */
/* Input: HL': Address of the target routine */
/* ------------------------------------------------ */
RUN_HLPR:	/* (MSXDOS: always through IDE_LDIR, from page 3) */
	ld	bc,(XFER_LEN)
	jp	IDE_LDIR

/* ------------------------------------------------ */
/* Setup the arbitrary block size LDIR helper to be used */
/* Input   : BC : block size  (must be >2 bytes) */
/* Output  : HL': Address of the LDIR helper in RAM */
/* Modifies: AF, DE', HL' */
/* ------------------------------------------------ */
SETLDIRHLPR:
	ld	(XFER_LEN),bc	/* (MSXDOS: what RUN_HLPR transfers) */
	ld	a,b
	or	c	/* Shortcut comparison. Takes advantage that */
/* only 512 and 2 will have this OR bitmask */
/* to save time */
	cp	+((512)>>8)	/* bc=512? */
	exx
	jr	nz,SETLDIRHLPR_useLDIR	/* No, must use LDIR then */

/* Check for a Z80 or R800 */
	xor	a	/* Clear Cy */
	dec	a	/* A=#FF */
	.db	0xED, 0xF9	/* mulub a,a */
	jr	c,SETLDIRHLPR_useLDIR	/* Always use LDIR in RAM for the R800 */

	ld	hl,LDI512
	exx
	ret

SETLDIRHLPR_useLDIR:
	exx
	push	bc
	exx
	pop	de	/* de=block size */
	ld	l,(ix+DEVINFO_pBASEWRK)
	ld	h,(ix+DEVINFO_pBASEWRK+1)
/* Set the the block size */
/* *** BLKLEN must be the first data in the workArea */
	ld	(hl),e
	inc	hl
	ld	(hl),d
/* Point to the data transfer routine */
	ld	de,WRKAREA_LDIRHLPR-1
	add	hl,de
	exx	/* hl'=Pointer to LDIR helper routine */
	ret



/* ------------------------------------------------ */
/* Initialize the work area */
/* ------------------------------------------------ */
INIWORK:
/* Clear the WorkArea */
	push	ix
	pop	hl
	push	hl
	ld	b,WRKAREA__SIZE
	xor	a
INIWORK_clrwork2:
	ld	(hl),a
	inc	hl
	djnz	INIWORK_clrwork2

	pop	hl
/* Set the pointers to go back to the base of the WorkArea */
	ld	(ix+WRKAREA_MASTER+DEVINFO_pBASEWRK),l
	ld	(ix+WRKAREA_MASTER+DEVINFO_pBASEWRK+1),h
	ld	(ix+WRKAREA_SLAVE+DEVINFO_pBASEWRK),l
	ld	(ix+WRKAREA_SLAVE+DEVINFO_pBASEWRK+1),h

/* Install the data transfer helper routine in the WorkArea */
/* This speeds up the LDIR speed a lot for the R800 */
	ld	de,WRKAREA_LDIRHLPR
	add	hl,de
	ex	de,hl
	ld	hl,R800DATHLP
	ld	bc,R800DATHLP_end-R800DATHLP
	ldir

/* Point the LD BC (addr) from LDIRHLPR to BLKLEN */
	push	ix
	pop	hl
	ld	de,WRKAREA_BLKLEN
	add	hl,de	/* hl=pointer to BLKLEN */
	ld	(ix+WRKAREA_LDIRHLPR+3),l
	ld	(ix+WRKAREA_LDIRHLPR+4),h
	ret

/* ------------------------------------------------ */
/* R800 data transfer routine, copied to the WorkArea */
/* ------------------------------------------------ */
R800DATHLP:
	exx
	ld	bc,(0)	/* The address will be set by INIWORK */
	ldir
	ret
R800DATHLP_end:

/*----------------------------------------------------------------------------- */

/* Restore screen parameters on MSX>=2 if they're not set yet */
/* Input   : none */
/* Output  : none */
/* Modifies: all */
MYSETSCR:
	ld	a,(MSXVER)
	or	a	/* MSX1? */
	jr	nz,MYSETSCR_notMSX1	/* No, skip */
MYSETSCR_MSX1:
	ld	a,(SCRMOD)
	or	a	/* SCREEN0 already? */
	ret	z	/* Yes, quit */
	jp	INITXT	/* set screen0 */

MYSETSCR_notMSX1:
	ld	c,0x23	/* Block-2, R#3 */
	ld	ix,REDCLK
	call	EXTROM
	and	1
	ld	b,a
	ld	a,(SCRMOD)
	cp	b
	jr	nz,MYSETSCR_restore
	inc	c
	ld	ix,REDCLK
	call	EXTROM
	ld	b,a
	inc	c
	ld	ix,REDCLK
	call	EXTROM
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	or	b
	ld	b,a
	ld	a,(LINLEN)
	cp	b
	ret	z
MYSETSCR_restore:
	xor	a	/* Don't displat the function keys */
	ld	ix,SDFSCR
	jp	EXTROM

/*----------------------------------------------------------------------------- */
/* Prints a byte in hex */
/* Input : A=byte to be printed */
/* Modifies: C */
PRINTHEXBYTE:
	ld	c,a
	rrca
	rrca
	rrca
	rrca
	and	0xF
	call	printnibble
	ld	a,c
	and	0xF
	call	printnibble
	ret

printnibble:
	cp	10	/* <=9? */
	jr	c,printnibble_print09	/* Yes, skip */
/*	ld	a,9		; Limit to 1 digit */
	cp	15
	jr	c,printnibble_printAF
	ld	a,0xF	/* Limit to 15 */
printnibble_printAF:
	add	a,'A'-10
	jp	CHPUT
printnibble_print09:
	add	a,'0'
	jp	CHPUT

/*----------------------------------------------------------------------------- */

/* Check if the STOP key was signaled on DRV_INIT */
/* Input   : none */
/* Output  : none */
/* Modifies: all */

INICHKSTOP:
	ld	a,(INTFLG)
	cp	4	/* Was STOP pressed? */
	ret	nz	/* No, quit as fast as possible */

/* Handle STOP to pause and read messages, and ask for the copyright info */
	ld	de,BOOTPAUSE_S
	call	PRINT
INICHKSTOP_wait1:
	ld	a,7
	call	B_SNSMAT
	and	0x10	/* Is STOP still pressed? */
	jr	z,INICHKSTOP_wait1	/* Wait for STOP to be released */
	xor	a
	ld	(INTFLG),a	/* Clear STOP flag */
	ld	b,0	/* b=inhibit 'i' key flag */
INICHKSTOP_wait2:
	call	B_CHSNS
	call	nz,INICHKSTOP_chkikey	/* Wait until a key is pressed */
	ld	a,(INTFLG)
	cp	4	/* Was STOP pressed? */
	jr	nz,INICHKSTOP_wait2	/* No, return */
	xor	a
	ld	(INTFLG),a	/* Clear STOP flag */
	call	B_KILBUF
	ld	b,30	/* Since the user is trying pause the */
INICHKSTOP_wait3:
	call	HALT_W	/* boot messages, this gives him enough */
/* time to react and pause the next */
/* driver */
	ld	a,(INTFLG)
	cp	4	/* Was STOP pressed? */
	ret	z	/* quit so the next driver can process it */
	djnz	INICHKSTOP_wait3	/* The user will have the impression */
/* that he has a perfect timing.   ;) */
	ret

INICHKSTOP_chkikey:
	bit	0,b	/* Was the copyright message shown? */
	ret	nz	/* Yes, return */
	call	B_CHGET
	cp	'i'
	jr	z,INICHKSTOP_showcopyright
	cp	'I'
	ret	nz
INICHKSTOP_showcopyright:
	inc	b	/* Inhibit further presses of the i key */
	ld	de,COPYRIGHT_S
	jp	PRINT





/*======================= */
/* Strings */
/*======================= */

INFO_S:
	.db	13
	.ascii	"Sunrise compatible IDE driver v"
	.db	27, 'J'
	.db	VER_MAIN+0x30, '.', VER_SEC+0x30, '.', VER_REV+0x30

#ifdef MASTER_ONLY

	.db	13, 10
	.ascii	"Master device only edition"

#endif

CRLF_S:
	.db	13, 10, 0
COPYRIGHT_S:
	.ascii	"(c) 2009 Zetaman"
	.db	13, 10
	.ascii	"(c) 2014 Piter Punk"
	.db	13, 10
	.ascii	"(c) 2017 FRS"
	.db	13, 10, 13, 10, 0

BOOTPAUSE_S:
	.ascii	"Paused. Press <i> to show the copyright info."
	.db	13, 10, 0

SEARCH_S:
	.ascii	"Searching: "
	.db	0

NODEVS_S:
	.ascii	"not found"
	.db	13, 10, 0
ABORTED_S:
	.ascii	"<aborted>"
	.db	13, 10, 0
INIT_S:
	.db	13
	.ascii	"Initializing : "
	.db	27, 'J', 0
MASTER_S:
	.db	13
	.ascii	"Master device: "
	.db	27, 'J', 0

#ifndef MASTER_ONLY

SLAVE_S:
	.db	13
	.ascii	"Slave device : "
	.db	27, 'J', 0

#endif

OK_S:
	.ascii	"Ok"
	.db	13, 10, 0
ERROR_S:
	.ascii	"Error!"
	.db	13, 10, 0

DETECT_S:
	.ascii	"detecting"
	.db	0
DETECT_S_unknown:
	.ascii	"Unknown device "
	.db	0
DETECT_S_unsupported:
	.ascii	"Unsuppored device"
	.db	0
DETECT_S_oparenthesis:
	.ascii	" ("
	.db	0
DETECT_S_chs:
	.ascii	"CHS"
	.db	0
DETECT_S_lba:
	.ascii	"LBA"
	.db	0
DETECT_S_atapi:
	.ascii	"ATP"
	.db	0


DIAGS_S:
DIAGS_S_nomaster:
	.ascii	"<failed>"
	.db	7, 13, 10, 0
DIAGS_S_formatter:
	.ascii	"<formatter device error>"
	.db	7, 13, 10, 0
DIAGS_S_buffer:
	.ascii	"<sector buffer error>"
	.db	7, 13, 10, 0
DIAGS_S_ECC:
	.ascii	"<ECC circuitry error>"
	.db	7, 13, 10, 0
DIAGS_S_microcontroller:
	.ascii	"<controlling microprocessor error>"
	.db	7, 13, 10, 0
DIAGS_S_unknown:
	.ascii	"<unknown error "
	.db	7, 0


/*======================= */
/* Variables */
/*======================= */
/*	.phase	#C000 */
/*TEMP_WORK	WRKTEMP */
/*	.dephase */



/*----------------------------------------------------------------------------- */

/* Padding up to the required driver size */

/*============================================================================= */
/* The layer that makes this a driver in RAM (MSXDOS) */
/*============================================================================= */

/* The driver runs in 4100h of a segment of the mapper, in page 1, and the */
/* registers of the interface are in page 1 of its slot: each one is read */
/* and written through RDSLT and WRSLT, keeping every register and the */
/* flags, and the 512-byte transfers run from page 3, from a routine */
/* copied to the stack that puts the slot of the interface in page 1. */

RAMAD0 = 0xF341	/* The RAM slots of pages 0-3 */
DRVTBL = 0xFB21	/* Drives and slot of each disk interface */

/* Driver query 6: initialize the driver in RAM */
/* Input:  B = RAM slot, C = segment of the driver, DE = character output */
/* Output: A = RESULT_OK or RESULT_INIT_ERROR, B = 0 (no hooks) */

DO_DRVQ_INIT_RAM:
	ld	a,b
	ld	(MYSLOT),a
	ld	a,c
	ld	(MYSEG),a
	push	de
	pop	iy	/* CHPUT goes through it */
	call	FIND_IDE
	jr	c,DO_DRVQ_INIT_RAM_noide
	ld	a,1
	call	DRV2_DRV_INIT
	ld	a,(WRKBASE+WRKAREA_MASTER+DEVINFO_t321D)
	and	3
	ld	a,RESULT_INIT_ERROR	/* no device: no driver */
	ret	z
	ld	b,0
	xor	a
	ret
DO_DRVQ_INIT_RAM_noide:
	ld	de,NOIDE_S
	call	PRINT
	ld	a,RESULT_INIT_ERROR
	ret

/* Driver query 7: shut down the driver in RAM */

DO_DRVQ_SHUTDOWN_RAM:
	xor	a
	ret

/* Find the slot of the interface, IDESLOT: the one in the initialization */
/* data ("n" or "n-m", as DEVICE=SUNRISE.DRV 1-2 gives it), or the first */
/* one, among the slots that are neither RAM nor a disk interface, where the */
/* sector count register keeps what is written to it once the IDE */
/* registers are on and the master is selected.  Output: Cy if none. */

FIND_IDE:
	ld	hl,0x4000	/* The initialization data */
	ld	a,(hl)
	or	a
	jr	z,FIND_IDE_scan
	ld	b,a
FIND_IDE_skip:
	inc	hl
	ld	a,(hl)
	cp	' '
	jr	nz,FIND_IDE_digit
	djnz	FIND_IDE_skip
	jr	FIND_IDE_scan
FIND_IDE_digit:
	sub	'0'
	cp	4
	jr	nc,FIND_IDE_scan
	ld	c,a	/* C = primary slot */
	inc	hl
	ld	a,(hl)
	cp	'-'
	ld	a,c
	jr	nz,FIND_IDE_given
	inc	hl
	ld	a,(hl)
	sub	'0'
	cp	4
	jr	nc,FIND_IDE_scan
	rlca
	rlca
	or	c
	or	0x80
FIND_IDE_given:
	call	TEST_IDE
	ret	nc
	scf
	ret
FIND_IDE_scan:
	ld	c,0	/* Primary slot */
FIND_IDE_prim:
	ld	hl,EXPTBL
	ld	a,l
	add	a,c
	ld	l,a
	ld	a,(hl)
	and	0x80
	or	c	/* A = slot, expanded or not */
	ld	b,4
	jp	p,FIND_IDE_one
FIND_IDE_sec:
	push	bc
	call	FIND_IDE_try
	pop	bc
	ret	nc
	add	a,4
	djnz	FIND_IDE_sec
	jr	FIND_IDE_nextprim
FIND_IDE_one:
	call	FIND_IDE_try
	ret	nc
FIND_IDE_nextprim:
	inc	c
	ld	a,c
	cp	4
	jr	nz,FIND_IDE_prim
	scf
	ret

/* Try the slot in A unless it is RAM or a disk interface (DRVTBL). */
/* Output: Cy if it is not the interface; A is kept */
FIND_IDE_try:
	push	af
	ld	hl,RAMAD0
	ld	b,4
FIND_IDE_ram:
	cp	(hl)
	jr	z,FIND_IDE_no
	inc	hl
	djnz	FIND_IDE_ram
	ld	hl,DRVTBL+1
	ld	b,4
FIND_IDE_drv:
	cp	(hl)
	jr	z,FIND_IDE_no
	inc	hl
	inc	hl
	djnz	FIND_IDE_drv
	call	TEST_IDE
	jr	c,FIND_IDE_no
	pop	af
	or	a
	ret
FIND_IDE_no:
	pop	af
	scf
	ret

/* Is the interface in slot A?  If so IDESLOT is A. */
/* Output: Cy if not; A is kept */
TEST_IDE:
	ld	(IDESLOT),a
	push	af
	call	IDE_ON
	ld	a,0xE0	/* the master (a missing slave reads FFh) */
	call	WR_HEAD
	ld	a,0x55
	call	WR_SECCNT
	call	RD_SECCNT
	cp	0x55
	jr	nz,TEST_IDE_no
	ld	a,0xAA
	call	WR_SECCNT
	call	RD_SECCNT
	cp	0xAA
	jr	nz,TEST_IDE_no
	call	IDE_OFF
	pop	af
	or	a
	ret
TEST_IDE_no:
	call	IDE_OFF
	pop	af
	scf
	ret

/* --- The registers, through the slot of the interface */

RD_STATUS:
	push	hl
	ld	hl,IDE_STATUS
	jr	ide_rd
RD_ERROR:
	push	hl
	ld	hl,IDE_ERROR
	jr	ide_rd
RD_SECCNT:
	push	hl
	ld	hl,IDE_SECCNT
	jr	ide_rd
RD_LBAMID:
	push	hl
	ld	hl,IDE_LBAMID
	jr	ide_rd
RD_LBAHIGH:
	push	hl
	ld	hl,IDE_LBAHIGH
	jr	ide_rd
RD_DATA0:
	push	hl
	ld	hl,IDE_DATA
	jr	ide_rd
RD_DATA1:
	push	hl
	ld	hl,IDE_DATA+1

/* A := the byte at HL of the slot of the interface; every other register */
/* and the flags are kept, and the interrupts are left as they were */
/* (the caller pushed HL) */
ide_rd:
	push	af
	push	bc
	push	de
	ld	a,i	/* P/V := interrupts enabled */
	push	af
	ld	a,(IDESLOT)
	call	0x000C	/* RDSLT */
	ld	(IDE_TMP),a
	pop	af
	jp	po,ide_rd_di
	ei
ide_rd_di:
	pop	de
	pop	bc
	pop	af
	ld	a,(IDE_TMP)
	pop	hl
	ret

WR_SECCNT:
	push	hl
	ld	hl,IDE_SECCNT
	jr	ide_wr
WR_CMD:
	push	hl
	ld	hl,IDE_CMD
	jr	ide_wr
WR_FEAT:
	push	hl
	ld	hl,IDE_FEAT
	jr	ide_wr
WR_LBALOW:
	push	hl
	ld	hl,IDE_LBALOW
	jr	ide_wr
WR_LBAMID:
	push	hl
	ld	hl,IDE_LBAMID
	jr	ide_wr
WR_LBAHIGH:
	push	hl
	ld	hl,IDE_LBAHIGH
	jr	ide_wr
WR_HEAD:
	push	hl
	ld	hl,IDE_HEAD
	jr	ide_wr
WR_DEVCTRL:
	push	hl
	ld	hl,IDE_DEVCTRL
	jr	ide_wr
WR_BANK:
	push	hl
	ld	hl,IDE_BANK

/* The byte at HL of the slot of the interface := A; every register and */
/* the flags are kept (the caller pushed HL) */
ide_wr:
	push	af
	push	bc
	push	de
	ld	e,a
	ld	a,i
	push	af
	ld	a,(IDESLOT)
	call	0x0014	/* WRSLT */
	pop	af
	jp	po,ide_wr_di
	ei
ide_wr_di:
	pop	de
	pop	bc
	pop	af
	pop	hl
	ret

WR_LBAMID_DE:
	push	af
	ld	a,e
	call	WR_LBAMID
	ld	a,d
	call	WR_LBAHIGH
	pop	af
	ret
WR_LBAMID_HL:
	push	af
	ld	a,l
	call	WR_LBAMID
	ld	a,h
	call	WR_LBAHIGH
	pop	af
	ret
RD_LBAMID_HL:
	push	af
	call	RD_LBAMID
	ld	(IDE_TMP2),a
	call	RD_LBAHIGH
	ld	h,a
	ld	a,(IDE_TMP2)
	ld	l,a
	pop	af
	ret
RD_DATA_HL:	/* the low byte first: it latches the high one */
	push	af
	call	RD_DATA0
	ld	(IDE_TMP2),a
	call	RD_DATA1
	ld	h,a
	ld	a,(IDE_TMP2)
	ld	l,a
	pop	af
	ret
RD_DATA_DE:
	push	af
	call	RD_DATA0
	ld	e,a
	call	RD_DATA1
	ld	d,a
	pop	af
	ret

/* --- DCOMPR (RST 20h of the BIOS): page 0 is not the BIOS here. */
/* Z if HL = DE, Cy if HL < DE; changes AF only */

DCOMPR_R:
	ld	a,h
	cp	d
	ret	nz
	ld	a,l
	cp	e
	ret

/* --- HALT, a wait for the next interrupt, of about 16 ms: in a driver in */
/* RAM the kernel may call with the interrupts off, and then it is a loop */
/* of about 20 ms at 3.58 MHz */

HALT_W:
	push	af
	ld	a,i
	jp	po,HALT_W_busy
	pop	af
	halt
	ret
HALT_W_busy:
	push	bc
	ld	bc,2750
HALT_W_loop:
	dec	bc
	ld	a,b
	or	c
	jr	nz,HALT_W_loop
	pop	bc
	pop	af
	ret

/* --- The BIOS, through its slot (page 0 is not the BIOS here) */

B_SNSMAT:
	push	ix
	ld	ix,SNSMAT
	jr	b_bios
B_CHSNS:
	push	ix
	ld	ix,CHSNS
	jr	b_bios
B_KILBUF:
	push	ix
	ld	ix,KILBUF
	jr	b_bios
B_CHGET:
	push	ix
	ld	ix,CHGET
	jr	b_bios
B_BREAKX:
	push	ix
	ld	ix,BREAKX
b_bios:
	push	iy
	ld	iy,(EXPTBL-1)
	call	CALSLT
	pop	iy
	pop	ix
	ret

/* --- Transfers: HL = source, DE = destination, BC = length, one of the */
/* two in the data window of the interface; as LDIR, HL and DE advance and */
/* BC ends zero.  The other side in page 1 (the segment of the driver) */
/* goes through 64 bytes of the stack. */

IDE_LDIR:
	push	af
	push	ix
	ld	a,b
	or	c
	jp	z,ildir_ret
	ld	a,h
	cp	0x7C	/* Reading: HL in the data window */
	jr	c,ildir_write
	cp	0x7E
	jr	nc,ildir_write
	ld	a,d
	and	0xC0
	cp	0x40
	jr	z,ildir_rchunk
	call	IDE_XFER
	jp	ildir_ret
ildir_write:
	ld	a,h
	and	0xC0
	cp	0x40
	jr	z,ildir_wchunk
	call	IDE_XFER
	jp	ildir_ret

ildir_rchunk:	/* interface -> stack -> page 1 */
	ld	ix,0-64
	add	ix,sp
	ld	sp,ix
ildir_rloop:
	ld	(XF_LEFT),bc
	call	ildir_n	/* BC := the chunk */
	push	de
	push	bc
	push	ix
	pop	de
	call	IDE_XFER
	pop	bc
	pop	de
	push	hl
	push	ix
	pop	hl
	push	bc
	ldir
	pop	bc
	pop	hl
	call	ildir_less
	jr	nz,ildir_rloop
	jr	ildir_unchunk

ildir_wchunk:	/* page 1 -> stack -> interface */
	ld	ix,0-64
	add	ix,sp
	ld	sp,ix
ildir_wloop:
	ld	(XF_LEFT),bc
	call	ildir_n
	push	de
	push	bc
	push	ix
	pop	de
	ldir
	pop	bc
	pop	de
	push	hl
	push	ix
	pop	hl
	push	bc
	call	IDE_XFER
	pop	bc
	pop	hl
	call	ildir_less
	jr	nz,ildir_wloop
ildir_unchunk:
	ld	ix,64
	add	ix,sp
	ld	sp,ix
ildir_ret:
	ld	bc,0
	pop	ix
	pop	af
	ret

/* BC := the smaller of BC and 64 */
ildir_n:
	ld	a,b
	or	a
	jr	nz,ildir_n64
	ld	a,c
	cp	64
	ret	c
ildir_n64:
	ld	bc,64
	ret

/* BC := what is left, (XF_LEFT) minus BC; NZ if it is not zero */
ildir_less:
	push	hl
	ld	hl,(XF_LEFT)
	or	a
	sbc	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
	ld	a,b
	or	c
	ret

/* LDIR from page 3, with the interface in page 1 and the interrupts off */
IDE_XFER:
	ld	(XF_HL),hl
	ld	(XF_DE),de
	ld	(XF_BC),bc
	push	af
	ld	a,i
	push	af
	di
	ld	hl,0-(XFER_END-XFER_CODE)
	add	hl,sp
	ld	sp,hl
	ex	de,hl
	ld	hl,XFER_CODE
	ld	bc,XFER_END-XFER_CODE
	push	de
	ldir
	pop	hl
	ld	(XF_JP+1),hl
	push	hl
	ld	bc,XFER_IDESLOT-XFER_CODE
	add	hl,bc
	ld	a,(IDESLOT)
	ld	(hl),a
	pop	hl
	ld	bc,XFER_MYSLOT-XFER_CODE
	add	hl,bc
	ld	a,(MYSLOT)
	ld	(hl),a
	ld	hl,(XF_HL)
	ld	de,(XF_DE)
	ld	bc,(XF_BC)
	call	XF_JP
	ld	(XF_HL),hl
	ld	(XF_DE),de
	ld	hl,XFER_END-XFER_CODE
	add	hl,sp
	ld	sp,hl
	pop	af
	jp	po,ide_xfer_di
	ei
ide_xfer_di:
	pop	af
	ld	hl,(XF_HL)
	ld	de,(XF_DE)
	ld	bc,0
	ret
XF_JP:
	jp	0

/* Copied to the stack: the slots are patched in */
XFER_CODE:
	push	hl
	push	de
	push	bc
	.db	0x3E	/* ld a,n */
XFER_IDESLOT:
	.db	0
	ld	h,0x40
	call	0x0024	/* ENASLT: the interface in page 1 */
	pop	bc
	pop	de
	pop	hl
	ldir
	push	hl
	push	de
	push	bc
	.db	0x3E
XFER_MYSLOT:
	.db	0
	ld	h,0x40
	call	0x0024	/* ENASLT: the driver again */
	pop	bc
	pop	de
	pop	hl
	ret
XFER_END:

NOIDE_S:
	.ascii	"Sunrise IDE: no interface found"
	.db	13, 10, 0

/* --- Variables and work area, in the segment */

XFER_LEN:	.dw	0
XF_HL:	.dw	0
XF_DE:	.dw	0
XF_BC:	.dw	0
XF_LEFT:	.dw	0
MYSLOT:	.db	0
MYSEG:	.db	0
IDESLOT:	.db	0
IDE_TMP:	.db	0
IDE_TMP2:	.db	0
WRKBASE:
	.ds	WRKAREA__SIZE
WRKTEMP_AREA:
	.ds	WRKTEMP__SIZE

DRV_END:
__endasm;
