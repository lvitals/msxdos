/* Redirection and pipes in the DOS 1 mode, whose kernel has no such thing:
 *	command <file >file >>file	a | b
 * While a command or a program runs, a block of code below the memory of the
 * shell is the DOS entry of all, (0006h): what is written with functions 02h,
 * 06h and 09h goes to the file, and 01h, 06h, 07h, 08h, 0Ah and 0Bh take the
 * keys from another.  It only transfers sectors: the clusters of the file it
 * writes are taken before (up to MaxCl; those left over are given back when
 * the command ends), as the FAT is not in its reach.
 *
 * A program ends in the warm start, which reads COMMAND.COM again: the block
 * is still there, and redir_end() closes the files. */
#include "sh.h"
#include <string.h>

enum { MaxCl = 64 };

/* the block: as rd_head below */
struct redir {
	u8 jump[3], magic[2];
	u16 old;		/* the DOS entry it took the place of */
	u8 out, in;
	u16 dta;
	u8 full;		/* what was written did not fit */
	u8 odrv, ospc, ocl, osn, onum;
	u16 opos, obuf;
	u8 idrv, ispc, icl, isn;
	u16 ipos, left, ibuf;
	u16 ol[MaxCl], il[MaxCl];	/* the first sector of each cluster */
	u16 odir, olast;	/* the cluster before the list */
	u32 obase;		/* where in the file the list starts */
	u8 oname[11];
	u16 idir;
	u8 iname[11];
	u8 idel;		/* the file of a pipe goes when it was read */
	u8 rest[3];
};

extern u8 rd_head[], rd_end[], rd_k[], __end[];
extern u16 rdr_table[];

__asm
	.text
	.globl	rd_head, rd_end, rd_k, rdr_table
rd_head:
	jp	rd_go
rdr01:
	.ascii	"RD"
	.dw	0
rd_out:	.db	0		; 1 a file, 2 the printer, 3 nothing; 0 the screen
rd_in:	.db	0
rd_dta:	.dw	0x80
rd_full: .db	0
rd_odrv: .db	0
rd_ospc: .db	0
rd_ocl:	.db	0
rd_osn:	.db	0
rd_onum: .db	0
rd_opos: .dw	0
rd_obuf: .dw	0
rd_idrv: .db	0
rd_ispc: .db	0
rd_icl:	.db	0
rd_isn:	.db	0
rd_ipos: .dw	0
rd_left: .dw	0
rd_ibuf: .dw	0
rd_ol:	.ds	128
rd_il:	.ds	128
rd_c:	.ds	36		; what only the C code knows
rd_go:
	push	af
	ld	a,c
	cp	2		; _CONOUT
	jr	z,rd_co
	cp	9		; _STROUT
	jr	z,rd_str
	cp	6		; _DIRIO
	jr	z,rd_dio
	cp	0x1A		; _SETDTA
	jr	z,rd_sdta
	ld	a,(rd_in)
rdr02:
	or	a
	jr	z,rd_pass
	ld	a,c
	cp	1		; _CONIN
	jr	z,rd_ci
	cp	7		; _DIRIN
	jr	z,rd_ci
	cp	8		; _INNOE
	jr	z,rd_ci
	cp	10		; _BUFIN
	jr	z,rd_line
	cp	11		; _CONST
	jr	z,rd_st
rd_pass:
	pop	af
rd_k:
	jp	0		; the DOS entry
rd_sdta:
	ld	(rd_dta),de
rdr03:
	jr	rd_pass
rd_co:
	ld	a,(rd_out)
rdr04:
	or	a
	jr	z,rd_pass
	pop	af
	ld	a,e
rd_cout:
	push	bc
	push	de
	push	hl
	call	rd_put
rdr05:
	pop	hl
	pop	de
	pop	bc
	ret
rd_str:
	ld	a,(rd_out)
rdr06:
	or	a
	jr	z,rd_pass
	pop	af
	push	de
rd_s1:
	ld	a,(de)
	cp	36
	jr	z,rd_s2
	call	rd_cout
rdr07:
	inc	de
	jr	rd_s1
rd_s2:
	pop	de
	ret
rd_dio:
	ld	a,e
	inc	a
	jr	nz,rd_co
	ld	a,(rd_in)
rdr08:
	or	a
	jr	z,rd_pass
	pop	af
	jr	rd_geta
rd_st:
	pop	af
	ld	a,0xFF
	ld	l,a
	ret
rd_ci:
	pop	af
	dec	c
	jr	nz,rd_geta
	call	rd_getc	; with echo
rdr09:
	push	af
	ld	e,a
	ld	c,2
	call	rd_head
rdr10:
	pop	af
	jr	rd_reta
rd_geta:
	call	rd_getc
rdr11:
rd_reta:
	ld	l,a
	ld	h,0
	or	a
	ret
rd_line:			; a line, that ends the way the kernel does
	pop	af
	push	de
	ld	a,(de)
	ld	b,a
	ld	c,0
	inc	de
	inc	de
rd_l1:
	push	bc
	push	de
	call	rd_getc
rdr12:
	pop	de
	pop	bc
	cp	13
	jr	z,rd_l2
	cp	0x1A
	jr	z,rd_l2
	ld	l,a
	ld	a,c
	inc	a
	cp	b
	jr	nc,rd_l1	; no room
	ld	c,a
	ld	a,l
	ld	(de),a
	inc	de
	jr	rd_l1
rd_l2:
	ld	a,13
	ld	(de),a
	pop	de
	ld	h,d
	ld	l,e
	inc	hl
	ld	(hl),c
	ret
; A := the next character of the file, without line feeds; ^Z at its end, and
; from then on the keyboard
rd_getc:
	ld	hl,(rd_left)
rdr13:
	ld	a,h
	or	l
	jr	z,rd_eof
	dec	hl
	ld	(rd_left),hl
rdr14:
	ld	hl,(rd_ipos)
rdr15:
	ld	a,h
	cp	2
	jr	c,rd_have
	ld	hl,(rd_icl)
rdr16:
	ld	b,h
	ld	a,l
	ld	hl,rd_il
rdr17:
	call	rd_sec
rdr18:
	ld	hl,rd_isn
rdr19:
	ld	a,(rd_ispc)
rdr20:
	call	rd_adv
rdr21:
	ld	a,(rd_idrv)
rdr22:
	ld	hl,(rd_ibuf)
rdr23:
	ld	c,0x2F
	call	rd_io
rdr24:
	jr	c,rd_eof
	ld	hl,0
rd_have:
	ld	de,(rd_ibuf)
rdr25:
	inc	hl
	ld	(rd_ipos),hl
rdr26:
	dec	hl
	add	hl,de
	ld	a,(hl)
	cp	10
	jr	z,rd_getc
	cp	0x1A
	ret	nz
rd_eof:
	xor	a
	ld	(rd_in),a
rdr27:
	ld	a,0x1A
	ret
; DE := the sector B of the cluster A of a list
rd_sec:
	add	a,a
	ld	e,a
	ld	d,0
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	a,b
	add	a,e
	ld	e,a
	ret	nc
	inc	d
	ret
; the next sector: HL -> its number in the cluster, before it the cluster
rd_adv:
	inc	(hl)
	cp	(hl)
	ret	nz
	ld	(hl),0
	dec	hl
	inc	(hl)
	ret
; the character A to the file
rd_put:
	ld	b,a
	ld	a,(rd_out)
rdr28:
	dec	a
	jr	z,rd_pf
	dec	a
	ret	nz
	ld	e,b
	ld	c,5		; _LSTOUT
	jr	rd_k1
rd_pf:
	ld	hl,(rd_opos)
rdr29:
	ld	de,(rd_obuf)
rdr30:
	push	hl
	add	hl,de
	ld	(hl),b
	pop	hl
	inc	hl
	ld	(rd_opos),hl
rdr31:
	ld	a,h
	cp	2
	ret	c
	ld	hl,0
	ld	(rd_opos),hl
rdr32:
	ld	hl,(rd_ocl)
rdr33:
	ld	a,(rd_onum)
rdr34:
	dec	a
	cp	l
	jr	c,rd_nospc
	ld	b,h
	ld	a,l
	ld	hl,rd_ol
rdr35:
	call	rd_sec
rdr36:
	ld	hl,rd_osn
rdr37:
	ld	a,(rd_ospc)
rdr38:
	call	rd_adv
rdr39:
	ld	a,(rd_odrv)
rdr40:
	ld	hl,(rd_obuf)
rdr41:
	ld	c,0x30
	call	rd_io
rdr42:
	ret	nc
rd_nospc:
	ld	a,1
	ld	(rd_full),a
rdr43:
	ret
rd_k1:
	jp	rd_k
rdr44:
; the sector DE of the drive A at HL: C = 2Fh reads, 30h writes; carry: error.
; The program keeps its transfer address and its registers
rd_io:
	push	ix
	push	iy
	exx
	push	bc
	push	de
	push	hl
	exx
	ex	af,af
	push	af
	ex	af,af
	push	de
	push	bc
	push	af
	ex	de,hl
	ld	c,0x1A
	call	rd_k
rdr45:
	pop	af
	pop	bc
	pop	de
	ld	l,a
	ld	h,1
	call	rd_k
rdr46:
	push	af
	ld	de,(rd_dta)
rdr47:
	ld	c,0x1A
	call	rd_k
rdr48:
	pop	bc
	ex	af,af
	pop	af
	ex	af,af
	exx
	pop	hl
	pop	de
	pop	bc
	exx
	pop	iy
	pop	ix
	push	bc
	pop	af
	ret
rd_end:
rdr_table:
	.dw	rdr01-2, rdr02-2, rdr03-2, rdr04-2, rdr05-2, rdr06-2, rdr07-2, rdr08-2
	.dw	rdr09-2, rdr10-2, rdr11-2, rdr12-2, rdr13-2, rdr14-2, rdr15-2, rdr16-2
	.dw	rdr17-2, rdr18-2, rdr19-2, rdr20-2, rdr21-2, rdr22-2, rdr23-2, rdr24-2
	.dw	rdr25-2, rdr26-2, rdr27-2, rdr28-2, rdr29-2, rdr30-2, rdr31-2, rdr32-2
	.dw	rdr33-2, rdr34-2, rdr35-2, rdr36-2, rdr37-2, rdr38-2, rdr39-2, rdr40-2
	.dw	rdr41-2, rdr42-2, rdr43-2, rdr44-2, rdr45-2, rdr46-2, rdr47-2, rdr48-2
	.dw	0
__endasm;

static struct redir *
block(void)
{
	struct redir *b = *(struct redir **)6;

	return b->magic[0] == 'R' && b->magic[1] == 'D' && b->jump[0] == 0xC3 ? b : 0;
}

/* a copy of code that is moved by `d`: the words of the table */
static void
relocate(const u16 *t, u16 d)
{
	for(; *t; t++)
		*(u16 *)(*t + d) += d;
}

/* PRN, NUL...: 0 for a file, 3 for nothing, 4 for the console */
static u8
device(const char *s)
{
	if(eq(s, "PRN") || eq(s, "LST"))
		return 2;
	if(eq(s, "NUL"))
		return 3;
	return eq(s, "CON") ? 4 : 0;
}

static u8
failed(const char *s)
{
	bad(s);
	return 0;
}

static u8
infile(struct redir *b, const char *s, u8 del)
{
	struct dirent e;
	u16 c, sec, off, dir;
	u8 n = 0;

	if(!progpath(s, &dir))
		return 0;
	if(fs_find(dir, tmp, &e, &sec, &off) || (e.attr & AttrDir))
		return failed("File not found");
	for(c = e.cluster; c && n < MaxCl; c = fs_nextcl(c))
		b->il[n++] = fs_secof(c);
	if(c || e.size > 0xFFFF)
		return failed("File too big");
	b->idrv = fs_drive();
	b->ispc = (u8)fs_spc();
	b->ipos = SecSize;
	b->left = (u16)e.size;
	b->idir = dir;
	memcpy(b->iname, tmp, 11);
	b->idel = del;
	b->in = 1;
	return 1;
}

static u8
outfile(struct redir *b, const char *s, u8 app)
{
	struct dirent e;
	u16 c, sec, off, n, dir;	/* sec and off: of its entry */
	u8 r, spc;

	if(!progpath(s, &dir))
		return 0;
	r = fs_find(dir, tmp, &e, &sec, &off);
	if(r == FsOk && (e.attr & (AttrDir | 1)))
		return failed(e.attr & 1 ? "Read only file" : "Directory exists");
	if(r == FsOk && !app) {
		r = fs_delete(dir, tmp);
		if(r)
			return failed(fs_error(r));
		r = FsNotFound;
	}
	if(r) {
		r = fs_create(dir, tmp, &e, &sec, &off);
		if(r)
			return failed(fs_error(r));
	}
	spc = (u8)fs_spc();
	b->ospc = spc;
	b->odrv = fs_drive();
	b->odir = dir;
	memcpy(b->oname, tmp, 11);
	/* the last cluster, if it has room */
	for(c = e.cluster; c; c = fs_nextcl(c)) {
		if(b->olast)
			b->obase += (u16)spc * SecSize;
		b->olast = c;
	}
	c = b->olast;
	if(c) {
		n = (u16)(e.size - b->obase);
		b->osn = (u8)(n / SecSize);
		b->opos = n % SecSize;
		if(b->osn < spc) {
			b->ol[b->onum++] = fs_secof(c);
			if(b->opos && fs_readsec(fs_secof(c) + b->osn, (u8 *)b->obuf))
				return failed(fs_error(FsDisk));
		} else {
			b->osn = 0;
			b->obase += (u16)spc * SecSize;
		}
	}
	while(b->onum < MaxCl && (n = fs_alloc(c)) != 0) {
		c = n;
		if(e.cluster == 0)
			e.cluster = c;
		b->ol[b->onum++] = fs_secof(c);
	}
	if(b->onum == 0)
		return failed(fs_error(FsFull));
	fs_flushfat();
	if(fs_putent(sec, off, &e))
		return failed(fs_error(FsDisk));
	b->out = 1;
	return 1;
}

/* the files for a command: 0, it cannot run (said why) */
u8
redir_begin(const char *in, const char *out, u8 app, u8 del)
{
	u16 n = (u16)(rd_end - rd_head), size = n, d;
	u8 di = in[0] ? device(in) : 4, dout = out[0] ? device(out) : 4;
	struct redir *b;

	if(di == 0)
		size += SecSize;
	if(dout == 0)
		size += SecSize;
	d = (u16)wb - size;
	if((u16)wb < size || d < (u16)__end || d < 0x8000)
		return failed("Not enough memory");
	b = (struct redir *)d;
	memcpy(b, rd_head, n);
	relocate(rdr_table, d - (u16)rd_head);
	b->old = *(u16 *)6;
	*(u16 *)(d + (rd_k - rd_head) + 1) = b->old;
	b->obuf = d + n;
	b->ibuf = d + size - SecSize;
	if(di == 0 && !infile(b, in, del))
		return 0;
	if(di == 3)
		b->in = 1;		/* it ends at once */
	if(dout == 0 && !outfile(b, out, app))
		return 0;
	if(dout == 2 || dout == 3)
		b->out = dout;
	*(u16 *)6 = d;
	return 1;
}

/* the end of the command: its files are closed.  A partial sector, the size,
 * and the clusters that were not used */
void
redir_end(void)
{
	struct redir *b = block();
	struct dirent e;
	u16 sec, off, last;
	u8 used, r = FsOk;

	if(b == 0)
		return;
	*(u16 *)6 = b->old;
	b->magic[0] = 0;
	if(b->out == 1) {
		fs_setdrive(b->odrv);
		r = fs_mount();
		used = b->ocl;
		if(b->ocl == b->onum)
			b->opos = 0;
		if(b->opos && r == FsOk)
			r = fs_writesec(b->ol[used] + b->osn, (u8 *)b->obuf);
		if(b->osn || b->opos)
			used++;
		last = used ? fs_clof(b->ol[used - 1]) : b->olast;
		if(r == FsOk)
			r = fs_where1(b->odir, b->oname, &sec, &off);
		if(r == FsOk) {
			memcpy(&e, wb->sec + off, sizeof e);
			if(last == 0) {
				fs_cut(e.cluster, 1);
				e.cluster = 0;
			} else
				fs_cut(last, 0);
			e.size = b->obase + ((u32)b->ocl * b->ospc + b->osn) * SecSize + b->opos;
			fs_stamp(&e);
			r = fs_flushfat();
			if(r == FsOk)
				r = fs_putent(sec, off, &e);
		}
		if(r || b->full)
			bad(fs_error(r ? r : FsFull));
	}
	if(b->idel) {
		fs_setdrive(b->idrv);
		if(fs_mount() == FsOk)
			fs_delete(b->idir, b->iname);
	}
	bdos(13, 0, 0);
	fs_setdrive(w->drive);
}
