#include "kernel.h"

__asm
	.globl	SETHOOKS, DSKERRMSG, FIND_CMD, CHK_FDISK
	.text
/* Disk BASIC code moved here from bank 0 (dskbasic.c) since it runs */
/* rarely: once per boot, when an error message is printed, or for CALL */
/* statements.  It's called through the BPROC vectors in bank.inc.  The */
/* handlers stay in bank 0: they are referenced through HK_xxx aliases defined */
/* there (by the $HOOK macro for the hook handlers), exported via b0lab_b1.inc. */

/* PROCNM = 0xFD89: in the headers */
TXTTAB = 0xF676

SETHOOKS:

/* Cancel hook at POSDSK to allow FILES "*.COM" etc. */

	ld	hl,POSDSK
	ld	de,0xFEBC	/* H.POSD */
	ld	bc,5
	ldir

/* Set up other hooks */

	ld	hl,HOKTBL
SDSKL:
	ld	e,(hl)	/* get hook address to [DE] */
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,e	/* end of table? */
	or	d
	ret	z	/* yes */
	ex	de,hl
	ld	(hl),0xF7	/* RST 30H operation code */
	inc	hl
	ld	a,(MASTER_SLOT)
	ld	(hl),a	/* set my slot address */
	inc	hl
	ex	de,hl
	ldi	/* set address */
	ldi
	ld	a,0xC9	/* set "RET" instruction */
	ld	(de),a
	jr	SDSKL

/* Hook data table */

HOKTBL:
	.dw	0xFDEF, HK_DSKO_
	.dw	0xFE17, HK_DSKI_
	.dw	0xFDF9, HK_NAME
	.dw	0xFDFE, HK_KILL
	.dw	0xFE08, HK_DKCOPY
	.dw	0xFE12, HK_DSKF
	.dw	0xFE21, HK_LSET
	.dw	0xFE26, HK_RSET
	.dw	0xFE2B, HK_FIELD
	.dw	0xFE30, HK_MKI_
	.dw	0xFE35, HK_MKS_
	.dw	0xFE3A, HK_MKD_
	.dw	0xFE3F, HK_CVI
	.dw	0xFE44, HK_CVS
	.dw	0xFE49, HK_CVD
	.dw	0xFE4E, HK_GETPTR
	.dw	0xFE58, HK_NOFOR
	.dw	0xFE5D, HK_NULOPN
	.dw	0xFE62, HK_NTFL0
	.dw	0xFE71, HK_BINSAV
	.dw	0xFE76, HK_BINLOD
	.dw	0xFE7B, HK_FILES
	.dw	0xFE80, HK_DGET
	.dw	0xFE85, HK_FILOU1
	.dw	0xFE8A, HK_INDSKC
	.dw	0xFE99, HK_LOC
	.dw	0xFE9E, HK_LOF
	.dw	0xFEA3, HK_EOF
	.dw	0xFEAD, HK_BAKUPT
	.dw	0xFEB2, HK_PARDEV
	.dw	0xFEB7, HK_NODEV
	.dw	0xFEFD, HK_ERRPRT
	.dw	0xFFA7, HK_PHYDIO
	.dw	0xFFAC, HK_FORMAT
	.dw	0	/* end of table */

/* Routine which allows FILES "*.BAS" etc. */

POSDSK:
	inc	sp
	inc	sp
	jp	0x6F1D

/* DSKERRMSG copies a disk BASIC error message to a buffer, for the H.ERRP */
/* hook handler (ERRPRT in bank 0). It maps the error code to the message */
/* number and calls this through the BPROC vector. */

/* Input:  B  = Message number (1 = first message of DERMSG) */
/* DE = Buffer for the message (MAXMSGLEN bytes) */
/* Output: HL = Buffer, it contains a zero, the message and a zero */
/* E  = 1 (error code to print the message at HL) */

DSKERRMSG:
	ld	hl,DERMSG
ERPRT1:
	ld	a,(hl)
	and	a
	inc	hl
	jr	nz,ERPRT1
	djnz	ERPRT1
	dec	hl
	push	de
	ld	bc,MAXMSGLEN
	ldir
	ld	e,1	/* modify error code */
	pop	hl	/* modify error message address */
	ret

/* Error codes 60 (3Ch) and up, in order. DOS 1 mode only has codes up to */
/* 71 and 76 to 80, and 80 there is "Illegal in emulation" (the last one). */

DERMSG:
	.db	0
	.ascii	"Bad FAT"
	.db	0
	.ascii	"Bad file mode"
	.db	0
	.ascii	"Bad drive name"
	.db	0
	.ascii	"Bad sector number"
	.db	0
	.ascii	"File still open"
	.db	0
	.ascii	"File already exists"
	.db	0
	.ascii	"Disk full"
	.db	0
	.ascii	"Too many files"
	.db	0
	.ascii	"Disk write protected"
	.db	0
	.ascii	"Disk I/O error"
	.db	0
	.ascii	"Disk offline"
	.db	0
	.ascii	"Rename across disk"
	.db	0

	.ascii	"File write protected"
	.db	0
	.ascii	"Directory already exists"
	.db	0
	.ascii	"Directory not found"
	.db	0
	.ascii	"RAM disk already exists"
	.db	0

	.ascii	"Invalid device driver"
	.db	0
	.ascii	"Invalid device number"
	.db	0
	.ascii	"Invalid partition number"
	.db	0
	.ascii	"Partition already in use"
	.db	0

	.ascii	"File is mounted"
	.db	0
	.ascii	"Bad file size"
	.db	0
	.ascii	"Cluster sequence error"
	.db	0
	.ascii	"Initialization error"
	.db	0

	.ascii	"Illegal in emulation"	/* DOS 1 mode code 80 */
	.db	0

/* '----+----1----+----2----' */

MAXMSGLEN = 24+2	/* 2 extra spaces are for terminators */

/* FIND_CMD searches the CALL statement name (PROCNM) in the table of */
/* expanded statements. */

/* Output: Cy=0 and DE = handler address if found (see the table for the */
/* encoding of the bank), Cy=1 if not found. HL is preserved. */

FIND_CMD:
	push	hl
	ld	hl,COMMAND
CKCMD1:
	ld	de,PROCNM
CKCMD2:
	ld	a,(de)	/* get specified statement */
	cp	(hl)	/* compare with my statement */
	jr	nz,NOTCMD	/* failed, try next statement */
	inc	de
	inc	hl
	and	a	/* end of name? */
	jr	nz,CKCMD2	/* check more characters */
	ld	e,(hl)	/* get address in [DE] */
	inc	hl
	ld	d,(hl)
	pop	hl	/* Cy=0 after "and a" */
	ret

NOTCMD:
	ld	c,0xFF	/* skip till end of name */
	xor	a
	cpir
	inc	hl	/* skip address */
	inc	hl
	cp	(hl)	/* end of table? */
	jr	nz,CKCMD1	/* no, search next */
	pop	hl
	scf	/* command not in this cartridge */
	ret

/* Table of expanded statements (CALL commands), searched by FIND_CMD. */

/* Each entry is: name (zero-terminated), address (2 bytes). */
/* Address encoding for the dispatch routine: */
/* - High byte = 41h: bank 4 jump table entry (called via CALBNK) */
/* - High byte = C1h: bank 6 jump table entry (bit 15 set, called via CALBNK) */
/* - Any other high byte: direct call in bank 0 */

/* This means bank 4 and 6 jump tables must not exceed 256 bytes */
/* (i.e. must stay within 4100h-41FFh), which allows up to 85 entries each. */

COMMAND:
	.ascii	"SYSTEM"
	.db	0
	.dw	HK_SYSTEM
	.ascii	"FORMAT"
	.db	0
	.dw	HK_CFORMAT
	.ascii	"CHDRV"
	.db	0
	.dw	CCHDRV
	.ascii	"CHDIR"
	.db	0
	.dw	HK_CHDIR
	.ascii	"MKDIR"
	.db	0
	.dw	HK_MKDIR
	.ascii	"RMDIR"
	.db	0
	.dw	HK_RMDIR
	.ascii	"RAMDISK"
	.db	0
	.dw	HK_RAMDISK
	.ascii	"FDISK"
	.db	0
	.dw	HK_FDISK
	.ascii	"MAPDRV"
	.db	0
	.dw	HK_MAPDRV
	.ascii	"MAPDRVL"
	.db	0
	.dw	HK_MAPDRVL
	.ascii	"LOCKDRV"
	.db	0
	.dw	CLOCKDRV
	.ascii	"USR"
	.db	0
	.dw	CUSR
	.ascii	"CURDRV"
	.db	0
	.dw	CCURDRV
	.ascii	"MSXDOS"
	.db	0
	.dw	CMSXDOS
	.ascii	"DRVINFO"
	.db	0
	.dw	CDRVINFO
	.ascii	"DRIVERS"
	.db	0
	.dw	CDRIVERS
	.ascii	"IDRIVER"
	.db	0
	.dw	CIDRIVER | 0x8000
	.ascii	"UDRIVER"
	.db	0
	.dw	CUDRIVER | 0x8000
	.ascii	"BOOTKEYS"
	.db	0
	.dw	CBOOTKEYS | 0x8000
	.ascii	"EMUKILL"
	.db	0
	.dw	CEMUKILL | 0x8000
	.ascii	"SETSCREEN"
	.db	0
	.dw	CSETSCREEN | 0x8000

	.db	0	/* end of table */

/* CHK_FDISK checks if there's a BASIC program in memory before running */
/* CALL FDISK (which overwrites it), and prints a warning if so. */

/* Output: Z if there's no program, NZ if there is (warning printed) */

CHK_FDISK:
	ld	hl,(TXTTAB)
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	or	h
	ret	z
	ld	hl,FDISK_PROGRAM_EXISTS_WARNING
CHK_FDISK_LOOP:
	ld	a,(hl)
	inc	hl
	or	a
	jr	z,CHK_FDISK_END
	rst	0x18	/* OUTDO */
	jr	CHK_FDISK_LOOP
CHK_FDISK_END:
	inc	a	/* NZ */
	ret
__endasm;

static const char FDISK_PROGRAM_EXISTS_WARNING[] =
	"There's a BASIC program in memory!\r\n"
	"Save it if you want to keep it,\r\n"
	"delete it with NEW, then try again.";
