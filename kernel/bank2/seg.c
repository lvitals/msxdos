#include "kernel.h"

__asm
	.globl	Q_ALL_SEG, Q_FRE_SEG, Q_FRE_USER_SEG
	.text
/* This module has been moved to bank 4. */
/* Here we just keep the entry points that call the real code. */

Q_ALL_SEG:
	push	ix
	ld	ix,ALLSEG
	jr	DO_CALL

Q_FRE_SEG:
	push	ix
	ld	ix,FRESEG
	jr	DO_CALL

Q_FRE_USER_SEG:
	push	ix
	ld	ix,FREUSEG

DO_CALL:
	ld	(A_SAVE),a
	call	Q_CALL4_PRESERVE_ALT
	pop	ix
	ret
__endasm;
