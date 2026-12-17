#include "tools.h"

__asm
	.text
	jp	START

	.db	13
USAGE_S:
	.ascii	"FASTOUT - Enable or disable the fast STROUT mode"
	.db	13, 10
	.db	13, 10
	.ascii	"When fast STROUT mode is enabled, MSX-DOS functions STROUT and ZSTROUT"
	.db	13, 10
	.ascii	"will print strings faster, but string length will be limited to"
	.db	13, 10
	.ascii	"511 characters (longer strings will be truncated)."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: FASTOUT [ON|OFF]"
	.db	13, 10
	.db	0x1A
	.db	0

START:
	call	CHK_MSXDOS

	ld	de,L_BUF
	ld	a,1
	call	EXTPAR
	jr	nz,FOUND_PARAMS

	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	5
	ld	b,a
	ld	c,_TERM
	jp	5
FOUND_PARAMS:

/* --- Set value */

	ld	hl,L_BUF
	call	CHKONOFF
	ld	b,a
	ld	a,1
	ld	c,_FOUT
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

/* --- Get current value */

DO_GET:
	xor	a
	ld	c,_FOUT
	call	5
	ld	d,b
	ld	b,a
	ld	c,_TERM
	jp	nz,5
	ld	b,d

	push	bc
	ld	de,INFO_MSG
	ld	c,_ZSTROUT
	call	5
	pop	af
	or	a
	ld	de,OFF_S
	jr	z,DO_INFO
	ld	de,ON_S
DO_INFO:
	ld	c,_ZSTROUT
	call	5

	ld	b,a
	ld	c,_TERM
	jp	5

INFO_MSG:
	.ascii	"Fast STROUT mode is currently "
	.db	0
ON_S:
	.ascii	"ON"
	.db	13, 10, 0
OFF_S:
	.ascii	"OFF"
	.db	13, 10, 0

L_BUF:
__endasm;
