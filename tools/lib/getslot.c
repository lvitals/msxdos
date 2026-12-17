#include "tools.h"

__asm
	.globl	GETSLOT
	.text
/* Extract a slot+segment from a string with the format <slot>[-<subslot>][:<segment>] */
/* If the string is not valid, terminate with "Invalid parameter" error. */

/* Input: HL = String address */
/* Output: A = Slot, B = Segment */
/* Modifies: AF, BC, DE, HL */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

GETSLOT:
	ld	a,-1
	ld	(SUBSLOT),a
	ld	(SEGMENT),a

	call	EXTNUM_TERM	/* Get main slot number */
	cp	4
	jp	nc,IPARM
	ld	(SLOT),a
	ld	a,e
	or	a
	jr	z,OK_SLOTSUBSEG
	cp	58
	jr	z,OK_SUBSLOT
	cp	45
	jp	nz,IPARM

	inc	hl
	call	EXTNUM_TERM	/* Get subslot number */
	cp	4
	jp	nc,IPARM
	ld	(SUBSLOT),a
	ld	a,e
	or	a
	jr	z,OK_SLOTSUBSEG
	cp	58
	jp	nz,IPARM
OK_SUBSLOT:

	inc	hl
	call	EXTNUM_TERM	/* Get segment number */
	ld	(SEGMENT),a
	ld	a,e
	or	a
	jp	nz,IPARM
OK_SLOTSUBSEG:

/* * Convert slot+subslot to slot byte */

	ld	a,(SUBSLOT)
	cp	-1
	jr	z,OK_MAKESLOT

	rlca
	rlca
	and	12
	ld	b,a
	ld	a,(SLOT)
	or	b
	or	128
	ld	(SLOT),a
OK_MAKESLOT:

	ld	a,(SEGMENT)
	ld	b,a
	ld	a,(SLOT)
	ret

SLOT:
	.db	0
SUBSLOT:
	.db	0
SEGMENT:
	.db	0

EXTNUM_TERM:
	call	EXT8
	ret	nc
IPARM:
	ld	b,E_IPARM
	ld	c,_TERM
	jp	BDOS
__endasm;
