/* A program for the test dos1-two: a file open on A: and another on B:, which
 * grow in turns, a record at a time.  Our DOS 1 kernel has one buffer for the
 * FATs of all the drives: it must be written and read again at each turn.
 * Then the files are compared, and the two copies of each FAT. */
#include <string.h>

typedef unsigned char u8;
typedef unsigned int u16;

static u8 f[2][40], buf[512], buf2[512];
static u16 r_hl;

__asm
	.text
	.globl	bdos
; u8 bdos(u8 fn, void *de, u16 hl)
bdos:
	pop	af
	pop	bc
	pop	de
	pop	hl
	push	hl
	push	de
	push	bc
	push	af
	push	ix
	push	iy
	call	5
	ld	(r_hl),hl
	pop	iy
	pop	ix
	ld	l,a
	ld	h,0
	ret
__endasm;
u8 bdos(u8 fn, void *de, u16 hl);

static void
s(const char *t)
{
	while(*t)
		bdos(2, (void *)*t++, 0);
}

static void
num(u16 v)
{
	if(v >= 10)
		num(v / 10);
	bdos(2, (void *)('0' + v % 10), 0);
}

static void
line(const char *t, u16 v)
{
	s(t);
	num(v);
	s("\r\n");
}

static void
fill(u8 d, u16 i)
{
	memset(buf, (u8)(i * 7 + d * 101 + 1), 128);
	*(u16 *)buf = i;
	buf[2] = d;
}

int
main(void)
{
	static const u16 n[2] = { 60, 45 };	/* records */
	u8 d, bad = 0;
	u16 i, k, spf = 3;

	bdos(0x1A, buf, 0);
	for(d = 0; d < 2; d++) {
		f[d][0] = d + 1;
		memcpy(f[d] + 1, d ? "TWO     DAT" : "ONE     DAT", 11);
		bad += bdos(0x16, f[d], 0) != 0;
	}
	for(i = 0; i < 60; i++)
		for(d = 0; d < 2; d++)
			if(i < n[d]) {
				fill(d, i);
				bad += bdos(0x15, f[d], 0) != 0;
			}
	for(d = 0; d < 2; d++)
		bad += bdos(0x10, f[d], 0) != 0;
	line("write errors ", bad);

	bdos(0x0D, 0, 0);
	bdos(0x1A, buf2, 0);
	bad = 0;
	for(d = 0; d < 2; d++) {
		memset(f[d] + 12, 0, 28);
		bad += bdos(0x0F, f[d], 0) != 0;
		line("size ", *(u16 *)(f[d] + 16));
	}
	for(i = 0; i < 60; i++)
		for(d = 0; d < 2; d++)
			if(i < n[d]) {
				fill(d, i);
				bad += bdos(0x14, f[d], 0) != 0;
				bad += memcmp(buf, buf2, 128) != 0;
			}
	line("read errors ", bad);

	bad = 0;
	for(d = 0; d < 2; d++) {
		bdos(0x1B, (void *)(d + 1), 0);
		line("free ", r_hl);
		for(i = 1; i <= spf; i++) {
			bdos(0x1A, buf, 0);
			bdos(0x2F, (void *)i, 0x0100 + d);
			bdos(0x1A, buf2, 0);
			bdos(0x2F, (void *)(i + spf), 0x0100 + d);
			bad += memcmp(buf, buf2, 512) != 0;
			for(k = 0; i == 1 && k < 512 && k < 3; k++)
				bad += d ? 0 : buf[0] != 0xF9;
		}
	}
	line("FAT errors ", bad);
	/* again, now deleting one with the other open */
	bdos(0x1A, buf, 0);
	memset(f[1] + 12, 0, 28);
	bdos(0x0F, f[1], 0);
	fill(1, 45);
	*(u16 *)(f[1] + 33) = 45;
	bad = bdos(0x22, f[1], 0) != 0;
	bad += bdos(0x13, f[0], 0) != 0;
	*(u16 *)(f[1] + 33) = 60;
	bad += bdos(0x22, f[1], 0) != 0;
	bad += bdos(0x10, f[1], 0) != 0;
	line("errors ", bad);
	for(d = 0; d < 2; d++) {
		bdos(0x1B, (void *)(d + 1), 0);
		line("free ", r_hl);
	}
	return 0;
}
