#include "tools.h"

__asm
	.globl	CHK_MSXDOS
	.text
/* Checks that msxdos 3 is running and that MSXDOS.SYS 2.0 is loaded. */
/* If so, returns normally; otherwise, terminates program. */
/* Corrupts AF, BC, DE. */


#ifdef COM_FILE
BDOS = 5
#else
BDOS = 0xF37D
#endif

CHK_MSXDOS:
	ld	b,0x5A
	ld	hl,0x1234
	ld	de,0xABCD
	ld	c,_DOSVER
	ld	ix,0
	call	BDOS
	push	de

	ld	de,BADKER_MSG
	ld	a,b
	cp	2
	jr	c,CHK_MSXDOS_ERR
	push	ix
	pop	bc
	ld	a,b
	cp	1	/* MSXDOS_ID */
	jr	nz,CHK_MSXDOS_ERR
	ld	a,c
	cp	3
	jr	c,CHK_MSXDOS_ERR

	pop	bc
	ld	de,BADSYS_MSG
	ld	a,b
	cp	2
	ret	nc

CHK_MSXDOS_ERR:
	ld	c,_STROUT
	call	BDOS
	ld	c,_TERM0
	jp	BDOS

BADKER_MSG:
	.ascii	"*** This program requires MSXDOS 3.0 or later"
	.db	13, 10, 36
BADSYS_MSG:
	.ascii	"*** Bad version of MSXDOS.SYS, version 2.0 or later is required"
	.db	13, 10, 36
__endasm;
