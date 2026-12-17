#include "tools.h"

__asm
	.globl	PRPAD
	.text
/* Prints a string which is padded with spaces at right */
/* (modifies the string by appending a 0 byte over the first padding space) */

/* Input: HL = String address */
/* BC = String length */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

PRPAD:
	ld	a,b
	or	c
	ret	z	/* Do nothing if BC=0 */
	push	hl
	add	hl,bc
PRPAD_LOOP:
	dec	hl
	ld	a,(hl)
	cp	32
	jr	nz,PRPAD_FOUND
	dec	bc
	ld	a,b
	or	c
	jr	nz,PRPAD_LOOP
	pop	hl
	ret	/* Do nothing if the string was just spaces */

PRPAD_FOUND:
	inc	hl
	ld	(hl),0

	pop	de
	ld	c,_ZSTROUT
	jp	BDOS
__endasm;
