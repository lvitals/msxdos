/* Commands of the DOS 1 mode on the machine: FORMAT, by the routines of the
 * disk interface, VERIFY, MODE, HERTZ and RESET. */
#include "sh.h"
#include <string.h>
#include "bootsect.h"	/* boot_code: made by the build */

extern u8 __end[];		/* the free memory, up to the work area */

u8 rdslt_bios(u16 addr);
u8 rdslt(u8 slot, u16 addr);
u16 slotcall(u8 slot, u16 addr, u16 a, u16 de, u16 hl, u16 bc);

__asm
	.text
	.globl	slotcall, c_reset
; u16 slotcall(slot, addr, a, de, hl, bc): a routine of a ROM.  HL, and
; carry and A in slotcf and slota
slotcall:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	a,(ix+6)
	push	af
	pop	iy
	ld	l,(ix+8)
	ld	h,(ix+9)
	push	hl
	ld	a,(ix+10)
	ld	e,(ix+12)
	ld	d,(ix+13)
	ld	l,(ix+14)
	ld	h,(ix+15)
	ld	c,(ix+16)
	ld	b,(ix+17)
	pop	ix
	call	0x001C		; CALSLT
	ei
	ld	(slota),a
	ld	a,0
	rla
	ld	(slotcf),a
	pop	iy
	pop	ix
	ret
	.globl	slota, slotcf
slota:	.db	0
slotcf:	.db	0

; void c_reset(void)
c_reset:
	ld	iy,(0xFCC0)
	ld	sp,0xF51F
	ld	ix,0
	jp	0x001C
__endasm;

extern u8 slota, slotcf;

static void
line(const char *s)
{
	puts1(s);
	crlf();
}

static u8
bad(const char *s)
{
	puts1("*** ");
	line(s);
	return 0;
}

/* the number `s`, 0xFF: it is not one up to 254 */
static u8
number(const char *s)
{
	u16 v = 0;

	if(*s == 0)
		return 0xFF;
	for(; *s; s++) {
		if(*s < '0' || *s > '9')
			return 0xFF;
		v = v * 10 + (*s - '0');
		if(v > 254)
			return 0xFF;
	}
	return (u8)v;
}

static u8
key(void)
{
	while(bdos(11, 0, 0))		/* what was typed before */
		getkey();
	return getkey();
}

/* the routine of the interface of the drive `d` and its number there: DRVTBL,
 * four pairs, drives and slot */
static u8
interface(u8 *d)
{
	const u8 *t = (const u8 *)0xFB21;
	u8 k;

	for(k = 0; k < 4; k++, t += 2) {
		if(*d < t[0])
			return t[1];
		*d -= t[0];
	}
	return 0;
}

static const char *
fmterror(u8 a)
{
	switch(a) {
	case 0: return "Write protected disk";
	case 2: return "Not ready";
	case 4: return "Data error";
	case 6: return "Seek error";
	case 8: return "Sector not found";
	case 10: return "Write error";
	case 12: return "Invalid parameter";
	case 14: return "Not enough memory";
	}
	return "Disk error";
}

/* the boot sector of the disk in `d`, with its parameters and a volume id */
static u8
bootsector(u8 d)
{
	u8 bpb[19], r = fs_use(d), k;
	u16 t = *(u16 *)0xFC9E;			/* JIFFY */

	if(r)
		return r;
	if(fs_readsec(0, wb->sec))
		return FsDisk;
	memcpy(bpb, wb->sec + 11, sizeof bpb);
	memcpy(wb->sec, boot_code, SecSize);
	memcpy(wb->sec + 11, bpb, sizeof bpb);
	for(k = 39; k < 43; k++) {
		wb->sec[k] = (u8)(t >> 8) & 0x7F;
		t = t * 181 + 359;
	}
	if(fs_writesec(0, wb->sec))
		return FsDisk;
	bdos(13, 0, 0);
	fs_setdrive(d);
	return FsOk;
}

/* the files of the system, from the drive it starts from */
static void
transfer(u8 d)
{
	static const char *const file[3] = { "A:\\IO.SYS", "A:\\MSXDOS.SYS", "A:\\COMMAND.COM" };
	char from[16], dest[4];
	u8 k;

	for(k = 0; k < 3; k++) {
		strcpy(from, file[k]);
		strcpy(dest, "A:\\");
		dest[0] += d;
		arg[1] = from;
		arg[2] = dest;
		nargs = 3;
		line(file[k] + 3);
		c_copy();
	}
}

/* FORMAT [d: [option] [/Q] [/S] [/X]] */
void
c_format(void)
{
	u8 d = 0xFF, unit, slot, choice = 0, quick = 0, sys = 0, ask = 1, k, c;
	u16 s, login;
	u8 *buf = __end;
	char *p;

	bdos(0x18, 0, 0);
	login = bdos_hl;
	for(k = 1; k < nargs; k++)
		for(p = arg[k]; *p; ) {
			if(*p == '/') {
				c = p[1] | 32;
				if(c == 'q')
					quick = 1;
				else if(c == 's')
					sys = 1;
				else if(c == 'x')
					ask = 0;
				else {
					bad("Invalid option");
					return;
				}
				p += 2;
			} else if(k == 1 && p == arg[1] && p[1] == ':') {
				d = (p[0] | 32) - 'a';
				p += 2;
			} else if(d != 0xFF && !choice && *p >= '1' && *p <= '9')
				choice = *p++ - '0';
			else {
				bad("Invalid parameter");
				return;
			}
		}
	if(d == 0xFF) {
		puts1("Drive name? (");
		for(k = 0; k < 8; k++)
			if(login >> k & 1) {
				if(k)
					putch(',');
				putch('A' + k);
			}
		puts1(") ");
		do
			d = (key() | 32) - 'a';
		while(d > 7 || !(login >> d & 1));
		putch('A' + d);
		crlf();
	}
	if(d > 7 || !(login >> d & 1) || (sys && d == 0)) {
		bad("Invalid drive");
		return;
	}
	if(!quick) {
		unit = d;
		slot = interface(&unit);
		/* CHOICE: a ROM may say what there is only with A = 1 */
		s = slotcall(slot, 0x4019, 1, (u16)unit << 8, 0, 0);
		if(s && !choice) {
			while((c = rdslt(slot, s++)) != 0)
				putch(c);
			puts1("? ");
			do
				choice = key() - '0';
			while(choice == 0 || choice > 9);
			putch('0' + choice);
			crlf();
		}
		if(!choice)
			choice = 1;
	}
	if(ask) {
		crlf();
		puts1("All data on drive ");
		putch('A' + d);
		line(": will be destroyed");
		puts1("Press any key to continue...");
		key();
		crlf();
	}
	if(quick) {
		k = fs_use(d);
		if(k == FsOk)
			k = fs_wipe();
		if(k) {
			bad(fs_error(k));
			return;
		}
	} else {
		k = fs_flushfat();
		if((u16)buf < 0x8000)
			buf = (u8 *)0x8000;
		/* DSKFMT, with all the memory up to this stack */
		slotcall(slot, 0x401C, choice, (u16)unit << 8, (u16)buf,
			(u16)(wb->stack - buf));
		c = slotcf;
		k = slota;
		fs_setdrive(d);		/* nothing in memory is of this disk */
		bdos(13, 0, 0);
		if(c) {
			bad(fmterror(k));
			return;
		}
	}
	line("Format complete");
	if(sys) {
		k = bootsector(d);
		if(k)
			bad(fs_error(k));
		else
			transfer(d);
	}
}

/* VERIFY [ON|OFF] */
void
c_verify(void)
{
	if(nargs > 1) {
		if(eq(arg[1], "ON"))
			bdos(0x2E, 1, 0);
		else if(eq(arg[1], "OFF"))
			bdos(0x2E, 0, 0);
		else
			bad("Invalid parameter");
		return;
	}
	puts1("VERIFY=");
	line(*(u8 *)0xF30D ? "ON" : "OFF");
}

/* MODE columns [rows]: 80 columns need the VDP of an MSX2 */
void
c_mode(void)
{
	u8 cols, rows = *(u8 *)0xF3B1;		/* CRTCNT */
	u8 slot = *(u8 *)0xFCC1;

	if(!need(1))
		return;
	cols = number(arg[1]);
	if(nargs > 2)
		rows = number(arg[2]);
	if(cols == 0 || cols > 80 || rows == 0 || rows > 26
	    || (cols > 40 && rdslt_bios(0x2D) == 0)) {
		bad("Invalid parameter");
		return;
	}
	*(u8 *)0xF3B1 = rows;
	if(cols > 32) {
		*(u8 *)0xF3AE = cols;		/* LINL40, INITXT */
		slotcall(slot, 0x6C, 0, 0, 0, 0);
	} else {
		*(u8 *)0xF3AF = cols;		/* LINL32, INIT32 */
		slotcall(slot, 0x6F, 0, 0, 0, 0);
	}
}

/* HERTZ 50|60: an MSX1 has only the frequency of its VDP */
void
c_hertz(void)
{
	u8 v, r = *(u8 *)0xFFE8;		/* RG9SAV */

	if(!need(1))
		return;
	v = number(arg[1]);
	if(v != 50 && v != 60) {
		bad("Invalid parameter");
		return;
	}
	if(rdslt_bios(0x2D) == 0)
		return;
	r = v == 50 ? r | 2 : r & 0xFD;
	slotcall(*(u8 *)0xFCC1, 0x47, 0, 0, 0, (u16)r << 8 | 9);	/* WRTVDP */
}

static void
hex4(u16 v)
{
	u8 k;

	for(k = 0; k < 4; k++, v <<= 4)
		putch("0123456789ABCDEF"[v >> 12]);
}

/* MEM, MEMORY: no mapper here, only the memory of the programs */
void
c_mem(void)
{
	u16 end = *(u16 *)6;

	line("Memory mapper: none");
	puts1("TPA end address: ");
	hex4(end);
	line("h");
	puts1("TPA size: ");
	putnum((end - 0x100) >> 10, 0);
	line("K");
}
