#include "kernel.h"

__asm
	.globl	S_DOSVER, DOSV0, S_DSKBASIC, BIOS_STAT, BIOS_IN, BIOS_OUT
	.globl	SCANKEYS, SCEND, OPEN_MSXDOS_SYS, D__INIT
	.globl	BSC, REBOOT
	.globl	BASIC, SET_DISKBASIC, DSKRW, HK_PHYDIO, D_MTOFF, TIMINT
	.globl	PROMPT, GSLT1, ALLOC
	.globl	GWRK, HOKFMT, HK_FORMAT, D_FORMAT, TO_BASIC_REQUIRED
	.globl	TIMI_NXT_AND_RAM, INIT_FIXED_DOS2, STAGE_KERNEL_HOOKS
	.text
start:
/* Conditional assembly switch */

#define NEW 1
#define BANKED 1
/* HYBRID	equ	-1		;DOS1/DOS2 hybrid system */

/* Some yummy ASCII control characters */

/* BELL = 0x7: in the headers */
/* TAB = 0x9: in the headers */
/* LF = 0xA: in the headers */
CLS = 0xC
/* CR = 0xD: in the headers */
/* ESC = 0x1B: in the headers */

/* MSX specific constants */

OUTDO = 0x18	/* output a character */
/* ID_BYTE = 0x2B: in the headers */
VERSION = 0x2D
CHAR_16 = 0x34
SNSMAT = 0x141	/* sense key matrix */
PHYDIO = 0x144	/* physical disk read/write */
KILBUF = 0x156	/* flush buffer */
CHGCPU = 0x180
GETCPU = 0x183

READYR = 0x409B	/* Warm start of BASIC */
INILIN = 0x4173	/* used to execute AUTOEXEC.BAS */
#if HYBRID
FCERR = 0x475A
#endif
CHKBRN = 0x6EF4
PRTTTL = 0x7D29

RAMLOW = 0xF380	/* Beginning of fixed work area for MSX */
#if HYBRID
USRTAB = 0xF39A	/* !=FCERR ==> ROM appl. /w MSX-DOS2 */
#endif
/* CNSDFG = 0xF3DE: in the headers */
CURLIN = 0xF41C	/* Current line number */
RG9SAV = 0xFFE8	/* Saved value of VDP register 9 (MSX2 and above) */
GHO_DRVTBL_PTR = 0xFD8E	/* PROCNM+5: DRVTBL pointer saved by ghost setup */
STKTOP = 0xF674	/* Pointer to bottom of stack */
TXTTAB = 0xF676	/* Beginning of BASIC text */
VARTAB = 0xF6C2
STREND = 0xF6C6	/* End of variable storage */
MAXFIL = 0xF85F	/* Maximum file number */

/* RS2IQ equ 0FAF5h */
/* HOKVLD = 0xFB20: in the headers */
HOOKSAV = 0xFB29	/* RS2IQ+52 Table of disk driver interrupt */

/* Definition of hooks */

/* H_TIMI = 0xFD9F: in the headers */
H_RUNC = 0xFECB	/* hook at RUNC */
H_CLEA = 0xFED0	/* hook at CLEARC */
H_LOPD = 0xFED5	/* hook at LOPDEF */
H_STKE = 0xFEDA	/* hook set by a auto-start cartridge */

/* Flags for disk system initialization */

MAXSEC = 0xF6AB	/* AUTLIN, used to detect the maximum */
/* sector size within the disk system. */
DISKID = 0xFD99	/* DEVICE, used to determine who is going */
/* to be the master. */

/* Extended BIOS hooks. */

FCALL = 0xFFCA	/* function call entry for devices */
DISINT = 0xFFCF	/* Disable device driver interrupts */
ENAINT = 0xFFD4	/* Enable device driver interrupts */

/* I/O ports. */

PPI_AR = 0xA8	/* PPI Port A data read */
PPI_AW = 0xA8	/* PPI Port A data write */

/* Disk system characteristics */

MASTER_DOS_VER = 0x99	/* 16*DOSVER##+SEC_DOS_VERSION_HIGH## */

MAXCARD = 4	/* max number of cartridges */
MAXDRV = 8	/* max number of drives supported by disk */
/* system */
BOOTAD = 0xC000	/* boot strap loader address */

/* Field definition of DPB */

DRVNUM = 0	/* drive number */
SECSIZ = 2	/* size of sector in bytes */
FATSIZ = 16	/* size of FAT in sectors */
FAT = 19	/* pointer to FAT */
DPBSIZE = 21	/* number of bytes per one DPB */

SCANKEYS_RAM_BASE = 0xA100

/* MACROs */

ORIGIN = KJUMP	/* ROM code starts here. */

START:

/* The entries of bank 1, each one at the address it has there: the call
 * leaves that address, plus three, on the stack */
	call	CALL_INIT	/* MAP_SCAN */
	call	CALL_INIT	/* DOSINIT */
	call	CALL_INIT	/* ROM_MSG */
	call	CALL_INIT	/* ERR_MSG */
	call	CALL_INIT	/* MAPBIO */
	call	CALL_INIT	/* BOOT_MENU */
	call	CALL_INIT	/* SKIP_FIRM */
	call	CALL_INIT	/* SETHOOKS */
	call	CALL_INIT	/* DSKERRMSG */
	call	CALL_INIT	/* FIND_CMD */
	call	CALL_INIT	/* CHK_FDISK */
	call	CALL_INIT	/* PRINT_HELP */
	call	CALL_INIT	/* INIT_KDATA */
	call	CALL_INIT	/* INIT_KSOURCE */
	call	CALL_INIT	/* INIT_KERNEL */

CALL_INIT:
	pop	ix
	ex	af,af
	ld	a,B_INIT
	dec	ix
	dec	ix
	dec	ix
	jp	CALBNK

/* Version and copyright strings. */

S_DOSVER:
DOSV0:
	.ascii	"MSXDOS kernel version "
	.db	MAIN_MSXDOS_VERSION+48, 46, SEC_MSXDOS_VERSION_HIGH+48

#if SEC_MSXDOS_VERSION_LOW > 0
	.db	46, SEC_MSXDOS_VERSION_LOW+48
#endif

#if ALPHA > 0
	.ascii	" alpha "
	.db	ALPHA+48, 32
#endif

#if BETA > 0
	.ascii	" beta "
	.db	BETA+48, 32
#endif

#if RC > 0
	.ascii	" RC "
	.db	RC+48, 32
#endif

#if RR > 0
	.db	114, RR+48, 32
#endif

	.db	0

S_DSKBASIC:
	.ascii	"MSXDOS "
	.db	MAIN_MSXDOS_VERSION+48, 46, SEC_MSXDOS_VERSION_HIGH+48
#if SEC_MSXDOS_VERSION_LOW > 0
	.db	46, SEC_MSXDOS_VERSION_LOW+48
#endif
	.ascii	" BASIC"
	.db	0

	.ascii	"Copyright (C) "
	.db	R_YEAR/1000 % 10 + 48
	.db	R_YEAR/ 100 % 10 + 48
	.db	R_YEAR/  10 % 10 + 48
	.db	R_YEAR      % 10 + 48
	.ascii	" Zetaman"
	.db	0

	.db	R_DATE/1000 % 10 + 48
	.db	R_DATE/ 100 % 10 + 48
	.db	R_DATE/  10 % 10 + 48
	.db	R_DATE      % 10 + 48
	.db	0

BIOS_STAT:
	ld	hl,KCONST
	jr	_GO_BIOS

BIOS_IN:
	ld	hl,KCONIN
	jr	_GO_BIOS

BIOS_OUT:
	ld	c,a	/* $OUT expects character in [A] */
	ld	hl,KCONOUT

_GO_BIOS:
	jp	MM_KERNEL_HL	/* Call the KBIOS in kernel page-0 */

/* These are the MSX-DOS1 compatible BDOS function  entries  scatterred */
/* around  41EFh~55FFh  in MSX-DOS version 1 ROM.  They must be kept as */
/* defined because MSXDOS.SYS version 1 calls them directly. */

	.ds	(0x41E8-ORIGIN)-(.-START), 0xC9
	jp	PROMPT

	.ds	(0x41EF-3-ORIGIN)-(.-START), 0xC9
	jp	SCANKEYS
CPMVER:
	ld	c,0xC
	jp	GO_DOS2

	.ds	(0x4200-ORIGIN)-(.-START), 0xC9

/* --- BOOT KEY INVERTERS --- */

/* These two bytes have one bit assigned for each key that has meaning at boot time. */
/* If the bit for one key is set, then the meaning of the key is inverted. */

/* E.g. if the bit for the SHIFT key is set, then all MSX-DOS kernels will be */
/* disabled by default, but will be enabled if the SHIFT key is pressed */
/* during boot (the opposite of the normal behavior). */

/* This does NOT have effect when setting the boot keys in RAM */
/* (if boot keys are set in RAM, the keyboard is completely ignored). */

/* These bytes are fixed at offset 200h (starting at 0) in ROM. */
/* They are always assembled as zero; to invert a key in the ROM itself, */
/* patch them in the ROM file (MKNEXROM does it with its /k option) */
/* before flashing in the hardware. Since msxdos 3 the usual way to */
/* invert a boot key is the persistent storage instead, which doesn't */
/* require modifying the ROM (see CALL BOOTKEYS and NEXBOOT /p). */

/* Bits are assigned to keys as follows: */

/* 0: 7654321. */
/* 1: ..CS.... (C = CTRL, S = SHIFT) */

/* "." bits are currently unused and should always be 0 to ensure compatibility */
/* with possible future extensions. */

KEYS_INV_0:
	.db	0

KEYS_INV_1:
	.db	0

/* This routine scans all the numeric and alphabetic keys, */
/* including the numeric keyboard. */

/* Input: A=0 for international keyboard, 1 for Russian keyboard */
/* Output: Keys in HLDEB (1 bit each, set if pressed): */

/* B: 76543210 */
/* E: FEDCBA98 */
/* D: NMLKJIHG */
/* L: VUTSRQPO */
/* H: ....ZYXW */

/* H holds also the status of CAPS, GRAPH, CTRL and SHIFT on bits 7,6,5,4 */
/* respectively. */

/* (routine placed here to use a big hole in ROM - may need to be moved */
/* if the routine grows) */

SK_ROW_0 = 0
SK_ROW_1 = 1
SK_ROW_2 = 2
SK_ROW_3 = 3
SK_ROW_4 = 4
SK_ROW_5 = 5
SK_ROW_6 = 6
SK_ROW_9 = 7
SK_ROW_10 = 8
SK_B = 9
SK_E = 10
SK_D = 11
SK_L = 12
SK_H = 13

SK_SIZE = 14

SCANKEYS:
	ld	ix,-SK_SIZE
	add	ix,sp
	ld	sp,ix

	push	af
	ld	bc,0x700
	push	ix
	pop	hl
	call	SK_GET_ROWS

	ld	bc,0x209
	call	SK_GET_ROWS

	pop	af
	or	a
	jr	nz,SCANK_RUSSIAN
	call	SK_INTERNATIONAL
	jr	SCANK_DONE
SCANK_RUSSIAN:
	call	SK_RUSSIAN
SCANK_DONE:

	ld	b,(ix+SK_B)
	ld	e,(ix+SK_E)
	ld	d,(ix+SK_D)
	ld	l,(ix+SK_L)
	ld	h,(ix+SK_H)

	ld	ix,SK_SIZE
	add	ix,sp
	ld	sp,ix
	ret

/* * International keyboard layout version */

/* 0: 76543210 */
/* 1: ......98 */
/* 2: BA...... */
/* 3: JIHGFEDC */
/* 4: RQPONMLK */
/* 5: ZYXWVUTS */
/* 6: .... CAPS GRAPH CTRL SHIFT */
/* Numeric: */
/* 9:  43210... */
/* 10: ...98765 */

SK_INTERNATIONAL:

/* * 0-7 */

	ld	a,(ix+SK_ROW_0)	/* 76543210 */
	ld	(ix+SK_B),a

/* * 8-F */

	ld	a,(ix+SK_ROW_1)
	and	3
	ld	b,a	/* ......89 */

	ld	a,(ix+SK_ROW_2)	/* BA...... */
	rrca
	rrca
	rrca
	rrca
	and	12	/* ....BA.. */
	or	b
	ld	b,a	/* ....BA89 */

	ld	a,(ix+SK_ROW_3)
	rlca
	rlca
	rlca
	rlca
	ld	c,a	/* FEDCJIHG */
	and	240	/* FEDC.... */
	or	b	/* FEDCBA89 */

	ld	(ix+SK_E),a

/* * G-N */

	ld	a,c
	and	15	/* ....JIHG */
	ld	b,a

	ld	a,(ix+SK_ROW_4)
	rlca
	rlca
	rlca
	rlca
	ld	c,a	/* NMLKRQPO */
	and	240	/* NMLK.... */
	or	b	/* NMLKJIHG */

	ld	(ix+SK_D),a

/* * O-V */

	ld	a,c
	and	15	/* ....RQPO */
	ld	b,a

	ld	a,(ix+SK_ROW_5)
	rlca
	rlca
	rlca
	rlca
	ld	c,a	/* VUTSZYXW */
	and	240	/* VUTS.... */
	or	b	/* VUTSRQPO */

	ld	(ix+SK_L),a

/* * W-Z */

	ld	a,c
	and	15	/* ....ZYXW */
	ld	(ix+SK_H),a
	ld	h,a

SK_COMMON:
/* Input: H = (SK_H) */

/* * CAPS-GRAPH-CTRL-SHIFT */

	ld	a,(ix+SK_ROW_6)
	rlca
	rlca
	rlca
	rlca
	and	240	/* CAPS-GRAPH-CTRL-SHIFT-ZYXW */
	or	h

	ld	(ix+SK_H),a

/* * Numeric keyboard */

	ld	a,(ix+SK_ROW_9)	/* 43210... from numeric keyboard */
	rrca
	rrca
	rrca
	and	31
	ld	b,a	/* ...43210 from numeric keyboard */

	ld	a,(ix+SK_ROW_10)	/* ...98765 from numeric keyboard */
	rlca
	rlca
	rlca
	rlca
	rlca
	ld	c,a	/* C = 765...98, we'll use it later */
	and	224	/* 765..... from numeric keyboard */
	or	b	/* 76543210 from numeric keyboard */

	or	(ix+SK_B)	/* 76543210 from either the regular or the numeric keyboard */
	ld	(ix+SK_B),a

	ld	a,c
	and	3	/* ......98 from numeric keyboard */
	or	(ix+SK_E)
	ld	(ix+SK_E),a	/* FEDCBA98, with 98 from either the regular or the numeric keyboard */

	ret

/* * Russian keyboard layout version */

/* 0: 654321.9 */
/* 1: V.H..087 */
/* 2: IF...B.. */
/* 3: O.RPAUWS */
/* 4: KJZ.TXDL */
/* 5: QN.CMGEY */
/* 6: .... CAPS GRAPH CTRL SHIFT */
/* Numeric: */
/* 9:  43210... */
/* 10: ...98765 */

SK_RUSSIAN:
	ld	a,(ix+SK_ROW_0)
	ld	c,a
	ld	b,(ix+SK_ROW_1)
	ld	e,0

	and	252	/* 654321.. */

	srl	b	/* Cy = 7 */
	rra	/* 7654321. */
	srl	a	/* .7654321 */

	srl	c	/* Cy = 9 */
	rl	e	/* E = .......9 */

	srl	b	/* Cy = 8 */
	rl	e	/* E = ......98 */

	srl	b	/* Cy = 0 */
	rl	a	/* 76543210 */

	ld	(ix+SK_B),a
	ld	(ix+SK_E),e

/* I'm sorry but that's it, only 9 disk image files supported in Russian keyboards. */
/* Pull request implementing the (hellish) conversion of the rest of the keys will be welcome. */

	xor	a
	ld	(ix+SK_D),a
	ld	(ix+SK_L),a
	ld	(ix+SK_H),a

	ld	h,a
	jp	SK_COMMON

/* Input:  HL = First work area address, B=Rows count, C=First row */
/* Output: HL = Last work area address used + 1 */
SK_GET_ROWS:
	ld	a,c
	call	SNSKEY
	cpl
	ld	(hl),a
	inc	hl
	inc	c
	djnz	SK_GET_ROWS
	ret

/* A clone of the SNSMAT routine in main BIOS */
SNSKEY:
	push	bc
	ld	c,a
	di
	in	a,(0xAA)
	and	0xF0
	add	a,c
	out	(0xAA),a
	ei
	in	a,(0xA9)
	pop	bc
	ret
SCEND:

NEWKEY = 0xFBE5
CAPST = 0xFCAB
KANAST = 0xFCAC
CLIKSW = 0xF3DB
KILBUF = 0x156

RAMKEYSIG_END:

	.ds	(0x436C-ORIGIN)-(.-START), 0xC9
FDEL:
	ld	c,0x13
	jp	GO_DOS2

	.ds	(0x4392-ORIGIN)-(.-START), 0xC9
FREN:
	ld	c,0x17
	jp	GO_DOS2

OPEN_MSXDOS_SYS:
	ld	de,NSYS_NAME
	xor	a
	ld	c,_OPEN
	jp	BOOT_BDOS

NSYS_NAME:
	.ascii	"\\IO.SYS"
	.db	0

	.ds	(0x4462-ORIGIN)-(.-START), 0xC9
FOPEN:
	ld	c,0xF
	jp	GO_DOS2

TIMI_DOS2_DRV:

/* Call the interrupt routines of drivers attached to MSX-DOS 2 kernels. */
/* These are the ones that have an entry in HOOKSAV whose slot number matches */
/* the entry with the same index in DRVTBL##, thus representing a "my hook" entry */
/* (if the slot number is different then the HOOKSAV entry has been */
/* set by a driver attached to a MSX-DOS 1 kernel, and in this case */
/* it represents a "previous hook" entry and the driver itself will call it */
/* at the end of its own interrupt routine). */

	ld	de,DRVTBL
	ld	hl,HOOKSAV
	ld	b,MAXCARD
scan_loop:
	ld	a,(de)	/* Get number of drives */
	and	a	/* no drives? */
	ret	z	/* yes, done */

	inc	de
	ld	a,(de)	/* Get slot address from DRVTBL## */
	inc	de
	cp	(hl)	/* same slot number in equivalent HOOKSAV entry? */
	jr	nz,next_cart	/* no, HOOKSAV entry has been set by DOS 1 SETINT */
	ld	a,(hl)	/* slot number */
	push	bc	/* save count */
	push	de	/* DRVTBL## pointer */
	push	hl	/* HOOKSAV pointer */
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)

/* Set IYh = slot (the value CALSLT will use as the target slot). */

	ld	h,a
	push	hl
	pop	iy

	push	de
	pop	ix
	call	CALSLT
	pop	hl
	pop	de
	pop	bc
next_cart:
	inc	hl
	inc	hl
	inc	hl
	djnz	scan_loop
	ret

	.ds	(0x456F-ORIGIN)-(.-START), 0xC9
FCLOSE:
	ld	c,0x10
	jp	GO_DOS2

	.ds	(0x461D-ORIGIN)-(.-START), 0xC9
FMAKE:
	ld	c,0x16
	jp	GO_DOS2

	.ds	(0x46BA-ORIGIN)-(.-START), 0xC9
RDABS:
	ld	c,0x2F
	jp	GO_DOS2

	.ds	(0x4720-ORIGIN)-(.-START), 0xC9
WRABS:
	ld	c,0x30
	jp	GO_DOS2

/* --- Check if this slot's INIT has been executed already. */
/* This can happen when using a cartridge with a mapper that mirrors */
/* information on other pages. */
/* Returns normally if code not executed already for this slot, */
/* otherwise POPs and RETs. */

/* (This code placed here to recycle the empty space between BDOS entries) */


PRT_CRLF:
	push	af
	ld	a,CR
	call	D_OUT
	ld	a,LF
	call	D_OUT
	pop	af
	ret

	.ds	(0x4775-ORIGIN)-(.-START), 0xC9
RDSEQ:
	ld	c,0x14
	jp	GO_DOS2

	.ds	(0x477D-ORIGIN)-(.-START), 0xC9
WRSEQ:
	ld	c,0x15
	jp	GO_DOS2

	.ds	(0x4788-ORIGIN)-(.-START), 0xC9
RDRND:
	ld	c,0x21
	jp	GO_DOS2

	.ds	(0x4793-ORIGIN)-(.-START), 0xC9
WRRND:
	ld	c,0x22
	jp	GO_DOS2

	.ds	(0x47B2-ORIGIN)-(.-START), 0xC9
RDBLK:
	ld	c,0x27
	jp	GO_DOS2

	.ds	(0x47BE-ORIGIN)-(.-START), 0xC9
WRBLK:
	ld	c,0x26
	jp	GO_DOS2

	.ds	(0x47D1-ORIGIN)-(.-START), 0xC9
WRZER:
	ld	c,0x28
	jp	GO_DOS2

/* There are about 2K bytes hole from here. */

D__INIT:
	.ds	(0x47DC-ORIGIN)-(.-START), 0xC9

BSC:
	ld	(0x6000),a
	ret
	.ds	48-4
MEM_CHK_OK2:

SPDEPTH = 2	/* Stack depth in bytes. */
MSXVER = 0x2D
WATLOP = 0x7D0D
SRCBAS = 0x7DEE
BASROM = 0xFBB1

/* HL = null terminated command line. */

REBOOT:
	ld	sp,BOOTAD+512	/* Must have stack in safe place. */
	ld	a,(MASTER_SLOT)	/* A kernel loaded into RAM may have its */
	bit	6,a	/* page-3 part over BOOTAD (behind a DOS 1 */
	jr	z,reboot_sp	/* disk ROM): its BDOS stack instead. */
	ld	sp,(BDOS_STACK)
reboot_sp:
	ld	a,(BOOT_DRV)
	push	hl
	ld	hl,BASIC	/* Set jump address when MSXDOS cannot */
	ex	(sp),hl	/* start. */

	push	af
	ld	a,0xFF	/* Say we're running MSXDOS */
	ld	(DOSFLG),a	/* just for compatibility reason. */
	pop	af

	call	TRYBOOT	/* Try to boot up MSX-DOS 2. */

	ld	a,(NOTFIRST)	/* If it failed and this is the reboot */
	or	a	/* don't try to boot up from the boot */
	ret	nz	/* sector. */
	ld	a,(MASTER_SLOT)	/* Nor from RAM: the sector would go */
	bit	6,a	/* to BOOTAD. */
	ret	nz

	call	TO_BASIC_REQUIRED
	ret	z

	call	READ_BOOT_SEC	/* Attempt to read the boot sector and */
	ret	z	/* give up if could not read one. */

#if HYBRID
	call	BSEC_TYPE	/* If this is not the MSX-DOS2 2.20/2.3x media */
	cp	1
	ret	nz	/* don't attempt to reboot. */

#endif
	ld	a,0xC3	/* Enable $DOSON, $DOSOFF and XFER */
	call	SET_XFER	/* then call the boot sector with */
	scf	/* carry flag set to boot up MSXDOS. */

	jp	JP_BOOT_SEC

IPLSTR:
	.ascii	"RUN"
	.db	34
	.ascii	"\\AUTOEXEC.BAS"
NULL_CMD:
	.db	0
NEW_CMD:
	.ascii	"NEW"
	.db	0
IPLLEN = .-IPLSTR

POPHL = BUF+10	/* "POP HL" and "RET" */
RUNSTR = POPHL+2
IPLNAME = RUNSTR+4

NOIPLVECT:
	.dw	NOIPL

/* Invoke disk BASIC */

BASIC:
	ld	sp,BOOTAD+512	/* Set stack pointer to a safe area */
	ld	a,(MASTER_SLOT)	/* A kernel loaded into RAM may have its */
	bit	6,a	/* page-3 part over BOOTAD (behind a DOS 1 */
	jr	z,basic_sp	/* disk ROM): its BDOS stack instead. */
	ld	sp,(BDOS_STACK)
basic_sp:

	call	CANCEL_XFER	/* Kill $DOSON, $DOSOFF and XFER */

	ld	hl,IPLSTR	/* transfer 'RUN"AUTOEXEC.BAS' string */
	call	TO_BASIC_REQUIRED
	jr	nz,BASIC2
	ld	hl,NEW_CMD
BASIC2:
	ld	de,RUNSTR
	ld	bc,IPLLEN
	ldir

	ld	hl,NOTFIRST
	ld	a,(hl)
	or	a	/* first time? */
	ld	(hl),h	/* set this since seen */
	jr	nz,FROMDOS	/* no, DOS is calling me */

	ld	(DOSFLG),a	/* reset DOS flag */
	ld	hl,NOIPLVECT	/* set error trap */
	ld	(DISKVECT),hl

	ld	de,IPLNAME
	ld	a,1	/* Read-only */
	ld	c,_OPEN
	call	BDOS
	jr	nz,NOIPL	/* "AUTOEXEC.BAS" does not exist */
	ld	c,_CLOSE
	call	BDOS	/* File handle in [B] is intact */

	jr	BASIC1	/* execute "AUTOEXEC.BAS" */

/* Invoke Disk BASIC from DOS. */

FROMDOS:
	ld	a,(0)
	cp	0xC3	/* instruction code for "JP" */
	jr	nz,NOIPL1	/* no, cannot be MSXDOS */
	ld	hl,0x80
	ld	b,(hl)	/* get length of command line */
	inc	b	/* any argument? */
	dec	b
	jr	z,NOIPL1	/* no */

IGNORE_BLANK:
	inc	hl
	ld	a,(hl)
	call	ISBLANK	/* blank? */
	jr	nz,NOT_BLANK	/* no */
	djnz	IGNORE_BLANK
	jr	NOIPL1	/* all was blank, no argument */

ISBLANK:
	cp	TAB
	ret	z
	cp	32
	ret

NOT_BLANK:
	ld	de,RUNSTR+4	/* RUN"<argument> */
	cp	95	/* "_": a CALL statement (INSTALL.COM's */
	jr	nz,NOT_CALL	/* CALL FDISK), which runs as it is, */
	ld	de,RUNSTR	/* with no title */
NOT_CALL:
	xor	a
	ld	c,b
	ld	b,a
	ldir
	ld	(de),a	/* put terminator */
	jr	BASIC1

NOIPL:
NOIPL1:
	xor	a
	ld	(RUNSTR+3),a	/* terminate the "RUN" string */

BASIC1:
	ld	sp,BOOTAD+512	/* set stack pointer to a safe area */
	ld	a,(MASTER_SLOT)	/* A kernel loaded into RAM may have its */
	bit	6,a	/* page-3 part over BOOTAD (behind a DOS 1 */
	jr	z,basic1_sp	/* disk ROM): its BDOS stack instead. */
	ld	sp,(BDOS_STACK)
basic1_sp:

	ld	a,(RAMAD2)	/* enable possible RAM at page-2 */
	ld	h,0x80
	call	ENASLT
	ld	a,(EXPTBL)	/* enable ROM at page-0 */
	ld	h,0
	call	ENASLT

	call	SET_DISKBASIC	/* set up for Disk BASIC */

rejoin:
	ld	bc,0*256+_JOIN	/* Reset file handles etc. */
	call	BDOS
	jr	nz,rejoin

	ld	hl,(BOTTOM)
	xor	a
	ld	(hl),a
	inc	hl
	ld	(TXTTAB),hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(VARTAB),hl
	ld	hl,-1	/* say we're in direct mode */
	ld	(CURLIN),hl
	ld	sp,(STKTOP)

	ld	a,(RUNSTR)	/* A CALL statement from DOS (NOT_BLANK): */
	cp	95	/* the screen as DOS left it, no title, */
	jr	nz,BASIC_TITLE	/* and back to DOS after it */
	call	SHELL_CALL
	jr	BASIC_RUN
BASIC_TITLE:
	call	SHELL_END	/* (never left behind) */
	ld	a,-1	/* display function key */
	ld	(CNSDFG),a
	call	INITXT	/* a clean text screen, with them, under */
			/* the title (what the system left goes) */

	ld	ix,PRTTTL+8	/* print copyright message */
	call	CALBAS
#if NEW
	call	PRT_CRLF
	ld	de,S_DSKBASIC
	call	MSG_DE
	call	PRT_CRLF
#else

/* ARABIC OS calls here. */

	call	STROUT
	.db	CR, LF
	.ascii	"Disk BASIC version 1.0"
	.db	CR, LF, 0
#endif

/* If the DOS environment loader (typically MSXDOS.SYS) left an error code */
/* at ERR_TO_BASIC, format the corresponding message via ERR_MSG and print */
/* it now, after the MSX BIOS title and msxdos banner have been emitted */
/* but before BASIC's prompt. */

	ld	a,(ERR_TO_BASIC)
	or	a
	call	nz,PRINT_ERR_TO_BASIC

BASIC_RUN:
	ld	hl,INILIN	/* set jump address */
	push	hl
	ld	hl,RUNSTR-1
	push	hl	/* set text pointer */
	ld	hl,POPHL
	push	hl
	ld	(hl),0xE1	/* "POP HL" */
	inc	hl
	ld	(hl),0xC9	/* "RET" */
	ld	a,(EXPTBL)	/* enable ROM at 4000h..7FFFh */
	ld	h,0x40
	jp	ENASLT

/* Set up environments for disk BASIC */

SET_DISKBASIC:
	ld	hl,(HIMSAV)	/* restore real HIMEM */
	ld	(HIMEM),hl

	call	DB_INIT	/* setup BDOS for Disk BASIC */

	ld	hl,DBERR
	ld	(DISKVECT),hl
	ld	hl,DBABORT
	ld	(BREAKVECT),hl

	ld	a,(MFLAGS)
	and	16	/* KILLD */
	ld	hl,(D_SECBUF)
	jr	nz,SET_DIRBUF	/* Allocate sector buffer for DSKI$, DSKO$ */
	ld	bc,(D_MAXSEC)	/* unless KILLDSKIO env item is set */
	call	RESERVE_BASIC
SET_DIRBUF:
	ld	(D_DIRBUF),hl
	ld	(PATHNAM),hl	/* Reuse this as Disk BASIC's pathname buffer */

/* Set BLOAD and BSAVE routine */

	ld	bc,BLOAD_BSAVE_LEN
	call	RESERVE_BASIC
	call	SET_BLOAD_BSAVE

	call	DEFILE	/* re-define file structure */
CANCEL_XFER:
	ld	a,0xC9	/* cancel $DOSON, $DOSOFF and XFER */
SET_XFER:
	ld	(D_DOSON),a
	ld	(D_DOSOFF),a
	ld	(MM_P1_COPY),a
	ret

SET_BLOAD_BSAVE:
	ld	(BLDCHK),hl
	ex	de,hl
	ld	hl,BLOAD_DATA
	ldir
	ld	hl,BSAVE_DATA - BLOAD_BSAVE_END
	add	hl,de
	ld	(BSVCHK),hl
	ld	a,(MASTER_SLOT)
	ld	hl,BLOAD_SLOT - BLOAD_BSAVE_END
	add	hl,de
	ld	(hl),a
	ld	hl,BSAVE_SLOT - BLOAD_BSAVE_END
	add	hl,de
	ld	(hl),a
	ret

/* RESERVE_BASIC reserves specified  amount  of  memory  down  from */
/* current  HIMEM.  It differs from ALLOC in that DOS variables are */
/* overwritten.  Solely called when MSX-DISK BASIC starts up. */

/* Inputs: */
/* BC = memory size to reserve */
/* Outputs: */
/* If successful, HL is pointing to the beginning of reserved */
/* area. */
/* Otherwise, jumps into PANIC. */

RESERVE_BASIC:
	ld	hl,(HIMEM)
	or	a
	sbc	hl,bc
	ld	(HIMEM),hl
CHECK_PANIC:
	jp	c,PANIC_HIMEM
	ld	a,h
	cp	0xC2
	jr	PALLOC1

PALLOC1:
	ret	nc	/* successfully allocated */

/* See if H.CLEA has been set.  If so intercept at H.LOPD. */

PBAS_HOOK:
	ld	hl,H_CLEA	/* PBAS? */
	ld	a,(hl)
	cp	0xC9
	ret	z
	ld	hl,H_LOPD
	ld	de,SAVE_HIMEM
/* ; */
/* ; */

/* Set a hook directed to us. */

/* HL = Hook address */
/* DE = Entry */

MYHOOK:
	ld	a,(MASTER_SLOT)
/* Same, with the slot in A. */
MYHOOK_A:
	ld	(hl),0xF7	/* "RST 30h" (far-call) instruction */
	inc	hl
	ld	(hl),a	/* My slot address */
	inc	hl
	ld	(hl),e	/* Jump entry low */
	inc	hl
	ld	(hl),d	/* Jump entry high */
	inc	hl
	ld	(hl),0xC9	/* "RET" instruction */
	ret

/* Following code is to fix the "PBAS" problem (preserves BC,HL) */

SAVE_HIMEM:
	ld	a,0xC9	/* cancel hook */
	ld	(H_LOPD),a
	ld	de,(HIMEM)	/* save HIMEM set by PBAS */
	ld	(HIMSAV),de
	ret

/* Instructions which should be transferred to RAM to check BLOAD */
/* or BSAVE to disk. */

BLOAD_DATA:
	rst	0x30
BLOAD_SLOT:
	.db	0	/* dummy */
	.dw	BLOAD
	push	hl	/* save text pointer */
	jp	CHKBRN	/* run if "R" option specified */

BSAVE_DATA:
	rst	0x30
BSAVE_SLOT:
	.db	0	/* dummy */
	.dw	BSAVE
	ret

BLOAD_BSAVE_END:

BLOAD_BSAVE_LEN = .-BLOAD_DATA

/* PHYDIO hook is directed to here. */

/* Inputs: */
/* [F]  = Carry flag reset for read, */
/* set for write. */
/* [A]  = Drive number (starts at 0). */
/* [B]  = Number of sectors to read/write. */
/* [C]  = Media descriptor (ignored???). */
/* [DE] = Logical sector number (starts at 0). */
/* [HL] = Transfer address. */

/* Outputs: */
/* if successful, carry flag reset, */
/* otherwise,     carry flag set, */
/* error code is placed in [A], */
/* number of remaining sectors in [B]. */

DSKRW:
HK_PHYDIO:	/* For SETHOOKS in bank 1 */
	ei	/* Re-enable interrupt because I was */
/* inter-slot called. */
	push	hl	/* save target address */
	push	af	/* save R/W flag */
	call	MAPDRV
	jr	c,DSKRW1	/* Found the proper entry */
	scf
	ld	a,12	/* Some sort of "other errors" */
	pop	hl
	pop	hl
	ret
DSKRW1:
	ld	l,a	/* save physical drive number */
	pop	af	/* restore R/W flag */
	ld	a,l	/* set physical drive number */
	pop	hl	/* Restore transfer address */
	push	hl	/* Save it again */
	ld	ix,DKRWENT	/* DSKRW entry address */
#if HYBRID
	call	GO_DRV
#else
	call	CALSLT
#endif
	pop	hl	/* Restore transfer address */
	ret

/* Maps logical drive number to physical drive number */

MAPDRV:
	push	bc
	ld	(TARGET),a	/* Save target drive (0 based) */
	ld	hl,DRVTBL
	ld	b,MAXCARD
MAPDR1:
	sub	(hl)	/* Subtract number of drives assigned */
/* to this cartridge */
	jr	nc,MAPDR2	/* Not yet found the target slot */
	add	a,(hl)	/* Make value to pass to physical driver */
	inc	hl
	ld	h,(hl)	/* Set slot address to [IYH] */
	push	hl
	pop	iy
	pop	bc
	ret
MAPDR2:
	inc	hl
	inc	hl
	djnz	MAPDR1
	pop	bc
	ret

/* MTOFF entry is directed to here. */

D_MTOFF:
	ld	hl,DRVTBL
	ld	b,MAXCARD
MTOFF_LOOP:
	inc	hl
	ld	a,(hl)	/* get slot address */
	push	af	/* copy it to IYH */
	pop	iy
	inc	hl
	push	hl	/* save pointer to table */
	push	bc	/* save counter */
	ld	hl,MTOFFENT
	push	hl
	pop	ix
	or	a	/* slot address 0? */
	call	nz,RDSLT	/* no, read entry */
	or	a	/* entry there? */
#if HYBRID
	call	nz,GO_DRV
#else
	call	nz,CALSLT	/* yes, call it */
#endif
	pop	bc	/* restore counter */
	pop	hl	/* save pointer to table */
	djnz	MTOFF_LOOP	/* more entries remain */
	ret

/* Timer interrupt handler. */

/* Note that both in normal mode and in DOS 1 mode jumping to the previous */
/* hook will trigger the chain of interrupt routines for the drivers */
/* attached to MSX-DOS 1 kernels (each will call its "previous hook" */
/* as configured in HOOKSAV). */

TIMINT:
	push	af	/* Save VDP status */
	ld	a,(DOS_VER)
	or	a
	jr	nz,DOS2INT

/* Interrupt handler, DOS 1 mode version */

	call	TIMI_MSXDOS_DRV	/* Call interrupt routine for msxdos drivers. */
	pop	af	/* Restore VDP status. */
	jp	TM1_SAVE	/* Jump to the previous interrupt routine. */

/* Interrupt handler, normal ("DOS 2 mode") version */

DOS2INT:
	call	TIME_IRQ	/* Call the master interrupt routine. */
	call	TIMI_DOS2_DRV	/* Call interrupt routines of drivers attached to DOS 2 kernels. */
	call	TIMI_NXT_AND_RAM	/* Call interrupt routines for msxdos and RAM drivers. */
	pop	af	/* Restore VDP status. */
	jp	TIMI_SAVE	/* Jump to the previous interrupt routine. */

TIMI_MSXDOS_DRV:

/* Call the interrupt routine of all drivers attached to msxdos kernels. */

	ld	hl,KERNEX
	ld	b,4
TNEX_LOOP:
	ld	a,(hl)
	bit	6,a	/* Zero if empty entry or if no interrupt declared */
	jr	z,TNEX_DJNZ

	push	hl
	push	bc
	and	143
	ld	h,a	/* H = slot (also stand-in for iyh) */
	push	hl
	pop	iy	/* IYh = slot */
	ld	a,(MASTER_SLOT)
	cp	h
	ld	a,h
	ld	h,0x40
	ld	ix,DV_TIRQ
	call	call_drv
	pop	bc
	pop	hl

TNEX_DJNZ:
	inc	hl
	djnz	TNEX_LOOP
	ret

call_drv:
	jp	nz,CALSLT	/* Was slave, call thru inter-slot call */
	jp	(ix)	/* Was me, just call my slot. */

PROMPT:
	ld	a,(TARGET)	/* get 0 based target drive number */
	add	a,65	/* make a drive name */

	call	H_PROMPT

	push	af	/* save drive name */
	call	PRT_CRLF
	ld	a,__PRM1	/* "Insert disk for drive". */
	call	PRT_ROM_MSG
	pop	af
	call	D_OUT
	ld	a,__PRM2	/* ":" after drive name. */
	call	PRT_ROM_MSG
	call	PRT_CRLF
	ld	a,__PRM3	/* "and strike a key when ready ". */
	call	PRT_ROM_MSG

PROMPT_WAIT:
	call	GET_CHAR	/* wait for response */
	jr	z,PROMPT_WAIT	/* ignore ctrl-C */

	jp	PRT_CRLF	/* put newline and return */

GET_CHAR:
	call	_GET_CHAR
	cp	3	/* return with Z if abort */
	ret

PRT_ROM_MSG:
	push	hl
	push	de
	ld	de,(D_SECBUF)
	call	ROM_MSG
	call	MSG_DE
	pop	de
	pop	hl
	ret

MSG_DE:
	ld	a,(de)
	inc	de
	or	a
	ret	z
	call	D_OUT
	jr	MSG_DE

_GET_CHAR:
	push	ix
	push	hl
	ld	ix,KILBUF	/* flush input buffer */
	call	CALROM
	pop	hl
	ld	ix,CHGET
	jr	IN_OUT

/* $OUT outputs code on screen (all registers are preserved). */
D_OUT:
	push	ix
	ld	ix,CHPUT
IN_OUT:
	call	CALROM
	pop	ix
	ret

CALROM:
	push	iy
	ld	iy,(EXPTBL-1)
	call	CALSLT
	ei	/* make sure interrupt is enabled */
	pop	iy
	ret

/* Get entry address into SLTWRK.  Result returned in [HL]. */
/* Preserves [DE]. */


/* These  routines return the slot address of the currently selected slot */
/* for the page specified by the entry.  To keep it as quick as possible, */
/* each  page  is  handled as a special case, although this does make the */
/* code rather large.  All registers except AF are preserved. */

/* Get slot address for page 1 */
GSLT1:
	push	hl
	push	bc
	in	a,(PPI_AR)	/* Get primary slot register */
	rrca	/* Isolate primary slot number */
	rrca	/* for page-1. */
	call	GSLT_SLTTBL
	jr	z,GSLT_RET	/* Slot is not expanded. */
	jr	GSLT_EXP	/* Form whole address. */

GSLT_EXP:
	and	12	/* Isolate secondary slot bits */
	or	128	/* Set "expanded slot" flag */
	or	c	/* Include primary slot. */

GSLT_RET:
	pop	bc
	pop	hl
	ret

GSLT_SLTTBL:
	and	3
	ld	c,a
	ld	b,0
	ld	hl,EXPTBL
	add	hl,bc	/* Look at expanded slot flag */
	bit	7,(hl)	/* for this slot and return */
	ret	z	/* if slot is not expanded. */

	inc	hl
	inc	hl
	inc	hl	/* Get current secondary slot */
	inc	hl	/* register value for this */
	ld	a,(hl)	/* slot */
	ret

/* Formatting code moved to the end of the file */
/* since it wrapped at 4FB8h (see ALIGN below). */


/* End of hole. */

	.ds	(0x4FB8-ORIGIN)-(.-START), 0xC9
SFIRST:
	ld	c,0x11
	jp	GO_DOS2

	.ds	(0x5006-ORIGIN)-(.-START), 0xC9
SNEXT:
	ld	c,0x12
	jp	GO_DOS2

/* Compare zero terminated strings pointed by HL and DE */
/* Return Z if they are equal, NZ if not */
/* Modifies AF, HL, DE */

	.ds	(0x501E-ORIGIN)-(.-START), 0xC9
FSIZE:
	ld	c,0x23
	jp	GO_DOS2

JP_BOOT_SEC:
	call	SBDAVEC

	ld	hl,DISKVECT	/* Jump into the MSX-DOS boot code */
	ld	de,D_DOSON	/* with necessary parameters in hand. */
	ld	a,(NOTFIRST)
	jp	BOOTAD+0x1E

	.ds	(0x504E-ORIGIN)-(.-START), 0xC9
LOGIN:
	ld	c,0x18
	jp	GO_DOS2

	.ds	(0x5058-ORIGIN)-(.-START), 0xC9
SETDTA:
	ld	c,0x1A
	jp	GO_DOS2

	.ds	(0x505D-ORIGIN)-(.-START), 0xC9
GETDPB:
	ld	c,0x1B
	jp	GO_DOS2

/* Validate DRVTBL## */

	.ds	(0x509F-ORIGIN)-(.-START), 0xC9
DSKRST:
	ld	c,0xD
	jp	GO_DOS2

	.ds	(0x50A9-ORIGIN)-(.-START), 0xC9
WRTFAT:
	ld	bc,256*0xFF+0x5F	/* Just flush disk buffers of all */
	ld	d,0	/* drives. */
	jp	GO_DOS2

	.ds	(0x50C4-ORIGIN)-(.-START), 0xC9
GETDRV:
	ld	c,0x19	/* Get current drive */
	jr	SETRND+2	/* alas there's no ROM space here. */

	.ds	(0x50C8-ORIGIN)-(.-START), 0xC9
SETRND:
	ld	c,0x24
	jp	GO_DOS2

	.ds	(0x50D5-ORIGIN)-(.-START), 0xC9
SELDSK:
	ld	c,0xE
	jp	GO_DOS2

	.ds	(0x50E0-ORIGIN)-(.-START), 0xC9
BUFIN:
	ld	c,0xA
	jp	GO_DOS2

	.ds	(0x5183-ORIGIN)-(.-START), 0xC9
CRLF:
	ld	e,CR
	call	CONOUT
	ld	e,LF
	jp	CONOUT

/* About 450 bytes hole here. */

#if HYBRID


AUTODRV_OK2:

/* End of creation of KERNEX_DOS1 */

#endif
	.ds	(0x535D-ORIGIN)-(.-START), 0xC9
BUFOUT:
	exx
	push	bc	/* Get error code in B' if it ever servives. */
	exx
	call	CRLF
	ld	a,__ASTS	/* Get the message string by a BDOS */
	ld	de,(D_SECBUF)	/* call and print it out preceeded by */
	call	ROM_MSG	/* "*** " and followed by a newline. */
	call	OUT_MSG
	pop	bc
	ld	de,(D_SECBUF)
	ld	c,_EXPLAIN
	call	BDOS
OUT_MSG:
	ld	a,(de)
	or	a
	ret	z
	push	de
	ld	e,a
	call	CONOUT
	pop	de
	inc	de
	jr	OUT_MSG

	.ds	(0x53A7-ORIGIN)-(.-START), 0xC9
CONOUT:
	ld	c,0x2
	jp	GO_DOS2

_PRTBUF:
	ld	hl,0x1A+0xC9*256	/* "LD A,(DE)" then "RET" */
	push	hl
	call	RD_MEM
	pop	hl
	cp	36
	ret	z
	push	de
	ld	e,a
	call	CONOUT
	pop	de
	inc	de
	jr	_PRTBUF

RD_MEM:
	ld	hl,D_DOSON
	push	hl
	ld	hl,4
	add	hl,sp
	push	hl
	jp	D_DOSOFF

/* PANIC routines moved here since code overwrapped */

PANIC_HIMEM:
	ld	a,__BHIM

PANIC:
	push	hl
	push	af
	ld	a,CLS
	call	D_OUT
	pop	af
	push	af
	ld	de,BUF	/* Can't be a PRT_ROM_MSG */
	call	ROM_MSG	/* because buffer may not yet be allocated. */
	call	MSG_DE
	pop	af
	cp	__INITE
	jr	nz,PANIC2
	pop	af
	add	a,48
	call	D_OUT
PANIC2:
	di
	halt

	.ds	(0x543C-ORIGIN)-(.-START), 0xC9
CONST:
	ld	c,0xB
	jp	GO_DOS2

	.ds	(0x5445-ORIGIN)-(.-START), 0xC9
CONIN:
	ld	c,0x1
	jp	GO_DOS2

	.ds	(0x544E-ORIGIN)-(.-START), 0xC9
INNOE:
	ld	c,0x8
	jp	GO_DOS2

	.ds	(0x5454-ORIGIN)-(.-START), 0xC9
DIRIO:
	ld	c,0x6
	jp	GO_DOS2

	.ds	(0x5462-ORIGIN)-(.-START), 0xC9
RAWINP:
	ld	c,0x7	/* Direct console input, no echo */
	.db	0x11	/* skip next 2 bytes */

	.ds	(0x5465-ORIGIN)-(.-START), 0xC9
LSTOUT:
	ld	c,0x5
	jp	GO_DOS2

	.ds	(0x546E-ORIGIN)-(.-START), 0xC9
AUXIN:
	ld	c,0x3
	jp	GO_DOS2

	.ds	(0x5474-ORIGIN)-(.-START), 0xC9
AUXOUT:
	ld	c,0x4
	jp	GO_DOS2

/* ALLOC and DEFILE are INCLUDEd here instead of being a module of their */
/* own because a separate module can only be linked after init.rel, while */
/* this way they fill the hole left before the next ALIGN, which frees */
/* their size in the (full) linear space of bank 0. */

/* This is the only copy: other banks call ALLOC through CALBNK */
/* (ALLOC is exported to them via b0labels.inc and b0lab_b6.inc). */

/* INCLUDEd by init.c, see the comment there. */

/* ALLOC allocates specified amount of memory downward from current */
/* HIMEM */

/* Inputs: */
/* HL = memory size to allocate */
/* Outputs: */
/* if successful, carry flag reset, (HIMEM) is the beginning */
/* of the allocated area */
/* otherwise, carry flag set, allocation not done. */

/* Note: HL and DE are corrupted by CLRFCB (FCB rebuild). */
/* To get the base of the allocated area, read (HIMEM) after return. */

MEMSIZ = 0xF672	/* Pointer to end of string space */
SAVSTK = 0xF6B1	/* Pointer to valid stack bottom */
FILTAB = 0xF860	/* Pointer to file pointer table */
NULBUF = 0xF862	/* Pointer to buffer #0 */

ALLOC:
	ld	a,l	/* is requested size 0? */
	or	h
	ret	z	/* yes, allocation always succeeds */
	ex	de,hl	/* calculate -size */
	ld	hl,0
	sbc	hl,de
	ld	c,l	/* remember specified size */
	ld	b,h
	add	hl,sp	/* [HL] = [SP] - size */
	ccf
	ret	c	/* size too big */

	ld	a,h
	cp	+((BOOTAD+512))>>8
	ret	c	/* no room left */
	ld	de,(BOTTOM)	/* get current RAM bottom */
	sbc	hl,de	/* get memory space left after allocation */
	ret	c	/* no space left */
	ld	a,h	/* do we still have breathing room? */
	cp	+(512)>>8
	ret	c	/* no, not enough space left */

/* Now, requested size is legal, begin allocation */

	push	bc	/* save -size */
	ld	hl,0
	add	hl,sp	/* get current stack pointer to [HL] */
	ld	e,l	/* move source address to [DE] */
	ld	d,h
	add	hl,bc
	push	hl	/* save destination */
	ld	hl,(STKTOP)
	or	a
	sbc	hl,de
	ld	c,l	/* move byte count to move to [BC] */
	ld	b,h
	inc	bc
	pop	hl	/* restore destination */
	ld	sp,hl	/* destination becomes the new SP */
	ex	de,hl
	ldir	/* move stack contents */
	pop	bc	/* restore -size */
	ld	hl,(HIMEM)
	add	hl,bc
	ld	(HIMEM),hl
	ld	de,-2*(2+9+256)
	add	hl,de
	ld	(FILTAB),hl	/* pointer to first FCB */
	ex	de,hl
	ld	hl,(MEMSIZ)	/* update MEMSIZ */
	add	hl,bc
	ld	(MEMSIZ),hl
	ld	hl,(NULBUF)	/* update NULBUF */
	add	hl,bc
	ld	(NULBUF),hl
	ld	hl,(STKTOP)	/* update STKTOP */
	add	hl,bc
	jr	CLRFCB

/* Re-build BASIC's file structures */

DEFILE:
	ld	a,1	/* load default MAXFIL */
	ld	(MAXFIL),a
	ld	hl,(HIMEM)
	ld	de,-2*(256+9+2)
	add	hl,de
	ld	(FILTAB),hl	/* pointer to first FCB */
	ld	e,l
	ld	d,h
	dec	hl
	dec	hl
	ld	(MEMSIZ),hl
	ld	bc,200	/* load default string space */
	or	a
	sbc	hl,bc
	push	hl	/* save new STKTOP */
	ld	hl,2*2+9	/* 4 for two FCB pointers, 9 for flags */
	add	hl,de
	ld	(NULBUF),hl
	pop	hl
CLRFCB:
	ld	(STKTOP),hl
	dec	hl	/* and SAVSTK */
	dec	hl
	ld	(SAVSTK),hl
	ld	l,e	/* get FILTAB in [HL] */
	ld	h,d
	inc	hl	/* point to first FCB */
	inc	hl
	inc	hl
	inc	hl
	ld	a,2
DSKFLL:
	ex	de,hl
	ld	(hl),e	/* set address in FILTAB */
	inc	hl
	ld	(hl),d
	inc	hl
	ex	de,hl
	ld	bc,7
	ld	(hl),b	/* make it look closed */
	add	hl,bc
	ld	(hl),b	/* clear flag byte */
	ld	bc,9+256-7
	add	hl,bc	/* point to next FCB */
	dec	a
	jr	nz,DSKFLL
	ret

	.ds	(0x553C-ORIGIN)-(.-START), 0xC9
GDATE:
	ld	c,0x2A
	jp	GO_DOS2

	.ds	(0x5552-ORIGIN)-(.-START), 0xC9
SDATE:
	ld	c,0x2B
	jp	GO_DOS2

/* Scan and store boot keys and check if keyboard is Russian if that hasn't been done yet. */

/* This is done only by the first msxdos kernel that gets initialized */
/* (its slot is the only one that CHK_DUP has registered so far), */
/* the others just use the boot keys state that it leaves in BOOTKEYS. */

/* The raw state of the keys is stored first. Then PS_BOOT in bank 6 inverts */
/* the keys that have their inverter set (the inverters are taken from the */
/* persistent storage if possible, otherwise from KEYS_INV_0/1) and forces */
/* the keys requested by the flags of the disk emulation mode pointer. */

	.ds	(0x55DB-ORIGIN)-(.-START), 0xC9
GTIME:
	ld	c,0x2C
	jp	GO_DOS2

	.ds	(0x55E6-ORIGIN)-(.-START), 0xC9
STIME:
	ld	c,0x2D
	jp	GO_DOS2

	.ds	(0x55FF-ORIGIN)-(.-START), 0xC9
VERIFY:
	ld	c,0x2E
	jp	GO_DOS2

/* --- Check boot sector type */
/* Input:  sector data at BOOTAD */
/* Output: A = sector type: */
/* 0 = DOS 1 */
/* 1 = DOS 2.20 or 2.3x */
/* 2 = Standard */

BSEC_TYPE:
/* 1) Check for "VOL_ID", if found, return type 1 */

	ld	hl,BOOTAD + UPB_VOLUME_ID
	ld	de,VID_STR
	ld	b,6
	call	CP_FLSTR
	ld	a,1
	ret	z

/* 2) Check for sector count >65535, if so, return type 2 */

	ld	hl,BOOTAD + UPB_TOTAL_SECTORS
	ld	a,(hl)
	inc	hl
	or	(hl)
	ld	a,2
	ret	z

/* 3) Check for EBS, if found, return type 2 */

	ld	a,(BOOTAD + UPB_EXTENDED_SIGNATURE)
	and	0x28
	cp	0x28
	jr	nz,NOEBS

	ld	hl,BOOTAD + UPB_FILESYSTEM
	ld	de,FAT_STR
	ld	b,4
	call	CP_FLSTR
	jr	nz,NOEBS

	ld	a,2
	ret
NOEBS:

/* 4) If all failed, assume a DOS 1 disk */

	xor	a
	ret

FAT_STR:
	.ascii	"FAT1"
VID_STR:
	.ascii	"VOL_ID"

/* --- Compare strings of fixed length */
/* Input: HL, DE=strings, B=length */
/* Output: Z set if same strings */

CP_FLSTR:
	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	hl
	inc	de
	djnz	CP_FLSTR
	ret

/* --- Get SLTWRK entry address for a given slot */
/* Input:  A  = Slot number, if 0, current slot in page 1 */
/* Output: IX = Work area address, A = Slot number */
/* Modifies: F */

GWRK:
	or	a
	jr	nz,GWORK2
	call	GSLT1
GWORK2:
	push	af
	push	bc
	ld	b,a
	rrca
	rrca
	rrca
	and	96
	ld	c,a	/* C = Slot * 32 */
	ld	a,b
	rlca
	and	24	/* A = Subslot * 8 */
	or	c
	ld	c,a
	ld	b,0
	ld	ix,SLTWRK
	add	ix,bc
	pop	bc
	pop	af
	ret

/* --- Clear the SLTATR area corresponding to pages 0, 2 and 3 */
/* for this slot. */
/* This is necessary because when using ROM mappers that mirror */
/* information in various pages, MSX BIOS incorrectly interprets */
/* that there is BASIC expansion statement management code */
/* in these pages, but pointing to code in page 1. */
/* This causes a crash when invoking a non existing CALL */
/* command from BASIC. */


CHK_CODE_SIZE = .-CHK_CODE

/* Media formatter */

/* HOKFMT:   FORMAT hook and 'CALL FORMAT' comes here. */
/* $FORMAT:  CLI FORMAT command comes here. */

HOKFMT:
HK_FORMAT:	/* For SETHOOKS in bank 1 */
	or	a
D_FORMAT:
	ei
	jr	c,GOT_AVAILABLE

/* get available memory if called from BASIC */

	ld	hl,-256	/* calculate end of work area */
	add	hl,sp
	ld	de,(STREND)	/* get start of work area */
	xor	a
	sbc	hl,de	/* calculate work area length */
	ld	c,l
	ld	b,h
	ex	de,hl	/* set start of work area in [HL] */
	jr	nc,GOT_AVAILABLE	/* free area is OK */
	ld	c,a	/* say no work area is available */
	ld	b,a

GOT_AVAILABLE:
	push	hl	/* save start of available memory */
	push	bc	/* save length of available memory */

	ld	l,0
	ld	bc,8*256+_FORMAT
FMT_CHK_DRIVE:
	add	hl,hl
	push	hl	/* Save drive list accumulator */
	push	bc	/* Save B (drive) and C (_FORMAT) */
	ld	a,0x80	/* See if format is supported by */
	ld	hl,(D_SECBUF)	/* drive [B]. */
	ld	de,255
	call	BDOS
	pop	bc	/* Restore B (drive) and C (_FORMAT) */
	pop	hl	/* Restore drive list accumulator */
	jr	z,FMT_HAS_DRIVE	/* Success: drive supports formatting */
	cp	E_ELONG	/* Truncated choice string is still OK */
	jr	nz,FMT_NO_DRIVE	/* (drive supports format, string was just too long) */
FMT_HAS_DRIVE:
	inc	hl	/* Add to the selection list. */
FMT_NO_DRIVE:
	djnz	FMT_CHK_DRIVE

	ld	a,l	/* If nothing remain, no way to proceed. */
	or	a
	jp	z,FMTABO2

	dec	a
	and	l
	ld	a,l	/* If only one drive, */
	jr	z,FMT_1DRIVE	/* no need to ask for drive name */

	push	hl	/* Save drive list. */
	ld	a,__FMT1
	call	PRT_ROM_MSG	/* "Drive name? (". */
	pop	hl
	push	hl
	ld	a,65-1
FMT_ASK_LOOP:
	inc	a	/* Try next drive */
	srl	l
	jr	nc,FMT_SKIPDRV
	call	D_OUT	/* Print drive name. */
	push	af
	ld	a,44
	call	nz,D_OUT	/* Print separator if something remain. */
	pop	af
FMT_SKIPDRV:
	jr	nz,FMT_ASK_LOOP

	ld	a,__FMT2
	call	PRT_ROM_MSG	/* ") " after drive name list. */
	pop	hl	/* Restore drive list */

FMT_ASKAGAIN:
	call	GET_CHAR
	jp	z,FMTABO2	/* abort */

	and	+(~ 0x20)&0xFF	/* Force to upper case */
	ld	c,a
	sub	65
	cp	8
	jr	nc,FMT_ASKAGAIN	/* Invalid drive name. */

	ld	b,a
	inc	b
	xor	a
	scf
FMT_GETMASK:
	rla
	djnz	FMT_GETMASK
	and	l
	jr	z,FMT_ASKAGAIN	/* Drive does not exist */
/* or does not support format. */
	push	af
	ld	a,c
	call	D_OUT	/* Echo to the console. */
	call	PRT_CRLF
	pop	af

FMT_1DRIVE:	/* Always comes here with B=0. */
FMT_GETDRIVE:
	inc	b	/* Convert bit mask back to drive number. */
	rrca
	jr	nc,FMT_GETDRIVE

/* Here with physical drive number in [B] (1 based) */

	ld	c,_FORMAT
	push	bc	/* Save drive number and _FORMAT */

/* Get the format choice string into BUF via BDOS. */
/* _FORMAT subfunction 80h handles MSX-DOS and msxdos drivers */
/* internally (with proper page 2 segment switching). */

	ld	a,0x80	/* Subfunction: get choice string to buffer */
	ld	hl,(D_SECBUF)
	ld	de,512	/* Buffer size (max allowed) */
	call	BDOS
	jr	z,fformat_choice_ok
	cp	E_ELONG
	jr	nz,FMTABO3	/* Real error: drive can't format */
	ld	b,1	/* B=1: truncated */
	jr	fformat_print_choice
fformat_choice_ok:
	ld	b,0	/* B=0: not truncated */

/* Print the choice string from SECBUF and ask for a choice. */

fformat_print_choice:
	ld	hl,(D_SECBUF)
	ld	a,(hl)
	or	a
	jr	z,FMT_NO_CHOICES	/* Empty string: no choices */

FMT_PRINT_CHOICE:
	call	D_OUT
	inc	hl
	ld	a,(hl)
	or	a
	jr	nz,FMT_PRINT_CHOICE

	dec	b	/* Was truncated? */
	jr	nz,fformat_not_truncated
	ld	a,46	/* Print "..." */
	call	D_OUT
	call	D_OUT
	call	D_OUT
fformat_not_truncated:

	ld	a,63
	call	D_OUT
	ld	a,32
	call	D_OUT

FMT_CHOICE_ASK:
	call	GET_CHAR
	jr	z,FMTABO3	/* Abort */

	sub	49
	cp	9
	jr	nc,FMT_CHOICE_ASK

	add	a,49
	call	D_OUT	/* Echo choice */
	call	PRT_CRLF
	sub	48	/* Convert to 1-9 */
	jr	FMT_HAVE_CHOICE

FMT_NO_CHOICES:
	ld	a,1	/* No choices: default = 1 */
FMT_HAVE_CHOICE:
	push	af	/* Save choice (1-9) */
	ld	a,__STRIKE
	call	PRT_ROM_MSG	/* "Strike a key when ready " */

	call	GET_CHAR
	jr	z,FMTABO4	/* abort */

	call	PRT_CRLF
	pop	af	/* restore choice number */
	pop	bc	/* restore drive number and _FORMAT */
	pop	de	/* restore length of available memory */
	pop	hl	/* restore start of available memory */
	call	BDOS
	jr	z,FMT_COMPLETE	/* no errors */

	ld	b,a	/* set error code */
	ld	de,(D_SECBUF)	/* set error messsage buffer */
	ld	c,_EXPLAIN
	call	BDOS
	jp	MSG_DE

FMT_COMPLETE:
	ld	a,__FORMAT	/* "Format complete" */
	jr	FMTEND

FMTABO4:
	pop	af
FMTABO3:
	pop	af
FMTABO2:
	pop	af
	pop	af
	call	PRT_CRLF
	ld	a,__ABORT	/* "Aborted" */
FMTEND:
	call	PRT_ROM_MSG
	jp	PRT_CRLF

GO_DOS2:
	xor	a
	ld	(CPMCALL),a
	jp	DOS1_GO

/* Return Z if direct jump to BASIC is required */
/* (so don't run MSXDOS.SYS, AUTOEXEC.BAS or the boot sector code) */

TO_BASIC_REQUIRED:
	ld	a,(NOTFIRST)
	inc	a
	dec	a
	ret	nz

	ld	a,(BOOTKEYS)
	and	8
	xor	8
	ret


TIMI_NXT_AND_RAM:
	call	TIMI_MSXDOS_DRV
	ld	a,(MFLAGS)
	and	RDRVM	/* Any RAM drivers installed? */
	ret	z	/* No: skip CTIMI_RAM */
	ex	af,af
	ld	a,4
	ld	ix,CTIMI_RAM
	jp	CALBNK

/* The fixed variables of the data area at DATABASE that the start-up sets */
/* up from the BIOS alone: the error code for BASIC, the second flags, the */
/* Kanji range, the date format, $AUXIN and $AUXOUT, the DOS 1 compatible */
/* PRTBUF, the page-1 entries of the kernel, the clock flag and the */
/* versions (set again: the master sets them before it gets here).  Written */
/* into the area at DE: DATABASE itself, or an image of it that a bootstrap */
/* still running on another kernel publishes later. */

/* Entry:     DE = Where the fixed data area (DATABASE...) is written */
/* A = ID byte of the BIOS (002Bh), C = MSX version (002Dh) */
/* HL = Address of the Kanji range of the BIOS (4 bytes, 0034h) */
/* Corrupts:  AF,BC,DE,HL,IX */

INIT_FIXED_DOS2:
	push	iy
	push	de
	pop	ix	/* IX -> DATABASE in the area, */
	push	de	/* IY 100h bytes after it. */
	pop	iy
	ld	bc,0x100
	add	iy,bc
	ld	b,a
	xor	a	/* ERR_TO_BASIC isn't in the F2B8-F326 LDIR clear range, */
	ld	(ix+ERR_TO_BASIC-DATABASE),a	/* so zero it explicitly at cold boot. */
	ld	(iy+MFLAGS2-DATABASE-0x100),a	/* MFLAGS2 mirrors environment items (BUFINSERT), which */
/* don't survive a reboot: start with all its flags clear */
/* (the DOS 1 kernel uses this byte as a scratch variable). */
	push	bc
	ex	de,hl	/* Get KANJI range */
	ld	bc,KANJTABLE-DATABASE
	add	hl,bc
	ex	de,hl
	ld	bc,4
	ldir
	pop	bc

	ld	a,b	/* Get country code from ROM */
	rrca
	rrca
	rrca
	rrca
	and	7	/* Extract date format */
	ld	(iy+COUNTRY-DATABASE-0x100),a	/* copy it in RAM */

/* Set up $AUXIN, $AUXOUT and BDOS entry */

	push	iy
	pop	hl
	ld	de,AUXBODY-DATABASE-0x100
	add	hl,de	/* Build $AUXIN that always return EOF. */
	ld	(hl),0x3E	/* "LD A,1Ah" */
	inc	hl
	ld	(hl),0x1A
	inc	hl
	ld	b,3+5	/* fill rest and $AUXOUT with RET. */
FILAUX:
	ld	(hl),0xC9
	inc	hl
	djnz	FILAUX

/* Build DOS1 compatible PRTBUF routine (at the moment) */

	ld	(ix+PRTBUF-DATABASE),0xCD	/* "CALL $DOSON" */
	ld	(ix+PRTBUF-DATABASE+1),D_DOSON&0xFF
	ld	(ix+PRTBUF-DATABASE+2),D_DOSON>>8
	ld	(ix+PRTBUF-DATABASE+3),0xC3	/* "JP _PRTBUF" */
	ld	hl,_PRTBUF
	ld	(ix+PRTBUF-DATABASE+4),l
	ld	(ix+PRTBUF-DATABASE+5),h

	ld	hl,ERR_MSG	/* Record address of */
	ld	(iy+D_ERR_MSG-DATABASE-0x100),l	/* error message routine. */
	ld	(iy+D_ERR_MSG-DATABASE-0x100+1),h
	ld	hl,PROMPT	/* Record address of */
	ld	(iy+D_PROMPT-DATABASE-0x100),l	/* disk change prompt routine. */
	ld	(iy+D_PROMPT-DATABASE-0x100+1),h

	ld	hl,BDOS_GO
	ld	(iy+D_BDOS-DATABASE-0x100),l
	ld	(iy+D_BDOS-DATABASE-0x100+1),h
	ld	hl,DOS1_GO
	ld	(iy+D_DOS1-DATABASE-0x100),l
	ld	(iy+D_DOS1-DATABASE-0x100+1),h

	ld	a,c
	or	a
	jr	z,NOCLOCK
	ld	(iy+TIMFLG-DATABASE-0x100),-1	/* say clock IC is present */
NOCLOCK:
	ld	(iy+DOS_VER-DATABASE-0x100),MASTER_DOS_VER
	ld	(iy+MSXDOS_VER-DATABASE-0x100),16*MAIN_MSXDOS_VERSION+SEC_MSXDOS_VERSION_HIGH
	pop	iy
	ret

/* Fill the hook area of DOS at HL (HOOKBEG, or its image) with RETs. */
/* Corrupts:  B,HL */

FILL_HOOKS:
	ld	b,HOOKLEN
INIHOOK:
	ld	(hl),0xC9
	inc	hl
	djnz	INIHOOK
	ret

/* The hooks of a kernel that a bootstrap still running on another kernel */
/* publishes later: in the image of the fixed data area, the hook area of */
/* DOS and the abort and disk error vectors; in the hook record (KHR_*), the */
/* timer interrupt and extended BIOS hooks as they are now and as the kernel */
/* sets them - a jump to its page-3 gateways, since the BIOS calls them with */
/* its own inter-slot call -, and the page-3 code the two vectors lead to. */
/* TIMI_SAVE and FCALSAV end the chains here, where the BIOS ends them: the */
/* other kernel saved what was below it in a place of its own.  Under a DOS 1 */
/* disk ROM the bootstrap sets TIMI_SAVE to the timer hook it finds when it */
/* publishes the kernel. */

/* Entry:     DE = Where the fixed data area (DATABASE...) is written */
/* HL = Hook record */
/* BC = Timer interrupt gateway, IY = Extended BIOS gateway */
/* Corrupts:  AF,BC,DE,HL */

STAGE_KERNEL_HOOKS:
	push	bc
	push	hl
	ld	hl,HOOKBEG-DATABASE
	add	hl,de
	call	FILL_HOOKS
	ld	hl,KDSK_VECT-DATABASE
	add	hl,de
	ld	(hl),KDERJ_CODE&0xFF
	inc	hl
	ld	(hl),KDERJ_CODE>>8
	inc	hl
	ld	(hl),KABJ_CODE&0xFF	/* KAB_VECT */
	inc	hl
	ld	(hl),KABJ_CODE>>8
	ld	hl,TIMI_SAVE-DATABASE	/* The chains below the kernel end */
	add	hl,de	/* where the BIOS ends them: the */
	call	stage_hook_ret	/* other kernel saved what was */
	ld	hl,FCALSAV-DATABASE	/* there in a place of its own */
	add	hl,de	/* (see above). */
	call	stage_hook_ret
	ld	hl,RSLREG-DATABASE	/* The read slot register routine. */
	add	hl,de
	ld	(hl),0xDB	/* IN A,(A8h) */
	inc	hl
	ld	(hl),0xA8
	inc	hl
	ld	(hl),0xC9	/* RET */
	pop	de
	ld	hl,H_TIMI	/* The hooks as they are, */
	ld	bc,5
	ldir
	pop	hl
	call	stage_hook_jp	/* and as the kernel sets them. */
	ld	hl,EXTBIO
	ld	bc,5
	ldir
	push	iy
	pop	hl
	call	stage_hook_jp
	ld	hl,KABJ_HOOKS_TEMPLATE
	ld	bc,KABJ_HOOKS_SIZE
	ldir
	ret

/* Write five RETs at HL: an empty hook. */
/* Corrupts:  B, HL */

stage_hook_ret:
	ld	b,5
stage_hook_ret_l:
	ld	(hl),0xC9
	inc	hl
	djnz	stage_hook_ret_l
	ret

/* Write at DE a hook that jumps to HL: JP, RET, RET. */
/* Corrupts:  AF, DE advanced by 5 */

stage_hook_jp:
	ex	de,hl
	ld	(hl),0xC3
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),0xC9
	inc	hl
	ld	(hl),0xC9
	inc	hl
	ex	de,hl
	ret

__endasm;
