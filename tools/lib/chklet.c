#include "tools.h"

__asm
	.globl	CHKLET
	.text
/* Check a parameter that must be a drive letter. */
/* If it is not a valid drive letter, terminate program with "Invalid parameter" error. */

/* Input:  HL = Pointer to zero-terminated parameter */
/* Output: A=Drive letter (1=A:, 2=B:, etc) */
/* Corrupts AF, HL */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

CHKLET:
	ld	a,(hl)
	or	32
	cp	97
	jp	c,IPARM
	cp	104+1
	jp	nc,IPARM
	push	af
	inc	hl
	ld	a,(hl)
	cp	58
	jp	nz,IPARM
	inc	hl
	ld	a,(hl)
	or	a
	jp	nz,IPARM

	pop	af
	sub	97-1
	ret

IPARM:
	ld	b,E_IPARM
	ld	c,_TERM
	jp	BDOS
__endasm;
