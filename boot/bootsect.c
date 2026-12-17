/* The boot sector of an msxdos disk, which starts IO.SYS in two ways.
 *
 * From a disk ROM (a floppy): the ROM loads it at C000h and calls C01Eh;
 * with carry set it loads IO.SYS at 0100h through the BDOS and jumps to
 * it, and starts Disk BASIC when the file is not on the disk.
 *
 * From the MBR of an SD card or an IDE disk (boot/mbr.c, run by the boot
 * firmware): it is the first sector of the partition, at C000h, and the
 * MBR jumps where the PC jump at its start goes, C03Eh, with IX = the
 * descriptor of the firmware.  There is no BDOS for files then: the code
 * finds IO.SYS in the root itself and reads its sectors through the
 * descriptor, which reads the sectors of the partition.  IO.SYS must be
 * one run of sectors (it is on a disk that INSTALL.COM or mkdsk made:
 * the first files of an empty disk) of 15872 bytes at most.
 *
 * mkdsk and INSTALL.COM fill in the disk parameters: offsets 0Bh to 1Dh
 * on a floppy, up to 3Dh on a partition (FAT16 and the DOS 4 fields; the
 * code from the disk ROM is not used there). */

__asm
BDOS	= 0xF37D
KBUF	= 0xF41F
DIRIN	= 0x07
STROUT	= 0x09
FOPEN	= 0x0F
SETDTA	= 0x1A
RDBLK	= 0x27
EXPTBL	= 0xFCC1
BUF	= 0x8000	/* a root sector, from the firmware */
D_JREAD	= 8	/* the descriptor of the firmware */

	.text
bs_start:
	.db	0xEB, 0x3C, 0x90	/* to 3Eh, as on a PC */
	.ascii	"MSXDOS  "
	.ds	19

	jr	boot_body	/* 1Eh: from the disk ROM */
	.ascii	"VOL_ID"
	.db	0, 0xFF, 0xFF, 0xFF, 0xFF
	.ds	5
	.ds	0x3E-(.-bs_start)
	jp	fw_body	/* 3Eh: from the MBR */


/* --- From the disk ROM, which copies only the first 256 bytes to C000h:
 * this code and its data are there */
boot_body:
	ret	nc
	ld	(doson+1),de
	ld	(notfirst+1),a
	ld	de,booterrvect
	ld	(hl),e
	inc	hl
	ld	(hl),d
retry_boot:
	ld	sp,KBUF+0x100
	ld	de,sysfcb
	ld	c,FOPEN
	call	BDOS
	inc	a
	jr	z,nofile
	ld	de,0x100
	ld	c,SETDTA
	call	BDOS
	ld	hl,1
	ld	(sysfcb+14),hl
	ld	hl,0x3F00
	ld	de,sysfcb
	ld	c,RDBLK
	call	BDOS
	jp	0x100

booterrvect:
	.dw	booterr
booterr:
doson:
	call	0
	ld	a,c
	and	0xFE
	sub	2
nofile:
notfirst:
	or	0
	jp	z,0x4022
	ld	de,booterr_msg
	ld	c,STROUT
	call	BDOS
	ld	c,DIRIN
	call	BDOS
	jr	retry_boot

booterr_msg:
	.ascii	"Boot error\r\nPress any key for retry\r\n$"
sysfcb:	/* a whole FCB of 37 bytes: past the name, zeros for _FOPEN */
	.db	0
	.ascii	"IO      SYS"
	.ds	37-12
bs_first_end:	/* (must be at C100h or below) */

/* --- From the MBR, with the whole sector at C000h.  The BPB is here, at
 * C00Bh. */
fw_body:
	push	ix
	pop	hl
	ld	de,D_JREAD
	add	hl,de
	ld	(fw_read+1),hl
	ld	a,(0xC00D)	/* sectors per cluster: a power of 2 */
	or	a
	jp	z,fw_err
	ld	hl,(0xC00E)	/* the root: after the reserved sectors */
	ld	de,(0xC016)	/* and the FATs */
	ld	a,(0xC010)
	or	a
	jp	z,fw_err
	ld	b,a
fw_fats:
	add	hl,de
	djnz	fw_fats
	ld	de,(0xC011)	/* its sectors: entries / 16 */
	ld	b,4
fw_rootsecs:
	srl	d
	rr	e
	djnz	fw_rootsecs
	push	hl
	add	hl,de
	ld	(fw_data),hl	/* the data area, after it */
	pop	hl
	ld	b,d
	ld	c,e
	ex	de,hl	/* DE = root sector, BC = left */
fw_root:
	ld	a,b
	or	c
	jp	z,fw_err
	push	bc
	push	de
	ld	hl,BUF
	ld	bc,0
	ld	a,1
	call	fw_read
	pop	de
	pop	bc
	or	a
	jp	nz,fw_err
	ld	hl,BUF
	push	bc
	ld	b,16
fw_entry:
	ld	a,(hl)
	or	a
	jp	z,fw_err	/* the end of the directory */
	push	hl
	push	de
	push	bc
	ld	de,sysfcb+1
	ld	b,11
fw_cmp:
	ld	a,(de)
	cp	(hl)
	jr	nz,fw_cmpd
	inc	hl
	inc	de
	djnz	fw_cmp
fw_cmpd:
	pop	bc
	pop	de
	pop	hl
	jr	z,fw_found
	push	de
	ld	de,32
	add	hl,de
	pop	de
	djnz	fw_entry
	pop	bc
	inc	de
	dec	bc
	jr	fw_root

fw_found:
	push	hl
	pop	ix
	ld	a,(ix+30)	/* 15872 bytes at most: 31 sectors from */
	or	(ix+31)	/* 0100h, up to 3F00h */
	jp	nz,fw_err
	ld	l,(ix+28)
	ld	h,(ix+29)
	ld	de,0x3E01
	sbc	hl,de	/* (Cy is clear: A was 0) */
	jp	nc,fw_err
	add	hl,de
	ld	de,511
	add	hl,de
	ld	a,h
	srl	a
	jp	z,fw_err
	push	af	/* sectors */
	ld	l,(ix+26)	/* the first one: data + (cluster - 2) */
	ld	h,(ix+27)	/* * sectors per cluster */
	dec	hl
	dec	hl
	ex	de,hl
	ld	bc,0
	ld	a,(0xC00D)
fw_mul:
	rrca
	jr	c,fw_muld
	sla	e
	rl	d
	rl	c
	rl	b
	jr	fw_mul
fw_muld:
	ld	hl,(fw_data)
	add	hl,de
	ex	de,hl
	ld	hl,0
	adc	hl,bc
	ld	b,h
	ld	c,l
	pop	af
	ld	hl,0x100
	call	fw_read
	or	a
	jp	nz,fw_err
	ld	sp,KBUF+0x100
	jp	0x100

/* No IO.SYS, or it cannot be read: a key starts the machine again */
fw_err:
	ld	de,booterr_msg
	ld	c,STROUT
	call	BDOS
	ld	c,DIRIN
	call	BDOS
	di
	jp	0

fw_read:
	jp	0
fw_data:
	.dw	0

	.ds	510-(.-bs_start)
	.db	0x55, 0xAA	/* the signature of a boot sector */
__endasm;
