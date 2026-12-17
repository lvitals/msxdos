#include "tools.h"

__asm
	.globl	BYTE2ASC
	.text
/* Convert a 8 bit number to an unterminated string */

/* Input:  A  = Number */
/* IX = Destination address */
/* Output: IX points after the generated string */
/* Modifies: C */


BYTE2ASC:
	cp	10
	jr	c,B2A_1D
	cp	100
	jr	c,B2A_2D
	cp	200
	jr	c,B2A_1XX
	jr	B2A_2XX

/* --- One digit */

B2A_1D:
	add	a,48
	ld	(ix),a
	inc	ix
	ret

/* --- Two digits */

B2A_2D:
	ld	c,48
B2A_2D2:
	inc	c
	sub	10
	cp	10
	jr	nc,B2A_2D2

	ld	(ix),c
	inc	ix
	jr	B2A_1D

/* --- Between 100 and 199 */

B2A_1XX:
	ld	(ix),49
	sub	100
B2A_XXX:
	inc	ix
	cp	10
	jr	nc,B2A_2D	/* If 1XY with X>0 */
	ld	(ix),48	/* If 10Y */
	inc	ix
	jr	B2A_1D

/* --- Between 200 and 255 */

B2A_2XX:
	ld	(ix),50
	sub	200
	jr	B2A_XXX
__endasm;
