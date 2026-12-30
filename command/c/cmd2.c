/* Commands of the DOS 1 mode that are not kept in memory (sh2.c): FORMAT, by
 * the routines of the disk interface, HERTZ and MEM. */
#include "sh.h"
#include <string.h>
#include "bootsect.h"	/* boot_code: made by the build */

extern u8 __end[];		/* the free memory, up to the work area */


static u8
key(void)
{
	nokeys();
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

/* the files of the system, from the drive it starts from: the shell copies
 * them when it is back */
static void
transfer(u8 d)
{
	static const char *const file[3] = { "IO.SYS", "MSXDOS.SYS", "COMMAND.COM" };
	char *p = w->next, rest[LineMax + 2];
	u8 k;

	strcpy(rest, p);
	*p = 0;
	for(k = 0; k < 3; k++) {
		strcat(p, "^ECHO ");
		strcat(p, file[k]);
		strcat(p, "^COPY A:\\");
		strcat(p, file[k]);
		strcat(p, " A:\\");
		p[strlen(p) - 3] += d;
	}
	if(strlen(p) + strlen(rest) < sizeof w->next)
		strcat(p, rest);
}

/* FORMAT [d: [option] [/Q] [/S] [/X]] */
void
c_format(void)
{
	u8 d = 0xFF, unit, slot, choice = 0, quick = 0, sys = 0, ask = 1, k, c;
	u16 s, login;
	u8 *buf = __end, *end;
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
		/* DSKFMT, with all the memory up to this stack, or to the
		 * block of a redirection */
		end = wb->stack;
		if(*(u8 **)6 < end)
			end = *(u8 **)6;
		slotcall(slot, 0x401C, choice, (u16)unit << 8, (u16)buf,
			(u16)(end - buf));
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
	u16 end = (u16)w - WORK_ENTRY_SIZE;

	line("Memory mapper: none");
	puts1("TPA end address: ");
	hex4(end);
	line("h");
	puts1("TPA size: ");
	putnum((end - 0x100) >> 10, 0);
	line("K");
}
