/* LOCK, DSKCHK, ASSIGN and BUFFERS on our DOS 1 kernel, which has no room for
 * them: three of its instructions, in the RAM, are made to go through code in
 * the work area of the shell.
 *	ISNEW	has the disk changed?  LOCK and DSKCHK answer for the driver
 *	UNIT	the drive of the interface for a letter: ASSIGN
 *	SECTORS	the transfers: the sectors that BUFFERS keeps
 * Each one is looked for by its bytes (kernel/dos1/dos1.c), once.  This is of
 * the second part (sh2.c): what it leaves goes on in the work area. */
#include "sh.h"
#include <string.h>

extern u8 hk_head[], hk_end[], hk_new[], hk_isnew[], hk_unit[], hk_drop[];
extern u8 hk_undo[], hk_1[], hk_2[], hk_3[], hk_4[], hk_5[], hk_6[], hk_7[];
extern u8 ca_head[], ca_end[], ca_drv[];
extern u16 hkr_table[], car_table[];

__asm
	.text
	.globl	hk_head, hk_end, hk_new, hk_isnew, hk_unit, hk_drop, hkr_table
	.globl	hk_undo, hk_1, hk_2, hk_3, hk_4, hk_5, hk_6, hk_7
	.globl	ca_head, ca_end, ca_drv, car_table
hk_head:
hk_lock: .db	0		; LOCK: a bit for each drive
hk_off:	.db	0		; DSKCHK OFF
hk_asg:	.db	0, 1, 2, 3, 4, 5, 6, 7	; ASSIGN
hk_new:
	ld	a,(ix+0)	; its drive
	inc	a
	ld	b,a
	ld	a,(hk_lock)
hkr01:
hk_l:
	rrca
	djnz	hk_l
	jr	c,hk_same
	ld	hl,0x4013	; DSKCHG
hk_isnew:
	call	0		; the rest of ISNEW
	push	af
	jr	c,hk_other
	ld	a,(hk_off)
hkr02:
	or	a
	jr	z,hk_test
	ld	a,b
	or	a
	jr	nz,hk_test
	inc	b		; unknown: the same one
hk_test:
	ld	a,b
	dec	a
hk_other:
hk_drop:
	call	nz,hk_ret	; what BUFFERS keeps is not of this disk
hkr03:
	pop	af
	ret
hk_same:
	ld	b,1
	or	a
hk_ret:
	ret
hk_unit:
	ld	a,(0)		; DRIVE
	ld	hl,hk_asg
hkr04:
	add	a,l
	ld	l,a
	jr	nc,hk_u1
	inc	h
hk_u1:
	ld	a,(hl)
	ret
; the kernel as it was: BASIC is about to start, or COMMAND.COM will be read
; over this
hk_undo:
	ld	a,0x21
hk_1:	ld	(0),a
	ld	hl,0x4013
hk_2:	ld	(0),hl
	ld	a,0x3A
hk_3:	ld	(0),a
hk_4:	ld	hl,0
hk_5:	ld	(0),hl
hk_6:	ld	hl,0
hk_7:	ld	(0),hl
	ret
hk_end:
hkr_table:
	.dw	hkr01-2, hkr02-2, hkr03-2, hkr04-2
	.dw	0
ca_head:
	jp	ca_go
car01:
	jp	ca_drop
car02:
ca_n:	.db	0
ca_next: .db	0
ca_buf:	.dw	0
ca_tab:	.ds	24		; MaxBufs times 3: drive (its DPB), sector
; instead of the driver: carry writes, B sectors from DE to HL, IX = the DPB
ca_go:
	jr	c,ca_write
	ld	a,b
	dec	a
	jr	nz,ca_drv0
	push	bc
	push	hl
	push	ix
	pop	hl
	ld	c,l
	ld	a,(ca_n)
car03:
	ld	b,a
	ld	hl,ca_tab
car04:
ca_find:
	ld	a,(hl)
	inc	hl
	cp	c
	jr	nz,ca_f2
	ld	a,(hl)
	cp	e
	jr	nz,ca_f2
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	d
	jr	z,ca_hit
ca_f2:
	inc	hl
	inc	hl
	djnz	ca_find
	pop	hl
	pop	bc
	push	de
	push	hl
	or	a
	call	ca_drv
car05:
	pop	hl
	pop	de
	ret	c
	push	hl		; it takes the place of the oldest one
	ld	a,(ca_n)
car06:
	ld	c,a
	ld	a,(ca_next)
car07:
	inc	a
	cp	c
	jr	c,ca_put
	xor	a
ca_put:
	ld	(ca_next),a
car08:
	push	af
	ld	c,a
	add	a,a
	add	a,c
	ld	c,a
	ld	b,0
	ld	hl,ca_tab
car09:
	add	hl,bc
	push	ix
	pop	bc
	ld	(hl),c
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	af
	call	ca_adr
car10:
	ex	de,hl
	pop	hl
	jr	ca_copy
ca_hit:
	ld	a,(ca_n)
car11:
	sub	b
	call	ca_adr
car12:
	pop	de
	pop	bc
ca_copy:
	ld	bc,512
	ldir
	xor	a
	ret
ca_adr:
	add	a,a
	ld	b,a
	ld	c,0
	ld	hl,(ca_buf)
car13:
	add	hl,bc
	ret
ca_write:			; what it writes over is not kept
	push	bc
	push	de
	push	hl
	call	ca_drop
car14:
	pop	hl
	pop	de
	pop	bc
	scf
	jr	ca_drv
ca_drv0:
	or	a
ca_drv:
	jp	0		; DRIVER
ca_drop:
	push	bc
	push	hl
	ld	hl,ca_tab
car15:
	ld	b,24
ca_d1:
	ld	(hl),0xFF
	inc	hl
	djnz	ca_d1
	pop	hl
	pop	bc
	ret
ca_end:
car_table:
	.dw	car01-2, car02-2, car03-2, car04-2, car05-2, car06-2, car07-2, car08-2
	.dw	car09-2, car10-2, car11-2, car12-2, car13-2, car14-2, car15-2
	.dw	0
__endasm;

#define HK(p)	((u8 *)w->hooks + ((p) - hk_head))

static u8
is(const u8 *k, const u8 *code, u16 mask, u8 n)
{
	for(; n; n--, k++, code++, mask >>= 1)
		if((mask & 1) && *k != *code)
			return 0;
	return 1;
}

/* a copy of code that is moved by `d`: the words of the table */
static void
relocate(const u16 *t, u16 d)
{
	for(; *t; t++)
		*(u16 *)(*t + d) += d;
}

/* the room for `n` sectors above the work area */
static u16
bufroom(u8 n)
{
	return n ? (u16)(ca_end - ca_head) + (u16)n * SecSize : 0;
}

static void
operand(u8 *p, u16 v)
{
	*(u16 *)(HK(p) + 1) = v;
}

/* the kernel goes through the work area, which may have moved.  0 (said): it
 * is not ours */
u8
hooks(void)
{
	static const u8 isnew[] = { 0x22, 0, 0, 0x06, 0x00, 0xDD, 0x4E, 0, 0xDD, 0xE5 };
	static const u8 unit[] = { 0xE5, 0x3A, 0, 0, 0x21, 0x21, 0xFB, 0xBE };
	static const u8 sectors[] = { 0xC5, 0xD5, 0xE5, 0xDD, 0x4E, 0, 0xCD, 0, 0, 0xE1, 0xD1, 0xC1, 0xC9 };
	u8 *p, *k = (u8 *)w->d1kernel, *isn, *un;

	if(!w->khooks && k)
		for(p = k; p < k + 0x1800; p++) {
			if(*p == 0x22 && is(p, isnew, 0x379, 10))
				w->kisnew = p;
			else if(*p == 0xE5 && is(p, unit, 0xF3, 8))
				w->kunit = p + 1;
			else if(*p == 0xC5 && is(p, sectors, 0x1E5F, 13))
				w->ksectors = p + 7;
		}
	isn = w->kisnew;
	un = w->kunit;
	if(!k || !isn || !un || !w->ksectors)
		return bad("Not available with the kernel of the Disk ROM");
	if(!w->khooks) {
		w->kdrive = *(u16 *)(un + 1);
		w->kdriver = *(u16 *)w->ksectors;
		w->hooks[0] = w->hooks[1] = 0;
		for(p = w->assign; p < w->assign + 8; p++)
			*p = (u8)(p - w->assign);
	}
	memcpy(w->hooks + 2, w->assign, 8);
	memcpy(w->hooks + 10, hk_head + 10, (u16)(hk_end - hk_head) - 10);
	relocate(hkr_table, (u16)w->hooks - (u16)hk_head);
	operand(hk_isnew, (u16)isn);
	operand(hk_unit, w->kdrive);
	operand(hk_1, (u16)isn - 3);
	operand(hk_2, (u16)isn - 2);
	operand(hk_3, (u16)un);
	operand(hk_4, w->kdrive);
	operand(hk_5, (u16)un + 1);
	operand(hk_6, w->kdriver);
	operand(hk_7, (u16)w->ksectors);
	p = 0;
	if(w->nbufs) {
		p = (u8 *)w + sizeof *w;
		memcpy(p, ca_head, (u16)(ca_end - ca_head));
		relocate(car_table, (u16)p - (u16)ca_head);
		p[6] = w->nbufs;
		*(u16 *)(p + 8) = (u16)p + (u16)(ca_end - ca_head);
		memset(p + 10, 0xFF, 24);
		*(u16 *)(p + (ca_drv - ca_head) + 1) = w->kdriver;
		operand(hk_drop, (u16)p + 3);
	}
	*(u16 *)(isn - 2) = (u16)HK(hk_new);
	isn[-3] = 0xC3;
	*(u16 *)(un + 1) = (u16)HK(hk_unit);
	un[0] = 0xCD;
	*(u16 *)w->ksectors = p ? (u16)p : w->kdriver;
	*(u16 *)(w->undo + 1) = (u16)HK(hk_undo);
	w->undo[0] = 0xC3;
	w->khooks = 1;
	return 1;
}

static u8 want;
void onload(void);

__asm
	.text
	.globl	onload
onload:
	ld	sp,0xF660	; LoadStack: the area goes over the other one
	call	movework
	jp	0
__endasm;

/* the work area to where `want` sectors fit after it, with all that points
 * into it */
void
movework(void)
{
	u8 *e = (u8 *)w - WORK_ENTRY_SIZE, k;
	u8 *to = (u8 *)((u16)((u8 *)(w->d1kernel - WORK_ENTRY_SIZE) -
		sizeof(struct work) - bufroom(want)) & 0xFFF0);
	u16 d = (u16)to - (u16)e;

	((void (*)(void))w->undo)();
	w->nbufs = want;
	memmove1((char *)to, (char *)e, WORK_ENTRY_SIZE + sizeof(struct work));
	mkentry(to, *(u16 *)(to + WORK_ENTRY_KERNEL), 0);
	*(u8 **)6 = to;
	w = (struct work *)(to + WORK_ENTRY_SIZE);
	for(k = 0; k < sizeof w->rlfix; k++)
		*(u16 *)(w->reload + w->rlfix[k]) += d;
	*(u16 *)1 = (u16)w->reload;
	hooks();
}

/* BUFFERS: as many as fit, up to `n` */
void
setbufs(u8 n)
{
	u8 asked = n;

	if(n > MaxBufs)
		n = MaxBufs;
	/* the shell has to fit below them, and to have room to copy */
	while(n && (u16)w + bufroom(w->nbufs) - bufroom(n) <
	    w->d1top + sizeof(struct workbuf) + WORK_ENTRY_SIZE + 1024)
		n--;
	want = n;
	if(n != asked) {
		puts1("BUFFERS=");	/* as many as fit */
		putnum(n, 1);
		crlf();
	}
	if(n != w->nbufs)
		onload();
}
