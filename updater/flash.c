/* The flash of the SD Mapper, for SDMUPD.COM (updater/sdmupd.c): the
 * routines that reach it, and the buffer of a block, in page 0 (this
 * object is linked right after the start), because pages 1 and 2 are the
 * slot of the interface while they run, with the interrupts off.
 *
 * v1 (msxsdmapper): port 5Fh, b7 = 1: the reads and writes of pages 1
 * and 2 of the slot go to the flash page of b2-b0, here at 4000h.
 * v2 (msxsdmapperv2): 7000h, in page 1, is the flash page of 8000h-BFFFh;
 * with b3 = 1 the reads and writes there go to the flash, page b2-b0 of
 * the half SW1 chooses.  7FF0h reads, with no card selected, SW1 in b1.
 *
 * The flash takes the JEDEC commands: AAh at 5555h and 55h at 2AAAh of
 * the chip, then the command at 5555h.  A block is 4 KB of the 128 KB:
 * FL_BLK 0-31, the page FL_BLK/4.
 *
 * For SDMUPD /I: the status register of the interface, and what each
 * subslot has in pages 1 and 2 (RAM, a MegaRAM, a mapper and its size);
 * every byte written there is put back. */

__asm
	.globl	FL_SLOT, FL_VER, FL_BLK, FL_MAN, FL_DEV, FL_SW, FL_BUF
	.globl	FlProbe, FlRead, FlProgram, FlErase, FlChip
	.globl	FL_TSLOT, FL_FLAGS, FL_HDR, FL_SEGS, HwStatus, SubTest, MapSize
	.text

ENASLT = 0x0024
RAMAD1 = 0xF342
RAMAD2 = 0xF343
V1PORT = 0x5F	/* v1: b7 flash on, b2-b0 its page */
V2PAGE2 = 0x7000	/* v2: the page of 8000h-BFFFh, b3 flash on */
V2CFG = 0x7FF0	/* v2: no card selected, b1 = SW1 */
BLKSIZE = 4096

FL_SLOT:	.db	0	/* the slot of the flash */
FL_VER:	.db	0	/* 1 or 2, 0: none */
FL_BLK:	.db	0	/* the block of FlRead, FlProgram, FlErase */
FL_MAN:	.db	0	/* the IDs FlProbe read */
FL_DEV:	.db	0
FL_SW:	.db	0	/* v2: the half of the flash, SW1 */
FL_BASE:	.dw	0	/* where its pages are: 4000h, v2 8000h */
FL_PG:	.db	0
FL_N0:	.db	0
FL_N1:	.db	0
FL_TSLOT:	.db	0	/* the slot SubTest and MapSize look at */
FL_FLAGS:	.db	0	/* SubTest: what it found, SUB_* */
FL_HDR:	.dw	0	/* the first two bytes of page 1 there */
FL_SEGS:	.dw	0	/* MapSize: the segments of the mapper */
FL_P2SEG:	.db	0
FL_SAVE:	.ds	256	/* MapSize: a byte of each segment */
FL_BUF:	.ds	BLKSIZE

/* --- The slot of the flash in pages 1 and 2, the interrupts off */
fl_on:
	ld	a,(FL_SLOT)
	ld	h,0x40
	call	ENASLT
	ld	a,(FL_SLOT)
	ld	h,0x80
	call	ENASLT
	di
	ret

/* The flash as after a reset (read mode, page 0, writes off) and the RAM */
/* back in pages 1 and 2 */
fl_off:
	ld	a,(FL_VER)
	or	a
	jr	z,fl_off_ram
	xor	a
	call	fl_page
	ld	hl,(FL_BASE)
	ld	(hl),0xF0	/* reset */
	ld	a,(FL_VER)
	cp	2
	jr	z,fl_off_2
	xor	a
	out	(V1PORT),a
	jr	fl_off_ram
fl_off_2:
	xor	a
	ld	(V2PAGE2),a
fl_off_ram:
	ld	a,(RAMAD1)
	ld	h,0x40
	call	ENASLT
	ld	a,(RAMAD2)
	ld	h,0x80
	call	ENASLT
	ei
	ret

/* The flash page A (0-7) at FL_BASE; every register but AF is kept */
fl_page:
	push	bc
	ld	b,a
	ld	a,(FL_VER)
	cp	2
	ld	a,b
	pop	bc
	jr	z,fl_page_2
	or	0x80
	out	(V1PORT),a
	ret
fl_page_2:
	or	0x08
	ld	(V2PAGE2),a
	ret

/* The unlock cycles, then the command A at 5555h; every register but AF */
/* is kept */
fl_cmd:
	push	af
	call	fl_unlock
	ld	a,1
	call	fl_page
	pop	af
	push	hl
	push	de
	ld	de,(FL_BASE)
	ld	hl,0x1555
	add	hl,de
	ld	(hl),a
	pop	de
	pop	hl
	ret

fl_unlock:
	push	hl
	push	de
	ld	de,(FL_BASE)
	ld	a,1
	call	fl_page
	ld	hl,0x1555	/* 5555h: page 1 */
	add	hl,de
	ld	(hl),0xAA
	xor	a
	call	fl_page
	ld	hl,0x2AAA	/* 2AAAh: page 0 */
	add	hl,de
	ld	(hl),0x55
	pop	de
	pop	hl
	ret

/* HL := the block FL_BLK in its page, which is FL_PG and is selected */
fl_block:
	ld	a,(FL_BLK)
	and	3
	rlca
	rlca
	rlca
	rlca
	ld	h,a
	ld	l,0
	ld	de,(FL_BASE)
	add	hl,de
	ld	a,(FL_BLK)
	rrca
	rrca
	and	7
	ld	(FL_PG),a
	jp	fl_page

/* The end of an erase at HL: the toggle bit stops, the byte FFh.  Cy if */
/* it is not FFh (no erase), or the timeout (about a minute at 3.58 MHz) */
fl_wait:
	ld	bc,0
	ld	e,0x40
fl_wait_l:
	ld	a,(hl)
	ld	d,a
	ld	a,(hl)
	cp	d
	jr	z,fl_wait_end
	dec	bc
	ld	a,b
	or	c
	jr	nz,fl_wait_l
	dec	e
	jr	nz,fl_wait_l
	scf
	ret
fl_wait_end:
	ld	a,d
	cp	0xFF
	ret	z
	scf
	ret

/* --- int FlProbe(void): is the flash of an SD Mapper in FL_SLOT?  Not */
/* where pages 1 or 2 are RAM; v1, then v2: its IDs differ from the bytes */
/* there in read mode.  FL_VER (returned), FL_MAN, FL_DEV, and FL_SW. */
FlProbe:
	push	ix
	push	iy
	xor	a
	ld	(FL_VER),a
	ld	(FL_SW),a
	call	fl_on
	ld	hl,0x5555
	call	is_ram
	jr	c,fl_probe_end
	ld	hl,0x9555
	call	is_ram
	jr	c,fl_probe_end
	ld	a,1
	ld	hl,0x4000
	call	fl_probe_id
	jr	nc,fl_probe_end
	xor	a
	out	(V1PORT),a
	ld	a,2
	ld	hl,0x8000
	call	fl_probe_id
	jr	c,fl_probe_none
	xor	a	/* no card selected: the switches */
	ld	(V2CFG),a
	ld	a,(V2CFG)
	rrca
	and	1
	ld	(FL_SW),a
	jr	fl_probe_end
fl_probe_none:
	xor	a
	ld	(V2PAGE2),a
	ld	(FL_VER),a
fl_probe_end:
	call	fl_off
	pop	iy
	pop	ix
	ld	a,(FL_VER)
	ld	l,a
	ld	h,0
	ret

/* Version A with its pages at HL: Cy if no flash answers */
fl_probe_id:
	ld	(FL_VER),a
	ld	(FL_BASE),hl
	xor	a
	call	fl_page
	ld	hl,(FL_BASE)
	ld	(hl),0xF0
	ld	a,(hl)
	ld	(FL_N0),a
	inc	hl
	ld	a,(hl)
	ld	(FL_N1),a
	ld	a,0x90	/* the IDs */
	call	fl_cmd
	xor	a
	call	fl_page
	ld	hl,(FL_BASE)
	ld	a,(hl)
	ld	(FL_MAN),a
	inc	hl
	ld	a,(hl)
	ld	(FL_DEV),a
	dec	hl
	ld	(hl),0xF0
	ld	a,(FL_N0)
	ld	b,a
	ld	a,(FL_MAN)
	cp	b
	jr	nz,fl_probe_yes
	ld	a,(FL_N1)
	ld	b,a
	ld	a,(FL_DEV)
	cp	b
	jr	nz,fl_probe_yes
	scf
	ret
fl_probe_yes:
	or	a
	ret

/* Cy if HL is RAM: a byte that keeps what is written; it is put back */
is_ram:
	ld	a,(hl)
	ld	b,a
	cpl
	ld	(hl),a
	cp	(hl)
	ld	(hl),b
	scf
	ret	z
	or	a
	ret

/* --- void FlRead(void): the block FL_BLK to FL_BUF */
FlRead:
	push	ix
	push	iy
	call	fl_on
	call	fl_block
	ld	de,FL_BUF
	ld	bc,BLKSIZE
	ldir
	call	fl_off
	pop	iy
	pop	ix
	ret

/* --- int FlProgram(void): FL_BUF to the erased block FL_BLK, byte by */
/* byte (the FFh ones stay), each one read back.  0, or 1 on error */
FlProgram:
	push	ix
	push	iy
	call	fl_on
	call	fl_block
	ld	ix,FL_BUF
	ld	bc,BLKSIZE
fl_prog_l:
	ld	a,(ix)
	cp	0xFF
	jr	z,fl_prog_next
	ld	a,0xA0
	call	fl_cmd
	ld	a,(FL_PG)
	call	fl_page
	ld	a,(ix)
	ld	(hl),a
	ld	de,0	/* while it is written the byte reads otherwise */
fl_prog_w:
	ld	a,(hl)
	cp	(ix)
	jr	z,fl_prog_next
	dec	de
	ld	a,d
	or	e
	jr	nz,fl_prog_w
	ld	iy,1
	jr	fl_prog_end
fl_prog_next:
	inc	ix
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,fl_prog_l
	ld	iy,0
fl_prog_end:
	push	iy
	call	fl_off
	pop	hl
	pop	iy
	pop	ix
	ret

/* --- int FlErase(void): erase the sector that has the block FL_BLK (4 KB */
/* to 128 KB, as the chip has them).  0, or 1 if it is not erased (the */
/* chip has no sector erase, or a locked sector) */
FlErase:
	push	ix
	push	iy
	call	fl_on
	ld	a,0x80
	call	fl_cmd
	call	fl_unlock
	call	fl_block
	ld	(hl),0x30
	ld	iy,0
	call	fl_wait
	jr	nc,fl_erase_end
	ld	iy,1
fl_erase_end:
	push	iy
	call	fl_off
	pop	hl
	pop	iy
	pop	ix
	ret

/* --- int FlChip(void): erase the whole chip (on the v2, both halves). */
/* 0, or 1 on error */
FlChip:
	push	ix
	push	iy
	call	fl_on
	ld	a,0x80
	call	fl_cmd
	ld	a,0x10
	call	fl_cmd
	xor	a
	call	fl_page
	ld	hl,(FL_BASE)
	ld	iy,0
	call	fl_wait
	jr	nc,fl_chip_end
	ld	iy,1
fl_chip_end:
	push	iy
	call	fl_off
	pop	hl
	pop	iy
	pop	ix
	ret

/* --- int HwStatus(void): the status register, no card selected: v1 */
/* 4800h with the SPI port on, v2 7FF0h */
HwStatus:
	push	ix
	push	iy
	ld	a,(FL_SLOT)
	ld	h,0x40
	call	ENASLT
	di
	ld	a,(FL_VER)
	cp	2
	jr	z,hw_status_2
	ld	a,1
	ld	(0x6001),a	/* SPI on */
	ld	a,0xFF
	ld	(0x4800),a	/* no card selected */
	ld	a,(0x4800)
	ld	b,a
	xor	a
	ld	(0x6001),a
	jr	hw_status_end
hw_status_2:
	xor	a
	ld	(V2CFG),a
	ld	a,(V2CFG)
	ld	b,a
hw_status_end:
	push	bc
	ld	a,(RAMAD1)
	ld	h,0x40
	call	ENASLT
	ei
	pop	bc
	pop	iy
	pop	ix
	ld	l,b
	ld	h,0
	ret

SUB_RAM1 = 1	/* page 1 is RAM */
SUB_RAM2 = 2	/* page 2 is RAM */
SUB_MEGA = 4	/* page 1 is RAM after OUT (8Eh): a MegaRAM */
MEGA_PORT = 0x8E

/* --- void SubTest(void): what FL_TSLOT has: FL_FLAGS, FL_HDR */
SubTest:
	push	ix
	push	iy
	ld	a,(FL_TSLOT)
	ld	h,0x40
	call	ENASLT
	ld	a,(FL_TSLOT)
	ld	h,0x80
	call	ENASLT
	di
	ld	c,0
	ld	hl,(0x4000)
	ld	(FL_HDR),hl
	ld	hl,0x4100
	call	is_ram
	jr	nc,sub_test_2
	set	0,c
sub_test_2:
	ld	hl,0x8100
	call	is_ram
	jr	nc,sub_test_mega
	set	1,c
sub_test_mega:
	bit	0,c
	jr	nz,sub_test_end
	out	(MEGA_PORT),a	/* MegaRAM: writes go to its RAM */
	ld	hl,0x4100
	call	is_ram
	in	a,(MEGA_PORT)	/* and to its page registers again */
	jr	nc,sub_test_end
	set	2,c
sub_test_end:
	ld	a,c
	ld	(FL_FLAGS),a
	call	ram_back
	pop	iy
	pop	ix
	ret

/* The RAM back in pages 1 and 2, the interrupts on */
ram_back:
	ld	a,(RAMAD1)
	ld	h,0x40
	call	ENASLT
	ld	a,(RAMAD2)
	ld	h,0x80
	call	ENASLT
	ei
	ret

/* --- void MapSize(void): the segments of the mapper in page 2 of */
/* FL_TSLOT (1: no mapper), to FL_SEGS: segment n gets n at 8000h, from */
/* 255 down, and the first segment that does not read its number is the */
/* size; the bytes are put back, and the segment of page 2 (GET_P2 of the */
/* mapper support).  Not for the RAM the system is in. */
MapSize:
	push	ix
	push	iy
	ld	de,0x0402	/* the mapper support: its jump table */
	ld	hl,0
	xor	a
	call	0xFFCA	/* EXTBIO */
	ld	a,h
	or	l
	ld	a,1	/* without it, the segment of page 2 in the TPA */
	jr	z,map_size_p2
	ld	de,0x27	/* GET_P2 */
	add	hl,de
	call	map_size_hl
map_size_p2:
	ld	(FL_P2SEG),a
	ld	a,(FL_TSLOT)
	ld	h,0x80
	call	ENASLT
	di
	ld	hl,FL_SAVE	/* what each segment has */
	ld	b,0
map_size_save:
	ld	a,b
	out	(0xFE),a
	ld	a,(0x8000)
	ld	(hl),a
	inc	hl
	inc	b
	jr	nz,map_size_save
	ld	b,255	/* its number in each one */
map_size_mark:
	ld	a,b
	out	(0xFE),a
	ld	(0x8000),a
	dec	b
	ld	a,b
	inc	a
	jr	nz,map_size_mark
	ld	de,0
map_size_count:
	ld	a,e
	out	(0xFE),a
	ld	a,(0x8000)
	cp	e
	jr	nz,map_size_got
	inc	de
	ld	a,d
	or	a
	jr	z,map_size_count
map_size_got:
	ld	(FL_SEGS),de
	ld	b,255	/* the bytes back, from the top */
map_size_back:
	ld	a,b
	out	(0xFE),a
	ld	e,b
	ld	d,0
	ld	hl,FL_SAVE
	add	hl,de
	ld	a,(hl)
	ld	(0x8000),a
	dec	b
	ld	a,b
	inc	a
	jr	nz,map_size_back
	ld	a,(FL_P2SEG)
	out	(0xFE),a
	call	ram_back
	pop	iy
	pop	ix
	ret

map_size_hl:
	jp	(hl)
__endasm;
