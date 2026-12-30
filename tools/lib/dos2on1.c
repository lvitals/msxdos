/* The MSX-DOS 2 functions of the disk tools, on a DOS 1 kernel (64 KiB and
 * no mapper).  A tool calls D2CALL in place of 0005h: with an MSX-DOS 2
 * kernel it is only a jump there; with a DOS 1 one the functions below are
 * made with those the kernel has, and the others go to it.
 *
 *	_DOSVER	2, and of this system, as in the full kernel
 *	_DPARM	from the boot sector
 *	_RDDRV, _WRDRV	by 2Fh and 30h, with the routine of _DEFER on an error
 *	_CHKCHR	without 16-bit characters
 *	_GDLI	every drive is a floppy of a Disk ROM
 *	_DSKCHK	nothing: it has nothing to act on
 *	_DEFAB	the routine runs on _TERM and on CTRL+C
 *	_TERM	says what the error is, as COMMAND.COM does on MSX-DOS 2
 *
 * The functions on paths and the one of FORMAT are in dos2path.c and
 * dos2fmt.c: a tool that needs them puts theirs in d2hook.
 *
 * A DOS 1 kernel has its ROM in page 1 during a disk call, and its drivers
 * use page 2 for what is below it, so a sector for memory below 8000h goes
 * through the last 512 bytes of the TPA: a tool ends its memory at the
 * address D2TOP gives (HL), not at (0006h). */
#include "types.h"
#include "dos2on1.h"

enum {
	Direct = 0x8000,
	/* errors */
	EWrite = 0xFE, EDisk = 0xFD, ENotReady = 0xFC, EData = 0xFA,
	ENotFound = 0xF9, EProtect = 0xF8, ESeek = 0xF3,
	/* what the routine of _DEFER answers */
	Retry = 2, Ignore = 3
};

extern uint d2dta, d2handler;
byte d2abs(uint fn, uint sec, uint drivecount);
byte d2error(uint code, uint drive, uint flags, uint sec);

__asm
	.text
	.globl	D2CALL, D2TOP, d2copy, d2call, d2hook, d2ix, d2a, d2b, d2c, d2l, d2de, d2hl, d2rw, d2dparm, d2term, d2chkchr
D2CALL:
	push	af
	ld	a,(0xF313)	; the version of the kernel: 0 is a DOS 1 one
	or	a
	jr	z,D2_ONE
	pop	af
	jp	5
; the kernel of MSX-DOS 2 keeps the other registers, and the tools rely on it
D2_ONE:
	pop	af
	exx
	push	bc
	push	de
	push	hl
	exx
	ex	af,af
	push	af
	ex	af,af
	call	D2_GO
	ex	af,af
	pop	af
	ex	af,af
	exx
	pop	hl
	pop	de
	pop	bc
	exx
	ret
D2_GO:
	ld	(d2a),a
	ld	a,b
	ld	(d2b),a
	ld	(d2ix),ix
	ld	a,l
	ld	(d2l),a
	ld	(d2de),de
	ld	(d2hl),hl
	ld	a,c
	cp	0x1A		; _SETDTA
	jp	z,D2_DTA
	cp	0x31		; _DPARM
	jp	z,D2_DPARM
	cp	0x5D		; _CHKCHR
	jp	z,D2_CHK
	cp	0x62		; _TERM
	jp	z,D2_TERM
	cp	0x63		; _DEFAB
	jp	z,D2_DEFAB
	cp	0x64		; _DEFER
	jp	z,D2_DEFER
	cp	0x6E		; _DSKCHK
	jp	z,D2_DSKCHK
	cp	0x6F		; _DOSVER
	jp	z,D2_VER
	cp	0x73		; _RDDRV
	jp	z,D2_READ
	cp	0x74		; _WRDRV
	jp	z,D2_WRITE
	cp	0x79		; _GDLI
	jp	z,D2_GDLI
	cp	0x72		; _ZSTROUT
	jr	z,D2_ZSTR
	ld	hl,(d2hook)
	ld	a,h
	or	l
	jr	nz,D2_HOOK
D2_KERNEL:
	ld	hl,(d2hl)
	ld	a,(d2a)
	push	ix
	push	iy
	call	5
	pop	iy
	pop	ix
	or	a
	ret
; uint hook(fn): the error, or 100h, it is not one of its functions
D2_HOOK:
	push	ix
	push	iy
	push	bc
	push	de
	ld	b,0
	push	bc
	call	D2_JPHL
	pop	bc
	pop	de
	pop	bc
	pop	iy
	pop	ix
	dec	h
	jr	z,D2_KERNEL
	ld	a,(d2b)
	ld	b,a
	ld	a,(d2c)
	ld	c,a
	ld	de,(d2de)
	ld	a,l
	ld	hl,(d2hl)
	or	a
	ret
D2_JPHL:
	jp	(hl)
D2_ZSTR:
	ld	a,(de)
	or	a
	ret	z
	push	de
	ld	e,a
	ld	c,2
	call	5
	pop	de
	inc	de
	jr	D2_ZSTR
D2_DTA:
	ld	(d2dta),de
D2_OK:
	xor	a
	ret
D2_DEFER:
	ld	(d2handler),de
	jr	D2_OK
D2_DSKCHK:
	ld	b,0
	jr	D2_OK
D2_VER:
	ld	b,2
	ld	c,0x31
	ld	d,b
	ld	e,c
	ld	ix,0x0103	; this system, 3.0
	ld	iy,0
	jr	D2_OK
D2_CHK:
	push	ix
	push	iy
	call	d2chkchr
	pop	iy
	pop	ix
	ld	de,(d2de)
	jr	D2_OK
D2_READ:
	ld	hl,0x2F
	jr	D2_RW
D2_WRITE:
	ld	hl,0x30
D2_RW:
	push	ix
	push	iy
	push	hl
	call	d2rw
	pop	bc
	jr	D2_RET
D2_DPARM:
	push	ix
	push	iy
	call	d2dparm
D2_RET:
	pop	iy
	pop	ix
	ld	de,(d2de)
	ld	a,l
	or	a
	ret
; status 1 (a device), slot 0, no segment, and a drive that is not FFh: of a
; Disk ROM
D2_GDLI:
	ld	a,(d2a)
	ld	e,a
	push	hl
	ld	(hl),1
	inc	hl
	ld	(hl),0
	inc	hl
	ld	(hl),0xFF
	inc	hl
	ld	(hl),e
	ld	b,60
D2_GD:
	inc	hl
	ld	(hl),0
	djnz	D2_GD
	pop	hl
	jr	D2_OK
D2_DEFAB:
	ld	(d2abort),de
	ld	hl,D2_VECTOR	; COMMAND.COM puts its own back
	ld	(0xF325),hl
	jp	D2_OK
D2_VECTOR:
	.dw	D2_BREAK
D2_BREAK:			; CTRL+C: the routine may not come back
	ld	a,0x9E
	jr	D2_END
D2_TERM:
	ld	a,(d2b)
D2_END:
	push	af
	ld	hl,(d2abort)
	ld	d,a
	ld	a,h
	or	l
	ld	a,d
	call	nz,D2_JPHL
	ld	hl,0		; only once, when it comes back
	ld	(d2abort),hl
	ld	hl,(d2hook)	; what is open is closed
	ld	a,h
	or	l
	ld	bc,0x62
	push	bc
	call	nz,D2_JPHL
	pop	bc
	pop	af
	ld	(d2b),a
	call	d2term
	jp	0

; HL := the end of the memory for the tool
D2TOP:
	ld	hl,(6)
	ld	a,(0xF313)
	or	a
	ret	nz
	push	de
	ld	de,-512
	add	hl,de
	pop	de
	ret

; byte d2abs(fn, sector, drive and count): 0, or the error of the driver + 1
d2abs:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	c,(ix+6)
	ld	e,(ix+8)
	ld	d,(ix+9)
	ld	l,(ix+10)
	ld	h,(ix+11)
	xor	a
	call	5
	ld	l,0
	jr	nc,D2_ABS
	inc	a
	ld	l,a
	jr	nz,D2_ABS
	dec	l
D2_ABS:
	ld	h,0
	pop	iy
	pop	ix
	ret
; void d2copy(d, s, n), n not 0
d2copy:
	ld	hl,2
	add	hl,sp
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	push	hl
	ld	h,(hl)
	ld	l,a
	ex	(sp),hl
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	pop	hl
	ldir
	ret
; void d2call(fn, de): a function of the kernel
d2call:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	c,(ix+6)
	ld	e,(ix+8)
	ld	d,(ix+9)
	call	5
	pop	iy
	pop	ix
	ret
; byte d2error(code, drive, flags, sector): what the routine of the tool says
d2error:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	a,(ix+6)
	ld	b,(ix+8)
	ld	c,(ix+10)
	ld	e,(ix+12)
	ld	d,(ix+13)
	ld	hl,D2_ERET
	push	hl
	ld	hl,(d2handler)
	jp	(hl)
D2_ERET:
	ld	l,a
	ld	h,0
	pop	iy
	pop	ix
	ret

; (here, and not in C: a tool in assembly does not clear its variables)
d2dta:		.dw	0x80
d2handler:	.dw	0
d2de:		.dw	0
d2hl:		.dw	0
d2ix:		.dw	0
d2hook:		.dw	0
d2abort:	.dw	0
d2a:		.db	0
d2c:		.db	0
d2b:		.db	0
d2l:		.db	0
__endasm;

/* what the driver says, as MSX-DOS 2 numbers it */
static byte
code(byte e)
{
	switch(e - 1) {
	case 0: return EProtect;
	case 2: return ENotReady;
	case 4: return EData;
	case 6: return ESeek;
	case 8: return ENotFound;
	case 10: return EWrite;
	case 12: return EDrive;		/* (the kernel's: no such drive) */
	}
	return EDisk;
}

/* one or more sectors; the drive, 0 = A: */
byte
d2sectors(uint fn, byte drive, uint sec, byte n, byte *p)
{
	byte *mid = (byte *)D2TOP();
	byte *b, k, e, single = 0;

	while(n) {
		k = 1;
		b = p;
		if((uint)p < Direct) {
			b = mid;
			if(fn == 0x30)
				d2copy(b, p, SectorSize);
		} else if(!single)
			k = n;
		d2call(0x1A, (uint)b);
		e = d2abs(fn, sec, (uint)k << 8 | drive);
		if(e) {
			if(k > 1) {	/* which one is it? */
				single = 1;
				continue;
			}
			e = code(e);
			k = d2handler ? d2error(e, drive + 1, 8 | (fn == 0x30), sec) : 0;
			if(k == Retry)
				continue;
			if(k != Ignore)
				return e;
			k = 1;
		}
		if(b == mid && b != p && fn == 0x2F)
			d2copy(p, b, SectorSize);
		n -= k;
		sec += k;
		p += (uint)k * SectorSize;
	}
	return 0;
}

uint
d2rw(uint fn)
{
	if(d2hl)
		return EParam;		/* past sector 65535 */
	return d2sectors(fn, d2a, d2de, d2b, (byte *)d2dta);
}

static void
put16(byte *p, uint v)
{
	p[0] = (byte)v;
	p[1] = (byte)(v >> 8);
}

uint
d2dparm(void)
{
	byte *b = (byte *)D2TOP(), *p = (byte *)d2de, drive = d2l, e, k;
	uint root, data, total;

	if(drive == 0)
		drive = *(byte *)0xF247;
	else
		drive--;
	if(drive > 7)
		return EDrive;
	e = d2sectors(0x2F, drive, 0, 1, b);
	if(e)
		return e;
	total = b[19] | (uint)b[20] << 8;
	if(b[11] || b[12] != 2 || b[13] == 0 || b[16] == 0 || total == 0)
		return ENotDos;
	for(k = 0; k < 32; k++)
		p[k] = 0;
	p[0] = drive;
	d2copy(p + 1, b + 11, 12);	/* the same fields, up to the sectors */
					/* of a FAT */
	root = (b[14] | (uint)b[15] << 8) + b[16] * (b[22] | (uint)b[23] << 8);
	data = root + ((b[17] | (uint)b[18] << 8) + 15) / 16;
	put16(p + 13, root);
	put16(p + 15, data);
	total = (total - data) / b[13];
	put16(p + 17, total + 2);
	for(k = 0; k < 4; k++)
		p[20 + k] = 0xFF;
	if((b[32] == 'V' && b[33] == 'O' && b[34] == 'L') || (b[38] & 0xFE) == 0x28) {
		p[19] = b[32] == 'V' ? b[38] : b[37];
		d2copy(p + 20, b + 39, 4);
	}
	put16(p + 24, b[19] | (uint)b[20] << 8);
	p[28] = total > 4084;
	return 0;
}

/* the character E with the flags D: upper case unless bit 0 is set, and
 * bit 4 when a name of a file cannot have it (bit 3: of a volume) */
void
d2chkchr(void)
{
	static const char ends[] = "\"*+,./:;<=>?[\\]|";
	byte c = (byte)d2de, f = (byte)(d2de >> 8) & 0xEF, k;

	if(!(f & 1) && c >= 'a' && c <= 'z')
		c -= 32;
	if(c < 32 || c == 127)
		f |= 16;
	else if(!(f & 8)) {
		if(c == 32)
			f |= 16;
		for(k = 0; k < sizeof ends - 1; k++)
			if(c == ends[k])
				f |= 16;
	}
	d2de = (uint)f << 8 | c;
}

void
d2term(void)
{
	static const struct {
		byte code;
		const char *text;
	} m[] = {
		{ EWrite, "Write error" }, { EDisk, "Disk error" },
		{ ENotReady, "Not ready" }, { EData, "Data error" },
		{ ENotFound, "Sector not found" },
		{ EProtect, "Write protected disk" },
		{ ENotDos, "Not a DOS disk" }, { ESeek, "Seek error" },
		{ ENoRam, "Not enough memory" }, { EDrive, "Invalid drive" },
		{ EParam, "Invalid parameter" }, { 0x88, "Invalid option" },
		{ 0xD9, "Invalid pathname" }, { ENoFile, "File not found" },
		{ ENoDir, "Directory not found" }, { 0x8A, "Too many parameters" },
		{ 0xDA, "Invalid filename" }, { 0xD5, "Root directory full" },
		{ 0xD4, "Disk full" }, { 0xD3, "Duplicate filename" },
		{ 0xD1, "Read only file" }, { 0xCB, "File exists" },
		{ 0xCC, "Directory exists" }, { 0xC4, "No spare file handles" },
		{ 0xC1, "Invalid device operation" },
		{ 0x8F, "Wrong version of COMMAND" }, { 0x9E, "Ctrl-C pressed" }
	};
	const char *p;
	byte k;

	for(k = 0; k < sizeof m / sizeof m[0]; k++)
		if(m[k].code == d2b) {
			for(p = "*** "; *p; p++)
				d2call(2, *p);
			for(p = m[k].text; *p; p++)
				d2call(2, *p);
			d2call(2, 13);
			d2call(2, 10);
		}
}
