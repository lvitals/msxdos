/* The ROM header: the first 256 bytes of every bank. The entries up to
 * 404Dh are called from outside the ROM and never move; the bank call
 * routines must be at the same place in every bank, because the bank
 * changes under them. Built once per bank (BANK), only the copy of
 * bank 0 exports its names. */
#include "kernel.h"

__asm
#if BANK == 0
	.globl	ROMST_, DRVENT, D_DOSVER, A_EXTBIO, JPIX, JPHL
	.globl	CHGBNK_KEEP_AF, C4PBK
	.globl	DV_TIRQ, A_TIME_IRQ, HEADEND, DKRWENT, MTOFFENT
#endif
	.text
ROMST_:
	.ascii	"AB"
	.dw	DOINIT			; start-up
	.dw	STATEMENT		; BASIC statement handler
	.dw	BASDEV_CHK		; BASIC device handler
	.dw	0, 0, 0, 0

; disk driver entries
DRVENT:
DKRWENT:
	jp	DIO_ENTRY		; sector read and write
	jp	CHG_ENTRY		; disk change
	jp	DPB_ENTRY		; disk parameter block
	jp	CHO_ENTRY		; format choice string
	jp	FMT_ENTRY		; format
MTOFFENT:
	jp	MOF_ENTRY		; motor off

	jp	BASIC			; the BASIC command of the shell
	scf				; the FORMAT command of the shell
	jp	D_FORMAT
	jp	D_MTOFF			; motor off on every drive
	nop
	jp	GSLT1			; 402Dh

	ld	hl,(DOSHIM)		; version 1 init entry
	ret
	jp	BIOS_STAT		; version 1 status entry
	nop
D_DOSVER:
	.dw	S_DOSVER		; version string
	.dw	0

	ld	a,(hl)			; 403Ch: read a byte of a bank (HL),
	ret				; through calbnk
	ret
	jp	callb0			; 403Fh
	jp	calbnk			; 4042h
	jp	GWRK			; 4045h
	jp	caldrv			; 4048h
	jp	callb0_ix_iy		; 404Bh

; Extended BIOS: the code in bank 1 comes back with bit 0 of IY set when
; the old hook is to be called too
A_EXTBIO:
	ld	ix,B1V_MAPBIO
	ex	af,af
	xor	a
	call	calbnk
	ex	af,af
	push	iy
	pop	af
	jr	nc,extb_ret
	ex	af,af
	jp	FCALSAV
extb_ret:
	ex	af,af
	ret

JPHL	= .+1
JPIX:
	jp	(ix)

; Call the routine at (BK4_ADD) in the disk driver; AF, BC, DE, HL and
; IY go to the routine
caldrv:
	ld	ix,(BK4_ADD)
	ex	af,af
	ld	a,DV_BANK
	jr	calbnk

; Switch to bank 0 and keep AF: for the page 3 hooks, called with any
; bank in page 1
CHGBNK_KEEP_AF:
	push	af
	xor	a
	call	CHGBNK
	pop	af
	ret

	.org	0x78, 0xFF
	jp	BIOS_IN			; version 1 input entry

	.ascii	"DOS3"			; 407Bh: this kernel
	.db	0
	.org	0x80, 0xFF

; As callb0, with IX and IY from (TMP_IX) and (TMP_IY)
callb0_ix_iy:
	ld	ix,(TMP_IX)
	ld	iy,(TMP_IY)
	jr	callb0

	.org	0x8F, 0xFF
	jp	BIOS_OUT		; version 1 output entry

; Call the routine at (BK4_ADD) in bank 4, or in bank 6 when bit 15 of
; the address is set. IY is the base of the kernel variables; every
; register but IX and the alternate ones goes to the routine
C4PBK:
	ld	iy,RAM_BASE
	ex	af,af
	push	hl
	ld	hl,BK4_ADD+1
	ld	a,(hl)
	res	7,(hl)
	pop	hl
	rlca
	sbc	a,a
	and	2
	or	4
	jr	callb0_cmn

; Call the routine at (BK4_ADD) in the main bank (0, or 3 in MSX-DOS 1
; mode) and come back to this bank; every register but the alternate
; ones goes to the routine
callb0:
	ex	af,af
	ld	a,(MAIN_BANK)
	push	ix
	exx
	pop	hl
	exx
callb0_cmn:
	ld	ix,(BK4_ADD)
	jr	calbnk

; Timer interrupt of the driver
DV_TIRQ:
	ex	af,af
	ld	a,DV_BANK
	ld	ix,DRIVER_TIMI_ENTRY

; Call a routine of another bank and come back to this one
;   A = bank, IX = routine, AF' = AF for the routine, HL' = IX for the
;   routine; BC, DE, HL and IY go to the routine
calbnk:
	exx
	ld	e,a
	ld	a,(BNK_ID)
	push	af
	call	cbnk_ret_to_ix
	ex	af,af
	pop	af
	call	CHGBNK			; back to the bank of the caller
	ex	af,af
	ret
cbnk_ret_to_ix:
	push	hl
	ex	(sp),ix
	ld	a,e
	exx
	call	CHGBNK
	ex	af,af
	ret				; to the routine

; Timer interrupt: the work of the system is in bank 0
A_TIME_IRQ:
	push	af			; VDP status
	ld	a,(BNK_ID)
	push	af
	xor	a
	call	CHGBNK
	call	TIMINT
	pop	af
	call	CHGBNK
	pop	af
	ret

; The start-up of a cartridge: this kernel is never one (it runs in RAM,
; and its banks there lose the "AB"), so there is nothing to do.
DOINIT:
	ret
HEADEND:
	.org	0xFE, 0xFF
	.db	KERNEL_BANKS		; 40FEh
	.db	BANK			; 40FFh
__endasm;
