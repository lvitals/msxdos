#include "tools.h"

__asm
	.globl	CHKONOFF
	.text
/* Check a string that must be either "on" or "off". */
/* If it is none of these, terminate program with "Invalid parameter" error. */

/* Input:  HL = Pointer to zero-terminated parameter */
/* Output: A=0, Z if "off"; A=FFh, NZ if "on" */
/* Corrupts AF, HL */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

CHKONOFF:
	ld	a,(hl)
	or	32
	cp	111
	jp	nz,IPARM

	inc	hl
	ld	a,(hl)
	or	32
	cp	102
	jr	nz,NO_OFF
	inc	hl
	ld	a,(hl)
	or	32
	cp	102
	jp	nz,IPARM
	inc	hl
	ld	a,(hl)
	or	a
	jp	nz,IPARM
	ret

NO_OFF:
	cp	110
	jp	nz,IPARM
	inc	hl
	ld	a,(hl)
	or	a
	jp	nz,IPARM
	dec	a
	ret

IPARM:
	ld	b,E_IPARM
	ld	c,_TERM
	jp	BDOS
__endasm;
