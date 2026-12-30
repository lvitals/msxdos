/* AsmCall: call a routine with the registers of a Z80_registers, and get
 * the registers it comes back with.
 *   address   the routine
 *   regs      the registers going in and coming out
 *   in, out   which ones: REGS_NONE, REGS_AF, REGS_MAIN (AF, BC, DE, HL)
 *             or REGS_ALL (with IX and IY)
 *   altAf     AF' going in */
#include "asmcall.h"

byte ASMRUT[4];		/* the jump to the routine */
byte OUT_FLAGS;

__asm
	.text
	.globl	AsmCallAlt
AsmCallAlt:
; Patch ASMRUT[0] with the JP opcode every call. Harmless if already set,
; and avoids relying on initialized-globals support in the CRT0.
	ld	a,0xC3
	ld	(ASMRUT),a

	push	ix
	ld	ix,4
	add	ix,sp
	ld	e,(ix+8)	; Alternate AF
	ld	d,(ix+9)
	ex	af,af
	push	de
	pop	af
	ex	af,af
	ld	l,(ix)	; HL=Routine address
	ld	h,(ix+1)
	ld	e,(ix+2)	; DE=regs address
	ld	d,(ix+3)
	ld	a,(ix+6)
	ld	(OUT_FLAGS),a
	ld	a,(ix+4)	; A=in registers detail

	ld	(ASMRUT+1),hl

	push	de
	or	a
	jr	z,ASMRUT_DO

	push	de
	pop	ix	; IX=&Z80regs

	exx
	ld	l,(ix)
	ld	h,(ix+1)	; AF
	dec	a
	jr	z,ASMRUT_DOAF
	exx

	ld	c,(ix+2)	; BC, DE, HL
	ld	b,(ix+3)
	ld	e,(ix+4)
	ld	d,(ix+5)
	ld	l,(ix+6)
	ld	h,(ix+7)
	dec	a
	exx
	jr	z,ASMRUT_DOAF

	ld	c,(ix+8)	; IX
	ld	b,(ix+9)
	ld	e,(ix+10)	; IY
	ld	d,(ix+11)
	push	de
	push	bc
	pop	ix
	pop	iy

ASMRUT_DOAF:
	push	hl
	pop	af
	exx

ASMRUT_DO:
	call	ASMRUT

; ASMRUT: call    0

	ex	(sp),ix	; IX to stack, now IX=&Z80regs
	ex	af,af	; Alternate AF

	ld	a,(OUT_FLAGS)
	or	a
	jr	z,CALL_END

	exx	; Alternate HLDEBC
	ex	af,af	; Main AF
	push	af
	pop	hl
	ld	(ix),l
	ld	(ix+1),h
	exx	; Main HLDEBC
	ex	af,af	; Alternate AF
	dec	a
	jr	z,CALL_END

	ld	(ix+2),c	; BC, DE, HL
	ld	(ix+3),b
	ld	(ix+4),e
	ld	(ix+5),d
	ld	(ix+6),l
	ld	(ix+7),h
	dec	a
	jr	z,CALL_END

	exx	; Alternate HLDEBC
	pop	hl
	ld	(ix+8),l	; IX
	ld	(ix+9),h
	push	iy
	pop	hl
	ld	(ix+10),l	; IY
	ld	(ix+11),h
	exx	; Main HLDEBC

	ex	af,af
	pop	ix
	ret

CALL_END:
	ex	af,af
	pop	hl
	pop	ix
	ret

; OUT_FLAGS:	.db	#0
__endasm;

/* A DOS function, through the entry at 0005h, or the one the program puts
 * here (tools/lib/dos2on1.c) */
uint dosentry = 0x0005;

void
DosCall(byte function, Z80_registers *regs, register_usage in, register_usage out)
{
	regs->Bytes.C = function;
	AsmCall(dosentry, regs, in < REGS_MAIN ? REGS_MAIN : in, out);
}
