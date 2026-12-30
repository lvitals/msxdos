/* The boot sector of a FAT32 partition, which starts IO.SYS: only from
 * the MBR (boot/mbr.c), which loads it at C000h and jumps where the PC
 * jump at its start goes, C05Ah, with IX = the descriptor of the firmware.
 * As in boot/bootsect.c, IO.SYS must be one run of sectors, of 15872 bytes
 * at most; the root directory is a chain of clusters.
 *
 * INSTALL.COM, FORMAT and mkdsk fill in the disk parameters, 0Bh to 59h. */

__asm
BDOS	= 0xF37D
KBUF	= 0xF41F
DIRIN	= 0x07
STROUT	= 0x09
BUF	= 0x8000	/* a sector of the root or of the FAT */
D_JREAD	= 8	/* the descriptor of the firmware */
SPC	= 0xC00D	/* sectors per cluster */
RESERVED = 0xC00E
NFATS	= 0xC010
SPF	= 0xC024
ROOT	= 0xC02C

	.text
bs_start:
	.db	0xEB, 0x58, 0x90
	.ascii	"MSXDOS  "
	.ds	0x5A-(.-bs_start)

	push	ix
	pop	hl
	ld	de,D_JREAD
	add	hl,de
	ld	(fw_read+1),hl
	ld	hl,(RESERVED)	/* the data area: after the reserved */
	ld	(fw_data),hl	/* sectors and the FATs */
	ld	a,(NFATS)
	ld	b,a
	ld	a,(SPC)
	or	a
	jp	z,fw_err
	inc	b
	jr	fw_fats
fw_fat:
	ld	hl,(fw_data)
	ld	de,(SPF)
	add	hl,de
	ld	(fw_data),hl
	ld	hl,(fw_data+2)
	ld	de,(SPF+2)
	adc	hl,de
	ld	(fw_data+2),hl
fw_fats:
	djnz	fw_fat

	ld	de,(ROOT)
	ld	bc,(ROOT+2)
fw_cluster:	/* BC:DE = a cluster of the root */
	ld	(fw_clu),de
	ld	(fw_clu+2),bc
	call	fw_sector
	ld	a,(SPC)
fw_rootsec:
	push	af
	push	bc
	push	de
	ld	a,1
	ld	hl,BUF
	call	fw_read
	or	a
	jp	nz,fw_err
	ld	hl,BUF
	ld	b,16
fw_entry:
	ld	a,(hl)
	or	a
	jp	z,fw_err	/* the end of the directory */
	push	hl
	push	bc
	ld	de,fw_name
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
	pop	hl
	jr	z,fw_found
	ld	de,32
	add	hl,de
	djnz	fw_entry
	pop	de
	pop	bc
	inc	de
	ld	a,d
	or	e
	jr	nz,fw_next
	inc	bc
fw_next:
	pop	af
	dec	a
	jr	nz,fw_rootsec

	ld	hl,(fw_clu)	/* the next cluster: entry C of the sector */
	ld	de,(fw_clu+2)	/* C / 128 of the FAT, which is what is */
	ld	b,h	/* left of C * 2 without its low byte */
	ld	c,l
	add	hl,hl
	rl	e
	rl	d
	ld	a,d	/* (Cy = 0: clusters have 28 bits) */
	ld	l,h
	ld	h,e
	ld	e,a
	ld	d,0
	push	bc
	ld	bc,(RESERVED)
	add	hl,bc
	jr	nc,fw_nocarry
	inc	de
fw_nocarry:
	ld	b,d
	ld	c,e
	ex	de,hl
	ld	hl,BUF
	ld	a,1
	call	fw_read
	pop	de
	or	a
	jr	nz,fw_err
	ld	a,e
	and	127
	ld	l,a
	ld	h,0
	add	hl,hl
	add	hl,hl
	ld	de,BUF
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	a,(hl)
	and	15
	ld	b,a
	cp	15	/* the end of the chain, more or less */
	jp	nz,fw_cluster
	jr	fw_err

fw_found:
	push	hl
	pop	ix
	ld	a,(ix+30)	/* 15872 bytes at most: 31 sectors from */
	or	(ix+31)	/* 0100h, up to 3F00h */
	jr	nz,fw_err
	ld	l,(ix+28)
	ld	h,(ix+29)
	ld	de,0x3E01
	sbc	hl,de	/* (Cy is clear: A was 0) */
	jr	nc,fw_err
	ld	de,0x3E01+511
	add	hl,de
	ld	a,h
	srl	a
	jr	z,fw_err
	push	af	/* sectors */
	ld	e,(ix+26)
	ld	d,(ix+27)
	ld	c,(ix+20)
	ld	b,(ix+21)
	call	fw_sector
	pop	af
	ld	hl,0x100
	call	fw_read
	or	a
	jr	nz,fw_err
	ld	sp,KBUF+0x100
	jp	0x100

/* No IO.SYS, or it cannot be read: a key starts the machine again */
fw_err:
	ld	de,fw_msg
	ld	c,STROUT
	call	BDOS
	ld	c,DIRIN
	call	BDOS
	di
	jp	0

/* BC:DE := the first sector of the cluster BC:DE */
fw_sector:
	ld	hl,-2
	add	hl,de
	ex	de,hl
	jr	c,fw_sec1
	dec	bc
fw_sec1:
	ld	a,(SPC)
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
	ld	hl,(fw_data+2)
	adc	hl,bc
	ld	b,h
	ld	c,l
	ret

fw_read:
	jp	0
fw_name:
	.ascii	"IO      SYS"
fw_msg:
	.ascii	"Boot error\r\nPress any key for retry\r\n$"
fw_clu:
	.dw	0, 0
fw_data:
	.dw	0, 0

	.ds	510-(.-bs_start)
	.db	0x55, 0xAA	/* the signature of a boot sector */
__endasm;
