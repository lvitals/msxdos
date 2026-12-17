#include "sys.h"

__asm
	.globl	SERIAL
	.text
start:
/* LF = 0xA: in the headers */
/* CR = 0xD: in the headers */

/* This file is the first to be linked  when  linking  MSX2-DOS.SYS.  It */
/* gets  loaded  at 100H and gets control when MSX2-DOS is due to start up. The */
/* first thing it needs to do is re-locate MSX2-DOS to the top of memory. It is */
/* not  as  simple  as  this  of course because MSX2-DOS needs certain parts of */
/* itself to be on 256-byte page boundaries for CP/M compatibility. */

/* When  MSX2-DOS  is  linked,  the  code  that is relocated (in SYS) is */
/* actually linked twice.  Since this module is a multiple of  256-bytes  long, */
/* and the two copies are linked consecutively, any differences between the two */
/* sets of linked object code are  the  high  bytes  of  addresses  which  need */
/* re-locating.  This  module thus looks through both copies of SYS, relocating */
/* the high bytes as necessary at the same time  as  copying  the  code  up  in */
/* memory. */

/* The actual L80 command line is: */

/* /P:100, RELOC, VERSION, REF, SYS, REAL, SYS, MESSAGES, END */

/* Since this module is a multiple of 256 bytes and  starts  on  a  page */
/* boundary,  so  do  both  copies of SYS. The modules REF and REAL just define */
/* global labels that are the start addresses of the  SYS  modules.  Note  that */
/* because  SYS  is  linked twice, it must not contain any global declarations. */
/* Also  it  must  not  contain  references  to  external  symbols  that   need */
/* re-locating. The module END just defines another label which, by subtracting */
/* the start address of the MESSAGES messages file (which is  the  end  of  the */
/* second  SYS), allows RELOC to calculate the size of the messages file, which */
/* is  necessary  to  ensure  that  SYS  starts  on  a  page  boundary.    This */
/* complication in RELOC saves the producers of the MESSAGES file, which may be */
/* an some external OEM, from having to bother about  making  MESSAGES  also  a */
/* multiple of 256 bytes long. */

/* The equation REAL-REF is used more than once below to give  the  size */
/* of the SYS modules. */

/* After  relocating  the  code and copying the messages, MSX-DOS.SYS in */
/* finally executed by jumping to the first entry point in the BIOS jump table. */

/* At offset 3 within the MSX-DOS.SYS file is a four byte serial number. */
/* This may be patched if required by the duplicators of MSX-DOS.SYS. It serves */
/* no purpose other than to be copied to just below the destination of the BDOS */
/* jump at 5. This is an undocumented feature of CP/M. */

START:
	jp	INIT

SERIAL:
	.db	0, 0, 0, 0	/* Serial number, may be patched by OEM. */

	.db	CR	/* ,LF				; Message at file start in case */
MSG:	/* someone TYPEs the file, and what the boot shows: COMMAND.COM ends */
	/* the line, and the installer animates its dots meanwhile. */
	.ascii	"Starting MSX-DOS"
	.db	0x1A	/* (version and copyright: in overlay.c) */

INIT:
	ld	hl,CH_COUNT	/* 5Ch: back from a CALL statement of */
	ld	a,(hl)	/* the shell (kernel, dskbasic.c, */
	ld	(hl),0	/* SHELL_BACK), which goes on as if */
	cp	0x5C	/* nothing had started. */
	jr	z,INIT_QUIET
	ld	hl,MSG
	call	PRINT
INIT_QUIET:

	ld	hl,(DOSHIM)	/* Get lowest address used by system. */
	ld	de,SYS_END+1	/* Size in memory+1: the second copy and */
	or	a	/* the messages. */
	sbc	hl,de
	ld	de,REAL
	add	hl,de	/* HL = first address that it is possible to use */
	ld	l,0	/* for MSX2-DOS.SYS, truncated to page start. */
	push	hl	/* Save addr of start of code for jumping to it. */
	ld	de,REAL	/* DE -> start of code to copy and relocate. */
	ld	a,h	/* Calculate page offset from current code */
	sub	d	/* address to destination code address for */
	exx	/* re-locating address high bytes. */
	ld	c,a	/* C=offset to add on to differing bytes. */
	ld	hl,REF	/* HL -> other copy of code. */
	exx
	push	hl	/* Size of code to copy and re-locate: */
	ld	hl,REAL	/* REAL-REF. */
	ld	bc,REF
	or	a
	sbc	hl,bc
	ld	b,h
	ld	c,l
	pop	hl

RELOC:
	ld	a,(de)	/* Get byte from code, compare with other copy, */
	inc	de	/* and copy it if the same. */
	exx
	cp	(hl)
	inc	hl
	jr	z,COPY

	add	a,c	/* Else convert to new value. */
COPY:
	exx
	ld	(hl),a
	cpi	/* INC HL, DEC BC, set flags. */
	jp	pe,RELOC

	push	hl	/* BC = bytes in the messages. DE still */
	ld	hl,SYS_END	/* points at their start; the swap below */
	or	a	/* turns it into the destination. */
	sbc	hl,de
	ld	b,h
	ld	c,l
	pop	hl
	ex	de,hl
	ldir	/* Copy messages to immediately after code. */

/* Clear SLTATR for RAM slot page 1 (prevents call extension crash */
/* when returning to BASIC if cartridge shares primary slot with RAM) */

	ld	a,(RAMAD1)	/* Slot ID for DOS RAM in page 1. */
	ld	b,a
	and	3	/* Primary slot number */
	rlca
	rlca
	rlca
	rlca	/* * 16 */
	ld	c,a
	ld	a,b
	and	0xC	/* Sub-slot * 4 */
	add	a,c
	ld	c,a
	ld	b,0
	ld	hl,SLTATR+1	/* Page-1 entry of the per-slot attribute table. */
	add	hl,bc
	ld	(hl),0

/* Loaded again (CALL SYSTEM) with the kernel this file published still in
 * RAM - its slot carries the tag, and the install record, in the variable
 * pages the copy above does not touch, says so -: the BDOS jump block stays
 * in the page below the kernel's page-3 area, as at the first start, and not
 * in its usual one, which the kernel's mapper records share. */
	ld	a,(MASTER_SLOT)
	bit	6,a	/* KERNEL_SLOT_TAG */
	ret	z
	pop	hl	/* HL := BIOS_TAB of the copy */
	push	hl
	ld	de,IO_KIS+KIS_STATUS
	add	hl,de
	ld	a,(hl)
	cp	KIS_STATUS_PUBLISHED
	ret	nz
	pop	hl
	ld	a,h
	sub	IO_VAR_PAGES+(IO_P3_AREA_SIZE>>8)+1
	push	hl
	ld	de,IO_TPA_PAGE
	add	hl,de
	ld	(hl),a
	pop	hl
	inc	hl	/* BIOS_TAB: JP STARTUP */
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	hl,5	/* STARTUP_TPA */
	add	hl,de
	jp	(hl)

/* The text at HL up to ^Z. */
PRINT:
	ld	a,(hl)
	cp	0x1A
	ret	z
	push	hl
	ld	e,a
	ld	c,_CONOUT
	call	BDOS
	pop	hl
	inc	hl
	jr	PRINT


	.p2align	8	/* Pad out to 256 byte page. */
__endasm;
