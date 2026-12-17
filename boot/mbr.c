/* The MBR of an msxdos disk (SD card or IDE): the code of sector 0, which
 * the boot firmware (firmware/core.c) loads at C000h and jumps to with
 * IX = its descriptor.  As the MBR of a PC, it knows no filesystem: it
 * moves itself to C200h, loads the first sector of the active partition
 * at C000h and runs it.  That boot sector is a FAT one, which begins with
 * the jump of a PC (EBh, displacement): its code is where the jump goes
 * (C03Eh for an msxdos one, boot/bootsect.c), entered with Cy set, A =
 * the device and IX = the descriptor, whose base (+14) is now the first
 * sector of the partition.
 *
 * Only the code is here (at most 440 bytes): mkdsk and INSTALL.COM put it
 * before the disk signature and the partition table. */

__asm
BDOS	= 0xF37D
DIRIN	= 0x08
STROUT	= 0x09
BOOTSEC	= 0xC000
TABLE	= 0xC200+446	/* the partition table, once moved */
D_JREAD	= 8	/* the descriptor */
D_PART	= 14

	.text
	jr	mbr_move	/* the jump the firmware wants at the start */
mbr_move:
	ld	hl,BOOTSEC	/* to C200h: the boot sector goes at C000h */
	ld	de,0xC200
	ld	bc,512
	ldir
	jp	mbr_main

mbr_main:
	push	ix
	pop	hl
	ld	de,D_JREAD
	add	hl,de
	ld	(mbr_read+1),hl
	ld	hl,TABLE	/* the active partition */
	ld	b,4
mbr_scan:
	ld	a,(hl)
	cp	0x80
	jr	z,mbr_found
	ld	de,16
	add	hl,de
	djnz	mbr_scan
	ld	de,mbr_noact
	jr	mbr_fail
mbr_found:
	ld	de,8	/* its first sector */
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	push	bc
	push	de
	ld	hl,BOOTSEC	/* (the base is still 0) */
	ld	a,1
	call	mbr_read
	pop	de
	pop	bc
	or	a
	ld	hl,mbr_ioerr
	jr	nz,mbr_fail_hl
	ld	hl,BOOTSEC+510	/* a boot sector, with the jump of a PC */
	ld	a,(hl)	/* to its code, past the BPB */
	cp	0x55
	jr	nz,mbr_nosys
	inc	hl
	ld	a,(hl)
	cp	0xAA
	jr	nz,mbr_nosys
	ld	a,(BOOTSEC)
	cp	0xEB
	jr	nz,mbr_nosys
	ld	a,(BOOTSEC+1)
	cp	0x1C
	jr	c,mbr_nosys
	cp	0x80
	jr	nc,mbr_nosys
	ld	(ix+D_PART),e	/* its sectors from now on */
	ld	(ix+D_PART+1),d
	ld	(ix+D_PART+2),c
	ld	(ix+D_PART+3),b
	ld	l,a
	ld	h,0
	ld	de,BOOTSEC+2
	add	hl,de
	ld	a,(ix+19)	/* the device */
	scf
	jp	(hl)

mbr_nosys:
	ld	de,mbr_nosys_s
	jr	mbr_fail
mbr_fail_hl:
	ex	de,hl
/* The message at DE; a key starts the machine again (ESC held, BASIC) */
mbr_fail:
	ld	c,STROUT
	call	BDOS
	ld	de,mbr_key
	ld	c,STROUT
	call	BDOS
	ld	c,DIRIN
	call	BDOS
	di
	jp	0

mbr_read:
	jp	0

mbr_noact:
	.ascii	"\r\nNo active partition$"
mbr_ioerr:
	.ascii	"\r\nDisk read error$"
mbr_nosys_s:
	.ascii	"\r\nMissing operating system$"
mbr_key:
	.ascii	"\r\nPress a key to restart (ESC: BASIC)\r\n$"
__endasm;
