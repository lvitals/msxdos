/* The routines the compiler calls to make and drop the frame of a
 * function, and one small routine of the kernel itself. A function of any bank calls them, so every bank has them
 * at the same address (KRT), right after the header, in KRT_SIZE bytes;
 * only the copy of bank 0 exports the names.
 *
 *   call __z80_enterb     n bytes of locals, n (1 to 255) in the byte
 *   .db  n                after the call
 *   ld hl,-n              any n; with none, call __z80_enter0
 *   call __z80_enter
 *   jp __z80_leave        back to the caller of the function, HL kept
 *   call __z80_enterr     the frame of a function whose arguments are
 *                         in BC, DE and HL: every register kept */

#include "kernel.h"

__asm
#if BANK == 0
	.globl	__z80_enter0, __z80_enter, __z80_enterb, __z80_leave
	.globl	__z80_enterr, PRINT_CALL_HELP
#endif
	.text
__z80_enterb:
	pop	de
	ld	a,(de)
	inc	de
	push	ix
	ld	ix,0
	add	ix,sp
	neg
	ld	l,a
	ld	h,0xFF
	add	hl,sp
	ld	sp,hl
	ex	de,hl
	jp	(hl)
__z80_enter0:
	ld	hl,0
__z80_enter:
	pop	de
	push	ix
	ld	ix,0
	add	ix,sp
	add	hl,sp
	ld	sp,hl
	ex	de,hl
	jp	(hl)
__z80_leave:
	ld	sp,ix
	pop	ix
	ret
__z80_enterr:
	ex	(sp),ix
	push	ix
	ld	ix,2
	add	ix,sp
	ret
; Print the text at HL, up to a zero, through the BIOS: for the CALL
; commands of banks 4 and 6, whose help texts bank 1 holds. Changes AF
; and HL. Here because, like the routines above, more than one bank
; calls its own copy.
PRINT_CALL_HELP:
	ld	a,(hl)
	or	a
	ret	z
	rst	0x18
	inc	hl
	jr	PRINT_CALL_HELP
	.org	KRT_SIZE, 0xFF		; what comes next is at KJUMP
__endasm;
