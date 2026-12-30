/* Commands of the DOS 1 mode that are not kept in memory (sh2.c): ATTRIB,
 * ATDIR, VOL, DATE, TIME, VER, COLOR, FREE, VERIFY and YENSLASH. */
#include "cmds.h"
#include "command_version.h"
#include "../../kernel/version.h"

/* -------- ATTRIB, ATDIR */

static u8 attron, attroff;

static u8
attrone(struct loc *l, struct dirent *e, u16 index)
{
	u16 s, o;

	if(!ask(e->name))
		return 0;
	fs_where(l->dir, index, &s, &o);
	e->attr = (u8)((e->attr | attron) & ~attroff);
	return fs_putent(s, o, e);
}

/* ATTRIB with no + or -: RHSA  D:\PATH\NAME, each letter or a space */
static u8
attrshow(struct loc *l, struct dirent *e, u16 index)
{
	static const char letters[] = "RHS\0\0A";
	char b[13];
	u8 k;

	(void)index;
	for(k = 0; k < 6; k++)
		if(letters[k])
			putch(e->attr & (1 << k) ? letters[k] : ' ');
	puts1("  ");
	putch((char)('A' + l->drive));
	putch(':');
	puts1(l->path);
	if(l->path[1])
		putch('\\');
	fname(b, e->name);
	msg(b);
	return 0;
}

/* ATTRIB {+|-}{R|H|A}... name... [/S] [/P] [/H]; with no + or - it
 * lists the attributes, of all the files when no name is given.  S is
 * not set: a system IO.SYS or MSXDOS.SYS would not boot.
 * ATDIR {+|-}H... name... [/S] [/P] [/H].  As in the full COMMAND.COM, a
 * letter both + and - is an error, and a hidden file is only found with
 * /H (-H too) */
static void
attrib1(u8 kind)
{
	struct loc l;
	u8 k, r, bit, list;
	char *a;

	if(!options("SPH"))
		return;
	attron = attroff = 0;
	for(k = 1; k < nargs && (arg[k][0] == '+' || arg[k][0] == '-'); k++)
		for(a = arg[k]; *a == '+' || *a == '-'; a += 2) {
			switch(upper(a[1])) {
			case 'R': bit = AttrRO; break;
			case 'H': bit = AttrHid; break;
			case 'A': bit = AttrArc; break;
			default: bit = 0;
			}
			if(bit == 0 || (kind == Dirs && bit != AttrHid) ||
			    (*a == '+' ? attroff : attron) & bit) {
				fail("Invalid attributes");
				return;
			}
			if(*a == '+')
				attron |= bit, attroff &= ~bit;
			else
				attroff |= bit, attron &= ~bit;
		}
	list = (attron | attroff) == 0;
	if(list ? kind == Dirs : k >= nargs) {
		fail("Missing parameter");
		return;
	}
	if(k >= nargs)
		arg[nargs++] = "";	/* ATTRIB alone: the current directory */
	for(; k < nargs; k++) {
		if(!locate(arg[k], &l, kind == Files))
			return;
		found = 0;
		r = each(&l, kind, list ? attrshow : attrone);
		if(r)
			failfs(r);
		else if(found == 0)
			fail(kind == Dirs ? "Directory not found" : "File not found");
	}
}

void c_attrib(void) { attrib1(Files); }
void c_atdir(void) { attrib1(Dirs); }

/* -------- VOL */

/* VOL [d:] [label] */
void
c_vol(void)
{
	struct dirent e;
	u16 i = 0, s, o;
	const char *p;
	u8 d, k;

	if(!options(""))
		return;
	d = drivepart(nargs > 1 ? arg[1] : "", &p);
	if(d == 0xFF)
		return;
	k = 1;
	if(nargs > 1 && arg[1][1] == ':' && arg[1][2] == 0)
		k = 2;
	if(nargs <= k) {
		volname(d);
		return;
	}
	while(fs_next(0, &i, &e))
		if(e.attr & AttrVol)
			break;
	if(!(e.attr & AttrVol) || i == 0) {
		if(fs_create(0, (const u8 *)"           ", &e, &s, &o) && fs_where(0, 0, &s, &o)) {
			failfs(FsFull);
			return;
		}
	} else
		fs_where(0, i - 1, &s, &o);
	memset(e.name, ' ', 11);
	for(p = arg[k]; *p && p - arg[k] < 11; p++)
		e.name[p - arg[k]] = upper(*p);
	e.attr = AttrVol;
	e.cluster = 0;
	e.size = 0;
	if(fs_putent(s, o, &e))
		failfs(FsDisk);
}

/* -------- DATE, TIME */

/* numbers separated by - / . : or space */
static u8
nums(const char *s, u16 *v, u8 max)
{
	u8 n = 0;

	while(*s && n < max) {
		if(*s < '0' || *s > '9')
			return 0;
		v[n] = 0;
		while(*s >= '0' && *s <= '9')
			v[n] = v[n] * 10 + (u16)(*s++ - '0');
		n++;
		if(*s == '-' || *s == '/' || *s == '.' || *s == ':' || *s == ' ')
			s++;
	}
	return *s == 0 ? n : 0;
}

static void
askline(const char *prompt, char *out)
{
	puts1(prompt);
	LINE[0] = 20;
	bdos(0x0A, (u16)LINE, 0);
	crlf();
	LINE[2 + LINE[1]] = 0;
	strcpy(out, (char *)LINE + 2);
}

/* DATE [date]: in the order of the DATE item, mm-dd-yy by default */
void
c_date(void)
{
	static const char *const dow[] = { "Sun", "Mon", "Tues", "Wednes",
		"Thurs", "Fri", "Satur" };
	char line[24];
	u16 v[3], y, m, d;
	u16 packed;

	if(nargs < 2) {
		/* HL = year, D = month, E = day, A = day of the week; the
		 * console output after it changes them */
		u8 wd = bdos(0x2A, 0, 0) % 7;

		packed = (u16)((bdos_hl - 1980) << 9 | (bdos_de >> 8) << 5 | (bdos_de & 31));
		puts1("Current date is ");
		puts1(dow[wd]);
		puts1("day ");
		date(packed);
		nl();
		askline("Enter new date: ", line);
		if(line[0] == 0)
			return;
	} else {
		strcpy(line, arg[1]);
	}
	if(nums(line, v, 3) != 3) {
		fail("Invalid date");
		return;
	}
	m = v[0], d = v[1], y = v[2];
	{
		char *f = getenv1("DATE");

		if(f && upper(*f) == 'D')
			d = v[0], m = v[1];
		else if(f && upper(*f) == 'Y')
			y = v[0], m = v[1], d = v[2];
	}
	if(y < 80)
		y += 2000;
	else if(y < 100)
		y += 1900;
	if(bdos(0x2B, (u16)(m << 8 | d), y))
		fail("Invalid date");
}

/* TIME [hh:mm[:ss]] */
void
c_time(void)
{
	char line[24];
	u16 v[3];
	u8 n;

	if(nargs < 2) {
		u16 hm, sec;

		bdos(0x2C, 0, 0);	/* H = hours, L = minutes, D = seconds */
		hm = bdos_hl;
		sec = bdos_de >> 8;
		puts1("Current time is ");
		two(hm >> 8);
		putch(':');
		two(hm & 255);
		putch(':');
		two(sec);
		nl();
		askline("Enter new time: ", line);
		if(line[0] == 0)
			return;
	} else
		strcpy(line, arg[1]);
	n = nums(line, v, 3);
	if(n < 2) {
		fail("Invalid time");
		return;
	}
	if(n < 3)
		v[2] = 0;
	if(bdos(0x2D, (u16)(v[2] << 8), (u16)(v[0] << 8 | v[1])))
		fail("Invalid time");
}

/* -------- VER */

/* VER: what the system that runs says of itself, as the full COMMAND.COM
 * shows it: the MSX generation from MSXVER (002Dh of the BIOS ROM), the
 * CPU (GETCPU on a turbo R, a Z80 on the others), the kernel and the
 * MSX-DOS API from _DOSVER - which only this system's kernel has in its
 * MSX-DOS 1 mode, the others of DOS 1 do not -, and the
 * version of this program from its build.  (The BIOS has no version of
 * its own to show: MSXVER is the generation.) */
u8 getcpu(void);
void dosver(void);
extern u16 dv_bc, dv_ix, dv_iy;

__asm
	.text
	.globl	getcpu, dosver, dv_bc, dv_ix, dv_iy
; u8 getcpu(void): GETCPU of a turbo R BIOS
getcpu:
	push	ix
	push	iy
	ld	iy,(0xFCC0)	; IYh := the slot of the BIOS
	ld	ix,0x0183	; GETCPU
	call	0x001C		; CALSLT
	ei
	pop	iy
	pop	ix
	ld	l,a
	ld	h,0
	ret

; void dosver(void): _DOSVER with the magic numbers
dosver:
	push	ix
	push	iy
	ld	b,0x5A
	ld	hl,0x1234
	ld	de,0xABCD
	ld	ix,0
	ld	c,0x6F
	call	5
	ld	(dv_bc),bc
	ld	(dv_ix),ix
	ld	(dv_iy),iy
	pop	iy
	pop	ix
	ret
dv_bc:	.dw	0
dv_ix:	.dw	0
dv_iy:	.dw	0
__endasm;

static void
dec(u8 v)
{
	putnum(v, 1);
}

void
c_ver(void)
{
	static const char *const gens[] = { "MSX1", "MSX2", "MSX2+", "MSX turboR" };
	static const char *const cpus[] = { "Z80", "R800-ROM", "R800-RAM" };
	u8 g = rdslt_bios(0x2D), c = 0, k;
	u8 dos2 = *(u8 *)0xF313 != 0, asks = dos2;	/* DOS_VER */

	/* A DOS 1 kernel does not check the function number: _DOSVER is
	 * asked only of one known to have it, the kernel of this system in
	 * its MSX-DOS 1 mode, whose banks all say "DOS3" at 407Bh of the
	 * master disk ROM (its slot at F348h) */
	if(!dos2) {
		for(k = 0; k < 4 && rdslt(*(u8 *)0xF348, 0x407B + k) == (u8)"DOS3"[k]; k++)
			;
		asks = k == 4;
	}

	puts1("MSX-DOS System Information");
	crlf();
	crlf();
	puts1("Hardware:");
	crlf();
	puts1("  MSX    : ");
	puts1(g < 4 ? gens[g] : "Unknown");
	crlf();
	puts1("  CPU    : ");
	if(g >= 3)
		c = getcpu();
	puts1(g < 3 ? "Z80" : c < 3 ? cpus[c] : "Unknown");
	crlf();
	crlf();
	puts1("Operating System:");
	crlf();
	puts1("  Kernel : ");
	if(asks)
		dosver();
	if(w->d1kernel) {		/* the same system, its DOS 1 kernel */
		dec(MAIN_MSXDOS_VERSION);
		putch('.');
		dec(SEC_MSXDOS_VERSION_HIGH);
		puts1(" (MSX-DOS 1 mode)");
	} else if(asks && dv_ix >> 8 == 1) {
		dec((u8)dv_ix);
		putch('.');
		dec((u8)(dv_iy >> 8));
		if((u8)dv_iy) {
			putch('.');
			dec((u8)dv_iy);
		}
		if(!dos2)
			puts1(" (MSX-DOS 1 mode)");
	} else
		puts1("Not available");
	crlf();
	puts1("  DOS API: MSX-DOS ");
	if(asks) {
		dec((u8)(dv_bc >> 8));
		putch('.');
		putch((char)('0' + (dv_bc >> 4 & 15)));
		putch((char)('0' + (dv_bc & 15)));
	} else
		putch('1');
	crlf();
	puts1("  Shell  : " COMMAND_VERSION);
	crlf();
	crlf();
	puts1("TYPE COMMAND.COM for more details");
	crlf();
}

/* -------- COLOR, FREE, VERIFY, YENSLASH */

/* COLOR foreground [background [border]]: 0 to 15, by the BIOS (CHGCLR) */
void chgclr(void);

__asm
	.text
	.globl	chgclr
chgclr:
	push	ix
	push	iy
	ld	iy,(0xFCC1-1)	; IYh := the slot of the BIOS (EXPTBL)
	ld	ix,0x0062	; CHGCLR
	call	0x001C		; CALSLT
	pop	iy
	pop	ix
	ei
	ret
__endasm;

void
c_color(void)
{
	u8 k, v;
	const char *p;

	if(!need(1))
		return;
	for(k = 1; k < nargs && k < 4; k++) {
		v = 0;
		for(p = arg[k]; *p >= '0' && *p <= '9'; p++)
			v = (u8)(v * 10 + (*p - '0'));
		if(*p || p == arg[k] || v > 15) {
			fail("Invalid parameter");
			return;
		}
		((u8 *)0xF3E9)[k - 1] = v;	/* FORCLR, BAKCLR, BDRCLR */
	}
	chgclr();
}

/* FREE [d:] */
void
c_free(void)
{
	const char *p;
	u32 f;
	u8 d;

	if(!options(""))
		return;
	d = drivepart(nargs > 1 ? arg[1] : "", &p);
	if(d == 0xFF)
		return;
	f = (u32)fs_free() * fs_spc() * SecSize;
	putch(' ');
	putnum(f / 1024, 1);
	msg("K free");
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

/* YENSLASH [ON|OFF [/T]] */
void
c_yenslash(void)
{
	if(nargs == 1) {
		puts1("YENSLASH=");
		line(w->yen ? "ON" : "OFF");
		return;
	}
	if(eq(arg[1], "ON"))
		w->yen = 1;
	else if(eq(arg[1], "OFF"))
		w->yen = 0;
	else {
		bad("Invalid parameter");
		return;
	}
	if(nargs == 2)
		setenv1("YENSLASH", w->yen ? "ON" : "");
	yenpat(w->yen);
}
