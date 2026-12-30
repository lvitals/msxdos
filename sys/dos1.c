/* The code that puts the DOS 1 kernel (kernel/dos1) in its place.  It is
 * transient, like overlay.c.  The kernel is at the end of MSXDOS.SYS, after
 * the seven banks, as "dostool relocs" makes it: its size, itself linked at
 * 8000h and the addresses to correct.  IO.SYS has no room for it: the boot
 * sector loads 15872 bytes of it at most. */
#include "sys.h"

__asm
	.globl	DOS1_INSTALL
	.text
P3BDOS = 0xF37D
DI_BUFFER = 0x8000	/* where it is read: it is free now */
DI_MAX = 0x2000		/* more than what there is to read */

/* HL = JBDOS, a page: the kernel goes right below it, if the Disk ROM is a
 * DOS 1 one.  HL := the DOS entry for (0006h): its own one, or still JBDOS.
 * With a DOS 2 Disk ROM, with the kernel of this system in a cartridge (which
 * has more than FAT12), or if it cannot be read, the one of the Disk ROM
 * goes on.  The jump at 0005h is set too. */
DOS1_INSTALL:
	call	DI_KERNEL
	ld	a,0xC3	/* the jumps of page 0 */
	ld	(0),a
	ld	(5),a
	ld	(6),hl
	ret
DI_KERNEL:
	ld	a,(DOS_VER)
	or	a
	ret	nz
	ld	a,h
	cp	0xC2	/* its stack must be in page 3 */
	ret	c
	push	hl
	ld	b,4
	ld	hl,0x407B
	ld	de,DI_SIGN
DI_SIGNED:
	push	bc
	push	de
	push	hl
	ld	a,(MASTER_SLOT)
	call	RDSLT
	ei
	pop	hl
	pop	de
	pop	bc
	ld	c,a
	ld	a,(de)
	inc	de
	inc	hl
	cp	c
	jr	nz,DI_READ	/* a DOS 1 one */
	djnz	DI_SIGNED
DI_NONE:
	pop	hl
	ret
DI_READ:
	/* The error vectors of the Disk ROM still lead into the boot sector: */
	/* CTRL+C or a disk error would jump anywhere.  In case its kernel stays, */
	/* CTRL+C goes to 0000h and an error aborts; ours sets its own ones. */
	ld	d,0
	pop	hl
	push	hl
	ld	l,9	/* DSK_ERRV (sys.c), in the page of the BDOS jump */
	ld	(0xF323),hl
	ld	(hl),13
	inc	l
	ld	(hl),h
	inc	l	/* BRK_ERRV */
	ld	(0xF325),hl
	ld	(hl),d
	inc	l
	ld	(hl),d
	inc	l
	ld	(hl),0x0E	/* ld c,2; ret */
	inc	l
	ld	(hl),2
	inc	l
	ld	(hl),0xC9
	ld	de,DI_FCB
	ld	c,_FOPEN
	call	P3BDOS
	inc	a
	jr	z,DI_NONE
	ld	de,DI_BUFFER
	ld	c,_SETDTA
	call	P3BDOS
	ld	hl,1	/* one-byte records, from 1C000h */
	ld	(DI_FCB+14),hl
	ld	hl,0xC000
	ld	(DI_FCB+33),hl
	ld	hl,1
	ld	(DI_FCB+35),hl
	ld	hl,DI_MAX
	ld	de,DI_FCB
	ld	c,_RDBLK
	call	P3BDOS
	ld	bc,(DI_BUFFER)
	or	a	/* all of it was read? */
	sbc	hl,bc
	jr	c,DI_NONE
	jr	z,DI_NONE
	ld	hl,DI_BUFFER+2
	ld	de,DI_SIGN2
	ld	b,DI_SIGN2_END-DI_SIGN2
DI_CHECK:
	ld	a,(de)
	cp	(hl)
	jr	nz,DI_NONE
	inc	de
	inc	hl
	djnz	DI_CHECK
	pop	hl
	ld	bc,(DI_BUFFER)
	or	a
	sbc	hl,bc	/* (whole pages) */
	push	hl
	ex	de,hl
	ld	hl,DI_BUFFER+2
	ldir
	pop	de
	push	de
	ld	a,d
	sub	0x80	/* the page it is linked at */
	ld	b,a
	dec	de
DI_RELOC:
	ld	a,(hl)	/* the distance to the next address */
	inc	hl
	or	a
	jr	z,DI_MOVED
	add	a,e
	ld	e,a
	jr	nc,DI_ADD
	inc	d
DI_ADD:
	ld	a,(de)
	add	a,b
	ld	(de),a
	jr	DI_RELOC
DI_MOVED:
	pop	hl
	push	hl
	ld	l,D1K_INSTALL
	call	DI_HL
	pop	hl
	ld	l,D1K_ENTRY
	ret
DI_HL:
	jp	(hl)
DI_SIGN:
	.ascii	"DOS3"
DI_SIGN2:
	.ascii	"MSXD1K"
DI_SIGN2_END:
DI_FCB:
	.db	0
	.ascii	"MSXDOS  SYS"
	.ds	37-12
	.p2align	8	/* REF must still start on a 256-byte boundary. */
__endasm;
