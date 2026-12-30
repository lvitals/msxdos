#include "kernel.h"

__asm
	.globl	Q_NC_DISK_ERR, Q_C_DISK_ERR, Q_DISK_ERR, Q_GO_ABORT, Q_GO_EXIT, GE_BANK_VAR
	.text
Q_NC_DISK_ERR:
	or	a	/* Clear carry => don't allow ignore */
	jr	Q_DISK_ERR

Q_C_DISK_ERR:
	scf	/* Set carry => don't allow ignore */

Q_DISK_ERR:

/* This routine is called when an error  has  been  received  from  a  unit */
/* handler  or  generated within MSX-DOS. If the media check timeout (UD_TIME) */
/* is non-zero then it will be set to one to ensure that the  next  access  to */
/* this  unit  (such  as  a  retry) will do a BUILD UPB call.  If the error is */
/* ".NOUPB" then this will automatically be retried without asking the user. */

/* While the user's routine is called, the standard I/O  redirection  flags */
/* ("IO_RDR")  are  temporarily cleared, and restored afterwards. This ensures */
/* that disk errors always go to the console. */

/* Entry:         A = Error code */
/* Carry = Set if IGNORE not allowed (if entered at DISK_ERR only) */
/* HL = Address of unit descriptor */
/* B:DE = Sector on which error occurred (-1 if invalid) :FAT16 */
/* Returns:    Z-flag   set (and A=0) => RETRY */
/* clear (and A=1) => IGNORE */
/* (ABORT will not return) */
/* Preserves:  BC,DE,HL,IX,AF',BC',DE',HL' */
/* Corrupts:   AF */

/* Assumes:     UD_TIME=UD_PHYSICAL_UNIT+1 */

	push	bc
	push	de
	push	hl
	exx
	push	hl	/* Must save all registers */
	push	de
	push	bc
	exx
	ex	af,af
	push	af
	ex	af,af
	push	ix

	push	af
	ld	c,0	/* Initialise flags, and set */
	jr	nc,ignore_ok	/* the ignore flag if ignore */
	set	1,c	/* is not allowed. */
ignore_ok:
	ld	a,(DSK_RW)
	or	a	/* Set the "write error" flag */
	jr	z,read_error	/* if the error was while */
	set	0,c	/* writing. */
read_error:
	ld	a,b
	ld	(ERR_EX_SECTOR),a
	and	d
	and	e	/* If sector number is not */
	inc	a	/* 0FFh:0FFFFh then set the sector */
	jr	z,sector_invalid	/* valid flag. */
	ld	a,(DIO_SEC_HI)	/* (There is no room for bits 24-31: */
	or	a	/* then it is not reported) */
	jr	nz,sector_invalid
	set	4,c	/* Set extended sector valid flag. */
	inc	b	/* If sector number is less than */
	dec	b	/* 10000h then set sector */
	jr	nz,sector_invalid	/* valid flag. */
	set	3,c
sector_invalid:
	push	ix
	push	hl
	pop	ix
	ld	b,(ix+UD_PHYSICAL_UNIT)
	bit	UF_DBD,(ix+UD_DFLAGS)
	jr	nz,err_no_upb
	ld	a,(ix+UD_TIME)	/* If UD_TIME is non-zero (UPB is defined) then set it to */
	or	a	/* one to force a BUILD UPB before next access. */
	jr	z,err_no_upb
	ld	(ix+UD_TIME),1
err_no_upb:
	pop	ix

	pop	af
	cp	E_STOP	/* If STOP key pressed then abort */
	jr	z,stop_abort	/* without further ado. */

	cp	E_NOUPB	/* If error code is .NOUPB then */
	jr	z,force_retry	/* jump to retry it without */
/* asking the user. */

	cp	E_IFAT	/* If it is .IFAT then set the */
	jr	nz,not_auto_abort	/* flag to suggest an auto- */
	set	2,c	/* matic abort. */
not_auto_abort:

	push	af	/* Look the error code up in */
	ld	hl,OLD_ERR_TAB-1	/* a table for translating */
old_err_loop:
	inc	hl	/* to the old MSX-DOS 1.0 */
	cp	(hl)	/* compatible errors. */
	inc	hl
	jr	z,got_old_err
	bit	7,(hl)	/* Use default error if not */
	jr	z,old_err_loop	/* found in the table. */
got_old_err:
	ld	a,(hl)
	add	a,a
	bit	0,c
	jr	z,not_old_write	/* If it is a write error then */
	inc	a	/* set bit zero. */
not_old_write:
	bit	2,c
	jr	z,not_old_auto	/* If it is an auto-abort */
	set	7,a	/* error then set bit-7. */
not_old_auto:
	ex	af,af	/* Put old error in A' */
	pop	af

	ld	h,(iy+IY_IO_RDR)	/* Save current setting of */
	push	hl	/* I/O redirection flags */
	ld	(iy+IY_IO_RDR),0	/* and clear them. */
	push	af
	push	iy
	ld	hl,(KDSK_VECT)	/* Call the user's routine. */
	call	Q_GO_EXIT
	pop	iy
	pop	bc	/* B := error code */
	pop	hl	/* Restore I/O redirection */
	ld	(iy+IY_IO_RDR),h	/* flags. */

	dec	a
	cp	3	/* Check that response is OK */
	jr	c,got_response	/* and if not, set it to 0 */
	xor	a	/* to force an ABORT. */
	jr	got_response

force_retry:
	ld	a,1
got_response:
	pop	ix
	ex	af,af
	pop	af
	ex	af,af
	exx
	pop	bc
	pop	de
	pop	hl
	exx

	pop	hl
	or	a	/* If response was ABORT then */
	jr	z,disk_abort	/* jump to do the abort. */

	pop	de
	pop	bc
	dec	a	/* Set Z-flag (& A=0) if RETRY */
	ret

disk_abort:
	ld	a,E_ABORT	/* ABORT - so get error code */
stop_abort:
	push	af
	push	hl
	ex	(sp),ix
	res	UF_LCK,(ix+UD_FLAGS)	/* Mark drive as unlocked */
	ex	(sp),ix
	pop	hl
	call	Q_INV_UD	/* Invalidate buffers for this */
	pop	af	/* drive. */

Q_GO_ABORT:
	ld	hl,(KAB_VECT)
Q_GO_EXIT:

/* This routine calls various exit routines in user address space. */

/* PUT_USER restores the user slot in page 1 too, but the caller may be code */
/* running in bank 4 or 6 of the kernel ROM in page 1 (e.g. the FCB functions): */
/* so if the kernel ROM is in page 1, the main bank is selected while the exit */
/* routine runs (it may do BDOS calls that need it, e.g. _EXPLAIN), and the ROM */
/* and its bank are restored when the exit routine returns. */

/* Entry:  HL = Address of exit routine */

	push	hl	/* Save exit routine address */
	push	af
	push	bc
	ld	a,(MASTER_SLOT)
	ld	c,a
	in	a,(0xA8)	/* Is the kernel ROM in page 1? */
	rrca
	rrca
	xor	c	/* Compare the primary slot */
	and	3
	jr	nz,ge_no_rom
	bit	7,c
	jr	z,ge_is_rom
	ld	a,c	/* If expanded, compare also */
	and	3	/* the secondary slot */
	ld	hl,0xFCC5	/* (from SLTTBL). */
	add	a,l
	ld	l,a
	ld	a,(hl)
	xor	c
	and	12
	jr	z,ge_is_rom
ge_no_rom:
	ld	a,0xFF	/* FFh = kernel ROM not in page 1 */
	jr	ge_save
ge_is_rom:
	bit	6,c	/* A kernel loaded into RAM shares */
	jr	z,ge_rom_slot	/* the slot with the TPA: it is in */
	ld	a,(P1_SEG)	/* page 1 only if the segment there */
GE_BANK_VAR:
	ld	hl,0	/* is its current bank (the variable */
	cp	(hl)	/* is patched in when it is staged). */
	jr	nz,ge_no_rom
ge_rom_slot:
	ld	a,(MAIN_BANK)
	ld	c,a
	ld	a,(0x40FF)	/* A := current bank (bank id byte) */
	ld	b,a
	ld	a,c
	call	CHGBNK	/* Select the main bank */
	ld	a,b
ge_save:
	ld	l,a	/* L := bank to restore */
	pop	bc
	pop	af
	ex	(sp),hl	/* (SP) := bank, HL := exit routine */
	push	hl
	ld	hl,Q_GE_RESTORE	/* Exit routine will return to */
	ex	(sp),hl	/* PUT_BDOS, which will return */
	push	hl	/* to ge_restore. */
	ld	hl,MM_ENTER
	ex	(sp),hl
	push	hl
	ld	hl,(ERR_EX_SECTOR)
	ld	h,0
	jp	MM_LEAVE

OLD_ERR_TAB:
	.db	E_WPROT, 0x0	/* Table for translating new */
	.db	E_NRDY, 0x1	/* error codes into the old */
	.db	E_DATA, 0x2	/* style error codes for */
	.db	E_SEEK, 0x3	/* MSX-DOS 1.0 compatible */

	.db	E_RNF, 0x4	/* disk error handlers. */
	.db	E_WRERR, 0x5
	.db	E_DISK, 0x6
	.db	E_DISK, 0x7
	.db	E_DISK, 0x8
	.db	E_NDOS, 0x9
	.db	E_NCOMP, 0xA
	.db	E_UFORM, 0xB
	.db	E_NOUPB, 0xC
	.db	0, 0x86	/* Default error */
__endasm;
