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
SECBUF = 0xF34D	/* -> a sector buffer; then two more */
DPBLST = 0xF355
DI_BUFFER = 0x8000	/* where it is read: it is free now */
DI_MAX = 0x2000		/* more than what there is to read */

/* HL = JBDOS, a page.  If the Disk ROM is a DOS 1 one, our kernel takes the
 * place of the resident part of IO.SYS, which it does not need, and its second
 * part the one of the FAT buffers of the Disk ROM but one; then it loads COMMAND.COM and does
 * not come back.  With a DOS 2 Disk ROM, with the kernel of this system in a
 * cartridge (which has more than FAT12), or if it cannot be read, the one
 * of the Disk ROM goes on, with IO.SYS: HL and (0006h) are JBDOS. */
DOS1_INSTALL:
	ld	a,0xC3	/* the jumps of page 0 */
	ld	(0),a
	ld	(5),a
	ld	(6),hl
	ld	a,(DOS_VER)
	or	a
	ret	nz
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
	ld	c,0x0D	/* the Disk ROM writes what it has */
	call	P3BDOS
	/* The second part: in the FAT buffers the Disk ROM does not need */
	/* any more, or below everything. */
	call	DI_FATS
	jr	c,DI_ONE
	call	DI_BELOW
	push	de
	ld	de,(HIMEM)
	or	a
	sbc	hl,de
	add	hl,de
	pop	de
	jr	nc,DI_PLACED
DI_ONE:
	ld	de,0
	ld	hl,(DOSHIM)
	call	DI_BELOW
DI_PLACED:
	ld	a,h
	cp	0xC0	/* its stack must be in page 3 */
	jp	c,DI_NONE
	ld	sp,0xF51F	/* the BASIC line buffer: IO.SYS disappears */
	push	de
	push	hl
	/* The first one: below the slot routines the Disk ROM has from */
	/* DOSHIM to HIMEM, or below the second part. */
	ld	de,(DOSHIM)
	or	a
	sbc	hl,de
	add	hl,de
	jr	c,DI_LOW
	ex	de,hl
DI_LOW:
	ld	de,D1K_PART1
	or	a
	sbc	hl,de
	ld	l,0
	pop	de
	push	de
	push	hl
	ld	a,h	/* what each address moves, by its page */
	sub	0x80
	ld	b,a
	ld	a,d
	sub	0x80+(D1K_PART2>>8)
	ld	c,a
	ld	hl,(DI_BUFFER)
	ld	de,DI_BUFFER+2
	add	hl,de
	dec	de
DI_RELOC:
	ld	a,(hl)	/* the distance to the next address */
	inc	hl
	or	a
	jr	z,DI_MOVE
	push	af
	add	a,e
	ld	e,a
	jr	nc,DI_THERE
	inc	d
DI_THERE:
	pop	af
	inc	a	/* 255: none here */
	jr	z,DI_RELOC
	ld	a,(de)
	cp	0x80+(D1K_PART2>>8)
	jr	c,DI_FIRST
	add	a,c
	jr	DI_ADDED
DI_FIRST:
	add	a,b
DI_ADDED:
	ld	(de),a
	jr	DI_RELOC
DI_MOVE:
	pop	de
	push	de
	ld	hl,DI_BUFFER+2
	ld	bc,D1K_PART1
	ldir
	ld	hl,(DI_BUFFER)
	ld	bc,-D1K_PART2
	add	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
	pop	de
	push	hl
	ld	hl,DI_BUFFER+2+D1K_PART2
	ldir
	pop	hl
	pop	de
	ld	l,D1K_INSTALL
	jp	(hl)
/* HL := the page where the second part may be, to end at HL or before */
DI_BELOW:
	push	de
	ld	de,(DI_BUFFER)
	ld	a,d
	sub	D1K_PART2>>8
	ld	d,a
	or	a
	sbc	hl,de
	ld	l,0
	pop	de
	ret

/* The FAT buffers of the Disk ROM, one for each drive, each after its state
 * byte.  One is enough for our kernel.  The first ones are given to the TPA
 * only if they are surely nothing else: they start at HIMEM, 1537 bytes
 * each (3 sectors, what a floppy needs), one after the other, all the
 * drives have theirs there, and the last one has that size too.  Otherwise
 * each drive keeps its own.
 * HL := the first byte in use; DE := the buffer to share.  Carry: none. */
DI_FATS:
	ld	hl,DRVTBL
	ld	b,4
	xor	a
DF_COUNT:
	add	a,(hl)
	inc	hl
	inc	hl
	djnz	DF_COUNT
	cp	9
	jr	nc,DF_NONE
	ld	c,a	/* the drives */
	or	a
	jr	z,DF_NONE
	ld	b,a	/* those not found yet */
	ld	de,(HIMEM)
	inc	de
DF_NEXT:
	push	bc
	ld	b,c
	ld	hl,DPBLST
DF_DRIVE:
	push	hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	add	a,19	/* D_FBUF of its DPB */
	ld	l,a
	jr	nc,DF_DPB
	inc	h
DF_DPB:
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	or	a
	sbc	hl,de
	pop	hl
	jr	z,DF_FOUND
	inc	hl
	inc	hl
	djnz	DF_DRIVE
	pop	bc
	jr	DF_NONE
DF_FOUND:
	pop	bc
	dec	b
	jr	z,DF_LAST
	ld	hl,1537
	add	hl,de
	ex	de,hl
	jr	DF_NEXT
DF_LAST:
	ld	hl,SECBUF	/* the three sector buffers after it */
	ld	b,3
DF_AFTER:
	push	hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	or	a
	sbc	hl,de
	jr	c,DF_SMALL
	push	de
	ld	de,1536
	sbc	hl,de
	pop	de
DF_SMALL:
	pop	hl
	jr	c,DF_NONE
	inc	hl
	inc	hl
	djnz	DF_AFTER
	ld	h,d
	ld	l,e
	dec	hl
	or	a
	ret
DF_NONE:
	scf
	ret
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
