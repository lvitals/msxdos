/* Common ROM/SYS initialization entry.  Fixed in the free tail of bank 0 so
 * both packages expose exactly the same ABI. */
#include "kernel.h"

__asm
	.globl	COMMON_INIT
	.text
COMMON_INIT:
	ld	a,(ix+0)
	cp	'K'
	jp	nz,COMMON_BAD_MAGIC
	ld	a,(ix+1)
	cp	'I'
	jp	nz,COMMON_BAD_MAGIC
	ld	a,(ix+2)
	cp	'N'
	jp	nz,COMMON_BAD_MAGIC
	ld	a,(ix+3)
	cp	'I'
	jp	nz,COMMON_BAD_MAGIC
	ld	a,(ix+4)	/* Descriptor version. */
	cp	KID_ABI_VERSION
	jp	nz,COMMON_BAD_VERSION
	ld	a,(ix+5)	/* Canonical bank count. */
	cp	7
	jp	nz,COMMON_BAD_BANKS
	ld	a,(ix+6)	/* Mapper destinations, RAM CHGBNK, materialized bank 2. */
	and	7
	cp	7
	jp	nz,COMMON_BAD_MAPPER
	ld	a,(ix+7)	/* CODE_SEG and DATA_SEG follow the seven banks. */
	cp	2
	jp	nz,COMMON_BAD_LAYOUT
	ld	l,(ix+8)	/* Nine segment identifiers. */
	ld	h,(ix+9)
	ld	a,h
	or	l
	jp	z,COMMON_BAD_LAYOUT
	ld	l,(ix+10)	/* Their mapper slots. */
	ld	h,(ix+11)
	ld	a,h
	or	l
	jp	z,COMMON_BAD_LAYOUT
	push	hl
	ld	b,9	/* PUT_P0/1/2 operate on the primary mapper only. */
COMMON_SLOT_LOOP:
	ld	a,(hl)
	or	a	/* ALL_SEG type 000 reports primary mapper as slot 0. */
	jp	nz,COMMON_BAD_SLOTS_POP
	inc	hl
	djnz	COMMON_SLOT_LOOP
	pop	hl
	ld	l,(ix+8)	/* CODE_SEG and DATA_SEG must be private destinations. */
	ld	h,(ix+9)
	ld	bc,7
	add	hl,bc
	ld	d,(hl)	/* Entry 7: CODE_SEG. */
	inc	hl
	ld	e,(hl)	/* Entry 8: DATA_SEG. */
	ld	a,d
	cp	e
	jp	z,COMMON_BAD_LAYOUT
	ld	l,(ix+8)
	ld	h,(ix+9)
	ld	b,7
COMMON_PRIVATE_LOOP:
	ld	a,(hl)
	cp	d
	jp	z,COMMON_BAD_LAYOUT
	cp	e
	jp	z,COMMON_BAD_LAYOUT
	inc	hl
	djnz	COMMON_PRIVATE_LOOP
	ld	l,(ix+12)	/* Validated public mapper jump table. */
	ld	h,(ix+13)
	ld	a,h
	or	l
	jp	z,COMMON_BAD_MAPPER
	ld	l,(ix+14)	/* Public mapper variables table. */
	ld	h,(ix+15)
	ld	a,h
	or	l
	jp	z,COMMON_BAD_MAPPER
	ld	l,(ix+KID_SOURCE)	/* Retained, media-neutral block source. */
	ld	h,(ix+KID_SOURCE+1)
	ld	a,h
	or	l
	jp	z,COMMON_BAD_SOURCE
	push	ix
	call	INIT_KSOURCE
	pop	ix
	or	a
	jp	nz,COMMON_BAD_SOURCE

	/* Initialize the page-2 work area of DATA_SEG, build the definitive
	 * mapper tables, buffers and internal variables of the kernel in it and
	 * stage its page-3 part there, with the same bank-1 code the ROM uses.
	 * Page 3 is only read: it still belongs to the bootstrap KBDOS.  The
	 * caller restores page 2. */
	push	ix
	push	ix
	pop	hl
	call	INIT_KERNEL	/* Through CALBNK: IX and the alternates change. */
	pop	ix
	or	a
	jp	nz,COMMON_BAD_MAPPER
	set	4,(ix+6)	/* Resident block-source ABI accepted. */
	xor	a
	or	a	/* Carry clear: descriptor accepted. */
	ret
COMMON_BAD_MAGIC:
	ld	a,1
	jr	COMMON_BAD
COMMON_BAD_VERSION:
	ld	a,2
	jr	COMMON_BAD
COMMON_BAD_BANKS:
	ld	a,3
	jr	COMMON_BAD
COMMON_BAD_MAPPER:
	ld	a,4
	jr	COMMON_BAD
COMMON_BAD_LAYOUT:
	ld	a,5
	jr	COMMON_BAD
COMMON_BAD_SOURCE:
	ld	a,6
COMMON_BAD:
	scf
	ret
COMMON_BAD_SLOTS_POP:
	pop	hl
	jr	COMMON_BAD_LAYOUT
	.p2align	8
__endasm;
