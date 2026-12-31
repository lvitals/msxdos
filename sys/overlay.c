/* Transient MSXDOS.SYS discovery and raw-sector reader.  This module is linked
 * once, before the REF/REAL resident copies, and is discarded when COMMAND.COM
 * replaces the low-memory image. */
#include "sys.h"
#include "kvar.h"
#include "version.h"

__asm
	.globl	IO_PROBE_KERNEL, IO_PUBLISH_KERNEL, IO_READ_BLOCKS
	.text
/* The entries, at fixed places at the start: sys.c knows them by address. */
IO_PROBE_KERNEL:
	jp	OVERLAY_PROBE_ENTRY
IO_PUBLISH_KERNEL:
	jp	OVERLAY_PUBLISH_ENTRY
IO_DOS1_KERNEL:
	jp	DOS1_INSTALL	/* (dos1.c) */

P3BDOS = 0xF37D

/* What the boot used to show, kept in the file (reloc.c has no room). */
OVERLAY_SIGNON:
	.ascii	"IO.SYS version "
	.db	VERSION+48, 46, 48
	.db	CR, LF
	.ascii	"Copyright ("
	.db	CRYEAR/1000 % 10 +48
	.db	CRYEAR/ 100 % 10 +48
	.db	CRYEAR/  10 % 10 +48
	.db	CRYEAR      % 10 +48
	.ascii	") Zetaman"
	.db	CR, LF, 0

/* The sector buffer of the installer: the start of page 2, free while the
 * system file is the only thing in the TPA.  The sector buffer of the disk
 * ROM cannot be used: (D_SECBUF) is a pointer of the DOS 2 fixed data area,
 * and a DOS 1 disk ROM has something else of its own at that address. */
IO_SECBUF = 0x8000

/* The table where each disk ROM keeps the timer hook its SETINT found (three
 * bytes, slot and address), one entry for each DRVTBL entry. */
OVERLAY_HOOKSAV = 0xFB29

/* When the kernel is not published, the system file goes on with the kernel
 * of the bootstrap and COMMAND.COM in its DOS 1 mode, with 0005h jumping to
 * a JP F37Dh at JBDOS, the top of the TPA: (0006h) then tells the programs,
 * and COMMAND.COM, where the memory they may use ends.  The jump only covers
 * the mapper records, which that path never uses.  A and F are kept. */
OVERLAY_PROBE_ENTRY:
	call	OVERLAY_PROBE
	bit	5,a
	ret	nz
	ld	b,a
	ld	a,(OVERLAY_NX_BOOT)	/* COMMAND.COM does not run on Nextor */
	or	a
	jp	nz,OVERLAY_NX_FAIL
	ld	a,b
OVERLAY_TPA_JUMP:
	push	af
	push	hl
	push	de
	call	OVERLAY_FEED_STOP
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	ld	de,IO_P3_AREA_SIZE	/* JBDOS, right above the area */
	add	hl,de
	ld	(hl),0xC3
	inc	hl
	ld	(hl),+(P3BDOS)&0xFF
	inc	hl
	ld	(hl),+(P3BDOS)>>8
	pop	de
	pop	hl
	pop	af
	ret
OVERLAY_PUBLISH_ENTRY:
	call	OVERLAY_PUBLISH
	jr	nz,OVERLAY_TPA_JUMP
	jp	OVERLAY_FW_ATTACH	/* Z */

/* Return A: bit 0 = file/header valid, bit 1 = raw FAT12 path valid,
 * bit 2 = all seven canonical bank headers valid, bit 3 = validated mapper,
 * bit 4 = complete eager transaction retained, bit 5 = kernel ready to be
 * published (KIS_STATUS_READY), with the KBDOS gate still unchanged. */
OVERLAY_PROBE:
	ld	(OVERLAY_RAM_CHGBNK),hl
	ld	(OVERLAY_RESIDENT_STATE),de
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_SOURCE),de
	ld	(OVERLAY_MAP_RECORDS),bc
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_MAP_RECORDS),bc
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA),ix
	/* The kernel banks are segments of the page-1 RAM slot. */
	ld	a,(RAMAD1)
	or	KERNEL_SLOT_TAG
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_MASTER_SLOT),a
	push	de
	pop	hl
	ld	(hl),0
	inc	de
	ld	bc,KIS_SIZE-1
	ldir	/* Never expose state left by an interrupted earlier attempt. */
	ld	hl,5	/* The KBDOS gate as the bootstrap has it. */
	ld	de,OVERLAY_GATE
	ld	bc,3
	ldir
	ld	hl,P3BDOS
	ld	bc,3
	ldir
	xor	a
	ld	(OVERLAY_RESULT),a
	/* Which mapper support the installation uses: the one a DOS 2 kernel in
	 * the bootstrap publishes, or the one this file installs over the
	 * hardware itself.  Ask the bootstrap BDOS: page 0 is RAM here, so
	 * (002Dh) is not the BIOS MSXVER byte. */
	ld	b,0	/* A DOS 1 BDOS leaves B unchanged. */
	ld	c,_DOSVER
	call	P3BDOS
	ld	a,b
	cp	2
	ld	a,0
	jr	nc,OVERLAY_HOST_MAPPER
	inc	a
OVERLAY_HOST_MAPPER:
	ld	(OVERLAY_NATIVE),a
	or	a	/* With no DOS 2 kernel, the RAM may have to */
	call	nz,OVERLAY_MOVE_CHECK	/* go to a bigger mapper */
	ld	a,(RAMAD1)	/* (and the kernel with it) */
	or	KERNEL_SLOT_TAG
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_MASTER_SLOT),a
	ld	a,(EXPTBL)	/* A turbo R (MSXVER 3) keeps four */
	ld	hl,0x2D	/* segments for R800 DRAM mode. */
	call	RDSLT
	ei
	sub	3
	sub	1	/* Carry: it was 3. */
	sbc	a,a
	ld	(OVERLAY_TURBOR),a
	call	OVERLAY_FW_DETECT	/* A boot firmware: the system is read */
	jp	z,OVERLAY_FW_PROBE	/* through its descriptor */
	ld	de,OVERLAY_FCB
	ld	c,_FOPEN
	call	P3BDOS
	inc	a
	ret	z
	ld	hl,OVERLAY_FCB+17	/* The banks, 114688 bytes, and the DOS 1 */
	ld	a,(hl)	/* kernel after them (dos1.c). */
	cp	0xC0
	jp	c,OVERLAY_CLOSE
	inc	hl
	ld	a,(hl)
	cp	1
	jp	nz,OVERLAY_CLOSE
	inc	hl
	ld	a,(hl)
	or	a
	jp	nz,OVERLAY_CLOSE
	ld	a,(OVERLAY_FCB)	/* Resolve the boot drive for direct DSKIO later. */
	or	a
	jr	nz,OVERLAY_FCB_DRIVE
	ld	c,_CURDRV	/* An unqualified FCB means the current drive. */
	call	P3BDOS
	jr	OVERLAY_DRIVE
OVERLAY_FCB_DRIVE:
	dec	a	/* The FCB counts drives from one, everything else from zero. */
OVERLAY_DRIVE:
	ld	(OVERLAY_DOS_DRIVE),a
	call	OVERLAY_NX_SCAN	/* the drives of a Nextor ROM */
	call	OVERLAY_RESOLVE_DRIVER
	jp	nz,OVERLAY_CLOSE
	ld	hl,(OVERLAY_FCB+26)
	ld	(OVERLAY_CLUSTER),hl
	ld	de,OVERLAY_HEADER
	ld	c,_SETDTA
	call	P3BDOS
	xor	a
	ld	(OVERLAY_FCB+12),a
	ld	(OVERLAY_FCB+32),a
	ld	(OVERLAY_FCB+33),a
	ld	(OVERLAY_FCB+34),a
	ld	(OVERLAY_FCB+35),a
	ld	hl,1
	ld	(OVERLAY_FCB+14),hl
	ld	hl,0x80
	ld	de,OVERLAY_FCB
	ld	c,_RDBLK
	call	P3BDOS
	cp	2
	jp	nc,OVERLAY_CLOSE
	ld	hl,OVERLAY_HEADER
	ld	a,(hl)
	cp	'A'
	jp	nz,OVERLAY_CLOSE
	inc	hl
	ld	a,(hl)
	cp	'B'
	jp	nz,OVERLAY_CLOSE
	ld	hl,OVERLAY_HEADER+0x7B
	call	OVERLAY_DOS3
	jp	nz,OVERLAY_CLOSE
	ld	a,1
	ld	(OVERLAY_RESULT),a
	call	OVERLAY_PREPARE_RAW
	jp	nz,OVERLAY_CLOSE
OVERLAY_RAW_OK:
	ld	a,3
	ld	(OVERLAY_RESULT),a
	call	OVERLAY_VALIDATE_BANKS
	jp	nz,OVERLAY_CLOSE
	ld	a,7
	ld	(OVERLAY_RESULT),a
	call	OVERLAY_DETECT_MAPPER
	jp	nz,OVERLAY_CLOSE
	ld	hl,OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS
	ld	e,0x1B	/* GET_P0: the TPA is the basic 64k */
	call	OVERLAY_GET_SEG	/* while the system file starts. */
	ld	e,0x21	/* GET_P1 */
	call	OVERLAY_GET_SEG
	ld	e,0x27	/* GET_P2 */
	call	OVERLAY_GET_SEG
	ld	e,0x2D	/* GET_P3 */
	call	OVERLAY_GET_SEG
	ld	a,15
	ld	(OVERLAY_RESULT),a
	ld	a,3	/* Reset mutable descriptor flags before each transaction. */
	ld	(OVERLAY_INIT_DESCRIPTOR+6),a
	call	OVERLAY_INSTALL_SEGMENTS
	jp	nz,OVERLAY_CLOSE
	call	OVERLAY_FW_LOAD_DRV	/* the driver of a boot firmware */
	jp	nz,OVERLAY_CLOSE
	ld	a,63	/* Retained and ready to publish. */
	ld	(OVERLAY_RESULT),a
OVERLAY_CLOSE:
	ld	de,OVERLAY_FCB
	ld	c,_FCLOSE
	call	P3BDOS
#ifdef TEST_PREFLIGHT
	/* Report how far the installer got and which internal tests passed, on
	 * every exit: a transaction that rolls back must say so, not fall
	 * silent like a build that never reached the installer at all. */
	ld	a,(OVERLAY_RESULT)
	call	OVERLAY_TEST_HEX
	ld	a,(OVERLAY_SELFTEST_MASK)
	call	OVERLAY_TEST_HEX
	ld	a,10
	out	(0x91),a
#endif
	ld	a,(OVERLAY_RESULT)
	ret

#ifdef TEST_PREFLIGHT
OVERLAY_TEST_HEX:
	push	af
	rrca
	rrca
	rrca
	rrca
	call	OVERLAY_TEST_NIBBLE
	pop	af
OVERLAY_TEST_NIBBLE:
	and	15
	add	a,48
	cp	58
	jr	c,OVERLAY_TEST_DIGIT
	add	a,7
OVERLAY_TEST_DIGIT:
	out	(0x91),a
	ret
#endif

/* Publish the kernel the probe left ready, at once and with interrupts
 * disabled: the page-3 area, the code of the abort and disk error vectors,
 * the ranges of the fixed data area the kernel owns - with its jump table, its
 * mapper support and its BDOS entry at F37Dh -, and the timer interrupt and
 * extended BIOS hooks.  The hooks must still be what they were when the kernel
 * staged them; otherwise nothing is published.  The part that can still be
 * given up comes first: the area and the vector code are memory this image
 * reserved.  Return Z when the kernel is published. */
OVERLAY_PUBLISH:
	ld	ix,(OVERLAY_RESIDENT_STATE)
	ld	a,(ix+KIS_STATUS)
	cp	KIS_STATUS_READY
	ret	nz
	push	iy
	ld	a,i	/* P/V := interrupts were enabled. */
	push	af
	di
	ld	a,(MASTER_SLOT)	/* The bootstrap's kernel, before the */
	ld	(OVERLAY_HOST_MASTER),a	/* fixed area becomes this one's. */
	ld	hl,OVERLAY_PUBLISH_SEGS	/* The paging as it is now. */
	ld	e,0x1B	/* GET_P0 */
	call	OVERLAY_GET_SEG
	ld	e,0x21	/* GET_P1 */
	call	OVERLAY_GET_SEG
	ld	e,0x27	/* GET_P2 */
	call	OVERLAY_GET_SEG
	ld	e,0x2D	/* GET_P3 */
	call	OVERLAY_GET_SEG
	ld	hl,TIMI_SAVE	/* What a DOS 2 kernel found below its own */
	ld	de,OVERLAY_HOST_TIMI	/* timer hook: see */
	ld	bc,5	/* OVERLAY_PUBLISH_HOOKS */
	ldir
	ld	ix,(OVERLAY_RESIDENT_STATE)
	ld	e,0x27	/* GET_P2 of the bootstrap. */
	call	OVERLAY_MAP_CALL
	push	af
	ld	a,(OVERLAY_SEGMENTS+8)
	ld	e,0x24	/* PUT_P2: the data segment. */
	call	OVERLAY_MAP_CALL
	di	/* (whatever the mapper did) */
	ld	l,(ix+KIS_PUBLISH)
	ld	h,(ix+KIS_PUBLISH+1)
	push	hl
	pop	ix	/* IX := publication record */
	ld	l,(ix+KPR_HOOKS)
	ld	h,(ix+KPR_HOOKS+1)
	push	hl
	pop	iy	/* IY := hook record */
	ld	de,KHR_TIMI_OLD	/* (HL is the hook record) */
	add	hl,de
	ld	de,H_TIMI
	call	OVERLAY_PUBLISH_SAME
	jp	nz,OVERLAY_PUBLISH_BAD
	push	iy
	pop	hl
	ld	de,KHR_BEXT_OLD
	add	hl,de
	ld	de,EXTBIO
	call	OVERLAY_PUBLISH_SAME
	jp	nz,OVERLAY_PUBLISH_BAD
	call	OVERLAY_LOAD_RUN	/* The other kernel's segments. */

	ld	l,(ix+KPR_AREA_IMAGE)
	ld	h,(ix+KPR_AREA_IMAGE+1)
	ld	e,(ix+KPR_AREA)
	ld	d,(ix+KPR_AREA+1)
	ld	c,(ix+KPR_AREA_LEN)
	ld	b,(ix+KPR_AREA_LEN+1)
	ldir
	push	iy
	pop	hl
	ld	de,KHR_KABJ
	add	hl,de
	ld	de,KABJ_CODE
	ld	bc,KABJ_HOOKS_SIZE
	ldir

	/* From here on the kernel is the one in page 3. */
	call	OVERLAY_NX_SWAP	/* (with the drives in its order) */
	ld	l,(ix+KPR_P0_RANGES)	/* The page-0 jumps of the TPA, */
	ld	h,(ix+KPR_P0_RANGES+1)	/* which is in page 0 here. */
	ld	e,(ix+KPR_P0_IMAGE)
	ld	d,(ix+KPR_P0_IMAGE+1)
	push	de
	ld	de,0
	call	OVERLAY_PUBLISH_RANGES
	ld	l,(ix+KPR_RANGES)	/* The fixed data area. */
	ld	h,(ix+KPR_RANGES+1)
	ld	e,(ix+KPR_IMAGE)
	ld	d,(ix+KPR_IMAGE+1)
	push	de
	ld	de,DATABASE
	call	OVERLAY_PUBLISH_RANGES
	jr	OVERLAY_PUBLISH_HOOKS

/* Copy the ranges of the list at HL from the image at (SP+2) to the area at
 * DE; the image address is taken off the stack. */
OVERLAY_PUBLISH_RANGES:
	ld	(OVERLAY_PUBLISH_TO),de
	pop	de	/* Return address */
	ex	(sp),hl	/* HL := image, (SP) := list */
	ld	(OVERLAY_PUBLISH_FROM),hl
	pop	hl
	push	de
OVERLAY_PUBLISH_RANGE:
	ld	c,(hl)
	inc	hl
	ld	b,(hl)	/* BC := offset */
	inc	hl
	ld	a,(hl)	/* A := length */
	inc	hl
	or	a
	ret	z
	push	hl
	ld	hl,(OVERLAY_PUBLISH_FROM)
	add	hl,bc
	push	hl
	ld	hl,(OVERLAY_PUBLISH_TO)
	add	hl,bc
	ex	de,hl
	pop	hl
	ld	c,a
	ld	b,0
	ldir
	pop	hl
	jr	OVERLAY_PUBLISH_RANGE
OVERLAY_PUBLISH_HOOKS:
	ld	hl,OVERLAY_PUBLISH_SEGS	/* What only the bootstrap knows: */
	ld	de,P0_SEG	/* the paging, which is the one */
	ld	bc,4	/* it saw before the data segment */
	ldir	/* went into page 2, */
	ld	a,(OVERLAY_SEGMENTS+8)
	ld	(P2_SEG),a	/* and is that segment now; */
	ld	a,(OVERLAY_BOOT_DRIVE)
	inc	a	/* the drive it booted from, */
	ld	(CUR_DRV),a
	ld	(BOOT_DRV),a
	ld	hl,0x80	/* the DTA of the TPA, */
	ld	(DTA_ADDR),hl
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	ld	(HIMSAV),hl	/* and the top of BASIC's memory: */
				/* the kernel's page-3 area and this */
				/* file stay above it. */
	/* A timer hook that is the far call of a DOS 1 disk ROM goes on
	 * below the kernel, in TIMI_SAVE: the ROM keeps the rest of the
	 * chain in HOOKSAV and turns the drive motor off there.  A disk
	 * ROM is DOS 1 when its HOOKSAV entry, the hook its SETINT found,
	 * is not a far call to itself - the rule TIMI_DOS2_DRV of the
	 * kernel goes by.  A hook to anything else, a DOS 2 kernel in
	 * particular, would run code the kernel has just replaced, and the
	 * chain ends there as the image has it.  The kernel of the bootstrap
	 * may have no HOOKSAV entry of its own (Nextor has none when its
	 * driver works by devices), so it is told by its slot; what it found
	 * under its hook, which may be a DOS 1 disk ROM, is looked at then. */
	ld	hl,H_TIMI
	ld	a,(OVERLAY_NATIVE)
	or	a
	jr	nz,OVERLAY_PUBLISH_TIMI_NEXT_AT	/* no DOS 2 kernel */
	ld	a,(OVERLAY_HOST_MASTER)
	ld	c,a
	ld	a,(H_TIMI+1)
	cp	c
	jr	nz,OVERLAY_PUBLISH_TIMI_NEXT_AT
	ld	hl,OVERLAY_HOST_TIMI
	ld	a,(OVERLAY_HOST_TIMI+1)
	cp	c
	jr	z,OVERLAY_PUBLISH_TIMI
OVERLAY_PUBLISH_TIMI_NEXT_AT:
	ld	a,(hl)
	cp	0xF7	/* RST 30h */
	jr	nz,OVERLAY_PUBLISH_TIMI
	ld	(OVERLAY_TIMI_FOUND),hl
	inc	hl
	ld	c,(hl)	/* C := slot of the hook */
	ld	hl,DRVTBL
	ld	de,OVERLAY_HOOKSAV
	ld	b,4
OVERLAY_PUBLISH_TIMI_SCAN:
	ld	a,(hl)	/* No more disk ROMs. */
	or	a
	jr	z,OVERLAY_PUBLISH_TIMI
	inc	hl
	ld	a,(hl)
	inc	hl
	cp	c
	jr	nz,OVERLAY_PUBLISH_TIMI_NEXT
	ld	a,(de)
	cp	c	/* Its own hook: a DOS 2 kernel. */
	jr	z,OVERLAY_PUBLISH_TIMI
	ld	hl,(OVERLAY_TIMI_FOUND)
	ld	de,TIMI_SAVE
	ld	bc,5
	ldir
	jr	OVERLAY_PUBLISH_TIMI
OVERLAY_PUBLISH_TIMI_NEXT:
	inc	de
	inc	de
	inc	de
	djnz	OVERLAY_PUBLISH_TIMI_SCAN
OVERLAY_PUBLISH_TIMI:
	push	iy
	pop	hl
	ld	de,KHR_TIMI
	add	hl,de
	ld	de,H_TIMI
	ld	bc,5
	ldir
	push	iy
	pop	hl
	ld	de,KHR_BEXT
	add	hl,de
	ld	de,EXTBIO
	ld	bc,5
	ldir
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	dec	hl	/* The stage served only this: it */
	dec	hl	/* goes back to the free chain of */
	res	0,(hl)	/* the data segment as FR_P2 marks */
				/* a block, which first fit reuses. */
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_RUN_SEGS)
	ld	a,h	/* The banks as they are once */
	or	l	/* published. */
	jr	z,OVERLAY_PUBLISH_MAPPED
	ld	de,(OVERLAY_RESIDENT_STATE)
	ld	bc,7
	ldir
	ld	a,0xFF
	call	OVERLAY_SET_WINDOW
	ld	ix,(OVERLAY_RESIDENT_STATE)
	ld	a,(ix+KIS_SEGMENTS)	/* The bank selected between calls. */
	ld	(ix+KIS_BANK),a
OVERLAY_PUBLISH_MAPPED:
	ld	ix,(OVERLAY_RESIDENT_STATE)
	ld	(ix+KIS_PUBLISH),0	/* The record went with the stage. */
	ld	(ix+KIS_PUBLISH+1),0
	ld	(ix+KIS_STATUS),KIS_STATUS_PUBLISHED
	call	OVERLAY_HIDE_ROMS
	ld	hl,(OVERLAY_RESIDENT_STATE)	/* The banks in RAM lose the "AB" */
	ld	b,7	/* of their header: a reset that leaves */
OVERLAY_PUBLISH_NOAB:	/* one in page 1 (an MSX1 BIOS does not */
	ld	a,(hl)	/* reset an external mapper) must not */
	bit	7,a	/* start it as a cartridge.  BASIC finds */
	jr	nz,OVERLAY_PUBLISH_NOAB_NEXT	/* the kernel through SLTATR. */
	out	(0xFE),a
	xor	a
	ld	(0x8000),a
OVERLAY_PUBLISH_NOAB_NEXT:
	inc	hl
	djnz	OVERLAY_PUBLISH_NOAB
	pop	af
	call	PUT_P2	/* The kernel's own mapper support now. */
	xor	a
	jr	OVERLAY_PUBLISH_END
OVERLAY_PUBLISH_BAD:
	pop	af
	ld	e,0x24	/* The bootstrap's mapper is still the one. */
	call	OVERLAY_MAP_CALL
	or	1
OVERLAY_PUBLISH_END:
	ld	b,a
	pop	af
	jp	po,OVERLAY_PUBLISH_DI
	ei
OVERLAY_PUBLISH_DI:
	pop	iy
	ld	a,b
	or	a
	ret

/* Read into the segments the kernel takes once published the banks that were
 * not resident there: those segments belonged to the other kernel until now,
 * and nothing of it runs any more (interrupts stay disabled).  Page 2 is left
 * with the data segment again. */
OVERLAY_LOAD_RUN:
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_RUN_SEGS)
	ld	a,h
	or	l
	ret	z
	push	ix
	push	iy
	ld	c,0	/* Bank */
OVERLAY_LOAD_RUN_LOOP:
	ld	a,(hl)
	bit	7,a	/* In the window: read when selected. */
	jr	nz,OVERLAY_LOAD_RUN_NEXT
	push	hl
	ld	hl,OVERLAY_SEGMENTS
	ld	b,0
	add	hl,bc
	cp	(hl)	/* Resident there already. */
	pop	hl
	jr	z,OVERLAY_LOAD_RUN_NEXT
	push	hl
	push	bc
	ld	e,0x24	/* PUT_P2 */
	call	OVERLAY_MAP_CALL
	pop	bc
	push	bc
	ld	a,c
	rrca
	rrca
	rrca	/* 32 sectors per bank */
	ld	e,a
	ld	d,0
	ld	hl,(OVERLAY_SECTOR)
	add	hl,de
	ex	de,hl
	ld	hl,0x8000
	ld	b,32
	call	OVERLAY_DRIVER_READ_DI
	ld	hl,0xBFD0	/* Its CHGBNK, as in every RAM copy. */
	ld	(hl),0xC3
	inc	hl
	ld	de,(OVERLAY_RAM_CHGBNK)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	bc
	pop	hl
OVERLAY_LOAD_RUN_NEXT:
	inc	hl
	inc	c
	ld	a,c
	cp	7
	jr	nz,OVERLAY_LOAD_RUN_LOOP
	ld	a,(OVERLAY_SEGMENTS+8)
	ld	e,0x24
	call	OVERLAY_MAP_CALL
	di
	pop	iy
	pop	ix
	ret

/* Is the hook at DE the 5 bytes at HL?  Return Z if it is. */
OVERLAY_PUBLISH_SAME:
	ld	b,5
OVERLAY_PUBLISH_SAME_LOOP:
	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	de
	inc	hl
	djnz	OVERLAY_PUBLISH_SAME_LOOP
	ret

/* Find the interface that actually owns the boot drive.  The slot paged into
 * page 1 when the boot sector ran is the bootstrap kernel's, which on a DOS 2
 * machine is not the disk driver at all; DRVTBL is the only place where the
 * driver slots and their drive counts are recorded.  Walking it also yields
 * the drive number relative to that interface, which is what DSKIO expects.
 * Return Z on success, with the driver slot and unit of the boot drive. */
OVERLAY_RESOLVE_DRIVER:
	ld	a,(OVERLAY_DOS_DRIVE)	/* Already counted from zero. */
OVERLAY_RESOLVE_DRIVE:	/* (the same for drive A) */
	ld	hl,DRVTBL
	ld	b,4
OVERLAY_RESOLVE_LOOP:
	ld	c,(hl)	/* Drives behind this interface. */
	inc	hl
	ld	d,(hl)	/* Its slot. */
	inc	hl
	ld	e,a
	sub	c
	jr	c,OVERLAY_RESOLVE_FOUND
	djnz	OVERLAY_RESOLVE_LOOP
OVERLAY_RESOLVE_BAD:
	or	1
	ret
OVERLAY_RESOLVE_FOUND:
	ld	a,d
	or	a
	jr	z,OVERLAY_RESOLVE_BAD	/* An empty entry cannot own a drive. */
	ld	(OVERLAY_DRIVER_SLOT),a
	ld	a,e
	ld	(OVERLAY_UNIT),a
	xor	a
	ret

OVERLAY_PREPARE_RAW:
	ld	de,IO_SECBUF
	call	OVERLAY_SETDTA
	ld	de,0
	ld	b,1
	call	IO_READ_DSK
	or	a
	ret	nz
	ld	ix,IO_SECBUF
	ld	a,(ix+11)
	or	a
	ret	nz
	ld	a,(ix+12)
	cp	2
	ret	nz
	ld	a,(ix+13)
	or	a
	ret	z
	ld	(OVERLAY_SPC),a
	ld	a,(ix+21)
	ld	(OVERLAY_MEDIA),a
	ld	l,(ix+24)
	ld	h,(ix+25)
	ld	(OVERLAY_SECTORS_TRACK),hl
	ld	a,h
	or	l
	ret	z
	ld	l,(ix+26)
	ld	h,(ix+27)
	ld	(OVERLAY_HEADS),hl
	ld	a,h
	or	l
	ret	z
	ld	e,(ix+14)
	ld	d,(ix+15)
	ld	c,(ix+22)
	ld	b,(ix+23)
	ld	a,(ix+16)
OVERLAY_FATS:
	or	a
	jr	z,OVERLAY_ROOT
	ex	de,hl
	add	hl,bc
	ex	de,hl
	dec	a
	jr	OVERLAY_FATS
OVERLAY_ROOT:
	ld	l,(ix+17)
	ld	h,(ix+18)
	ld	b,4
OVERLAY_ROOT_SHIFT:
	srl	h
	rr	l
	djnz	OVERLAY_ROOT_SHIFT
	add	hl,de
	ex	de,hl
	ld	hl,(OVERLAY_CLUSTER)
	ld	bc,-2
	add	hl,bc
	ret	nc
	ld	a,(OVERLAY_SPC)
	ld	b,a
	dec	a
	and	b
	ret	nz
OVERLAY_CLUSTER_SHIFT:
	ld	a,b
	cp	1
	jr	z,OVERLAY_BASE
	add	hl,hl
	srl	b
	jr	OVERLAY_CLUSTER_SHIFT
OVERLAY_BASE:
	add	hl,de
	ld	(OVERLAY_SECTOR),hl
	ld	de,0
	ld	b,1
	call	IO_READ_BLOCKS
	ret	nz
	ld	hl,IO_SECBUF
	ld	a,(hl)
	cp	'A'
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	'B'
	ret	nz
	ld	bc,0x7A
	add	hl,bc
	call	OVERLAY_DOS3
	ret

/* Block-source ABI used by the transient installer.
 * Entry: DE = sector relative to MSXDOS.SYS, B = sector count (1..127),
 * destination = current DTA. Return: A = bootstrap driver's status. */
IO_READ_BLOCKS:
	call	IO_PIECE	/* A long read goes by cylinders, so */
	jr	z,IO_READ_ONE	/* the spinner turns while it runs. */
	ld	hl,(OVERLAY_DTA)
	push	hl
IO_READ_PIECE:
	call	IO_PIECE
	jr	z,IO_READ_LAST
	push	bc
	push	de
	ld	b,a
	call	IO_READ_ONE
	pop	de
	pop	bc
	or	a
	jr	nz,IO_READ_END
	ld	a,(OVERLAY_N)
	ld	c,a
	ld	l,a
	ld	h,0
	add	hl,de
	ld	a,b
	sub	c
	ld	b,a
	push	hl
	push	bc
	ld	a,c
	add	a,a	/* n * 512 */
	ld	d,a
	ld	e,0
	ld	hl,(OVERLAY_DTA)
	add	hl,de
	ex	de,hl
	call	OVERLAY_SETDTA
	pop	bc
	pop	de
	jr	IO_READ_PIECE
IO_READ_LAST:
	call	IO_READ_ONE
IO_READ_END:
	pop	de	/* The DTA as it was. */
	push	af
	call	OVERLAY_SETDTA
	pop	af
	ret

/* A = OVERLAY_N := the sectors of B from DE (of MSXDOS.SYS) up to the end
 * of their cylinder; Z when that is all of them. */
IO_PIECE:
	push	hl
	push	de
	ld	hl,(OVERLAY_SECTOR)
	add	hl,de
	ex	de,hl
	call	OVERLAY_PIECE
	pop	de
	pop	hl
	ret

/* The same for the absolute sector DE.  A cylinder of 18 sectors (two
 * sides of 9, as a 720 KB floppy has): its head steps there in any case,
 * so one more call to the driver costs almost nothing (at the end of a
 * side it would cost a turn of the disk); elsewhere a piece is only a call
 * more.  Keeps BC, DE and HL. */
OVERLAY_PIECE:
	push	hl
	push	de
	ex	de,hl
	ld	de,18
OVERLAY_PIECE_MOD:
	or	a
	sbc	hl,de
	jr	nc,OVERLAY_PIECE_MOD
	add	hl,de	/* L := the sector in its cylinder */
	ld	a,18
	sub	l
	pop	de
	pop	hl
	cp	b
	jr	c,OVERLAY_PIECE_N
	ld	a,b
OVERLAY_PIECE_N:
	ld	(OVERLAY_N),a
	cp	b
	ret

OVERLAY_N:
	.db	0

IO_READ_ONE:
	call	OVERLAY_TICK
	ld	hl,(OVERLAY_SECTOR)
	add	hl,de
	ex	de,hl
	ld	a,(OVERLAY_FW+1)	/* through a boot firmware: to the DTA, */
	or	a	/* sector of its partition */
	jr	z,IO_READ_DSK
	ld	hl,(OVERLAY_DTA)
	ld	a,b
	jp	OVERLAY_FW_SYS
IO_READ_DSK:
	ld	a,(OVERLAY_NX_BOOT)	/* through a Nextor ROM: its _RDABS */
	or	a	/* refuses FAT16 */
	jr	z,IO_READ_ABS
	ld	hl,(OVERLAY_DTA)
	call	OVERLAY_NX_READ
	sbc	a,a	/* A = 0 and Z: read */
	ret
IO_READ_ABS:
	ld	a,(OVERLAY_DOS_DRIVE)
	ld	l,a
	ld	h,b
	ld	c,_RDABS
	jp	P3BDOS

/* The loading feedback after "Starting MSX-DOS" (reloc.c): a spinner,
 * - \ | /, that turns a step at every read (a long one goes by
 * cylinders), and a dot more before it at each of its turns, one at a
 * time, going on on the next rows when a row is full.  Its code (RD_IMAGE,
 * below) goes to the top of the TPA, and the door of the resident copy
 * (messages.c, RD_FEED) leads to it through the rest of the start - while
 * the kernel loads its banks, and COMMAND.COM is read -, so it never goes
 * back.  Most reads run with interrupts disabled
 * - the timer hook still leads to the kernel being replaced -, so it goes
 * straight to the VRAM of the text screen, SCREEN 0 or 1, from where the
 * BIOS cursor is; the cursor does not move, and COMMAND.COM takes the
 * spinner away, puts the cursor on the last row of dots and ends the
 * line.  Every register but AF is kept. */
TXTNAM = 0xF3B3	/* Name table of SCREEN 0 (sdk.h has the rest). */
T32NAM = 0xF3BD	/* Name table of SCREEN 1. */

OVERLAY_TICK:
	call	OVERLAY_FEED
	ret	c
	push	hl
	push	de
	push	bc
	push	ix
	call	OVERLAY_RD_FEED
	push	hl	/* RD_FEED there */
	inc	hl
	inc	hl	/* (RDS_CODE) */
	ld	a,(hl)
	inc	hl
	or	(hl)
	dec	hl
	call	z,OVERLAY_FEED_COPY
	pop	hl
	xor	a	/* A step of the spinner. */
	call	OVERLAY_JPHL
	pop	ix
	pop	bc
	pop	de
	pop	hl
	ret

OVERLAY_JPHL:
	jp	(hl)

/* HL := RD_FEED of the resident copy (DE is lost). */
OVERLAY_RD_FEED:
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,-IO_KIS
	add	hl,de	/* BIOS_TAB of the resident copy */
	ld	de,REAL
	add	hl,de
	ld	de,REF
	or	a
	sbc	hl,de	/* its messages */
	ld	de,RD_FEED
	add	hl,de
	ld	de,MSGS
	or	a
	sbc	hl,de
	ret

/* The kernel is not published: COMMAND.COM is loaded the way of that kernel,
 * not through RD_FEED, so the feedback ends here, as at the end of that
 * read (RDI_FINISH).  Keeps IX and BC. */
OVERLAY_FEED_STOP:
	ld	a,(OVERLAY_RESIDENT_STATE+1)
	or	a
	ret	z
	push	bc
	push	ix
	call	OVERLAY_RD_FEED
	inc	hl
	inc	hl	/* (RDS_CODE) */
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	a,d
	or	e
	jr	z,OVERLAY_FEED_STOPPED
	push	de
	pop	ix
	ld	hl,RDI_FINISH-RD_IMAGE
	add	hl,de
	ld	bc,OVERLAY_FEED_STOPPED	/* (where it returns) */
	push	bc
	xor	a	/* (the "result" it keeps) */
	push	af
	jp	(hl)
OVERLAY_FEED_STOPPED:
	pop	ix
	pop	bc
	ret

/* NC (A = CSRX) when the feedback is shown: only on the text screens, and
 * only after "Starting MSX-DOS" (reloc.c ends the line itself when this
 * kernel already runs). */
OVERLAY_FEED:
	ld	a,(SCRMOD)
	cp	2
	ccf
	ret	c
	ld	a,(OVERLAY_RESIDENT_STATE+1)
	or	a
	scf
	ret	z	/* (not known yet) */
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA+1)
	cp	0xC0+RD_PAGES+1	/* Its code must be in page 3: page 2 */
	ret	c	/* is the window of the installer. */
	ld	a,(CSRX)
	cp	17
	ret

/* The code of the feedback (RD_IMAGE) to the top of the TPA, below the page
 * of the BDOS jump, which the kernel puts below its page-3 area: TPA that
 * nothing uses till COMMAND.COM is read, and that read stops below it.  HL
 * = RD_CODE of the resident messages, which gets its address; then its
 * state, from the cursor. */
OVERLAY_FEED_COPY:
	push	hl
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA+1)
	sub	RD_PAGES+1
	ld	d,a
	ld	e,0
	ld	(hl),e
	inc	hl
	ld	(hl),d
	push	de
	ld	hl,RD_IMAGE
	ld	bc,RD_IMAGE_END-RD_IMAGE
	ldir
	pop	ix
	pop	hl
	ld	(ix+RDO_STUB),l
	ld	(ix+RDO_STUB+1),h

/* The state at IX for the cursor (CSRX, CSRY) of the text screen, as the
 * BIOS places it: in SCREEN 0 rows of 40 (80 when wider than 40), the text
 * centred by (41 - LINLEN) / 2; in SCREEN 1 rows of 32, centred by
 * (33 - LINLEN) / 2.  Keeps HL. */
OVERLAY_FEED_START:
	push	hl
	ld	a,(SCRMOD)
	or	a
	ld	a,(LINLEN)
	ld	de,32
	ld	b,33
	ld	hl,(T32NAM)
	jr	nz,OVERLAY_FEED_W
	ld	hl,(TXTNAM)
	ld	e,40
	ld	b,41
	cp	41
	jr	c,OVERLAY_FEED_W
	ld	e,80
	ld	b,81
OVERLAY_FEED_W:
	ld	c,a	/* C := LINLEN */
	ld	(ix+RDO_WIDTH),a
	ld	a,e
	sub	c
	ld	(ix+RDO_SKIP),a
	ld	a,b
	sub	c
	srl	a	/* A := the left margin */
	add	a,l
	ld	l,a
	jr	nc,OVERLAY_FEED_M
	inc	h
OVERLAY_FEED_M:
	ld	a,(CSRX)
	dec	a
	add	a,l
	ld	l,a
	jr	nc,OVERLAY_FEED_R
	inc	h
OVERLAY_FEED_R:
	ld	a,(CSRY)
	ld	b,a
	jr	OVERLAY_FEED_ROW
OVERLAY_FEED_DOWN:
	add	hl,de
OVERLAY_FEED_ROW:
	djnz	OVERLAY_FEED_DOWN
	ld	(ix+RDO_BASE),l
	ld	(ix+RDO_BASE+1),h
	ld	a,i	/* The spinner there, as the step */
	push	af	/* finds it (the first one shows */
	di	/* the next, \). */
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F
	or	0x40	/* Write. */
	out	(0x99),a
	ld	a,'-'
	out	(0x98),a
	pop	af
	jp	po,OVERLAY_FEED_DI
	ei
OVERLAY_FEED_DI:
	ld	a,(CSRY)
	ld	(ix+RDO_Y),a
	ld	a,(CSRX)	/* The cells from the cursor to */
	ld	(ix+RDO_X),a
	ld	b,a	/* the end of the row. */
	ld	a,c
	inc	a
	sub	b
	jr	nc,OVERLAY_FEED_ROOM
	xor	a
OVERLAY_FEED_ROOM:
	ld	(ix+RDO_ROOM),a
	ld	a,(CSRY)	/* The rows below, but the last one. */
	ld	b,a
	ld	a,(CRTCNT)
	sub	b
	jr	z,OVERLAY_FEED_ROWS
	jr	c,OVERLAY_FEED_NONE
	dec	a
	jr	OVERLAY_FEED_ROWS
OVERLAY_FEED_NONE:
	xor	a
OVERLAY_FEED_ROWS:
	ld	(ix+RDO_ROWS),a
	pop	hl
	ret


/* The loading feedback, put by OVERLAY_FEED_COPY at the top of the TPA,
 * in page 3, and reached through RD_FEED of the resident messages (its
 * RD_CODE) till COMMAND.COM is read: then RD_CODE goes back to 0, and this
 * memory is the TPA's again.  So it costs the resident part nothing.  It
 * does not depend on where it is (IX = itself, HL as it is entered), and
 * its state is in the fields below (sys.h, RDO_*) and on the screen.  With
 * A = 0 a step of the spinner (RAM_LOAD_BANK, OVERLAY_TICK); else the
 * first read of COMMAND.COM (B = its handle, DE = 0100h), by 18 sectors,
 * with the spinner turning between them, up to this code. Z, or NZ and A =
 * the error, as _READ. */
RD_IMAGE:
	jr	RDI_GO
RDI_CHARS:
	.ascii	"-\\|/"
RDI_BASE:	/* The installer sets these (sys.h, RDO_*). */
	.dw	0
RDI_ROOM:
	.db	0
RDI_WIDTH:
	.db	0
RDI_SKIP:
	.db	0
RDI_ROWS:
	.db	0
RDI_REQ:
	.dw	0
RDI_GOT:
	.dw	0
RDI_STUB:	/* RD_CODE of the resident messages */
	.dw	0
RDI_X:	/* CSRX and CSRY at RDI_BASE */
	.db	0
RDI_Y:
	.db	0
RDI_GO:
	push	hl
	pop	ix
	or	a	/* A = 0: the spinner only, while */
	jr	nz,RDI_FILE	/* there is one. */
	ld	a,(ix+RDO_BASE)
	or	(ix+RDO_BASE+1)
	ret	z
	ld	de,RDI_TICK-RD_IMAGE	/* (it returns to the caller) */
	add	hl,de
	jp	(hl)
RDI_FILE:
	push	ix	/* Up to this code. */
	pop	hl
	dec	h	/* (less the 0100h it starts at) */
	ld	a,(ix+RDO_BASE)
	or	(ix+RDO_BASE+1)
	jr	nz,RDI_LOOP
	ld	c,_READ
	jp	5
RDI_ERR:
	pop	hl
	cp	E_EOF	/* The end of the file at the end of a */
	jr	nz,RDI_END	/* piece: read all of it. */
	dec	d
	ld	a,d
	or	e
	ld	a,E_EOF
	jr	z,RDI_FAIL	/* (nothing read at all) */
RDI_OK:
	xor	a
RDI_END:
	push	af	/* (RDI_FINISH, out of reach of a jump) */
	push	ix
	pop	hl
	ld	de,RDI_FINISH-RD_IMAGE
	add	hl,de
	jp	(hl)
RDI_FAIL:
	or	a
	jr	RDI_END
RDI_LOOP:
	push	hl	/* HL := the bytes of this piece */
	ld	a,h
	cp	0x24
	jr	c,RDI_PIECE
	ld	hl,0x2400	/* 18 sectors */
RDI_PIECE:
	ld	(ix+RDO_REQ),l
	ld	(ix+RDO_REQ+1),h
	push	de
	push	bc
	push	ix
	ld	c,_READ
	call	5
	pop	ix
	pop	bc
	pop	de
	jr	nz,RDI_ERR
	ld	(ix+RDO_GOT),l
	ld	(ix+RDO_GOT+1),h
	ex	de,hl
	add	hl,de	/* DE := past what it read */
	ex	de,hl
	ex	(sp),hl	/* HL := what was left; it keeps */
	pop	af	/* what it read below the stack */
	push	de
	ld	e,(ix+RDO_GOT)
	ld	d,(ix+RDO_GOT+1)
	or	a
	sbc	hl,de
	push	hl
	ld	l,(ix+RDO_REQ)
	ld	h,(ix+RDO_REQ+1)
	sbc	hl,de	/* (no carry) */
	pop	hl
	pop	de
	jr	nz,RDI_OK	/* Less than asked: the end of the file. */
	ld	a,h
	or	l
	jr	z,RDI_OK	/* All the room read. */
	push	hl	/* The spinner, back to RDI_LOOP: */
	push	ix	/* it is out of reach of a jump */
	pop	hl	/* here, and a call is not relative. */
	push	bc
	ld	bc,RDI_LOOP-RD_IMAGE
	add	hl,bc
	pop	bc
	ex	(sp),hl
/* The spinner a quarter of a turn on; at the end of a turn, a dot more
 * where it was and the spinner after it, while the row has room; when it
 * has none, a dot in its last cell and the next row goes on with one,
 * while there is a row.  The spinner is the first
 * cell after the dots, from RDI_BASE on (past the margins of the rows); if
 * it is not there - COMMAND.COM has ended the line, or the screen is not
 * that any more -, nothing is done.  With relative jumps only: the code is
 * not where it was linked.  Keeps BC, DE and HL. */
RDI_TICK:
	ld	a,(SCRMOD)
	cp	2
	ret	nc
	push	hl
	push	de
	push	bc
	ld	a,i	/* P/V := interrupts enabled, in bit 2 */
	push	af	/* of E; none till the end: the timer */
	pop	de	/* interrupt may load a bank of the */
	di	/* kernel, and with it turn this too. */
	ld	l,(ix+RDO_BASE)
	ld	h,(ix+RDO_BASE+1)
	ld	c,(ix+RDO_ROOM)	/* C := cells left in the row */
	ld	b,(ix+RDO_ROWS)	/* B := rows left below */
RDI_ROW:
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F	/* Read. */
	out	(0x99),a
	ex	(sp),hl	/* (the VDP needs time to fetch the */
	ex	(sp),hl	/* first byte: else it gives an old one) */
RDI_SCAN:
	in	a,(0x98)
	cp	'.'
	jr	nz,RDI_FOUND
	inc	hl
	dec	c
	jr	nz,RDI_SCAN
	ld	a,b
	or	a
	jr	z,RDI_NONE
	dec	b
	ld	a,(ix+RDO_SKIP)	/* The next row. */
	add	a,l
	ld	l,a
	jr	nc,RDI_ROW_NC
	inc	h
RDI_ROW_NC:
	ld	c,(ix+RDO_WIDTH)
	jr	RDI_ROW
RDI_FOUND:
	push	hl	/* Which character of the spinner? */
	push	ix
	pop	hl
	inc	hl
	inc	hl	/* (RDO_CHARS) */
	ld	d,4
RDI_WHICH:
	cp	(hl)
	jr	z,RDI_IS
	inc	hl
	dec	d
	jr	nz,RDI_WHICH
	pop	hl
RDI_NONE:
	jr	RDI_TICKED	/* Not the spinner: nothing to do. */
RDI_IS:
	ld	a,4
	sub	d	/* A := its phase */
	pop	hl
	inc	a
	and	3
	ld	d,a	/* D := the next phase */
	push	de
	ld	e,0	/* E: bit 7 a dot, bits 5-0 spaces and */
	jr	nz,RDI_SPIN	/* bit 6 a dot after them */
	ld	a,c
	cp	2	/* A dot and the spinner after it. */
	jr	nc,RDI_DOT
	ld	a,b
	or	a
	jr	z,RDI_SPIN	/* (the last row: the dots stop) */
	ld	a,(ix+RDO_SKIP)	/* A dot in the last cell, the margins, */
	or	0x40	/* and one in the first of the next row */
	ld	e,a	/* (a row of dots starts with one). */
RDI_DOT:
	set	7,e
RDI_SPIN:
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F
	or	0x40	/* Write. */
	out	(0x99),a
	bit	7,e
	jr	z,RDI_SPACES
	ld	a,'.'
	out	(0x98),a
RDI_SPACES:
	ld	a,e
	and	0x3F
	jr	z,RDI_DOT2
	ld	c,a
RDI_SPACE:
	ld	a,' '
	out	(0x98),a
	dec	c
	jr	nz,RDI_SPACE
RDI_DOT2:
	bit	6,e
	jr	z,RDI_CHAR
	ld	a,'.'
	out	(0x98),a
RDI_CHAR:
	pop	de
	push	ix
	pop	hl
	ld	a,d
	add	a,RDO_CHARS
	add	a,l
	ld	l,a
	jr	nc,RDI_OUT
	inc	h
RDI_OUT:
	ld	a,(hl)
	out	(0x98),a
RDI_TICKED:
	bit	2,e
	jr	z,RDI_EI
	ei
RDI_EI:
	pop	bc
	pop	de
	pop	hl
	ret
/* COMMAND.COM is read: the spinner goes, the cursor goes where it was,
 * after the last dot, and the line ends (with an empty one after it), so
 * that the prompt comes below the dots; then this code is no more (A and F
 * are the result of the read). */
RDI_FINISH:
	ld	a,i	/* P/V := interrupts enabled */
	push	af
	di
	ld	a,(SCRMOD)
	cp	2
	jr	nc,RDI_FNONE
	ld	l,(ix+RDO_BASE)
	ld	h,(ix+RDO_BASE+1)
	ld	c,(ix+RDO_ROOM)
	ld	b,(ix+RDO_ROWS)
	ld	e,(ix+RDO_X)	/* E, D := its column and row */
	ld	d,(ix+RDO_Y)
RDI_FROW:
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F	/* Read. */
	out	(0x99),a
	ex	(sp),hl	/* (time for the VDP) */
	ex	(sp),hl
RDI_FSCAN:
	in	a,(0x98)
	cp	'.'
	jr	nz,RDI_FFOUND
	inc	hl
	inc	e
	dec	c
	jr	nz,RDI_FSCAN
	ld	a,b
	or	a
	jr	z,RDI_FNONE
	dec	b
	inc	d	/* The next row, from its first column. */
	ld	e,1
	ld	a,(ix+RDO_SKIP)
	add	a,l
	ld	l,a
	jr	nc,RDI_FROW_NC
	inc	h
RDI_FROW_NC:
	ld	c,(ix+RDO_WIDTH)
	jr	RDI_FROW
RDI_FFOUND:
	push	hl	/* The spinner? */
	push	ix
	pop	hl
	inc	hl
	inc	hl	/* (RDO_CHARS) */
	ld	b,4
RDI_FWHICH:
	cp	(hl)
	jr	z,RDI_FIS
	inc	hl
	djnz	RDI_FWHICH
	pop	hl
RDI_FNONE:
	ld	b,0	/* Not there: COMMAND.COM sees to it. */
	jr	RDI_FDONE
RDI_FIS:
	pop	hl
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F
	or	0x40	/* Write. */
	out	(0x99),a
	ld	a,' '
	out	(0x98),a
	ld	b,0	/* Something written since: the cursor */
	ld	a,(CSRX)	/* is its own. */
	cp	(ix+RDO_X)
	jr	nz,RDI_FDONE
	ld	a,(CSRY)
	cp	(ix+RDO_Y)
	jr	nz,RDI_FDONE
	ld	a,e
	ld	(CSRX),a
	ld	a,d
	ld	(CSRY),a
	ld	b,2	/* Two line ends. */
RDI_FDONE:
	pop	hl	/* (L: the P/V of LD A,I) */
	bit	2,l
	jr	z,RDI_FDI
	ei
RDI_FDI:
	ld	a,b
	or	a
	jr	z,RDI_FIN_END
RDI_FCRLF:
	push	bc
	push	ix
	ld	e,13
	ld	c,_CONOUT
	call	5
	ld	e,10
	ld	c,_CONOUT
	call	5
	pop	ix
	pop	bc
	djnz	RDI_FCRLF
RDI_FIN_END:
	pop	af
	ld	(ix+RDO_BASE),0
	ld	(ix+RDO_BASE+1),0
	ld	l,(ix+RDO_STUB)	/* No more of it: the TPA's again. */
	ld	h,(ix+RDO_STUB+1)
	ld	(hl),0
	inc	hl
	ld	(hl),0
	or	a
	ret
RD_IMAGE_END:
	.ds	RD_PAGES*256-(RD_IMAGE_END-RD_IMAGE)	/* (it must fit) */

/* Validate every bank before any future installer publishes kernel state. */
OVERLAY_VALIDATE_BANKS:
	xor	a
	ld	(OVERLAY_BANK),a
	ld	(OVERLAY_BANK_SECTOR),a
OVERLAY_BANK_LOOP:
	ld	a,(OVERLAY_BANK_SECTOR)
	ld	e,a
	ld	d,0
	ld	b,1
	call	IO_READ_BLOCKS
	or	a
	ret	nz
	ld	hl,IO_SECBUF
	ld	a,(hl)
	cp	'A'
	jr	nz,OVERLAY_BANK_BAD
	inc	hl
	ld	a,(hl)
	cp	'B'
	jr	nz,OVERLAY_BANK_BAD
	ld	bc,0x7A
	add	hl,bc
	call	OVERLAY_DOS3
	jr	nz,OVERLAY_BANK_BAD
	ld	hl,IO_SECBUF
	ld	bc,0xFE
	add	hl,bc
	ld	a,(hl)
	cp	7
	jr	nz,OVERLAY_BANK_BAD
	inc	hl
	ld	a,(OVERLAY_BANK)
	cp	(hl)
	jr	nz,OVERLAY_BANK_BAD
	inc	a
	ld	(OVERLAY_BANK),a
	cp	7
	ret	z
	ld	a,(OVERLAY_BANK_SECTOR)
	add	a,32
	ld	(OVERLAY_BANK_SECTOR),a
	jr	OVERLAY_BANK_LOOP
OVERLAY_BANK_BAD:
	or	1
	ret

/* The mapper interface the installation uses: the one the bootstrap kernel
 * publishes, or, when it has none, the one this file installs itself. */
OVERLAY_DETECT_MAPPER:
	ld	a,(OVERLAY_NATIVE)
	or	a
	jp	nz,OVERLAY_NATIVE_MAPPER

/* Query the public DOS 2 mapper interface without allocating a segment.
 * Success requires both EXTBIO tables and the six jump entries used by the
 * installer.  Merely having an EXTBIO hook is not sufficient. */
	ld	de,0x0402
	call	EXTBIO
	ld	a,h
	or	l
	jr	z,OVERLAY_MAPPER_BAD
	ld	(OVERLAY_MAP_JUMPS),hl
	ld	(OVERLAY_INIT_DESCRIPTOR+12),hl
	ld	de,OVERLAY_MAPPER_OFFSETS
	ld	a,8
	ld	(OVERLAY_MAPPER_LEFT),a
OVERLAY_MAPPER_JUMP:
	push	hl
	ld	a,(de)
	ld	c,a
	ld	b,0
	add	hl,bc
	ld	a,(hl)
	pop	hl
	cp	0xC3	/* Every public entry is JP target. */
	jr	nz,OVERLAY_MAPPER_BAD
	inc	de
	ld	a,(OVERLAY_MAPPER_LEFT)
	dec	a
	ld	(OVERLAY_MAPPER_LEFT),a
	jr	nz,OVERLAY_MAPPER_JUMP
	ld	de,0x0401
	call	EXTBIO
	ld	a,h
	or	l
	jr	z,OVERLAY_MAPPER_BAD
	ld	(OVERLAY_MAP_VARS),hl
	ld	(OVERLAY_INIT_DESCRIPTOR+14),hl
	xor	a
	ret
OVERLAY_MAPPER_BAD:
	or	1
	ret

/* ***** The mapper support of a bootstrap whose kernel has none *****
 *
 * A DOS 1 disk ROM - what an MSX1 has, and what some emulators give every
 * machine below the turbo R - boots this file without any of the DOS 2
 * services the installation needs.  The hardware may still be there, and with
 * 128 KiB or more the complete kernel is installed anyway: this bootstrap
 * publishes over that hardware the same interface the kernel asks its
 * bootstrap for, at the same address and with the same segments.  Nothing in
 * the kernel tells the two cases apart; in the installer only
 * OVERLAY_NATIVE does.
 *
 * The block below is that interface.  It runs in page 3, because the kernel
 * calls it with its code, bank and data segments in pages 0 to 2, and it is
 * assembled for offset 0 of a page, so that only the high byte of each
 * address of its own needs fixing once it is copied to its home. */
OVERLAY_NATIVE_BLOCK:
	jp	nb_all_seg-OVERLAY_NATIVE_BLOCK
	jp	nb_fre_seg-OVERLAY_NATIVE_BLOCK
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* RD_SEG */
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* WR_SEG */
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* CAL_SEG */
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* CALLS */
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* PUT_PH */
	jp	nb_none-OVERLAY_NATIVE_BLOCK	/* GET_PH */
	jp	nb_put_p0-OVERLAY_NATIVE_BLOCK
	jp	nb_get_p0-OVERLAY_NATIVE_BLOCK
	jp	nb_put_p1-OVERLAY_NATIVE_BLOCK
	jp	nb_get_p1-OVERLAY_NATIVE_BLOCK
	jp	nb_put_p2-OVERLAY_NATIVE_BLOCK
	jp	nb_get_p2-OVERLAY_NATIVE_BLOCK
	jp	nb_put_p3-OVERLAY_NATIVE_BLOCK
	jp	nb_get_p3-OVERLAY_NATIVE_BLOCK

/* The record of the only mapper there is, in the format the kernel's own
 * tables are copied from, followed by the record that ends the table. */
nb_vars:
	.db	0	/* Slot address of the mapper. */
	.db	0	/* Total segments. */
	.db	0	/* Free. */
	.db	0	/* The system's. */
	.db	0	/* A user's: none while the kernel is installed. */
	.ds	3
	.db	0
nb_shadow:
	.ds	4	/* The segments of pages 0 to 3. */
nb_owned:
	.ds	32	/* One bit per segment: set when it is taken. */

/* The paging of each page: the register and the image of it this block
 * answers with, because a mapper need not answer reads. */
nb_put_p0:
	ld	(nb_shadow+0-OVERLAY_NATIVE_BLOCK),a
	out	(0xFC),a
	ret
nb_put_p1:
	ld	(nb_shadow+1-OVERLAY_NATIVE_BLOCK),a
	out	(0xFD),a
	ret
nb_put_p2:
	ld	(nb_shadow+2-OVERLAY_NATIVE_BLOCK),a
	out	(0xFE),a
	ret
nb_put_p3:
	ld	(nb_shadow+3-OVERLAY_NATIVE_BLOCK),a
	out	(0xFF),a
	ret
nb_get_p0:
	ld	a,(nb_shadow+0-OVERLAY_NATIVE_BLOCK)
	ret
nb_get_p1:
	ld	a,(nb_shadow+1-OVERLAY_NATIVE_BLOCK)
	ret
nb_get_p2:
	ld	a,(nb_shadow+2-OVERLAY_NATIVE_BLOCK)
	ret
nb_get_p3:
	ld	a,(nb_shadow+3-OVERLAY_NATIVE_BLOCK)
	ret

/* Reading, writing and calling another segment, which neither the installer
 * nor the initialization of the kernel ever asks of its bootstrap: the
 * published kernel has its own for the system to use. */
nb_none:
	scf
	ret

/* Allocate a segment.  Entry: A = 0 for a user segment, 1 for one of the
 * system (this bootstrap owns them all the same way), B = slot, which can
 * only be the primary mapper.  Return: A = segment, B = 0, carry set when
 * none is free. */
nb_all_seg:
	push	hl
	push	de
nb_all_total:
	ld	a,(nb_vars+1-OVERLAY_NATIVE_BLOCK)
	ld	e,a	/* E := total segments */
	ld	d,0	/* D := candidate */
nb_all_try:
	ld	a,d
	cp	e
	jr	nc,nb_all_none
nb_all_call:
	call	nb_bit-OVERLAY_NATIVE_BLOCK
	ld	a,(hl)
	and	b
	jr	z,nb_all_take
	inc	d
	jr	nb_all_try
nb_all_take:
	ld	a,(hl)
	or	b
	ld	(hl),a
nb_all_free:
	ld	hl,nb_vars+2-OVERLAY_NATIVE_BLOCK
	dec	(hl)
	ld	a,d
	ld	b,0	/* The primary mapper is slot 0 to a caller. */
	pop	de
	pop	hl
	or	a	/* Carry clear: A is the segment. */
	ret
nb_all_none:
	pop	de
	pop	hl
	scf
	ret

/* Free a segment.  Entry: A = segment, B = slot.  Return: carry set when the
 * segment was not one this bootstrap had given out. */
nb_fre_seg:
	push	hl
	push	de
	push	af
nb_fre_total:
	ld	hl,nb_vars+1-OVERLAY_NATIVE_BLOCK
	cp	(hl)
	jr	nc,nb_fre_bad
nb_fre_call:
	call	nb_bit-OVERLAY_NATIVE_BLOCK
	ld	a,(hl)
	and	b
	jr	z,nb_fre_bad
	ld	a,(hl)
	xor	b
	ld	(hl),a
nb_fre_free:
	ld	hl,nb_vars+2-OVERLAY_NATIVE_BLOCK
	inc	(hl)
	pop	af
	pop	de
	pop	hl
	or	a
	ret
nb_fre_bad:
	pop	af
	pop	de
	pop	hl
	scf
	ret

/* The bit of segment A: HL -> its byte of the bitmap, B = its mask. */
nb_bit:
	push	de
	push	af
	srl	a
	srl	a
	srl	a
	ld	e,a
	ld	d,0
nb_bit_map:
	ld	hl,nb_owned-OVERLAY_NATIVE_BLOCK
	add	hl,de
	pop	af
	pop	de
	and	7
	inc	a
	ld	b,1
nb_bit_shift:
	dec	a
	ret	z
	rlc	b
	jr	nb_bit_shift
OVERLAY_NATIVE_BLOCK_END:
	/* One page, which is what its home has: a block past it does not
	 * assemble, because the reservation below goes backwards. */
	.ds	0x100-(OVERLAY_NATIVE_BLOCK_END-OVERLAY_NATIVE_BLOCK)

/* Where the block refers to itself, apart from its sixteen jump entries: the
 * high byte of each of these addresses is the page of its home. */
OVERLAY_NATIVE_RELOC:
	.db	nb_put_p0+2-OVERLAY_NATIVE_BLOCK
	.db	nb_put_p1+2-OVERLAY_NATIVE_BLOCK
	.db	nb_put_p2+2-OVERLAY_NATIVE_BLOCK
	.db	nb_put_p3+2-OVERLAY_NATIVE_BLOCK
	.db	nb_get_p0+2-OVERLAY_NATIVE_BLOCK
	.db	nb_get_p1+2-OVERLAY_NATIVE_BLOCK
	.db	nb_get_p2+2-OVERLAY_NATIVE_BLOCK
	.db	nb_get_p3+2-OVERLAY_NATIVE_BLOCK
	.db	nb_all_total+2-OVERLAY_NATIVE_BLOCK
	.db	nb_all_call+2-OVERLAY_NATIVE_BLOCK
	.db	nb_all_free+2-OVERLAY_NATIVE_BLOCK
	.db	nb_fre_total+2-OVERLAY_NATIVE_BLOCK
	.db	nb_fre_call+2-OVERLAY_NATIVE_BLOCK
	.db	nb_fre_free+2-OVERLAY_NATIVE_BLOCK
	.db	nb_bit_map+2-OVERLAY_NATIVE_BLOCK
	.db	0

/* The RAM of the machine when the bootstrap kernel has no mapper support:
 * if the four pages are not segments of a mapper of 128 KiB or more (an
 * MSX1 of 64 KiB, say, with a mapper in a cartridge, as the one of the SD
 * Mapper), they go to the biggest mapper in the slots, as MSX-DOS 2 does,
 * when it has 128 KiB or more.  Each page is copied, through a window, to
 * segment 7 minus the page there, and then switched, which changes nothing
 * the code sees; then, all in that mapper, each goes the same way to segment
 * 3 minus the page, as the BIOS of an MSX2 gives them and the kernel
 * expects.  Segments 4 to 7 first: the pages a disk ROM may have put in that
 * mapper already (a DOS 1 one takes the first RAM it finds for pages 0 and
 * 1) have the ones after a reset, 0 to 3; and a smaller mapper the RAM was
 * in, which takes the writes too, sees the values 3 to 0 all along, as it
 * had them.  RAMAD0-3 and SLTTBL get the new slot.
 * AF, BC, DE, HL corrupted. */
OVERLAY_MOVE_CHECK:
	ld	a,i	/* P/V := interrupts were enabled. */
	push	af
	di
	call	OVERLAY_GET_PAGE1_SLOT
	push	af
	ld	a,(RAMAD1)	/* The scan pages segments into page 1. */
	ld	h,0x40
	call	0x24
	di
	call	OVERLAY_NATIVE_SCAN
	ld	a,0xFF
	call	nz,OVERLAY_MOVE_RAM	/* A := the old slot if they moved */
	pop	bc	/* The slot page 1 had: the RAM there */
	ld	c,a	/* that moved is the new RAM. */
	ld	a,b
	cp	c
	jr	nz,OVERLAY_MOVE_CHECK_P1
	ld	a,(RAMAD1)
OVERLAY_MOVE_CHECK_P1:
	ld	h,0x40
	call	0x24
	pop	af
	ret	po
	ei
	ret

/* Find the biggest mapper but that of RAMAD2, and move the four pages to
 * it if it has 8 segments or more.  Interrupts off.  A := the old slot of
 * the RAM if they moved, else FFh. */
OVERLAY_MOVE_RAM:
	ld	a,(RAMAD2)
	ld	(OVERLAY_MOVE_OLD),a
	xor	a
	ld	(OVERLAY_MOVE_SEGS),a
	ld	b,a	/* B := primary slot */
OVERLAY_MOVE_PRIM:
	ld	hl,EXPTBL
	ld	e,b
	ld	d,0
	add	hl,de
	ld	a,(hl)
	and	0x80
	or	b
	ld	c,a	/* C := slot, subslot 0 */
OVERLAY_MOVE_SUB:
	ld	a,(OVERLAY_MOVE_OLD)
	cp	c
	jr	z,OVERLAY_MOVE_NEXT
	push	bc
	call	OVERLAY_MOVE_COUNT
	pop	bc
	ld	hl,OVERLAY_MOVE_SEGS
	cp	(hl)
	jr	c,OVERLAY_MOVE_NEXT
	jr	z,OVERLAY_MOVE_NEXT
	ld	(hl),a
	ld	a,c
	ld	(OVERLAY_MOVE_TO),a
OVERLAY_MOVE_NEXT:
	bit	7,c
	jr	z,OVERLAY_MOVE_NEXTP
	ld	a,c
	add	a,4
	ld	c,a
	and	0x0C
	jr	nz,OVERLAY_MOVE_SUB
OVERLAY_MOVE_NEXTP:
	inc	b
	ld	a,b
	cp	4
	jr	nz,OVERLAY_MOVE_PRIM
	ld	a,(OVERLAY_MOVE_OLD)	/* Page 2 as it was: its slot, and */
	ld	h,0x80	/* the segment the scan found there. */
	call	0x24
	di
	ld	a,(nb_shadow+2)
	inc	a
	jr	z,OVERLAY_MOVE_P2
	dec	a
	out	(0xFE),a
OVERLAY_MOVE_P2:
	ld	a,(OVERLAY_MOVE_SEGS)
	cp	8
	ld	a,0xFF
	ret	c	/* No mapper of 128 KiB. */

	ld	a,(OVERLAY_MOVE_TO)	/* Pages 1, 0 and 3 to segments 6, 7 */
	ld	h,0x80	/* and 4, through page 2. */
	call	0x24
	di
	ld	a,6
	ld	hl,0x4000
	call	OVERLAY_MOVE_COPY
	ld	a,7
	ld	hl,0x0000
	call	OVERLAY_MOVE_COPY
	ld	a,4
	ld	hl,0xC000
	call	OVERLAY_MOVE_COPY
	ld	a,(OVERLAY_MOVE_OLD)	/* Page 2 to segment 5, through */
	ld	h,0x80	/* page 1. */
	call	0x24
	ld	a,(OVERLAY_MOVE_TO)
	ld	h,0x40
	call	0x24
	di
	ld	a,5
	out	(0xFD),a
	ld	hl,0x8000
	ld	de,0x4000
	ld	bc,0x4000
	ldir
	ld	a,6	/* Page 1: its copy. */
	out	(0xFD),a
	ld	a,5	/* Page 2: its copy. */
	out	(0xFE),a
	ld	a,(OVERLAY_MOVE_TO)
	ld	h,0x80
	call	0x24
	di
	ld	a,4	/* Pages 3 and 0: segments 4 and 7, */
	out	(0xFF),a	/* their copies where they are in this */
	ld	a,7	/* mapper already. */
	out	(0xFC),a
	ld	a,(OVERLAY_MOVE_TO)
	ld	c,a
	and	3
	ld	b,a	/* B := its primary slot */
	rrca
	rrca
	ld	d,a
	in	a,(0xA8)	/* Page 3: no stack until it is */
	and	0x3F	/* there. */
	or	d
	out	(0xA8),a
	bit	7,c
	jr	z,OVERLAY_MOVE_P0
	ld	a,c
	and	0x0C
	rlca
	rlca
	rlca
	rlca
	ld	d,a
	ld	a,(0xFFFF)
	cpl
	and	0x3F
	or	d
	ld	(0xFFFF),a
	ld	a,c	/* Page 0: its subslot, while page 3 */
	rrca	/* reaches the register. */
	rrca
	and	3
	ld	d,a
	ld	a,(0xFFFF)
	cpl
	and	0xFC
	or	d
	ld	(0xFFFF),a
	ld	hl,SLTTBL
	ld	e,b
	ld	d,0
	add	hl,de
	ld	(hl),a
OVERLAY_MOVE_P0:
	in	a,(0xA8)
	and	0xFC
	or	b
	out	(0xA8),a
	ld	a,3	/* Now all in this mapper: each page to */
	ld	hl,0x0000	/* the segment it has by convention, 3 */
	call	OVERLAY_MOVE_COPY	/* minus the page, through page 2 */
	ld	a,2	/* (page 2 through page 1) */
	ld	hl,0x4000
	call	OVERLAY_MOVE_COPY
	xor	a
	ld	hl,0xC000
	call	OVERLAY_MOVE_COPY
	ld	a,5
	out	(0xFE),a
	ld	a,1
	out	(0xFD),a
	ld	hl,0x8000
	ld	de,0x4000
	ld	bc,0x4000
	ldir
	ld	a,3	/* and switched */
	out	(0xFC),a
	ld	a,2
	out	(0xFD),a
	ld	a,1
	out	(0xFE),a
	xor	a
	out	(0xFF),a
	ld	a,(OVERLAY_MOVE_TO)
	ld	c,a
	ld	hl,RAMAD0
	ld	(hl),c
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),c
	inc	hl
	ld	(hl),c
	ld	a,(OVERLAY_MOVE_OLD)
	ret

/* Page HL to segment A of the mapper in page 2 (16 KiB but the last byte,
 * the secondary slot register in page 3) */
OVERLAY_MOVE_COPY:
	out	(0xFE),a
	ld	de,0x8000
	ld	bc,0x3FFF
	ldir
	ret

/* A := the segments of the mapper in slot C: 0 with no RAM in its page 2, 1
 * for RAM that is no mapper.  The first byte of each is lost, but in the
 * pages the code sees. */
OVERLAY_MOVE_COUNT:
	ld	a,(0x0000)	/* (the first byte of pages 0, 1 and 3, */
	ld	d,a	/* which may be segments of it) */
	ld	a,(0x4000)
	ld	e,a
	ld	a,(0xC000)
	push	de
	push	af
	ld	a,c
	ld	h,0x80
	call	0x24
	di
	ld	hl,0x8000
	ld	b,0
OVERLAY_MOVE_FILL:
	ld	a,b
	out	(0xFE),a
	ld	(hl),0xAA
	inc	b
	jr	nz,OVERLAY_MOVE_FILL
OVERLAY_MOVE_TALLY:
	ld	a,b
	out	(0xFE),a
	ld	a,(hl)
	cp	0xAA
	jr	nz,OVERLAY_MOVE_TALLIED
	ld	(hl),0x55
	ld	a,(hl)
	cp	0x55
	jr	nz,OVERLAY_MOVE_TALLIED
	inc	b
	jr	nz,OVERLAY_MOVE_TALLY
	dec	b
OVERLAY_MOVE_TALLIED:
	pop	af
	ld	(0xC000),a
	pop	de
	ld	a,e
	ld	(0x4000),a
	ld	a,d
	ld	(0x0000),a
	ld	a,b
	ret

/* Scan the mapper and put the block in page 3.  Interrupts stay disabled
 * while segments are paged in and out.  Return Z on success. */
OVERLAY_NATIVE_MAPPER:
	ld	a,i	/* P/V := interrupts were enabled. */
	push	af
	di
	call	OVERLAY_GET_PAGE1_SLOT
	push	af
	ld	a,(RAMAD1)	/* The scan pages segments into page 1, */
	ld	h,0x40	/* which must show the RAM whatever the */
	call	0x24	/* bootstrap left there. */
	di
	call	OVERLAY_NATIVE_SCAN
	jr	nz,OVERLAY_NATIVE_MAPPER_END
	call	OVERLAY_NATIVE_INSTALL
OVERLAY_NATIVE_MAPPER_END:
	ld	c,a
	pop	af	/* The slot page 1 had. */
	push	bc
	ld	h,0x40
	call	0x24
	pop	bc
	pop	af
	jp	po,OVERLAY_NATIVE_MAPPER_DI
	ei
OVERLAY_NATIVE_MAPPER_DI:
	ld	a,c
	or	a
	ret

/* Count the segments of the mapper the machine booted on and find the four it
 * has in pages 0 to 3.  The mapper registers are never read, because a mapper
 * need not answer reads; writing and reading the memory itself also proves
 * that the four pages are segments of the one mapper, which is what the
 * kernel is installed in.  Only the first three bytes of each page are used,
 * saved and restored: the first, which the count writes in every segment, and
 * the mark of the page in the other two, which the count never touches, so
 * that the pass that pages every segment into page 1 recognizes them.  Page 2
 * is the window of the count and page 1 that of the marks: a page that was
 * paged out keeps nothing the rest of the boot needs, because the command
 * interpreter is loaded over the whole TPA afterwards either way.
 * Return Z, with the result in the record of the block. */
OVERLAY_NATIVE_SCAN:
	xor	a
	ld	(OVERLAY_NATIVE_DUP),a
	ld	hl,nb_vars
	ld	de,nb_vars+1
	ld	bc,nb_owned+32-nb_vars-1
	ld	(hl),0
	ldir
	ld	hl,nb_shadow
	ld	b,4
OVERLAY_NATIVE_NOSEG:
	ld	(hl),0xFF	/* No segment of any page found yet. */
	inc	hl
	djnz	OVERLAY_NATIVE_NOSEG

	ld	hl,0
	ld	de,OVERLAY_NATIVE_FIRST
	ld	b,4
OVERLAY_NATIVE_MARK:
	ld	a,(hl)	/* The three bytes of this page, */
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	ld	(de),a
	inc	de
	ld	(hl),0x5A	/* and its mark in two of them. */
	dec	hl
	ld	a,0xA4
	sub	b
	ld	(hl),a
	dec	hl
	ld	a,h
	add	a,0x40
	ld	h,a
	djnz	OVERLAY_NATIVE_MARK

	ld	hl,0x8000
	ld	b,0
OVERLAY_NATIVE_FILL:
	ld	a,b	/* AAh in the first byte of every */
	out	(0xFE),a	/* segment, aliases included. */
	ld	(hl),0xAA
	inc	b
	jr	nz,OVERLAY_NATIVE_FILL
OVERLAY_NATIVE_COUNT:
	ld	a,b
	out	(0xFE),a
	ld	a,(hl)
	cp	0xAA	/* A segment that aliases one already */
	jr	nz,OVERLAY_NATIVE_TOTAL	/* seen has lost the AAh, and one */
	ld	a,0x55	/* that is not memory cannot keep the */
	ld	(hl),a	/* 55h: the mapper ends either way. */
	cp	(hl)
	jr	nz,OVERLAY_NATIVE_TOTAL
	inc	b
	jr	nz,OVERLAY_NATIVE_COUNT
	dec	b	/* 255 segments at most. */
OVERLAY_NATIVE_TOTAL:
	ld	a,b
	ld	(nb_vars+1),a

	ld	c,b	/* C := total segments */
	ld	b,0	/* B := candidate */
	ld	a,c
	or	a
	jr	z,OVERLAY_NATIVE_FIND_END
OVERLAY_NATIVE_FIND:
	ld	a,b
	out	(0xFD),a
	ld	a,(0x4002)
	cp	0x5A	/* Both bytes of the mark: a segment */
	jr	nz,OVERLAY_NATIVE_FIND_NEXT	/* that is in no page keeps */
	ld	a,(0x4001)	/* whatever it had. */
	sub	0xA0
	jr	c,OVERLAY_NATIVE_FIND_NEXT
	cp	4
	jr	nc,OVERLAY_NATIVE_FIND_NEXT
	ld	e,a
	ld	d,0
	ld	hl,nb_shadow
	add	hl,de
	ld	a,(hl)
	inc	a	/* FFh: no segment of that page yet; */
	jr	nz,OVERLAY_NATIVE_FIND_DUP	/* two cannot share one. */
	ld	(hl),b
OVERLAY_NATIVE_FIND_NEXT:
	inc	b
	ld	a,b
	cp	c
	jr	c,OVERLAY_NATIVE_FIND
OVERLAY_NATIVE_FIND_END:
	ld	a,(nb_shadow+2)
	inc	a	/* The two pages that were paged out */
	jr	z,OVERLAY_NATIVE_BACK_P1	/* go back, now that their */
	dec	a	/* segments are known. */
	out	(0xFE),a
OVERLAY_NATIVE_BACK_P1:
	ld	a,(nb_shadow+1)
	inc	a
	jr	z,OVERLAY_NATIVE_BACK
	dec	a
	out	(0xFD),a
OVERLAY_NATIVE_BACK:
	ld	hl,0
	ld	de,OVERLAY_NATIVE_FIRST
	ld	b,4
OVERLAY_NATIVE_UNMARK:
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	hl
	inc	de
	ld	a,(de)
	ld	(hl),a
	inc	de
	dec	hl
	dec	hl
	ld	a,h
	add	a,0x40
	ld	h,a
	djnz	OVERLAY_NATIVE_UNMARK

	ld	a,(OVERLAY_NATIVE_DUP)
	or	a
	jr	nz,OVERLAY_NATIVE_SCAN_BAD
	ld	a,(nb_vars+1)
	cp	8	/* 128 KiB: the least a machine can */
	jr	c,OVERLAY_NATIVE_SCAN_BAD	/* hold the kernel in. */
	ld	hl,nb_shadow
	ld	b,4
OVERLAY_NATIVE_COMPLETE:
	ld	a,(hl)
	inc	a	/* Every page must be a segment of */
	jr	z,OVERLAY_NATIVE_SCAN_BAD	/* this mapper. */
	inc	hl
	djnz	OVERLAY_NATIVE_COMPLETE

	ld	a,(RAMAD1)	/* The slot of the RAM the banks go in. */
	ld	(nb_vars),a
	ld	a,(nb_vars+1)
	sub	4	/* The basic 64k is the system's from */
	ld	(nb_vars+2),a	/* the start, and nothing */
	ld	a,4	/* else is taken yet. */
	ld	(nb_vars+3),a
	ld	hl,nb_shadow
	ld	b,4
OVERLAY_NATIVE_OWN:
	ld	a,(hl)
	push	hl
	call	OVERLAY_NATIVE_SET
	pop	hl
	inc	hl
	djnz	OVERLAY_NATIVE_OWN
	xor	a
	ret
OVERLAY_NATIVE_FIND_DUP:
	ld	a,1
	ld	(OVERLAY_NATIVE_DUP),a
	jr	OVERLAY_NATIVE_FIND_NEXT
OVERLAY_NATIVE_SCAN_BAD:
	or	1
	ret

/* Mark segment A as taken in the bitmap of the block, which the block itself
 * cannot be asked to do before its own addresses are fixed. */
OVERLAY_NATIVE_SET:
	push	bc
	push	de
	push	af
	srl	a
	srl	a
	srl	a
	ld	e,a
	ld	d,0
	ld	hl,nb_owned
	add	hl,de
	pop	af
	and	7
	inc	a
	ld	b,1
OVERLAY_NATIVE_SET_SHIFT:
	dec	a
	jr	z,OVERLAY_NATIVE_SET_BIT
	rlc	b
	jr	OVERLAY_NATIVE_SET_SHIFT
OVERLAY_NATIVE_SET_BIT:
	ld	a,(hl)
	or	b
	ld	(hl),a
	pop	de
	pop	bc
	ret

/* Copy the block to its home and make it the mapper interface of the
 * installation.  Its home is the page below the area reserved for the
 * kernel's page-3 part: free TPA while the system file installs the kernel,
 * and the page the BDOS jump block takes once it is published, by when
 * nothing calls this code any more.  Return Z on success. */
OVERLAY_NATIVE_INSTALL:
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	ld	a,l
	or	a	/* The area starts a page and the block */
	jr	nz,OVERLAY_NATIVE_HOME_BAD	/* takes the one below it, */
	ld	a,h
	dec	a
	cp	0xC0	/* which must be in page 3 whatever */
	jr	c,OVERLAY_NATIVE_HOME_BAD	/* memory the machine has. */
	ld	h,a
	ld	(OVERLAY_NATIVE_HOME),hl
	ex	de,hl
	ld	hl,OVERLAY_NATIVE_BLOCK
	ld	bc,OVERLAY_NATIVE_BLOCK_END-OVERLAY_NATIVE_BLOCK
	ldir
	ld	hl,(OVERLAY_NATIVE_HOME)
	ld	a,h
	inc	hl
	inc	hl
	ld	b,16
OVERLAY_NATIVE_FIX_JUMP:
	ld	(hl),a	/* The sixteen entries of the table, */
	inc	hl
	inc	hl
	inc	hl
	djnz	OVERLAY_NATIVE_FIX_JUMP
	ld	hl,OVERLAY_NATIVE_RELOC
OVERLAY_NATIVE_FIX:
	ld	e,(hl)	/* then the addresses it lists. */
	inc	hl
	ld	a,e
	or	a
	jr	z,OVERLAY_NATIVE_FIXED
	push	hl
	ld	hl,(OVERLAY_NATIVE_HOME)
	ld	d,0
	add	hl,de
	ld	a,(OVERLAY_NATIVE_HOME+1)
	ld	(hl),a
	pop	hl
	jr	OVERLAY_NATIVE_FIX
OVERLAY_NATIVE_FIXED:
	ld	hl,(OVERLAY_NATIVE_HOME)
	ld	(OVERLAY_MAP_JUMPS),hl
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_MAP_JUMPS),hl
	ld	de,nb_vars-OVERLAY_NATIVE_BLOCK
	add	hl,de
	ld	(OVERLAY_MAP_VARS),hl
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_MAP_VARS),hl
	xor	a
	ret
OVERLAY_NATIVE_HOME_BAD:
	or	1
	ret

/* Give the kernel the interface at the address its own code calls during the
 * initialization.  With a DOS 2 kernel in the bootstrap that address already
 * holds its mapper support and nothing is done; with a DOS 1 one it holds
 * private variables of its own, which go back in place if the transaction is
 * rolled back.  Publishing the kernel writes its own mapper support there,
 * which the ranges of the publication record cover. */
OVERLAY_NATIVE_VECT:
	ld	a,(OVERLAY_NATIVE)
	or	a
	ret	z
	ld	hl,MAP_VECT
	ld	de,OVERLAY_NATIVE_SAVE
	ld	bc,48
	ldir
	ld	hl,(OVERLAY_NATIVE_HOME)
	ld	de,MAP_VECT
	ld	bc,48
	ldir
	ret

OVERLAY_NATIVE_UNVECT:
	ld	a,(OVERLAY_NATIVE)
	or	a
	ret	z
	ld	hl,OVERLAY_NATIVE_SAVE
	ld	de,MAP_VECT
	ld	bc,48
	ldir
	ret

/* Reserve the complete eager layout transactionally: seven source banks plus
 * the page-0 executable segment and the page-2 data/work segment.  Load each
 * canonical bank directly at 8000h while its final segment is mapped there. */
OVERLAY_INSTALL_SEGMENTS:
	xor	a
	ld	(OVERLAY_SEG_COUNT),a
OVERLAY_ALLOC_LOOP:
	ld	a,1	/* System segment, from any mapper. */
	ld	b,0
	ld	e,0	/* ALL_SEG. */
	call	OVERLAY_MAP_CALL
	jr	c,OVERLAY_ALLOC_END
	ld	c,a
	ld	a,(OVERLAY_SEG_COUNT)
	ld	l,a
	ld	h,0
	ld	de,OVERLAY_ALLOC
	add	hl,de
	ld	(hl),c
	ld	de,9
	add	hl,de
	ld	(hl),b	/* Its slot. */
	ld	a,(OVERLAY_SEG_COUNT)
	inc	a
	ld	(OVERLAY_SEG_COUNT),a
	cp	9
	jr	nz,OVERLAY_ALLOC_LOOP
OVERLAY_ALLOC_END:
	ld	a,(OVERLAY_NX_BOOT)	/* From a drive of a Nextor ROM every */
	or	a	/* bank has to fit: they are not read later. */
	jr	z,OVERLAY_ALLOC_LAYOUT
	ld	a,(OVERLAY_SEG_COUNT)
	cp	9
	jp	nz,OVERLAY_SEG_FAIL
OVERLAY_ALLOC_LAYOUT:
	call	OVERLAY_LAYOUT
	jp	nz,OVERLAY_SEG_FAIL
	ld	e,0x27	/* Save current page-2 segment. */
	call	OVERLAY_MAP_CALL
	ld	(OVERLAY_OLD_P2),a
	ld	de,0x8000
	call	OVERLAY_SETDTA
	xor	a
	ld	(OVERLAY_LOAD_BANK),a
OVERLAY_LOAD_LOOP:
	ld	a,(OVERLAY_LOAD_BANK)
	ld	l,a
	ld	h,0
	ld	de,OVERLAY_SEGMENTS
	add	hl,de
	ld	a,(hl)
	bit	7,a	/* Not resident: read when selected. */
	jr	nz,OVERLAY_LOAD_NEXT
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	a,(OVERLAY_LOAD_BANK)
	add	a,a
	add	a,a
	add	a,a
	add	a,a
	add	a,a	/* bank * 32 sectors */
	ld	e,a
	ld	d,0
	ld	b,32
	call	IO_READ_BLOCKS
	or	a
	jp	nz,OVERLAY_LOAD_FAIL
	/* Replace CHGBNK only in this RAM copy (BFD0h maps bank address 7FD0h). */
	ld	hl,0xBFD0
	ld	(hl),0xC3
	inc	hl
	ld	de,(OVERLAY_RAM_CHGBNK)
	ld	(hl),e
	inc	hl
	ld	(hl),d
OVERLAY_LOAD_NEXT:
	ld	a,(OVERLAY_LOAD_BANK)
	inc	a
	ld	(OVERLAY_LOAD_BANK),a
	cp	7
	jr	nz,OVERLAY_LOAD_LOOP
	call	OVERLAY_MATERIALIZE_BANK2
	jp	nz,OVERLAY_LOAD_FAIL
	ld	a,(OVERLAY_INIT_DESCRIPTOR+6)
	or	4	/* CODE_SEG contains executable bank-2 code. */
	ld	(OVERLAY_INIT_DESCRIPTOR+6),a
	call	OVERLAY_PERSIST_SOURCE
	call	OVERLAY_SELFTEST	/* Before the kernel is asked to accept it. */
	jp	nz,OVERLAY_LOAD_FAIL
	call	OVERLAY_NX_ORDER	/* The kernel sees the drives in its */
	call	OVERLAY_STAGE	/* order; the bootstrap, in its own. */
	push	af
	call	OVERLAY_NX_SWAP
	pop	af
	ei
	jp	nz,OVERLAY_LOAD_FAIL
	ld	a,(OVERLAY_OLD_P2)
	ld	e,0x24
	call	OVERLAY_MAP_CALL
	/* Commit the allocation transaction: all nine segment identifiers already
	 * reside above the transient overlay.  From here only a later kernel
	 * activation phase may release them. */
	xor	a
	ld	(OVERLAY_SEG_COUNT),a
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_PUBLISH
	add	hl,de
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_PUBLISH)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_STATUS
	add	hl,de
	ld	(hl),KIS_STATUS_READY
#ifdef TEST_DRIVER
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_SELFTEST
	add	hl,de
	ld	a,(hl)
	and	KST_READ|KST_ERROR
	cp	KST_READ|KST_ERROR
	ld	a,'E'
	jr	nz,OVERLAY_TEST_DRIVER_PRINT
	ld	a,'D'
OVERLAY_TEST_DRIVER_PRINT:
	out	(0x91),a
	ld	a,10
	out	(0x91),a
#endif
	xor	a
	ret
/* The kernel builds its state and it is checked.  Z if it is right */
OVERLAY_STAGE:
	call	OVERLAY_COMMON_PREFLIGHT
	jp	c,OVERLAY_STATE_BAD
	call	OVERLAY_VERIFY_DATA
	ret	nz
	call	OVERLAY_VERIFY_STATE
	ret	nz
	call	OVERLAY_VERIFY_RESIDENT
	ret	nz
	jp	OVERLAY_VERIFY_PUBLISH
OVERLAY_LOAD_FAIL:
	ld	a,(OVERLAY_OLD_P2)
	ld	e,0x24
	call	OVERLAY_MAP_CALL
OVERLAY_SEG_FAIL:
	call	OVERLAY_RELEASE_SEGMENTS
	or	1
	ret

/* Check, through the public mapper, what COMMON_INIT reported: the descriptor
 * flag and the RAM chain head of the private DATA_SEG work area.  Return Z on
 * success; page 2 is left with DATA_SEG and restored by the caller. */
OVERLAY_VERIFY_DATA:
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_FLAGS)
	and	0xF8	/* Work area, block source, tables, state, hooks. */
	cp	0xF8
	jp	nz,OVERLAY_DATA_BAD
	ld	hl,(OVERLAY_MAP_RECORDS)
	ld	a,(hl)	/* Slot of the primary mapper. */
	or	a
	jp	z,OVERLAY_DATA_BAD
	inc	hl
	ld	a,(hl)	/* Total segments. */
	inc	hl
	sub	(hl)	/* Minus the ones still free. */
	inc	hl
	cp	(hl)	/* Is what the record calls the system's. */
	jp	nz,OVERLAY_DATA_BAD
	push	hl
	ld	b,a
	call	OVERLAY_COUNT_KERNEL	/* The base 64k and the kernel's. */
	cp	b
	pop	hl
	jp	nz,OVERLAY_DATA_BAD
	inc	hl
	ld	a,(hl)	/* No user segment exists before publication. */
	or	a
	jp	nz,OVERLAY_DATA_BAD
	ld	bc,4
	add	hl,bc
	ld	b,IO_MAP_RECORDS	/* The other mappers' records, then */
OVERLAY_VERIFY_NULL:	/* the null one that ends the table, */
	ld	a,(hl)	/* inside the room reserved for them. */
	or	a
	jr	z,OVERLAY_VERIFY_NULL_END
	ld	de,8
	add	hl,de
	djnz	OVERLAY_VERIFY_NULL
	jp	OVERLAY_DATA_BAD
OVERLAY_VERIFY_NULL_END:
	ld	a,(OVERLAY_SEGMENTS+8)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	hl,(OVERLAY_MAP_RECORDS)
	ld	a,(hl)
	and	15	/* The slot indexes MAP_TBL. */
	add	a,a
	add	a,a
	ld	c,a
	ld	b,0
	ld	hl,MAP_TBL
	add	hl,bc
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	push	hl
	ld	hl,(OVERLAY_MAP_RECORDS)
	inc	hl	/* MAP_TBL points first at the segment counts. */
	or	a
	sbc	hl,de
	pop	hl
	jp	nz,OVERLAY_DATA_BAD
	ld	e,(hl)	/* And then at the segment list. */
	inc	hl
	ld	d,(hl)
	ld	hl,OVERLAY_SEGMENTS
	ld	b,9
OVERLAY_VERIFY_OWNED:
	ld	a,(hl)
	and	0x7F	/* (a window is the segment too) */
	push	hl
	ld	l,a
	ld	h,0
	add	hl,de
	ld	a,(hl)
	inc	a	/* FFh: the segment belongs to the system. */
	pop	hl
	jp	nz,OVERLAY_DATA_BAD
	inc	hl
	djnz	OVERLAY_VERIFY_OWNED
	ld	hl,(OVERLAY_MAP_RECORDS)
	inc	hl
	ld	e,(hl)	/* The segment list came first out of the RAM */
	ld	d,0	/* chain; the state COMMON_INIT builds after */
	ld	hl,VAR_BOT	/* it comes out of it too. */
	or	a
	sbc	hl,de
	ex	de,hl
	ld	hl,(RAM_PTR)
	or	a
	sbc	hl,de
	jr	z,OVERLAY_DATA_CHAIN
	jp	nc,OVERLAY_DATA_BAD
OVERLAY_DATA_CHAIN:
	ld	a,(VAR_TOP-1)	/* Last byte of the zeroed region. */
	ld	hl,0x8000	/* First byte of the zeroed region. */
	or	(hl)
	ret
OVERLAY_DATA_BAD:
	or	1
	ret

/* Check what COMMON_INIT built for publication, with DATA_SEG still in page 2:
 * the buffers and internal variables of the data segment, and the staged
 * image of the kernel's page-3 part - fixed variables, TPA segments, stacks
 * and the jumps into its code - for the area this image reserved.  Page 3
 * itself must still be the bootstrap's.  Return Z on success. */
OVERLAY_VERIFY_STATE:
	ld	a,(B_COUNT)
	cp	DEFAULT_SECTOR_BUFFERS
	jp	nz,OVERLAY_STATE_BAD
	ld	b,a
	ld	hl,(B_CHAIN)
OVERLAY_VERIFY_BUFFER:
	bit	7,h	/* Every buffer is in the data segment. */
	jp	z,OVERLAY_STATE_BAD
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	djnz	OVERLAY_VERIFY_BUFFER
	ld	a,h	/* And the chain ends there. */
	or	l
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(UC_TAB+97)	/* 'a' */
	cp	65	/* 'A' */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(BUF_UNIT)
	inc	a	/* FFh: nothing in the CP/M buffer. */
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(CUR_LINE)
	ld	de,CIRC_BUFF
	or	a
	sbc	hl,de
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(CIRC_BUFF)
	cp	CR
	jp	nz,OVERLAY_STATE_BAD

	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	bit	7,h	/* The image is in the data segment, */
	jp	z,OVERLAY_STATE_BAD
	ld	de,(RAM_PTR)	/* inside its RAM chain. */
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	ix,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	a,(ix+JUMPBASE-DATABASE)
	cp	0xC3	/* The first jump of the table */
	jp	nz,OVERLAY_STATE_BAD
	push	iy	/* The rest is beyond the reach of IX. */
	push	ix
	ld	de,0x100
	add	ix,de
	push	ix
	pop	iy
	pop	ix
	call	OVERLAY_VERIFY_IMAGE
	pop	iy
	ret	nz
	push	iy
	call	OVERLAY_VERIFY_UNITS
	pop	iy
	ret	nz
	call	OVERLAY_VERIFY_HOOKS
	ret	nz
	jp	OVERLAY_VERIFY_KINIT

/* The fields of the staged image, with IY 100h bytes into it and IX at its
 * start.  Return Z when they hold what the kernel must publish. */
OVERLAY_VERIFY_IMAGE:
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	ld	de,IRQS_SZ
	add	hl,de
	ld	e,(iy+IRQ_STACK-DATABASE-0x100)
	ld	d,(iy+IRQ_STACK-DATABASE-0x100+1)
	or	a
	sbc	hl,de
	jp	nz,OVERLAY_STATE_BAD
	ex	de,hl
	ld	de,BDS_SZ
	add	hl,de
	ld	e,(iy+BDOS_STACK-DATABASE-0x100)
	ld	d,(iy+BDOS_STACK-DATABASE-0x100+1)
	or	a
	sbc	hl,de
	jp	nz,OVERLAY_STATE_BAD
	ld	l,(ix+JUMPBASE-DATABASE+1)	/* leads into the code, after */
	ld	h,(ix+JUMPBASE-DATABASE+2)	/* both stacks and inside the */
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)	/* area. */
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	de,IRQS_SZ+BDS_SZ
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	de,IO_P3_CAPACITY-IRQS_SZ-BDS_SZ
	sbc	hl,de
	jp	nc,OVERLAY_STATE_BAD
	ld	l,(iy+BUF_1-DATABASE-0x100)	/* The BDOS_GO buffers come after */
	ld	h,(iy+BUF_1-DATABASE-0x100+1)	/* the code, one after the other, */
	ld	e,(ix+JUMPBASE-DATABASE+1)	/* and end inside the area. */
	ld	d,(ix+JUMPBASE-DATABASE+2)
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	add	hl,de
	ld	de,LEN_1
	ld	b,BUF_2-DATABASE-0x100
	call	OVERLAY_VERIFY_NEXT
	jp	nz,OVERLAY_STATE_BAD
	ld	de,LEN_2
	ld	b,BUF_3-DATABASE-0x100
	call	OVERLAY_VERIFY_NEXT
	jp	nz,OVERLAY_STATE_BAD
	ld	de,LEN_3
	ld	b,ERR_BUF-DATABASE-0x100
	call	OVERLAY_VERIFY_NEXT
	jp	nz,OVERLAY_STATE_BAD
	ld	de,64
	add	hl,de
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	or	a
	sbc	hl,de
	ld	de,IO_P3_CAPACITY+1
	sbc	hl,de
	jp	nc,OVERLAY_STATE_BAD
	ld	a,(ix+PRTBUF-DATABASE)	/* The fixed data of the start-up: */
	cp	0xCD	/* PRTBUF, $AUXIN, the page-1 BDOS */
	jp	nz,OVERLAY_STATE_BAD	/* entry and the version. */
	ld	a,(iy+AUXBODY-DATABASE-0x100)
	cp	0x3E
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+D_BDOS-DATABASE-0x100+1)
	and	0xC0
	cp	0x40
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+MSXDOS_VER-DATABASE-0x100)
	cp	16*MAIN_MSXDOS_VERSION+SEC_MSXDOS_VERSION_HIGH
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+P0_TPA-DATABASE-0x100)	/* The TPA is the basic 64k */
	ld	hl,OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS	/* the */
	cp	(hl)	/* bootstrap reported. */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+P3_TPA-DATABASE-0x100)
	ld	hl,OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS+3
	cp	(hl)
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+DATA_SEG-DATABASE-0x100)
	ld	hl,OVERLAY_SEGMENTS+8
	cp	(hl)
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+CODE_SEG-DATABASE-0x100)
	dec	hl
	cp	(hl)
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+ST_COUNT-DATABASE-0x100)
	dec	a
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(iy+TIM_RATE-DATABASE-0x100)
	or	a
	jp	z,OVERLAY_STATE_BAD
	ld	a,(DATA_SEG)	/* Page 3 is still the bootstrap's. */
	cp	(iy+DATA_SEG-DATABASE-0x100)
	jp	z,OVERLAY_STATE_BAD
	ld	de,DATASIZE-0x100	/* Both stacks start out zeroed. */
	add	iy,de
	ld	bc,IRQS_SZ+BDS_SZ
OVERLAY_VERIFY_STACKS:
	ld	a,(iy+0)
	or	a
	jp	nz,OVERLAY_STATE_BAD
	inc	iy
	dec	bc
	ld	a,b
	or	c
	jr	nz,OVERLAY_VERIFY_STACKS
	ret
OVERLAY_STATE_BAD:
	or	1
	ret

/* The drives of the data segment: the RAM disk unit, through the kernel slot
 * and the DPB of the staged area; a unit for every drive of DRVTBL, with its
 * slot, its relative number and its DPB from D_DPBLIST; ASG_TAB assigning every
 * drive to itself; and the five character devices.  Return Z on success. */
OVERLAY_VERIFY_UNITS:
	ld	ix,(RM_UD)
	ld	a,(RAMAD1)
	or	KERNEL_SLOT_TAG
	cp	(ix+UD_SLOT)
	jp	nz,OVERLAY_STATE_BAD
	bit	UF_RDD,(ix+UD_DFLAGS)
	jp	z,OVERLAY_STATE_BAD
	ld	a,(ix+UD_PHYSICAL_UNIT)
	or	a
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	de,RM_DPB-DATABASE
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)	/* Where the RAM disk DPB runs, */
	ld	a,(ix+UD_DPB_ADDRESS)
	cp	e
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+UD_DPB_ADDRESS+1)
	cp	d
	jp	nz,OVERLAY_STATE_BAD
	ex	de,hl
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	de,IO_P3_CAPACITY-21
	sbc	hl,de	/* inside the area, */
	jp	nc,OVERLAY_STATE_BAD
	add	hl,de
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	add	hl,de
	ld	de,DATASIZE
	add	hl,de
	ld	a,(hl)	/* with the drive number of the */
	inc	a	/* RAM disk in its image. */
	jp	nz,OVERLAY_STATE_BAD

	ld	hl,DRVTBL
	ld	de,D_DPBLIST
	ld	ix,UNIT_TAB+2	/* The entry of unit 1. */
	ld	b,4
OVERLAY_VERIFY_DRIVER:
	ld	a,(hl)	/* Drives of this driver */
	inc	hl
	ld	c,(hl)	/* and its slot. */
	inc	hl
	or	a
	jr	z,OVERLAY_VERIFY_DRIVER_NEXT
	push	hl
	push	bc
	ld	b,a
	xor	a
	ld	(OVERLAY_RELATIVE),a
OVERLAY_VERIFY_UNIT:
	ld	l,(ix+0)
	ld	h,(ix+1)
	bit	7,h	/* The unit descriptor is in page 2, */
	jr	z,OVERLAY_VERIFY_UNIT_BAD
	push	hl
	pop	iy
	ld	a,c
	cp	(iy+UD_SLOT)	/* with the slot of the driver, */
	jr	nz,OVERLAY_VERIFY_UNIT_BAD
	ld	a,(OVERLAY_RELATIVE)
	cp	(iy+UD_RELATIVE_UNIT_NUMBER)	/* the number in it */
	jr	nz,OVERLAY_VERIFY_UNIT_BAD
	inc	a
	ld	(OVERLAY_RELATIVE),a
	ld	a,(de)	/* and the DPB of the drive. */
	cp	(iy+UD_DPB_ADDRESS)
	jr	nz,OVERLAY_VERIFY_UNIT_BAD
	inc	de
	ld	a,(de)
	cp	(iy+UD_DPB_ADDRESS+1)
	jr	nz,OVERLAY_VERIFY_UNIT_BAD
	inc	de
	inc	ix
	inc	ix
	djnz	OVERLAY_VERIFY_UNIT
	pop	bc
	pop	hl
OVERLAY_VERIFY_DRIVER_NEXT:
	djnz	OVERLAY_VERIFY_DRIVER

	ld	hl,ASG_TAB
	xor	a
OVERLAY_VERIFY_ASSIGN:
	cp	(hl)
	jp	nz,OVERLAY_STATE_BAD
	inc	hl
	inc	a
	cp	MAX_UNITS+1
	jr	nz,OVERLAY_VERIFY_ASSIGN

	ld	hl,(DEV_CHAIN)	/* AUX is the last one linked. */
	ld	de,DD_DEVICE_NAME+2
	add	hl,de
	ld	a,(hl)
	cp	65	/* 'A' */
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(DEV_CHAIN)
	ld	b,5
OVERLAY_VERIFY_DEVICE:
	bit	7,h
	jp	z,OVERLAY_STATE_BAD
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	djnz	OVERLAY_VERIFY_DEVICE
	ld	a,h	/* Five, and no more. */
	or	l
	ret
OVERLAY_VERIFY_UNIT_BAD:
	pop	bc
	pop	hl
	jp	OVERLAY_STATE_BAD

/* The hooks: the record holds the timer interrupt and extended BIOS hooks as
 * they still are and the far calls to the kernel banks that replace them, and
 * the code the abort and disk error vectors of the image lead to; the image
 * has the hook area of DOS reset.  Return Z on success. */
OVERLAY_VERIFY_HOOKS:
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_HOOKS)
	bit	7,h	/* In the data segment, */
	jp	z,OVERLAY_STATE_BAD
	ld	de,(RAM_PTR)	/* inside its RAM chain. */
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	ix,(OVERLAY_INIT_DESCRIPTOR+KID_HOOKS)
	ld	hl,H_TIMI
	ld	de,KHR_TIMI_OLD
	call	OVERLAY_VERIFY_HOOK
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,EXTBIO
	ld	de,KHR_BEXT_OLD
	call	OVERLAY_VERIFY_HOOK
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KHR_KABJ)
	cp	0xCD	/* CALL CHGBNK_KEEP_AF */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KHR_KABJ+3)
	cp	0xC3	/* JP KABR */
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	de,KDSK_VECT-DATABASE
	add	hl,de
	ld	a,(hl)
	cp	KDERJ_CODE&0xFF
	jp	nz,OVERLAY_STATE_BAD
	inc	hl
	ld	a,(hl)
	cp	KDERJ_CODE>>8
	jp	nz,OVERLAY_STATE_BAD
	inc	hl
	ld	a,(hl)
	cp	KABJ_CODE&0xFF
	jp	nz,OVERLAY_STATE_BAD
	inc	hl
	ld	a,(hl)
	cp	KABJ_CODE>>8
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	de,HOOKBEG-DATABASE
	add	hl,de
	ld	b,HOOKLEN
OVERLAY_VERIFY_HOOKBEG:
	ld	a,(hl)
	cp	0xC9
	ret	nz
	inc	hl
	djnz	OVERLAY_VERIFY_HOOKBEG
	ret

/* The publication record: it describes exactly the staged image, area and
 * hooks already checked, its ranges are inside the fixed data area and in
 * order, the image points MAP_TAB at the records this image reserved, and the
 * KBDOS gate - 0005h and F37Dh - is still what the bootstrap had.  Page 2 is
 * left with DATA_SEG.  Return Z on success. */
OVERLAY_VERIFY_PUBLISH:
	ld	a,(OVERLAY_SEGMENTS+8)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_FLAGS2)
	and	2
	jp	z,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_PUBLISH)
	bit	7,h
	jp	z,OVERLAY_STATE_BAD
	ld	de,(RAM_PTR)
	or	a
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD
	ld	ix,(OVERLAY_INIT_DESCRIPTOR+KID_PUBLISH)
	ld	a,(ix+KPR_MAGIC)
	cp	75	/* 'K' */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KPR_MAGIC+1)
	cp	80	/* 'P' */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KPR_MAGIC+2)
	cp	85	/* 'U' */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KPR_MAGIC+3)
	cp	66	/* 'B' */
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KPR_VERSION)
	cp	KPR_VERSION_1
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	b,KPR_IMAGE
	call	OVERLAY_VERIFY_FIELD
	jp	nz,OVERLAY_STATE_BAD
	ld	de,DATASIZE
	add	hl,de
	ld	b,KPR_AREA_IMAGE
	call	OVERLAY_VERIFY_FIELD
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	ld	b,KPR_AREA
	call	OVERLAY_VERIFY_FIELD
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_HOOKS)
	ld	b,KPR_HOOKS
	call	OVERLAY_VERIFY_FIELD
	jp	nz,OVERLAY_STATE_BAD
	ld	l,(ix+KPR_AREA_LEN)	/* The area fits what was reserved */
	ld	h,(ix+KPR_AREA_LEN+1)	/* and holds at least the stacks. */
	ld	de,IO_P3_CAPACITY+1
	or	a
	sbc	hl,de
	jp	nc,OVERLAY_STATE_BAD
	add	hl,de
	ld	de,IRQS_SZ+BDS_SZ
	sbc	hl,de
	jp	c,OVERLAY_STATE_BAD

	ld	l,(ix+KPR_RANGES)
	ld	h,(ix+KPR_RANGES+1)
	ld	de,0	/* Where the previous range ended. */
OVERLAY_VERIFY_RANGE:
	ld	c,(hl)
	inc	hl
	ld	b,(hl)	/* BC := offset */
	inc	hl
	ld	a,(hl)	/* A := length */
	inc	hl
	or	a
	jr	z,OVERLAY_VERIFY_RANGES_END
	push	hl
	ld	h,b
	ld	l,c
	or	a
	sbc	hl,de	/* Not before the previous one, */
	pop	hl
	jp	c,OVERLAY_STATE_BAD
	push	hl
	ld	h,b
	ld	l,c
	ld	e,a
	ld	d,0
	add	hl,de
	ex	de,hl	/* DE := its end */
	ld	hl,DATASIZE
	or	a
	sbc	hl,de	/* and inside the area. */
	pop	hl
	jp	c,OVERLAY_STATE_BAD
	jr	OVERLAY_VERIFY_RANGE
OVERLAY_VERIFY_RANGES_END:
	ld	a,d	/* There is at least one range. */
	or	e
	jp	z,OVERLAY_STATE_BAD

	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	de,MAP_TAB-DATABASE
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	hl,(OVERLAY_MAP_RECORDS)
	or	a
	sbc	hl,de
	jp	nz,OVERLAY_STATE_BAD

	ld	hl,5	/* The gate is untouched. */
	ld	de,OVERLAY_GATE
	ld	b,3
	call	OVERLAY_VERIFY_SAME
	ret	nz
	ld	hl,P3BDOS
	ld	b,3
OVERLAY_VERIFY_SAME:
	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	de
	inc	hl
	djnz	OVERLAY_VERIFY_SAME
	ret

/* Is the word at IX+B equal to HL?  Return Z if so. */
OVERLAY_VERIFY_FIELD:
	push	ix
	ld	e,b
	ld	d,0
	add	ix,de
	ld	a,(ix+0)
	cp	l
	jr	nz,OVERLAY_VERIFY_FIELD_END
	ld	a,(ix+1)
	cp	h
OVERLAY_VERIFY_FIELD_END:
	pop	ix
	ret

/* What the rest of KINIT left: the first process with its five standard
 * handles open, and in the image the flags of a kernel without a driver bank,
 * no msxdos kernel slots and as many drives as DRVTBL has.  Page 3 itself must
 * still be the bootstrap's, which OVERLAY_VERIFY_IMAGE already checked.
 * Return Z on success. */
OVERLAY_VERIFY_KINIT:
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_FLAGS2)
	rrca
	jp	nc,OVERLAY_STATE_BAD
	ld	a,(PROC_ID)
	dec	a
	jp	nz,OVERLAY_STATE_BAD
	ld	ix,(HANDLES)	/* The handle vector: its link, */
	ld	b,5	/* then one word per handle. */
OVERLAY_VERIFY_HANDLE:
	inc	ix
	inc	ix
	ld	a,(ix+1)
	bit	7,a	/* An open handle points at its */
	jp	z,OVERLAY_STATE_BAD	/* access block, in page 2. */
	djnz	OVERLAY_VERIFY_HANDLE
	ld	ix,(OVERLAY_INIT_DESCRIPTOR+KID_STAGE)
	ld	de,0x100
	add	ix,de
	ld	a,(ix+MFLAGS-DATABASE-0x100)
	cp	1<<NODRV
	jp	nz,OVERLAY_STATE_BAD
	ld	a,(ix+KERNEX-DATABASE-0x100)
	or	(ix+KERNEX-DATABASE-0x100+1)
	or	(ix+KERNEX-DATABASE-0x100+2)
	or	(ix+KERNEX-DATABASE-0x100+3)
	jp	nz,OVERLAY_STATE_BAD
	ld	hl,DRVTBL
	ld	b,4
	xor	a
OVERLAY_VERIFY_NUMDRV:
	add	a,(hl)
	inc	hl
	inc	hl
	djnz	OVERLAY_VERIFY_NUMDRV
	cp	(ix+D_NUMDRV-DATABASE-0x100)
	ret

/* Is the hook at HL what the record at IX+DE says it was, and is the next
 * entry of the record a far call to the kernel slot?  Return Z if so. */
OVERLAY_VERIFY_HOOK:
	push	ix
	add	ix,de
	ld	b,5
OVERLAY_VERIFY_HOOK_OLD:
	ld	a,(hl)
	cp	(ix+0)
	jr	nz,OVERLAY_VERIFY_HOOK_END
	inc	hl
	inc	ix
	djnz	OVERLAY_VERIFY_HOOK_OLD
	ld	a,(ix+0)
	cp	0xC3	/* JP to a gateway of the kernel, */
	jr	nz,OVERLAY_VERIFY_HOOK_END
	ld	l,(ix+1)
	ld	h,(ix+2)
	ld	de,(OVERLAY_INIT_DESCRIPTOR+KID_P3_AREA)
	or	a
	sbc	hl,de
	jr	c,OVERLAY_VERIFY_HOOK_BAD
	ld	de,IO_P3_CAPACITY	/* inside its page-3 area, */
	sbc	hl,de
	jr	nc,OVERLAY_VERIFY_HOOK_BAD
	ld	a,(ix+3)
	cp	0xC9	/* and RET. */
OVERLAY_VERIFY_HOOK_END:
	pop	ix
	ret
OVERLAY_VERIFY_HOOK_BAD:
	or	1
	pop	ix
	ret

/* Does the image word at IY+B (B is an offset below 80h) hold HL+DE?  Return
 * Z if it does, with HL advanced to it. */
OVERLAY_VERIFY_NEXT:
	add	hl,de
	push	iy
	ld	e,b
	ld	d,0
	add	iy,de
	ld	a,(iy+0)
	cp	l
	jr	nz,OVERLAY_NEXT_END
	ld	a,(iy+1)
	cp	h
OVERLAY_NEXT_END:
	pop	iy
	ret

/* Internal tests the installer runs on the state it is about to retain, with
 * the block source already answering through the resident ABI and nothing yet
 * published.  Every test must pass: a partial mask aborts the transaction and
 * the rollback restores the bootstrap kernel untouched.  Return Z on success;
 * page 2 is left with an arbitrary segment and restored by the caller. */
OVERLAY_SELFTEST:
	xor	a
	ld	(OVERLAY_SELFTEST_MASK),a
	call	OVERLAY_TEST_ERROR
	ld	b,KST_ERROR
	call	z,OVERLAY_SELFTEST_PASS
	call	OVERLAY_TEST_READ	/* Restores whatever the test above fetched. */
	ld	b,KST_READ
	call	z,OVERLAY_SELFTEST_PASS
	call	OVERLAY_TEST_VERSION
	ld	b,KST_VERSION
	call	z,OVERLAY_SELFTEST_PASS
	call	OVERLAY_TEST_MEMORY
	ld	b,KST_MEMORY
	call	z,OVERLAY_SELFTEST_PASS
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_SELFTEST
	add	hl,de
	ld	a,(OVERLAY_SELFTEST_MASK)
	ld	(hl),a
	cp	KST_ALL
	ret	nz
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_DRIVER_STATUS
	add	hl,de
	ld	(hl),1	/* The adapter has answered, and may now be relied on. */
	xor	a
	ret

OVERLAY_SELFTEST_PASS:
	ld	a,(OVERLAY_SELFTEST_MASK)
	or	b
	ld	(OVERLAY_SELFTEST_MASK),a
	ret

/* Reading: the retained driver, not the bootstrap BDOS, must deliver the last
 * canonical bank from its own absolute sector.  Bank 6 exercises the full
 * 16-bit sector arithmetic, and its header identifies the bank unambiguously,
 * so a read that lands anywhere else is rejected. */
OVERLAY_TEST_READ:
	ld	hl,(OVERLAY_SECTOR)
	ld	de,6*32
	add	hl,de
	ex	de,hl
	call	OVERLAY_DRIVER_SECTOR
	jp	c,OVERLAY_SELFTEST_BAD
	call	OVERLAY_CHECK_BANK
	jp	nz,OVERLAY_SELFTEST_BAD
	ld	a,(0x80FF)
	cp	6
	jp	nz,OVERLAY_SELFTEST_BAD
	xor	a
	ret

/* Error: a sector the image cannot have must never end up accepted as one of
 * its banks.  The medium may answer such a request with an error or with
 * whatever happens to be at that address; only the first is a failure the
 * driver itself detects, so the installer must reject the second on its own. */
OVERLAY_TEST_ERROR:
	ld	de,0xFFF0
	call	OVERLAY_DRIVER_SECTOR
	jr	c,OVERLAY_SELFTEST_OK
	call	OVERLAY_CHECK_BANK
	jp	z,OVERLAY_SELFTEST_BAD
OVERLAY_SELFTEST_OK:
	xor	a
	ret

/* One sector through the retained driver, landing on the segment that already
 * holds the last canonical bank.  Nothing of the bootstrap is used as scratch,
 * and the two signature bytes are poisoned first so a reply that never arrives
 * cannot be mistaken for the bank that is already there.
 * Entry: DE = absolute sector.  Return: carry set if the driver refused. */
OVERLAY_DRIVER_SECTOR:
	push	de
	ld	a,0xFF	/* (the window, if it is bank 6's home, */
	call	OVERLAY_SET_WINDOW	/* holds no bank now) */
	ld	a,(OVERLAY_SEGMENTS+6)
	and	0x7F
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	pop	de
	ld	hl,0x8000
	ld	(hl),0
	inc	hl
	ld	(hl),0
	dec	hl
	ld	b,1
	jp	OVERLAY_DRIVER_READ

/* Does page 2 start with a header of the canonical seven-bank image? */
OVERLAY_CHECK_BANK:
	ld	a,(0x8000)
	cp	'A'
	ret	nz
	ld	a,(0x8001)
	cp	'B'
	ret	nz
	ld	hl,0x807B
	call	OVERLAY_DOS3
	ret	nz
	ld	a,(0x80FE)
	cp	7
	ret

/* Version: the loaded banks must announce the kernel this IO.SYS was built
 * for.  The string is reached the same way any caller reaches it, through the
 * D_DOSVER pointer of the canonical bank-0 header. */
OVERLAY_TEST_VERSION:
	ld	a,(OVERLAY_SEGMENTS)
	bit	7,a	/* Bank 0 not resident: read it into the */
	jr	z,OVERLAY_TEST_VERSION_MAP	/* window. */
	and	0x7F
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	de,(OVERLAY_SECTOR)
	ld	hl,0x8000
	ld	b,32
	call	OVERLAY_DRIVER_READ
	jp	c,OVERLAY_SELFTEST_BAD
	ld	hl,0xBFD0
	ld	(hl),0xC3
	inc	hl
	ld	de,(OVERLAY_RAM_CHGBNK)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	xor	a	/* The window holds bank 0. */
	call	OVERLAY_SET_WINDOW
	jr	OVERLAY_TEST_VERSION_READ
OVERLAY_TEST_VERSION_MAP:
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
OVERLAY_TEST_VERSION_READ:
	ld	hl,(0x8038)	/* D_DOSVER, at 4038h of every bank header. */
	ld	de,0x4000	/* Bank addresses are 4000h based. */
	add	hl,de
	ld	a,h
	cp	0x80
	jp	c,OVERLAY_SELFTEST_BAD
	cp	0xC0
	jp	nc,OVERLAY_SELFTEST_BAD
	ld	de,OVERLAY_VERSION
	ld	b,OVERLAY_VERSION_END-OVERLAY_VERSION
OVERLAY_TEST_VERSION_LOOP:
	ld	a,(de)
	cp	(hl)
	jp	nz,OVERLAY_SELFTEST_BAD
	inc	de
	inc	hl
	djnz	OVERLAY_TEST_VERSION_LOOP
	xor	a
	ret

/* Memory: after the eager reservation the mapper must still serve the kernel.
 * One allocate/free round trip proves both the remaining memory and that the
 * nine retained segments did not corrupt the allocator. */
OVERLAY_TEST_MEMORY:
	ld	a,1	/* System segment, from any mapper. */
	ld	b,0
	ld	e,0	/* ALL_SEG. */
	call	OVERLAY_MAP_CALL
	jr	nc,OVERLAY_TEST_MEMORY_FREE
	ld	a,(OVERLAY_SEG_COUNT)	/* None left: right only if the */
	cp	9	/* lean layout took them all. */
	jp	z,OVERLAY_SELFTEST_BAD
	xor	a
	ret
OVERLAY_TEST_MEMORY_FREE:
	ld	e,3	/* FRE_SEG, with the slot still in B. */
	call	OVERLAY_MAP_CALL
	jp	c,OVERLAY_SELFTEST_BAD
	xor	a
	ret

OVERLAY_SELFTEST_BAD:
	or	1
	ret

/* The retained block-source ABI, called as the kernel will call it.
 * Entry: DE = absolute sector, B = sector count, HL = destination outside
 * page 1.  Return: carry set on failure. */
OVERLAY_DRIVER_READ:
	call	OVERLAY_DRIVER_READ_DI
	ei	/* DSKIO returns with interrupts disabled. */
	ret

/* The same, leaving interrupts disabled. */
OVERLAY_DRIVER_READ_DI:
	call	OVERLAY_PIECE	/* By cylinders, as IO_READ_BLOCKS. */
	jr	z,OVERLAY_DRIVER_ONE
	push	bc
	push	de
	push	hl
	ld	b,a
	call	OVERLAY_DRIVER_ONE
	pop	hl
	pop	de
	pop	bc
	ret	c
	ld	a,(OVERLAY_N)
	ld	c,a
	ld	a,b
	sub	c
	ld	b,a
	ld	a,c
	add	a,a	/* n * 512 */
	add	a,h
	ld	h,a
	ld	a,c
	add	a,e
	ld	e,a
	jr	nc,OVERLAY_DRIVER_READ_DI
	inc	d
	jr	OVERLAY_DRIVER_READ_DI

OVERLAY_DRIVER_ONE:
	call	OVERLAY_TICK
	ld	a,(OVERLAY_FW+1)	/* a boot firmware: its descriptor */
	or	a
	jr	z,OVERLAY_DRIVER_DSK
	ld	a,b
	call	OVERLAY_FW_SYS
	or	a
	ret	z
	scf
	ret
OVERLAY_DRIVER_DSK:
	ld	a,(OVERLAY_NX_BOOT)	/* a device of a Nextor ROM */
	or	a
	jp	nz,OVERLAY_NX_READ
	push	bc
	ld	ix,(OVERLAY_RESIDENT_STATE)
	ld	b,(ix+KIS_DRIVER_SLOT)
	ld	c,0
	push	bc
	pop	iy
	pop	bc
	ld	c,(ix+KIS_MEDIA)
	ld	a,(ix+KIS_UNIT)
	ld	ix,0x4010	/* DSKIO of the retained Disk ROM. */
	or	a	/* Carry clear selects read. */
	jp	0x1C	/* CALSLT. */

/* Persist the source and mapper side of the media-neutral install ABI. */
OVERLAY_PERSIST_SOURCE:
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_UNIT
	add	hl,de
	ld	a,(OVERLAY_UNIT)
	ld	(hl),a
	inc	hl
	ld	de,(OVERLAY_SECTOR)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),0	/* KIS_PUBLISH: set only once the kernel is ready. */
	inc	hl
	ld	(hl),0
	inc	hl
	ld	a,(OVERLAY_SEGMENTS)	/* KIS_BANK: bank 0 is the one */
	ld	(hl),a	/* selected between calls. */
	inc	hl
	ld	(hl),0xFF	/* KIS_WINDOW_BANK: none yet */
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_DRIVER
	add	hl,de
	ld	(hl),KIS_DRIVER_DISK_ROM
	inc	hl
	ld	a,(OVERLAY_DRIVER_SLOT)
	ld	(hl),a
	inc	hl
	ld	a,(OVERLAY_MEDIA)
	ld	(hl),a
	inc	hl
	ld	(hl),0	/* Set only after a direct read succeeds. */
	ret

/* The transient and resident views must agree before ownership is committed. */
OVERLAY_VERIFY_RESIDENT:
	ld	hl,OVERLAY_SEGMENTS
	ld	de,(OVERLAY_RESIDENT_STATE)
	ld	b,18	/* Nine segment IDs followed by their nine slots. */
OVERLAY_RESIDENT_LOOP:
	ld	a,(de)
	cp	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	inc	de
	inc	hl
	djnz	OVERLAY_RESIDENT_LOOP
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_UNIT
	add	hl,de
	ld	a,(OVERLAY_UNIT)
	cp	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	inc	hl
	ld	de,(OVERLAY_SECTOR)
	ld	a,e
	cp	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	inc	hl
	ld	a,d
	cp	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	inc	hl
	ld	a,(hl)	/* Not ready before it is checked. */
	inc	hl
	or	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	inc	hl
	ld	a,(OVERLAY_SEGMENTS)	/* The bank selected now is 0 again. */
	and	0x7F
	cp	(hl)
	jr	nz,OVERLAY_RESIDENT_BAD
	xor	a
	ret
OVERLAY_RESIDENT_BAD:
	or	1
	ret

/* Build the executable page-0 image in segment 7 without mapping page 0.
 * Reading the complete canonical bank into page 2 keeps the operation inside
 * one segment; the overlapping LDIR then removes its 256-byte ROM header. */
OVERLAY_MATERIALIZE_BANK2:
	ld	a,(OVERLAY_SEGMENTS+7)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	de,0x8000
	call	OVERLAY_SETDTA
	ld	de,64	/* Bank 2 starts at sector 2 * 32. */
	ld	b,32
	call	IO_READ_BLOCKS
	or	a
	ret	nz
	ld	hl,0x8100
	ld	de,0x8000
	ld	bc,0x3ED0	/* Canonical payload, excluding CHGBNK. */
	ldir
	xor	a
	ret

OVERLAY_RELEASE_SEGMENTS:
	ld	hl,(OVERLAY_RESIDENT_STATE)	/* No segment is the kernel's. */
	ld	b,18
OVERLAY_RELEASE_CLEAR:
	ld	(hl),0
	inc	hl
	djnz	OVERLAY_RELEASE_CLEAR
OVERLAY_RELEASE_LOOP:
	ld	a,(OVERLAY_SEG_COUNT)
	or	a
	ret	z
	dec	a
	ld	(OVERLAY_SEG_COUNT),a
	ld	l,a
	ld	h,0
	ld	de,OVERLAY_ALLOC
	add	hl,de
	ld	a,(hl)
	ld	de,9
	add	hl,de
	ld	b,(hl)
	ld	e,3	/* FRE_SEG. */
	call	OVERLAY_MAP_CALL
	jr	OVERLAY_RELEASE_LOOP

/* Lay the kernel out on the segments the mapper gave, OVERLAY_SEG_COUNT of them
 * in OVERLAY_ALLOC.  Nine: the seven banks, the code and the data segments,
 * all resident, as always.  Fewer, but at least two: the code and data
 * segments, then the banks in the order they are needed most (0, 4, 1, 6, 5,
 * 3, 2), as many as there are segments for; the rest are read when selected
 * into a window, the TPA segment of page 1, lent while nothing is loaded in
 * the TPA, as is that of page 2 for the work of the kernel's installation.
 * Once published, the kernel also has the segments of the other kernel, those
 * that are neither the TPA's nor this installer's nor free: they take banks
 * in the same order, bank 0 always among them, and the last one is the window.
 * Fills OVERLAY_SEGMENTS, OVERLAY_RUN, the descriptor and the install record.
 * Return Z if the kernel can be laid out. */
OVERLAY_LAYOUT:
	ld	a,(OVERLAY_SEG_COUNT)
	cp	9
	jr	nz,OVERLAY_LAYOUT_LEAN
	ld	hl,OVERLAY_ALLOC	/* Nine: the segments in order. */
	ld	de,OVERLAY_SEGMENTS
	ld	bc,9
	ldir
	jp	OVERLAY_LAYOUT_RECORD
OVERLAY_LAYOUT_LEAN:
	cp	2
	jp	c,OVERLAY_LAYOUT_BAD
	ld	hl,OVERLAY_ALLOC
	ld	de,OVERLAY_SEGMENTS+7	/* Code and data segments. */
	ldi
	ldi
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS+1)
	or	0x80	/* The window: the TPA of page 1, */
	ld	c,a
	ld	a,(OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS+2)
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_TEMP_SEG),a	/* page 2's. */
	ld	hl,OVERLAY_ALLOC+2	/* Resident banks now. */
	ld	a,(OVERLAY_SEG_COUNT)
	sub	2
	ld	b,a
	ld	de,OVERLAY_SEGMENTS
	call	OVERLAY_ASSIGN
	/* Homes once published: the resident ones, then the other kernel's. */
	ld	hl,OVERLAY_ALLOC+2
	ld	de,OVERLAY_HOMES
	ld	a,(OVERLAY_SEG_COUNT)
	sub	2
	ld	c,a	/* C := homes so far */
	jr	z,OVERLAY_HOMES_COPIED
	ld	b,0
	push	bc
	ldir
	pop	bc
OVERLAY_HOMES_COPIED:
	ld	hl,(OVERLAY_MAP_VARS)
	inc	hl
	ld	b,(hl)	/* Total segments of the primary mapper. */
	ld	a,b
	dec	a
OVERLAY_HOMES_SCAN:
	push	af
	call	OVERLAY_SEG_TAKEN
	jr	z,OVERLAY_HOMES_SKIP
	pop	af
	push	af
	ld	(de),a	/* The other kernel's. */
	inc	de
	inc	c
	ld	a,c
	cp	7
	jr	nc,OVERLAY_HOMES_ENOUGH
OVERLAY_HOMES_SKIP:
	pop	af
	dec	a
	cp	0xFF
	jr	nz,OVERLAY_HOMES_SCAN
	push	af
OVERLAY_HOMES_ENOUGH:
	pop	af
	ld	a,c
	cp	2	/* Bank 0 and a window at least. */
	jr	c,OVERLAY_LAYOUT_BAD
	ld	b,a
	cp	7
	jr	nc,OVERLAY_RUN_ALL
	dec	b	/* The last home is the window. */
	ld	hl,OVERLAY_HOMES
	ld	e,b
	ld	d,0
	add	hl,de
	ld	a,(hl)
	or	0x80
	ld	c,a
	jr	OVERLAY_RUN_SET
OVERLAY_RUN_ALL:
	ld	b,7
	ld	c,0x80	/* (no window) */
OVERLAY_RUN_SET:
	ld	hl,OVERLAY_HOMES
	ld	de,OVERLAY_RUN
	call	OVERLAY_ASSIGN
	ld	hl,OVERLAY_RUN
	ld	(OVERLAY_INIT_DESCRIPTOR+KID_RUN_SEGS),hl
OVERLAY_LAYOUT_RECORD:
	ld	hl,OVERLAY_SEGMENT_SLOTS	/* Every one in the primary */
	ld	b,9	/* mapper. */
OVERLAY_LAYOUT_SLOTS:
	ld	(hl),0
	inc	hl
	djnz	OVERLAY_LAYOUT_SLOTS
	ld	hl,OVERLAY_SEGMENTS
	ld	de,(OVERLAY_RESIDENT_STATE)
	ld	bc,18
	ldir
	xor	a
	ret
OVERLAY_LAYOUT_BAD:
	or	1
	ret

/* Give the banks, in the order OVERLAY_ORDER, the B segments at HL, and the
 * rest C, in the bank map at DE. */
OVERLAY_ASSIGN:
	push	ix
	ld	ix,OVERLAY_ORDER
	ld	a,7
OVERLAY_ASSIGN_LOOP:
	push	af
	push	de
	ld	a,e
	add	a,(ix+0)
	ld	e,a
	jr	nc,OVERLAY_ASSIGN_DE
	inc	d
OVERLAY_ASSIGN_DE:
	ld	a,b
	or	a
	ld	a,c
	jr	z,OVERLAY_ASSIGN_REST
	ld	a,(hl)
	inc	hl
	dec	b
OVERLAY_ASSIGN_REST:
	ld	(de),a
	pop	de
	inc	ix
	pop	af
	dec	a
	jr	nz,OVERLAY_ASSIGN_LOOP
	pop	ix
	ret

/* Is segment A the TPA's, this installer's or free?  Return Z if it is.  The
 * installer took every free one, so it is enough to look at the other two. */
OVERLAY_SEG_TAKEN:
	push	hl
	push	bc
	ld	hl,OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS
	ld	bc,4
	cpir
	jr	z,OVERLAY_SEG_TAKEN_END
	ld	hl,OVERLAY_ALLOC
	ld	bc,(OVERLAY_SEG_COUNT-1)	/* B := count */
	ld	c,b
	ld	b,0
	cpir
OVERLAY_SEG_TAKEN_END:
	pop	bc
	pop	hl
	ret

/* Consume the same fixed bank-0 entry present in ROM and MSXDOS.SYS.  The
 * kernel reaches the mapper through the page-3 address of its bootstrap's
 * interface, and the RAM CHGBNK of this file does too, so that interface is
 * in place for as long as the kernel runs. */
OVERLAY_COMMON_PREFLIGHT:
	call	OVERLAY_TICK	/* (the kernel's own start is long) */
	call	OVERLAY_NATIVE_VECT
	call	OVERLAY_GET_PAGE1_SLOT
	ld	(OVERLAY_OLD_P1_SLOT),a
	ld	e,0x21	/* GET_P1. */
	call	OVERLAY_MAP_CALL
	ld	(OVERLAY_OLD_P1),a
	ld	a,(RAMAD1)
	ld	h,0x40
	call	0x24	/* ENASLT: expose mapper RAM in page 1. */
	xor	a	/* Bank 0, read into the window */
	ld	hl,(OVERLAY_RAM_CHGBNK)	/* if it is not resident. */
	call	OVERLAY_JP_HL
	ld	ix,OVERLAY_INIT_DESCRIPTOR
	call	0x7ED0	/* COMMON_INIT in canonical bank 0. */
	push	af
	ld	a,(OVERLAY_OLD_P1)
	ld	e,0x1E
	call	OVERLAY_MAP_CALL
	ld	a,(OVERLAY_OLD_P1_SLOT)
	ld	h,0x40
	call	0x24
	pop	af
	push	af
	call	OVERLAY_NATIVE_UNVECT
	pop	af
	ret

/* BASIC no longer sees the CALL statements and devices of the bootstrap's
 * kernel and of the disk ROMs of DRVTBL, now only drivers: they would run
 * code whose page-3 data is gone, and BASIC tries them before the kernel's
 * when their slots come first.  The kernel answers from RAM (DB_INIT). */
OVERLAY_HIDE_ROMS:
	ld	a,(OVERLAY_HOST_MASTER)
	call	OVERLAY_HIDE_SLOT
	ld	hl,DRVTBL
	ld	b,4
OVERLAY_HIDE_DRV:
	ld	a,(hl)
	inc	hl
	or	a
	ld	a,(hl)
	inc	hl
	call	nz,OVERLAY_HIDE_SLOT
	djnz	OVERLAY_HIDE_DRV
	ret

/* Clear the statement and device bits of the four pages of slot A in SLTATR
 * (16*primary+4*secondary+page): a ROM can be seen in more than one, as a
 * disk ROM mirrored in page 0 is.  HL and B are kept. */
OVERLAY_HIDE_SLOT:
	push	hl
	push	bc
	ld	b,a
	and	3
	rlca
	rlca
	rlca
	rlca
	ld	c,a
	ld	a,b
	and	0x0C
	or	c
	ld	c,a
	ld	b,0
	ld	hl,0xFCC9	/* SLTATR */
	add	hl,bc
	ld	b,4
OVERLAY_HIDE_PAGE:
	ld	a,(hl)
	and	0x9F
	ld	(hl),a
	inc	hl
	djnz	OVERLAY_HIDE_PAGE
	pop	bc
	pop	hl
	ret

OVERLAY_GET_PAGE1_SLOT:
	push	hl
	push	bc
	in	a,(0xA8)
	rrca
	rrca
	and	3
	ld	c,a
	ld	b,0
	ld	hl,EXPTBL
	add	hl,bc
	bit	7,(hl)
	jr	z,OVERLAY_GET_P1_DONE
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a,(hl)
	and	12
	or	0x80
	or	c
OVERLAY_GET_P1_DONE:
	pop	bc
	pop	hl
	ret

/* Store at (HL) the segment the mapper entry at offset E returns, and advance
 * HL. */
OVERLAY_GET_SEG:
	push	hl
	call	OVERLAY_MAP_CALL
	pop	hl
	ld	(hl),a
	inc	hl
	ret

OVERLAY_JP_HL:
	jp	(hl)

/* How many segments of the primary mapper are the system's once the kernel is
 * installed: the basic 64k, those of the kernel now and once published. */
OVERLAY_COUNT_KERNEL:
	push	bc
	ld	hl,(OVERLAY_MAP_VARS)
	inc	hl
	ld	b,(hl)	/* Total segments */
	ld	c,0
OVERLAY_COUNT_LOOP:
	ld	a,b
	dec	a
	call	OVERLAY_IS_KERNEL
	jr	nz,OVERLAY_COUNT_NEXT
	inc	c
OVERLAY_COUNT_NEXT:
	djnz	OVERLAY_COUNT_LOOP
	ld	a,c
	pop	bc
	ret

/* Is segment A the basic 64k's or the kernel's?  Return Z if so. */
OVERLAY_IS_KERNEL:
	push	hl
	push	bc
	push	de
	ld	hl,OVERLAY_INIT_DESCRIPTOR+KID_SYS_SEGS
	ld	bc,4
	cpir
	jr	z,OVERLAY_IS_KERNEL_END
	ld	e,a
	ld	hl,OVERLAY_SEGMENTS
	ld	b,9
	call	OVERLAY_IN_MAP
	jr	z,OVERLAY_IS_KERNEL_END
	ld	hl,(OVERLAY_INIT_DESCRIPTOR+KID_RUN_SEGS)
	ld	a,h
	or	l
	jr	z,OVERLAY_IS_KERNEL_NO
	ld	b,7
	call	OVERLAY_IN_MAP
	jr	z,OVERLAY_IS_KERNEL_END
OVERLAY_IS_KERNEL_NO:
	ld	a,(OVERLAY_TURBOR)	/* On a turbo R the kernel also keeps */
	or	a	/* the last four, which R800 DRAM mode */
	jr	z,OVERLAY_IS_KERNEL_NOT	/* runs the ROMs from. */
	ld	hl,(OVERLAY_MAP_VARS)
	inc	hl
	ld	a,(hl)	/* Total segments */
	sub	5
	cp	e	/* Carry: E is one of the last four. */
	jr	nc,OVERLAY_IS_KERNEL_NOT
	xor	a
	jr	OVERLAY_IS_KERNEL_END
OVERLAY_IS_KERNEL_NOT:
	or	1
OVERLAY_IS_KERNEL_END:
	pop	de
	pop	bc
	pop	hl
	ret

/* Is segment E in the B entries at HL, bit 7 aside?  Return Z if so. */
OVERLAY_IN_MAP:
	ld	a,(hl)
	and	0x7F
	cp	e
	ret	z
	inc	hl
	djnz	OVERLAY_IN_MAP
	or	1
	ret

/* Record in the install record that the window holds bank A (FFh: none). */
OVERLAY_SET_WINDOW:
	push	hl
	push	de
	ld	hl,(OVERLAY_RESIDENT_STATE)
	ld	de,KIS_WINDOW_BANK
	add	hl,de
	ld	(hl),a
	pop	de
	pop	hl
	ret

/* Call mapper jump-table entry at offset E. */
OVERLAY_MAP_CALL:
	push	hl
	push	de
	ld	hl,(OVERLAY_MAP_JUMPS)
	ld	d,0
	add	hl,de
	ld	(OVERLAY_MAP_INVOKE+1),hl
	pop	de
	pop	hl
OVERLAY_MAP_INVOKE:
	call	0
	ret

/* --- Starting from a boot firmware (firmware/core.c), through the MBR
 * and the boot sector: the descriptor it leaves 32 bytes below (0006h),
 * "MSXBOOT2", reads the sectors of the partition the MBR started (its base
 * is the first sector of it); the files are found in the root here
 * (OVERLAY_FW_FIND), since the firmware knows no filesystem.  The disk
 * driver of the interface (named there) is loaded into a segment of its
 * own before the kernel is published, and installed and given the
 * partition as the boot drive after it. */

/* Z if there is one: OVERLAY_FW and the two calls are set */
OVERLAY_FW_DETECT:
	ld	hl,(6)
	ld	de,0-32
	add	hl,de
	push	hl
	ld	de,OVERLAY_FW_SIG
	ld	b,8
OVERLAY_FW_DETECT_L:
	ld	a,(de)
	cp	(hl)
	jr	nz,OVERLAY_FW_NONE
	inc	hl
	inc	de
	djnz	OVERLAY_FW_DETECT_L
	pop	hl
	ld	(OVERLAY_FW),hl
	ld	de,8
	add	hl,de
	ld	(OVERLAY_FW_READ+1),hl
	xor	a
	ld	(OVERLAY_FAT_OK),a
	ret
OVERLAY_FW_NONE:
	pop	hl
	ld	hl,0
	ld	(OVERLAY_FW),hl
	or	1
	ret

/* The same, from the sector DE of MSXDOS.SYS */
OVERLAY_FW_SYS:
	push	hl
	ld	hl,(OVERLAY_FW_BASE)
	add	hl,de
	ex	de,hl
	ld	hl,(OVERLAY_FW_BASE+2)
	ld	bc,0
	adc	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
/* Read A sectors, from BC DE of the partition, to HL: A = 0 if read */
OVERLAY_FW_READ:
	jp	0

/* Find the name at HL (11 characters, as in a directory entry) in the */
/* root of the partition: A = 0 and HL = its first sector (4 bytes, of the */
/* partition), size (4), nonzero if its clusters follow each other (1); */
/* else A = FFh.  The sectors go through IO_SECBUF.  A sector or a cluster */
/* is BC DE; the root of FAT32 is a chain of clusters, and is read as one */
/* fixed root for each. */
OVERLAY_FW_FIND:
	ld	(OVERLAY_FAT_NAME),hl
	ld	a,(OVERLAY_FAT_OK)
	or	a
	call	z,OVERLAY_FAT_OPEN
	jp	c,OVERLAY_FIND_FAIL
	ld	de,(OVERLAY_FAT_ROOT)
	ld	bc,(OVERLAY_FAT_ROOT+2)
	ld	hl,(OVERLAY_FAT_ROOTCNT)
	ld	a,(OVERLAY_FAT_TYPE)
	cp	2
	jr	nz,OVERLAY_FIND_SEC
OVERLAY_FIND_CHAIN:
	ld	(OVERLAY_FAT_CLUS),de
	ld	(OVERLAY_FAT_CLUS+2),bc
	call	OVERLAY_CLUS_SEC
	ld	hl,(OVERLAY_FAT_ROOTCNT)
OVERLAY_FIND_SEC:
	ld	a,h
	or	l
	jr	z,OVERLAY_FIND_MORE
	push	hl
	push	bc
	push	de
	call	OVERLAY_FAT_READ
	jr	c,OVERLAY_FIND_FAIL2
	ld	hl,IO_SECBUF
	ld	b,16
OVERLAY_FIND_ENT:
	ld	a,(hl)
	or	a
	jr	z,OVERLAY_FIND_FAIL2	/* the end of the directory */
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	pop	hl
	and	0x18	/* not a directory nor the volume name */
	jr	nz,OVERLAY_FIND_NEXT
	push	bc
	push	hl
	ld	de,(OVERLAY_FAT_NAME)
	ld	b,11
OVERLAY_FIND_CMP:
	ld	a,(de)
	cp	(hl)
	jr	nz,OVERLAY_FIND_CMPD
	inc	hl
	inc	de
	djnz	OVERLAY_FIND_CMP
OVERLAY_FIND_CMPD:
	pop	hl
	pop	bc
	jr	z,OVERLAY_FIND_GOT
OVERLAY_FIND_NEXT:
	ld	de,32
	add	hl,de
	djnz	OVERLAY_FIND_ENT
	pop	de
	pop	bc
	pop	hl
	inc	de
	ld	a,d
	or	e
	jr	nz,OVERLAY_FIND_LEFT
	inc	bc
OVERLAY_FIND_LEFT:
	dec	hl
	jr	OVERLAY_FIND_SEC
OVERLAY_FIND_MORE:
	ld	a,(OVERLAY_FAT_TYPE)
	cp	2
	jr	nz,OVERLAY_FIND_FAIL
	ld	de,(OVERLAY_FAT_CLUS)
	ld	bc,(OVERLAY_FAT_CLUS+2)
	call	OVERLAY_FAT_NEXT
	jr	c,OVERLAY_FIND_FAIL
	call	OVERLAY_IS_END
	jr	nc,OVERLAY_FIND_CHAIN
	jr	OVERLAY_FIND_FAIL
OVERLAY_FIND_FAIL2:
	pop	de
	pop	bc
	pop	hl
OVERLAY_FIND_FAIL:
	ld	a,0xFF
	ret
OVERLAY_FIND_GOT:
	pop	de
	pop	bc
	pop	de
	ld	de,20
	add	hl,de
	ld	c,(hl)	/* its first cluster: the high word, of FAT32 */
	inc	hl
	ld	b,(hl)
	ld	a,(OVERLAY_FAT_TYPE)
	cp	2
	jr	z,OVERLAY_FIND_HIGH
	ld	bc,0
OVERLAY_FIND_HIGH:
	ld	de,5
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	push	bc
	push	de
	ld	de,OVERLAY_FAT_RESULT+4	/* its size */
	ld	bc,4
	ldir
	pop	de
	pop	bc
	push	bc
	push	de
	call	OVERLAY_CLUS_SEC
	ld	(OVERLAY_FAT_RESULT),de
	ld	(OVERLAY_FAT_RESULT+2),bc
	pop	de
	pop	bc
	ld	a,1	/* do its clusters follow? */
	ld	(OVERLAY_FAT_RESULT+8),a
	ld	a,b
	or	c
	or	d
	or	e
	jr	z,OVERLAY_FIND_DONE	/* an empty file */
OVERLAY_FIND_CONT:
	inc	de	/* the one that should follow */
	ld	a,d
	or	e
	jr	nz,OVERLAY_FIND_CONT1
	inc	bc
OVERLAY_FIND_CONT1:
	ld	(OVERLAY_FAT_CLUS),de
	ld	(OVERLAY_FAT_CLUS+2),bc
	dec	de
	ld	a,d
	and	e
	inc	a
	jr	nz,OVERLAY_FIND_CONT2
	dec	bc
OVERLAY_FIND_CONT2:
	call	OVERLAY_FAT_NEXT
	jp	c,OVERLAY_FIND_FAIL
	call	OVERLAY_IS_END
	jr	c,OVERLAY_FIND_DONE
	ld	hl,(OVERLAY_FAT_CLUS)
	or	a
	sbc	hl,de
	jr	nz,OVERLAY_FIND_SPLIT
	ld	hl,(OVERLAY_FAT_CLUS+2)
	sbc	hl,bc
	jr	z,OVERLAY_FIND_CONT
OVERLAY_FIND_SPLIT:
	xor	a
	ld	(OVERLAY_FAT_RESULT+8),a
OVERLAY_FIND_DONE:
	ld	hl,OVERLAY_FAT_RESULT
	xor	a
	ret

/* The filesystem, from the boot sector of the partition.  Cy if it is not */
/* a FAT one. */
OVERLAY_FAT_OPEN:
	ld	de,0
	ld	b,d
	ld	c,e
	call	OVERLAY_FAT_READ
	ret	c
	ld	ix,IO_SECBUF
	ld	a,(ix+11)	/* 512 bytes a sector */
	or	a
	scf
	ret	nz
	ld	a,(ix+12)
	cp	2
	scf
	ret	nz
	ld	a,(ix+13)	/* sectors per cluster: a power of 2 */
	or	a
	scf
	ret	z
	ld	b,a
	dec	a
	and	b
	scf
	ret	nz
	ld	a,b
	ld	c,0
OVERLAY_FAT_SHIFTL:
	rrca
	jr	c,OVERLAY_FAT_SHIFTD
	inc	c
	jr	OVERLAY_FAT_SHIFTL
OVERLAY_FAT_SHIFTD:
	ld	a,c
	ld	(OVERLAY_FAT_SHIFT),a
	ld	a,(ix+16)	/* 1 or 2 FATs */
	dec	a
	cp	2
	ccf
	ret	c
	inc	a
	ld	b,a
	ld	l,(ix+14)	/* the root: after the reserved sectors */
	ld	h,(ix+15)	/* and the FATs */
	ld	(OVERLAY_FAT_RES),hl
	ld	e,(ix+22)
	ld	d,(ix+23)
	ld	a,d
	or	e
	jp	z,OVERLAY_FAT_OPEN32	/* 0 only in FAT32 */
OVERLAY_FAT_FATS:
	add	hl,de
	djnz	OVERLAY_FAT_FATS
	ld	(OVERLAY_FAT_ROOT),hl
	ld	e,(ix+17)	/* entries / 16 */
	ld	d,(ix+18)
	ld	b,4
OVERLAY_FAT_ROOTL:
	srl	d
	rr	e
	djnz	OVERLAY_FAT_ROOTL
	ld	(OVERLAY_FAT_ROOTCNT),de
	add	hl,de
	ld	(OVERLAY_FAT_DATA),hl
	ld	e,(ix+19)	/* total sectors, 16 or 32 bits */
	ld	d,(ix+20)
	ld	bc,0
	ld	a,d
	or	e
	jr	nz,OVERLAY_FAT_TOTAL
	ld	e,(ix+32)
	ld	d,(ix+33)
	ld	c,(ix+34)
	ld	b,(ix+35)
OVERLAY_FAT_TOTAL:
	ex	de,hl	/* BC HL = total - first data sector */
	ld	de,(OVERLAY_FAT_DATA)
	or	a
	sbc	hl,de
	jr	nc,OVERLAY_FAT_TOTAL2
	dec	bc
OVERLAY_FAT_TOTAL2:
	ld	a,(OVERLAY_FAT_SHIFT)
OVERLAY_FAT_CLUSL:
	or	a
	jr	z,OVERLAY_FAT_CLUSD
	srl	b
	rr	c
	rr	h
	rr	l
	dec	a
	jr	OVERLAY_FAT_CLUSL
OVERLAY_FAT_CLUSD:
	ld	(OVERLAY_FAT_ROOT+2),bc	/* (BC = 0 up to FAT16) */
	ld	(OVERLAY_FAT_DATA+2),bc
	ld	a,b	/* clusters: FAT16 from 4085 on */
	or	c
	ld	a,1
	jr	nz,OVERLAY_FAT_OPENED
	ld	de,4085
	or	a
	sbc	hl,de
	ld	a,0
	jr	c,OVERLAY_FAT_OPENED
	inc	a
OVERLAY_FAT_OPENED:
	ld	(OVERLAY_FAT_TYPE),a
	ld	a,1
	ld	(OVERLAY_FAT_OK),a
	or	a
	ret

OVERLAY_FAT_OPEN32:
	ld	c,a	/* A = 0: BC HL = the reserved sectors */
	ld	a,b
	ld	b,c
OVERLAY_FAT_FATS32:
	ld	e,(ix+36)
	ld	d,(ix+37)
	add	hl,de
	push	hl
	ld	l,(ix+38)
	ld	h,(ix+39)
	adc	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
	dec	a
	jr	nz,OVERLAY_FAT_FATS32
	ld	(OVERLAY_FAT_DATA),hl
	ld	(OVERLAY_FAT_DATA+2),bc
	ld	l,(ix+44)	/* the root: its first cluster */
	ld	h,(ix+45)
	ld	(OVERLAY_FAT_ROOT),hl
	ld	l,(ix+46)
	ld	h,(ix+47)
	ld	(OVERLAY_FAT_ROOT+2),hl
	ld	l,(ix+13)
	ld	h,0
	ld	(OVERLAY_FAT_ROOTCNT),hl
	ld	a,2
	jr	OVERLAY_FAT_OPENED

/* Read the sector BC DE of the partition to IO_SECBUF, which is then no */
/* FAT sector.  Cy on error. */
OVERLAY_FAT_READ:
	ld	hl,0xFFFF
	ld	(OVERLAY_FAT_SEC+2),hl
	ld	hl,IO_SECBUF
	ld	a,1
	call	OVERLAY_FW_READ
	or	a
	ret	z
	scf
	ret

/* BC DE := the first sector of cluster BC DE */
OVERLAY_CLUS_SEC:
	ld	hl,0-2
	add	hl,de
	ex	de,hl
	jr	c,OVERLAY_CLUS_SEC1
	dec	bc
OVERLAY_CLUS_SEC1:
	ld	a,(OVERLAY_FAT_SHIFT)
OVERLAY_CLUS_SECL:
	or	a
	jr	z,OVERLAY_CLUS_SECD
	sla	e
	rl	d
	rl	c
	rl	b
	dec	a
	jr	OVERLAY_CLUS_SECL
OVERLAY_CLUS_SECD:
	ld	hl,(OVERLAY_FAT_DATA)
	add	hl,de
	ex	de,hl
	ld	hl,(OVERLAY_FAT_DATA+2)
	adc	hl,bc
	ld	b,h
	ld	c,l
	ret

/* Cy if BC DE ends a chain (or is not a cluster) */
OVERLAY_IS_END:
	ld	a,b
	or	c
	or	d
	jr	nz,OVERLAY_IS_END_HI
	ld	a,e
	cp	2
	ret
OVERLAY_IS_END_HI:
	ld	a,(OVERLAY_FAT_TYPE)	/* 0FF8h, FFF8h or 0FFFFFF8h */
	or	a
	ld	a,d
	jr	nz,OVERLAY_IS_END_16
	or	0xF0
OVERLAY_IS_END_16:
	inc	a
	jr	nz,OVERLAY_IS_END_NO
	ld	a,(OVERLAY_FAT_TYPE)
	cp	2
	jr	nz,OVERLAY_IS_END_LOW
	ld	a,b
	or	0xF0
	and	c
	inc	a
	jr	nz,OVERLAY_IS_END_NO
OVERLAY_IS_END_LOW:
	ld	a,e
	cp	0xF8
	ccf
	ret
OVERLAY_IS_END_NO:
	or	a
	ret

/* BC DE := the FAT entry of cluster BC DE.  Cy on error. */
OVERLAY_FAT_NEXT:
	ld	a,(OVERLAY_FAT_TYPE)
	or	a
	jr	z,OVERLAY_FAT12_NEXT
	push	de
	dec	a
	jr	nz,OVERLAY_FAT32_NEXT
	ld	e,d	/* FAT16: sector = cluster / 256 */
	ld	d,0
	call	OVERLAY_FAT_SECTOR
	pop	hl
	ret	c
	ld	h,0
	add	hl,hl
	ld	de,IO_SECBUF
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	bc,0
	ret
OVERLAY_FAT32_NEXT:
	ld	a,e	/* sector = cluster / 128 */
	ld	e,d
	ld	d,c
	ld	c,b
	ld	b,0
	rla
	rl	e
	rl	d
	rl	c
	call	OVERLAY_FAT_SECTOR
	pop	hl
	ret	c
	ld	a,l
	and	127
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	ld	de,IO_SECBUF
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	a,(hl)
	and	0x0F	/* (Cy := 0) */
	ld	b,a
	ret
OVERLAY_FAT12_NEXT:
	ex	de,hl
	push	hl	/* byte offset = cluster * 3 / 2 */
	ld	d,h
	ld	e,l
	srl	d
	rr	e
	add	hl,de
	push	hl
	call	OVERLAY_FAT_BYTE
	ld	c,a
	pop	hl
	jr	c,OVERLAY_FAT12_ERR
	inc	hl
	push	bc
	call	OVERLAY_FAT_BYTE
	pop	bc
	jr	c,OVERLAY_FAT12_ERR
	ld	b,a
	pop	hl
	bit	0,l
	ld	d,b
	ld	e,c
	ld	bc,0
	jr	z,OVERLAY_FAT12_EVEN
	ld	b,4
OVERLAY_FAT12_ODD:
	srl	d
	rr	e
	djnz	OVERLAY_FAT12_ODD
	or	a
	ret
OVERLAY_FAT12_EVEN:
	ld	a,d
	and	0x0F
	ld	d,a
	ret
OVERLAY_FAT12_ERR:
	pop	hl
	scf
	ret

/* A := byte HL of the FAT */
OVERLAY_FAT_BYTE:
	push	hl
	ld	e,h	/* sector = offset / 512 */
	srl	e
	ld	d,0
	ld	b,d
	ld	c,d
	call	OVERLAY_FAT_SECTOR
	pop	hl
	ret	c
	ld	a,h
	and	1
	ld	h,a
	ld	de,IO_SECBUF
	add	hl,de
	ld	a,(hl)
	or	a
	ret

/* The FAT sector BC DE (from the first one) in IO_SECBUF.  Cy on error. */
OVERLAY_FAT_SECTOR:
	ld	hl,(OVERLAY_FAT_RES)
	add	hl,de
	ex	de,hl
	jr	nc,OVERLAY_FAT_SECTOR1
	inc	bc
OVERLAY_FAT_SECTOR1:
	ld	hl,(OVERLAY_FAT_SEC)
	or	a
	sbc	hl,de
	jr	nz,OVERLAY_FAT_SECTOR2
	ld	hl,(OVERLAY_FAT_SEC+2)
	sbc	hl,bc
	ret	z
OVERLAY_FAT_SECTOR2:
	push	bc
	push	de
	call	OVERLAY_FAT_READ
	pop	de
	pop	bc
	ret	c
	ld	(OVERLAY_FAT_SEC),de
	ld	(OVERLAY_FAT_SEC+2),bc
	ret

/* MSXDOS.SYS through the firmware, instead of the bootstrap BDOS: the same
 * checks, and it must be contiguous.  Its sectors count from its first one
 * (OVERLAY_FW_BASE), which 16 bits may not hold: OVERLAY_SECTOR is 0. */
OVERLAY_FW_PROBE:
	xor	a
	ld	(OVERLAY_DOS_DRIVE),a
	ld	hl,OVERLAY_FCB+1
	call	OVERLAY_FW_FIND
	or	a
	jp	nz,OVERLAY_CLOSE
	push	hl
	pop	ix
	ld	a,(ix+8)
	or	a
	jp	z,OVERLAY_CLOSE
	ld	a,(ix+7)	/* 114688 bytes, or more: see above */
	or	a
	jp	nz,OVERLAY_CLOSE
	ld	a,(ix+5)
	cp	0xC0
	jp	c,OVERLAY_CLOSE
	ld	a,(ix+6)
	cp	1
	jp	nz,OVERLAY_CLOSE
	ld	hl,OVERLAY_FAT_RESULT
	ld	de,OVERLAY_FW_BASE
	ld	bc,4
	ldir
	ld	h,b
	ld	l,c
	ld	(OVERLAY_SECTOR),hl
	ld	a,1
	ld	(OVERLAY_RESULT),a
	ld	de,IO_SECBUF
	call	OVERLAY_SETDTA
	ld	de,0
	ld	b,1
	call	IO_READ_BLOCKS
	or	a
	jp	nz,OVERLAY_CLOSE
	ld	hl,IO_SECBUF
	ld	a,(hl)
	cp	'A'
	jp	nz,OVERLAY_CLOSE
	inc	hl
	ld	a,(hl)
	cp	'B'
	jp	nz,OVERLAY_CLOSE
	ld	bc,0x7A
	add	hl,bc
	call	OVERLAY_DOS3
	jp	nz,OVERLAY_CLOSE
	jp	OVERLAY_RAW_OK

/* The driver into a segment: the initialization data at 4000h (the slot of
 * the interface, "n" or "n-m", as DEVICE= gives it) and the file at 4100h.
 * All the banks must be resident: the firmware does not read the system
 * file once the kernel is published.  Z if done, or if no firmware. */
OVERLAY_FW_LOAD_DRV:
	ld	a,(OVERLAY_FW+1)
	or	a
	jp	z,OVERLAY_NX_LOAD
	call	OVERLAY_ALL_RESIDENT
	ret	nz
	ld	hl,(OVERLAY_FW)
	ld	de,20
	add	hl,de
	call	OVERLAY_FW_FIND
	or	a
	jp	nz,OVERLAY_FW_BAD
	push	hl
	pop	ix
	ld	a,(ix+8)
	or	a
	jp	z,OVERLAY_FW_BAD
	ld	a,(ix+6)
	or	(ix+7)
	jp	nz,OVERLAY_FW_BAD
	ld	a,(ix+5)	/* up to 31 sectors: 8100h-BEFFh */
	cp	0x3E
	jp	nc,OVERLAY_FW_BAD
	ld	l,(ix+4)
	ld	h,(ix+5)
	ld	de,511
	add	hl,de
	ld	a,h
	srl	a
	jp	z,OVERLAY_FW_BAD
	ld	(OVERLAY_FW_SECS),a
	ld	l,(ix+0)
	ld	h,(ix+1)
	ld	(OVERLAY_FW_TMP),hl
	ld	l,(ix+2)
	ld	h,(ix+3)
	ld	(OVERLAY_FW_TMP+2),hl
	ld	hl,(OVERLAY_FW)
	ld	de,18	/* the slot of the interface */
	add	hl,de
	ld	a,(hl)
	call	OVERLAY_DRV_SEG
	jp	c,OVERLAY_FW_BAD
	ld	de,(OVERLAY_FW_TMP)
	ld	bc,(OVERLAY_FW_TMP+2)
	ld	hl,0x8100
	ld	a,(OVERLAY_FW_SECS)
	call	OVERLAY_FW_READ
	push	af
	ld	a,(OVERLAY_FW_P2)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	pop	af
	or	a
	ret
OVERLAY_FW_BAD:
	or	1
	ret

/* Z if the seven banks are resident */
OVERLAY_ALL_RESIDENT:
	ld	hl,OVERLAY_SEGMENTS
	ld	b,7
OVERLAY_ALL_RES_L:
	bit	7,(hl)
	ret	nz
	inc	hl
	djnz	OVERLAY_ALL_RES_L
	ret

/* A segment for a driver, seen in page 2 (OVERLAY_FW_P2 is the one that was
 * there), with A, the slot of its interface, in the initialization data.
 * Cy if there is none. */
OVERLAY_DRV_SEG:
	push	af
	ld	a,1	/* System segment, from any mapper. */
	ld	b,0
	ld	e,0	/* ALL_SEG. */
	call	OVERLAY_MAP_CALL
	pop	hl
	ret	c
	push	hl
	ld	(OVERLAY_FW_SEG),a
	ld	a,b	/* (0: the primary mapper, the RAM of page 1) */
	or	a
	jr	nz,OVERLAY_FW_SEGSLOT
	ld	a,(RAMAD1)
OVERLAY_FW_SEGSLOT:
	ld	(OVERLAY_FW_SLOT),a
	ld	e,0x27	/* GET_P2. */
	call	OVERLAY_MAP_CALL
	ld	(OVERLAY_FW_P2),a
	ld	a,(OVERLAY_FW_SEG)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	ld	hl,0x8000
	ld	(hl),0
	ld	de,0x8001
	ld	bc,255
	ldir
	pop	bc	/* B := the slot of the interface */
	ld	hl,0x8001
	ld	a,b
	and	3
	add	a,'0'
	ld	(hl),a
	ld	c,1
	bit	7,b
	jr	z,OVERLAY_FW_TEXT
	inc	hl
	ld	(hl),'-'
	inc	hl
	ld	a,b
	rrca
	rrca
	and	3
	add	a,'0'
	ld	(hl),a
	ld	c,3
OVERLAY_FW_TEXT:
	ld	a,c
	ld	(0x8000),a
	or	a	/* (Cy = 0) */
	ret

/* --- Starting under a Nextor ROM (version 2) whose driver works by devices.
 * Such a drive has no DSKIO of its own once that kernel is replaced; the
 * driver of the ROM is called through NEXTOR.DRV, loaded here from the boot
 * drive, and its drives go after the floppies.  When the system starts from one
 * of them, the banks are read through the ROM too, and the driver has to be
 * there; else the system goes on without those drives. */

/* Fill in OVERLAY_NX_TAB: for each drive, its device (0: not of the ROM)
 * and its first sector */
OVERLAY_NX_SCAN:
	ld	a,(OVERLAY_NATIVE)
	or	a
	ret	nz
	ld	e,a	/* the drive */
	ld	ix,OVERLAY_NX_TAB
OVERLAY_NX_DRIVE:
	push	de
	push	ix
	ld	a,e
	ld	hl,IO_SECBUF
	ld	c,_GDLI
	call	P3BDOS
	pop	ix
	pop	de
	or	a	/* (MSX-DOS 2 does not know the function) */
	jr	nz,OVERLAY_NX_NEXT
	ld	hl,(IO_SECBUF)	/* L = 1: a device, H = the slot */
	ld	a,l
	or	a
	jr	z,OVERLAY_NX_FREE
	dec	a
	jr	nz,OVERLAY_NX_NEXT
	ld	a,(IO_SECBUF+2)	/* FFh: the driver is in ROM */
	inc	a
	jr	nz,OVERLAY_NX_NEXT
	ld	a,(IO_SECBUF+5)	/* only the logical unit 1 */
	dec	a
	jr	nz,OVERLAY_NX_NEXT
	ld	a,(OVERLAY_NX_SLOT)	/* and one ROM */
	or	a
	jr	z,OVERLAY_NX_FIRST
	cp	h
	jr	nz,OVERLAY_NX_NEXT
OVERLAY_NX_FIRST:
	ld	a,h
	ld	(OVERLAY_NX_SLOT),a
	push	de
	ld	a,(IO_SECBUF+4)
	ld	(ix+0),a
	push	ix
	pop	de
	inc	de
	ld	hl,IO_SECBUF+6
	ld	bc,4
	ldir
	pop	de
	ld	a,(OVERLAY_DOS_DRIVE)
	cp	e
	jr	nz,OVERLAY_NX_NEXT
	ld	a,(ix+0)
	ld	(OVERLAY_NX_BOOT),a
	ld	hl,(IO_SECBUF+6)
	ld	(OVERLAY_NX_BASE),hl
	ld	hl,(IO_SECBUF+8)
	ld	(OVERLAY_NX_BASE+2),hl
	jr	OVERLAY_NX_NEXT
/* A drive of the ROM with nothing in it: no medium, or no partition that
 * Nextor knows.  It gets the device of its order, and the partition is looked
 * for at the first access. */
OVERLAY_NX_FREE:
	push	de
	ld	a,e
	call	OVERLAY_RESOLVE_DRIVE
	pop	de
	jr	nz,OVERLAY_NX_NEXT
	ld	hl,OVERLAY_DRIVER_SLOT
	ld	a,(MASTER_SLOT)
	cp	(hl)
	jr	nz,OVERLAY_NX_NEXT
	ld	(OVERLAY_NX_SLOT),a
	ld	a,(OVERLAY_UNIT)
	inc	a
	ld	(ix+0),a
OVERLAY_NX_NEXT:
	ld	bc,5
	add	ix,bc
	inc	e
	ld	a,e
	cp	8
	jp	nz,OVERLAY_NX_DRIVE
	ld	a,(OVERLAY_NX_SLOT)
	or	a
	ret	z
	ld	hl,0x40FE	/* the first bank of its driver */
	call	RDSLT
	ei
	ld	(OVERLAY_NX_BANK),a
	ret

/* The drives of the ROM go after the ones of the disk ROMs, so the floppies
 * are A: and B: whatever the slot of each one: DRVTBL, and with it HOOKSAV,
 * the list of DPBs and OVERLAY_NX_TAB, before the kernel makes its units
 * from them.  The kernel of the bootstrap has units of its own already, and
 * its letters go on being OVERLAY_DOS_DRIVE. */
OVERLAY_NX_ORDER:
	ld	a,(OVERLAY_DOS_DRIVE)
	ld	(OVERLAY_BOOT_DRIVE),a
	ld	a,(OVERLAY_NX_SLOT)
	or	a
	ret	z
	di
	ld	hl,OVERLAY_NX_MAPTAB	/* new letter of each drive: the same */
	xor	a
OVERLAY_NXO_SAME:
	ld	(hl),a
	inc	hl
	inc	a
	cp	8
	jr	nz,OVERLAY_NXO_SAME
	ld	hl,DRVTBL
	ld	de,OVERLAY_NX_OLD
	ld	bc,8+4*3	/* (HOOKSAV is right after DRVTBL) */
	ldir
	ld	hl,D_DPBLIST
	ld	c,8*2
	ldir
	ld	hl,DRVTBL
	ld	de,DRVTBL+1
	ld	bc,8+4*3-1
	ld	(hl),0
	ldir
	ld	de,DRVTBL
	exx
	ld	de,OVERLAY_HOOKSAV
	exx
	xor	a
	ld	(OVERLAY_NXO_NEW),a
	call	OVERLAY_NXO_PASS	/* the disk ROMs (A = 0), */
	ld	a,1
	call	OVERLAY_NXO_PASS
	ld	hl,D_DPBLIST
	ld	a,2
	call	OVERLAY_NXO_MOVE
	ld	hl,OVERLAY_NX_TAB
	ld	a,5
	call	OVERLAY_NXO_MOVE
	ld	a,(OVERLAY_DOS_DRIVE)
	call	OVERLAY_NXO_LETTER
	ld	(OVERLAY_BOOT_DRIVE),a
	/* (interrupts disabled until OVERLAY_NX_SWAP) */

/* The first byte of each DPB is the number of its drive */
OVERLAY_NXO_NUMBER:
	ld	hl,D_DPBLIST
	ld	bc,(OVERLAY_NXO_NEW-1)	/* B := the drives there are */
	ld	c,0
OVERLAY_NXO_NUM_L:
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d	/* (one the disk ROM left with none) */
	or	e
	jr	z,OVERLAY_NXO_NUM_N
	ld	a,c
	ld	(de),a
OVERLAY_NXO_NUM_N:
	inc	c
	djnz	OVERLAY_NXO_NUM_L
	ret

/* The tables of the bootstrap in place of the ones of the kernel, or the
 * other way round.  With interrupts disabled. */
OVERLAY_NX_SWAP:
	ld	a,(OVERLAY_NX_OLD+1)	/* (no order was made: no slot) */
	or	a
	ret	z
	ld	hl,DRVTBL
	ld	de,OVERLAY_NX_OLD
	ld	b,8+4*3
	call	OVERLAY_NXO_SWAP
	ld	hl,D_DPBLIST
	ld	b,8*2
	call	OVERLAY_NXO_SWAP
	jr	OVERLAY_NXO_NUMBER
OVERLAY_NXO_SWAP:
	ld	c,(hl)
	ld	a,(de)
	ld	(hl),a
	ld	a,c
	ld	(de),a
	inc	hl
	inc	de
	djnz	OVERLAY_NXO_SWAP
	ret

/* The entries of OVERLAY_NX_OLD that are of the ROM (A = 1) or are not
 * (A = 0), to DE and DE' */
OVERLAY_NXO_PASS:
	ld	(OVERLAY_NXO_WHICH),a
	exx
	ld	hl,OVERLAY_NX_OLD+8
	exx
	ld	hl,OVERLAY_NX_OLD
	ld	bc,4*256+0	/* C = the drive */
OVERLAY_NXO_ENTRY:
	ld	a,(hl)
	or	a
	jr	z,OVERLAY_NXO_SKIP	/* (no more) */
	inc	hl
	ld	a,(OVERLAY_NX_SLOT)
	sub	(hl)
	dec	hl
	sub	1	/* Cy: it is the ROM */
	ld	a,(OVERLAY_NXO_WHICH)
	sbc	a,0
	jr	nz,OVERLAY_NXO_OTHER
	push	hl
	push	bc
	ldi
	ldi
	exx
	ld	bc,3
	ldir
	exx
	pop	bc
	pop	hl
	push	de
	push	bc
	push	hl
	ld	b,(hl)
OVERLAY_NXO_DRIVE:
	ld	hl,OVERLAY_NX_MAPTAB
	ld	a,c
	ld	e,a
	ld	d,0
	add	hl,de
	ld	a,(OVERLAY_NXO_NEW)
	ld	(hl),a
	inc	a
	ld	(OVERLAY_NXO_NEW),a
	inc	c
	djnz	OVERLAY_NXO_DRIVE
	pop	hl
	pop	bc
	pop	de
	jr	OVERLAY_NXO_COUNT
OVERLAY_NXO_OTHER:
	exx
	inc	hl
	inc	hl
	inc	hl
	exx
OVERLAY_NXO_COUNT:
	ld	a,(hl)
	add	a,c
	ld	c,a
OVERLAY_NXO_SKIP:
	inc	hl
	inc	hl
	djnz	OVERLAY_NXO_ENTRY
	ret

/* A := the new letter of drive A */
OVERLAY_NXO_LETTER:
	ld	hl,OVERLAY_NX_MAPTAB
	ld	e,a
	ld	d,0
	add	hl,de
	ld	a,(hl)
	ret

/* The table at HL, 8 drives of A bytes, in the new order */
OVERLAY_NXO_MOVE:
	ld	c,a
	ld	b,0
	push	hl
	push	bc
	add	a,a
	add	a,a
	add	a,a
	ld	c,a
	ld	de,OVERLAY_NXO_BUF
	ldir
	pop	bc
	pop	de	/* DE = the table */
	ld	hl,OVERLAY_NXO_BUF
	xor	a
OVERLAY_NXO_MOVE_L:
	push	af
	push	de
	push	bc
	push	hl
	push	de
	call	OVERLAY_NXO_LETTER
	pop	hl
	inc	a
	jr	OVERLAY_NXO_MOVE_T
OVERLAY_NXO_MOVE_A:
	add	hl,bc
OVERLAY_NXO_MOVE_T:
	dec	a
	jr	nz,OVERLAY_NXO_MOVE_A
	ex	de,hl
	pop	hl
	ldir
	pop	bc
	pop	de
	pop	af
	inc	a
	cp	8
	jr	nz,OVERLAY_NXO_MOVE_L
	ret

/* B sectors from DE, of the boot drive, to HL (not in page 1): Cy if not
 * read */
OVERLAY_NX_READ:
	push	hl
	push	bc
	ld	hl,(OVERLAY_NX_BASE)
	add	hl,de
	ex	de,hl
	ld	hl,(OVERLAY_NX_BASE+2)
	ld	bc,0
	adc	hl,bc
	pop	bc
	ex	(sp),hl	/* the sector, in the stack */
	push	de
	ex	de,hl
	ld	hl,0
	add	hl,sp
	ex	de,hl	/* DE := its address */
	push	hl
	push	de
	push	bc
	ld	a,(OVERLAY_NX_BANK)
	call	OVERLAY_NX_SETBANK
	pop	bc
	pop	de
	pop	hl
	ld	a,(OVERLAY_NX_BOOT)
	ld	c,1	/* logical unit */
	or	a	/* Cy = 0: read */
	ld	ix,0x4160	/* DEV_RW */
	call	OVERLAY_NX_ROM
	pop	de
	pop	de
	push	af
	xor	a	/* the bank of the interrupt and of a reset */
	call	OVERLAY_NX_SETBANK
	pop	af
	or	a
	ret	z
	scf
	ret
OVERLAY_NX_SETBANK:
	ld	ix,0x7FD0	/* CHGBNK, in every bank */
OVERLAY_NX_ROM:
	ld	iy,(OVERLAY_NX_SLOT-1)
	jp	CALSLT

/* The driver into a segment.  Z if done or not needed */
OVERLAY_NX_LOAD:
	ld	a,(OVERLAY_NX_SLOT)
	or	a
	ret	z
	ld	de,OVERLAY_NX_FCB
	ld	c,_FOPEN
	call	P3BDOS
	or	a
	jr	nz,OVERLAY_NX_NONE
	ld	a,(OVERLAY_NX_SLOT)
	call	OVERLAY_DRV_SEG
	jr	c,OVERLAY_NX_NONE
	ld	de,0x8100
	ld	c,_SETDTA
	call	P3BDOS
	ld	hl,1
	ld	(OVERLAY_NX_FCB+14),hl	/* records of a byte */
	ld	de,OVERLAY_NX_FCB
	ld	hl,0x3E00
	ld	c,_RDBLK
	call	P3BDOS
	push	hl
	ld	a,(OVERLAY_FW_P2)
	ld	e,0x24	/* PUT_P2. */
	call	OVERLAY_MAP_CALL
	pop	hl
	ld	a,h	/* (an empty file) */
	or	l
	jr	z,OVERLAY_NX_NONE
	xor	a
	ret
OVERLAY_NX_NONE:
	xor	a
	ld	(OVERLAY_NX_SLOT),a
	ld	a,(OVERLAY_NX_BOOT)
	or	a	/* NZ: the system cannot go on without it */
	ret

/* It cannot start from a drive of the ROM: say it, and a key starts the
 * machine again */
OVERLAY_NX_FAIL:
	call	OVERLAY_FEED_STOP
	ld	de,OVERLAY_NX_MSG
	ld	c,_STROUT
	call	P3BDOS
	ld	c,_DIRIN
	call	P3BDOS
	ld	iy,(EXPTBL-1)
	ld	ix,0
	call	CALSLT
OVERLAY_NX_MSG:
	.db	CR, LF, LF
	.ascii	"Cannot start from this disk: it needs"
	.db	CR, LF
	.ascii	"NEXTOR.DRV, and 256 KB of RAM"
	.db	CR, LF
	.ascii	"Press any key$"

/* Once the kernel is published: install the driver and give it the drives */
OVERLAY_NX_ATTACH:
	ld	a,(OVERLAY_NX_SLOT)
	or	a
	ret	z
	ld	a,0xC9	/* (what it prints is not shown) */
	ld	(KBUF),a
	call	OVERLAY_DRV_INSTALL
	jr	nz,OVERLAY_NX_ATTACHED
	xor	a
	ld	(OVERLAY_FW_DRIVE),a
	ld	hl,OVERLAY_NX_TAB
OVERLAY_NX_MAP:
	ld	a,(hl)
	inc	hl
	or	a
	jr	z,OVERLAY_NX_MAPPED
	ld	(OVERLAY_FW_DEV),a
	push	hl
	ld	a,(hl)	/* From sector 0, with no partition: on a */
	inc	hl	/* drive with no medium it is only what it */
	or	(hl)	/* starts with, so it is looked for again */
	inc	hl
	or	(hl)
	inc	hl
	or	(hl)
	pop	hl
	push	hl
	jr	nz,OVERLAY_NX_MAPIT
	ld	hl,OVERLAY_FW_DRIVE	/* - unless the system comes from it */
	ld	a,(OVERLAY_BOOT_DRIVE)
	cp	(hl)
	pop	hl
	push	hl
	jr	z,OVERLAY_NX_MAPIT
	ld	hl,OVERLAY_FW_NOPART
OVERLAY_NX_MAPIT:
	call	OVERLAY_FW_MAP
	pop	hl
OVERLAY_NX_MAPPED:
	inc	hl
	inc	hl
	inc	hl
	inc	hl
	ld	a,(OVERLAY_FW_DRIVE)
	inc	a
	ld	(OVERLAY_FW_DRIVE),a
	cp	8
	jr	nz,OVERLAY_NX_MAP
OVERLAY_NX_ATTACHED:
	xor	a
	ret

/* Once the kernel is published: install the driver (_DRVRO), give the
 * first free drive the boot partition (_MAPDRV) and make it the current
 * and the boot drive.  Z always: without it the system goes on, and does
 * not find COMMAND.COM. */
OVERLAY_FW_ATTACH:
	ld	a,(OVERLAY_FW+1)
	or	a
	jp	z,OVERLAY_NX_ATTACH
OVERLAY_FW_ATTACH_GO:
	ld	hl,OVERLAY_FW_PRINT	/* the character output, in page 3 */
	ld	de,KBUF
	ld	bc,OVERLAY_FW_PRINT_END-OVERLAY_FW_PRINT
	ldir
	ld	a,13	/* the driver says what it found on a line */
	call	KBUF	/* of its own */
	ld	a,10
	call	KBUF
	call	OVERLAY_DRV_INSTALL
	jr	nz,OVERLAY_FW_ATTACH_END
	call	OVERLAY_FW_FREEDRV
	jr	c,OVERLAY_FW_ATTACH_END
	ld	(OVERLAY_FW_DRIVE),a
	ld	hl,(OVERLAY_FW)	/* the boot partition */
	ld	bc,19
	add	hl,bc
	ld	a,(hl)
	ld	(OVERLAY_FW_DEV),a
	ld	hl,(OVERLAY_FW)
	ld	bc,14
	add	hl,bc
	call	OVERLAY_FW_MAP
	jr	nz,OVERLAY_FW_ATTACH_END
	ld	a,(OVERLAY_FW_DRIVE)
	inc	a
	ld	(CUR_DRV),a
	ld	(BOOT_DRV),a
	ld	a,1	/* the other device: a drive too, its partition */
OVERLAY_FW_OTHERS:	/* found at the first access */
	ld	hl,(OVERLAY_FW)
	ld	bc,19
	add	hl,bc
	cp	(hl)
	jr	z,OVERLAY_FW_OTHER_NEXT
	push	af
	ld	(OVERLAY_FW_DEV),a
	call	OVERLAY_FW_FREEDRV
	jr	c,OVERLAY_FW_OTHER_END
	ld	(OVERLAY_FW_DRIVE),a
	ld	hl,OVERLAY_FW_NOPART
	call	OVERLAY_FW_MAP
	pop	af
OVERLAY_FW_OTHER_NEXT:
	inc	a
	cp	3	/* the interfaces have devices 1 and 2 */
	jr	nz,OVERLAY_FW_OTHERS
	jr	OVERLAY_FW_ATTACH_END
OVERLAY_FW_OTHER_END:
	pop	af
OVERLAY_FW_ATTACH_END:
	xor	a
	ret

/* Install the driver of OVERLAY_FW_SEG, which prints through KBUF: Z if done */
OVERLAY_DRV_INSTALL:
	ld	a,(OVERLAY_FW_SEG)
	ld	b,a
	ld	a,(OVERLAY_FW_SLOT)
	ld	de,KBUF
	ld	hl,0x100	/* H = 1: initialize */
	ld	c,_DRVRO
	call	P3BDOS
	or	a
	ret

/* A := the first drive without an assignment (0 = A:); Cy if none */
OVERLAY_FW_FREEDRV:
	ld	e,0
OVERLAY_FW_FREE:
	push	de
	ld	a,e
	ld	hl,KBUF+32
	ld	c,_GDLI
	call	P3BDOS
	pop	de
	or	a
	jr	nz,OVERLAY_FW_FREE_NEXT
	ld	a,(KBUF+32)
	or	a
	ld	a,e
	ret	z
OVERLAY_FW_FREE_NEXT:
	inc	e
	ld	a,e
	cp	8
	jr	nz,OVERLAY_FW_FREE
	scf
	ret

/* Map OVERLAY_FW_DRIVE to device OVERLAY_FW_DEV of the driver, from the
 * first sector at HL (4 bytes).  Z if done. */
OVERLAY_FW_MAP:
	ld	de,KBUF+32+4
	ld	bc,4
	ldir
	ld	hl,KBUF+32	/* slot, segment, device, 0 */
	ld	a,(OVERLAY_FW_SLOT)
	ld	(hl),a
	inc	hl
	ld	a,(OVERLAY_FW_SEG)
	ld	(hl),a
	inc	hl
	ld	a,(OVERLAY_FW_DEV)
	ld	(hl),a
	inc	hl
	ld	(hl),0
	ld	a,(OVERLAY_FW_DRIVE)
	ld	b,2
	ld	hl,KBUF+32
	ld	c,_MAPDRV
	call	P3BDOS
	or	a
	ret

OVERLAY_FW_NOPART:	/* no partition yet: found at the first access */
	.db	0xFF, 0xFF, 0xFF, 0xFF

/* The character output the driver gets, as DEVICE= gives it: CHPUT through
 * the BIOS slot, keeping every register but AF */
OVERLAY_FW_PRINT:
	push	hl
	push	de
	push	bc
	push	ix
	push	iy
	ld	iy,(EXPTBL-1)
	ld	ix,0x00A2
	call	0x001C
	pop	iy
	pop	ix
	pop	bc
	pop	de
	pop	hl
	ret
OVERLAY_FW_PRINT_END:

/* _SETDTA, remembered for the reads through a firmware */
OVERLAY_SETDTA:
	ld	(OVERLAY_DTA),de
	ld	c,_SETDTA
	jp	P3BDOS

OVERLAY_FW_SIG:
	.ascii	"MSXBOOT2"
OVERLAY_FW:
	.dw	0
OVERLAY_FAT_OK:	/* 1 once OVERLAY_FAT_OPEN has read the filesystem */
	.db	0
OVERLAY_FAT_SHIFT:	/* log2 of the sectors per cluster */
	.db	0
OVERLAY_FAT_TYPE:	/* 0: FAT12, 1: FAT16, 2: FAT32 */
	.db	0
OVERLAY_FAT_RES:	/* the first FAT sector */
	.dw	0
OVERLAY_FAT_ROOT:	/* the first root sector; of FAT32, its cluster */
	.dw	0, 0
OVERLAY_FAT_ROOTCNT:	/* the root sectors; of FAT32, of a cluster */
	.dw	0
OVERLAY_FAT_DATA:	/* the first data sector */
	.dw	0, 0
OVERLAY_FAT_SEC:	/* the FAT sector in IO_SECBUF, FFFFxxxxh: none */
	.dw	0, 0xFFFF
OVERLAY_FAT_NAME:
	.dw	0
OVERLAY_FAT_CLUS:
	.dw	0, 0
OVERLAY_FW_BASE:	/* the first sector of MSXDOS.SYS */
	.dw	0, 0
OVERLAY_FAT_RESULT:	/* of OVERLAY_FW_FIND */
	.ds	9
OVERLAY_DTA:
	.dw	0x8000
OVERLAY_NX_FCB:
	.db	0
	.ascii	"NEXTOR  DRV"
	.ds	25
OVERLAY_NX_MAPTAB:	/* of each drive of the bootstrap, its number here */
	.ds	8
OVERLAY_NX_OLD:	/* DRVTBL, HOOKSAV and D_DPBLIST in the other order */
	.ds	8+4*3+8*2
OVERLAY_NXO_BUF:
	.ds	8*5
OVERLAY_NXO_NEW:
	.db	0
OVERLAY_NXO_WHICH:
	.db	0
OVERLAY_BOOT_DRIVE:	/* the boot drive, once the kernel is published */
	.db	0
OVERLAY_NX_TAB:	/* 8 drives: device, first sector */
	.ds	8*5
OVERLAY_NX_BASE:	/* the first sector of the boot drive */
	.ds	4
OVERLAY_NX_BOOT:	/* its device; 0: it is not of the ROM */
	.db	0
OVERLAY_NX_BANK:
	.db	0
	.db	0	/* (OVERLAY_NX_SLOT-1: the low byte of IY) */
OVERLAY_NX_SLOT:	/* the slot of the ROM; 0: none */
	.db	0
OVERLAY_FW_TMP:
	.ds	4
OVERLAY_FW_SEG:
	.db	0
OVERLAY_FW_SLOT:
	.db	0
OVERLAY_FW_P2:
	.db	0
OVERLAY_FW_SECS:
	.db	0
OVERLAY_FW_DRIVE:
	.db	0
OVERLAY_FW_DEV:
	.db	0

OVERLAY_DOS3:
	ld	de,OVERLAY_SIGNATURE
	ld	b,4
OVERLAY_DOS3_LOOP:
	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	de
	inc	hl
	djnz	OVERLAY_DOS3_LOOP
	ret

OVERLAY_SIGNATURE:
	.ascii	"DOS3"
OVERLAY_VERSION:
	.ascii	"MSXDOS kernel version "
	.db	MAIN_MSXDOS_VERSION+48, 46, SEC_MSXDOS_VERSION_HIGH+48
OVERLAY_VERSION_END:
OVERLAY_SELFTEST_MASK:
	.db	0
OVERLAY_GATE:
	.ds	6	/* 0005h and F37Dh before the installer ran. */
OVERLAY_PUBLISH_SEGS:
	.ds	4
OVERLAY_PUBLISH_FROM:
	.dw	0
OVERLAY_PUBLISH_TO:
	.dw	0
OVERLAY_RELATIVE:
	.db	0
OVERLAY_FCB:
	.db	0
	.ascii	"MSXDOS  SYS"
	.ds	25
OVERLAY_RESULT:
	.db	0
OVERLAY_UNIT:
	.db	0
OVERLAY_DOS_DRIVE:
	.db	0
OVERLAY_SPC:
	.db	0
OVERLAY_MEDIA:
	.db	0
OVERLAY_DRIVER_SLOT:
	.db	0
OVERLAY_SECTORS_TRACK:
	.dw	0
OVERLAY_HEADS:
	.dw	0
OVERLAY_CLUSTER:
	.dw	0
OVERLAY_SECTOR:
	.dw	0
OVERLAY_BANK:
	.db	0
OVERLAY_BANK_SECTOR:
	.db	0
OVERLAY_MAP_JUMPS:
	.dw	0
OVERLAY_MAP_VARS:
	.dw	0
OVERLAY_MAP_RECORDS:
	.dw	0
OVERLAY_MAPPER_LEFT:
	.db	8
OVERLAY_MAPPER_OFFSETS:
	.db	0,3,6,9,0x1E,0x21,0x24,0x27
OVERLAY_HOST_TIMI:	/* TIMI_SAVE of the bootstrap's kernel */
	.ds	5
OVERLAY_TIMI_FOUND:	/* the hook that goes on below the kernel */
	.dw	0
OVERLAY_HOST_MASTER:
	.db	0
OVERLAY_TURBOR:
	.db	0
OVERLAY_NATIVE:
	.db	0	/* The mapper support is this file's, not the bootstrap's. */
OVERLAY_NATIVE_DUP:
	.db	0
OVERLAY_MOVE_OLD:	/* The RAM moved from, the mapper it went */
	.db	0	/* to and its segments */
OVERLAY_MOVE_TO:
	.db	0
OVERLAY_MOVE_SEGS:
	.db	0
OVERLAY_NATIVE_HOME:
	.dw	0
OVERLAY_NATIVE_FIRST:
	.ds	12	/* The first three bytes of pages 0 to 3. */
OVERLAY_NATIVE_SAVE:
	.ds	48	/* What the bootstrap has where the interface goes. */
OVERLAY_SEG_COUNT:
	.db	0
OVERLAY_ALLOC:
	.ds	9	/* The segments the mapper gave, */
	.ds	9	/* and their slots. */
OVERLAY_HOMES:
	.ds	9
OVERLAY_RUN:
	.ds	7	/* Banks 0-6 once published. */
OVERLAY_ORDER:
	.db	0,4,1,6,5,3,2	/* The banks, most needed first. */
OVERLAY_LOAD_BANK:
	.db	0
OVERLAY_OLD_P2:
	.db	0
OVERLAY_OLD_P1:
	.db	0
OVERLAY_OLD_P1_SLOT:
	.db	0
OVERLAY_RAM_CHGBNK:
	.dw	0
OVERLAY_RESIDENT_STATE:
	.dw	0
OVERLAY_INIT_DESCRIPTOR:
	.ascii	"KINI"
	.db	KID_ABI_VERSION,7,3,2	/* ABI, banks, flags, ops */
	.dw	OVERLAY_SEGMENTS
	.dw	OVERLAY_SEGMENT_SLOTS
	.dw	0	/* Filled with the validated public mapper jump table. */
	.dw	0	/* Filled with the validated public mapper variables table. */
	.dw	0	/* Filled with the resident block-source record. */
	.dw	0	/* Filled with the page-3 home of the mapper records. */
	.db	IO_MAP_RECORDS_SIZE
	.dw	0	/* Filled with the page-3 home of stacks and code. */
	.dw	IO_P3_CAPACITY
	.dw	0	/* The kernel returns its staged page-3 image here. */
	.db	0	/* Filled with the slot of the kernel banks. */
	.dw	0	/* The kernel returns its hook record here. */
	.db	0	/* And here whether KINIT completed. */
	.dw	0	/* And here the publication record. */
	.ds	4	/* Filled with the segments of pages 0-3 at boot. */
	.dw	0	/* The banks once published, if not all fit now. */
	.db	0	/* The segment lent to the kernel, if any. */
OVERLAY_DESCRIPTOR_END:
	/* The descriptor must be exactly what the kernel writes. */
	.ds	KID_SIZE-(OVERLAY_DESCRIPTOR_END-OVERLAY_INIT_DESCRIPTOR)
	.ds	(OVERLAY_DESCRIPTOR_END-OVERLAY_INIT_DESCRIPTOR)-KID_SIZE
OVERLAY_SEGMENTS:
	.ds	9	/* banks 0..6, CODE_SEG, DATA_SEG */
OVERLAY_SEGMENT_SLOTS:
	.ds	9
OVERLAY_HEADER:
	.ds	0x80
	.p2align	8	/* REF must still start on a 256-byte boundary. */
__endasm;
