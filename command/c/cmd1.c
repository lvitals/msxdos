/* The commands on files and directories of the DOS 1 mode, with the
 * syntax and the options of the full COMMAND.COM (docs/en/internals/shell-commands.md):
 * DIR and DIRB, CD and CDD, MD, RD, REN and RNDIR, DEL, TYPE, COPY,
 * CONCAT, MOVE and MVDIR, ATTRIB and ATDIR, VOL, FREE, PATH and CDPATH,
 * and the small ones of the console: ECHOS, BEEP, DATE and TIME.
 *
 * A name may have a drive and a path, and * and ? in its last part; a
 * directory alone stands for all of its files.  The options:
 *	/A /B	text (up to ^Z) or binary
 *	/H	hidden and system files too
 *	/P	one screen at a time, or each file asked for
 *	/S	the subdirectories too (as in MS-DOS 5)
 * (the same letters as the full COMMAND.COM, where /S is only in DIR
 * and ATTRIB)
 *	/T	the copy gets the current date and time, not those of the
 *		file (as in the full COMMAND.COM)
 *	/V	what is written is read back and compared
 *	/W /2	DIR: wide, or two columns */
#include "sh.h"
#include <string.h>

enum {
	OptA = 1, OptB = 2, OptH = 4, OptP = 8, OptS = 16, OptT = 32,
	OptV = 64, OptW = 128, Opt2 = 256
};
static const char optnames[] = "ABHPSTVW2";

static u16 opt;
static u8 lines, paging;

enum { Files = 1, Dirs = 2, Both = 3 };
enum { Stop = 0xFF };	/* each() stops, the error already shown */
#define AttrRO		0x01
#define AttrHid		0x02
#define AttrSys		0x04
#define AttrArc		0x20

/* the place a name selects: a drive, a directory and the 8 + 3 of the
 * names in it, ? for any character */
struct loc {
	u8 drive;
	u16 dir;
	u8 pat[11];
	char path[64];		/* the directory, \ ... */
};

/* what the small C library of the tools does not have */
static char *
chr(const char *s, char c)
{
	for(; *s; s++)
		if(*s == c)
			return (char *)s;
	return 0;
}

static u8
wild(const u8 *n)
{
	u8 k;

	for(k = 0; k < 11; k++)
		if(n[k] == '?')
			return 1;
	return 0;
}

static void
move(char *d, const char *s, u16 n)
{
	if(d < s)
		while(n--)
			*d++ = *s++;
	else
		while(n--)
			d[n] = s[n];
}

static void
msg(const char *s)
{
	puts1(s);
	nl();
}

/* *** and the message, as the full COMMAND.COM shows an error */
static void
fail(const char *s)
{
	puts1("*** ");
	msg(s);
}

static void
failfs(u8 e)
{
	fail(fs_error(e));
}

void
paged(u8 on)
{
	paging = on;
	lines = 0;
}

/* a new line; with /P a full screen waits for a key */
void
nl(void)
{
	crlf();
	if(paging && ++lines >= *(u8 *)0xF3B1 - 1) {	/* CRTCNT */
		puts1("Press any key to continue ");
		getkey();
		crlf();
		lines = 0;
	}
}

static u8
upper(char c)
{
	return (u8)(c >= 'a' && c <= 'z' ? c - 32 : c);
}

/* the /X options of the line, out of arg[]: 0 (said why) for one that is
 * not in `valid`.  An option may follow a word with no space: DIR/W */
static u8
options(const char *valid)
{
	u8 i, k = 1;
	char *s, *p;
	const char *v;

	opt = 0;
	for(i = 1; i < nargs; i++) {
		s = arg[i];
		for(p = s; *p && *p != '/'; p++)
			;
		while(*p == '/') {
			*p = 0;
			for(v = valid; *v && *v != upper(p[1]); v++)
				;
			if(*v == 0 || p[1] == 0 || (p[2] && p[2] != '/')) {
				fail("Invalid option");
				return 0;
			}
			opt |= 1 << (chr(optnames, *v) - optnames);
			p += 2;
		}
		if(*s)
			arg[k++] = s;
	}
	nargs = k;
	paged((opt & OptP) != 0);
	return 1;
}

/* the drive of a name, and that drive in use; 0xFF (said why) when it
 * cannot be */
static u8
drivepart(const char *s, const char **rest)
{
	u8 d = w->drive, r;

	*rest = s;
	if(s[0] && s[1] == ':') {
		d = (u8)((s[0] | 32) - 'a');
		*rest = s + 2;
		if(d > 7) {
			fail("Invalid drive");
			return 0xFF;
		}
	}
	r = fs_use(d);
	if(r) {
		failfs(r);
		return 0xFF;
	}
	return d;
}

/* what the name `s` selects.  With `contents`, a directory stands for
 * all that is in it; else the last part is the name to look for, in the
 * directory of the rest */
static u8
locate(const char *s, struct loc *l, u8 contents)
{
	const char *p, *last;
	char pre[64];
	u16 d;
	u8 k;

	l->drive = drivepart(s, &p);
	if(l->drive == 0xFF)
		return 0;
	if(contents) {
		d = walk(s, l->path);
		if(d != 0xFFFF) {
			l->dir = d;
			memset(l->pat, '?', 11);
			return 1;
		}
	}
	for(last = p; *p; p++)
		if(*p == '\\')
			last = p + 1;
	k = (u8)(last - s);
	if(k > sizeof pre - 1)
		k = sizeof pre - 1;
	memcpy(pre, s, k);
	pre[k] = 0;
	if(k > 1 && pre[k - 1] == '\\' && pre[k - 2] != ':')
		pre[k - 1] = 0;
	d = walk(pre, l->path);
	if(d == 0xFFFF) {
		fail("Directory not found");
		return 0;
	}
	l->dir = d;
	if(*last == 0) {
		memset(l->pat, '?', 11);
		return 1;
	}
	if(!tofcb(last, l->pat)) {
		fail("Invalid name");	/* "." and ".." too, which */
		return 0;		/* no command takes as a name */
	}
	return 1;
}

static u8
match(const u8 *pat, const u8 *name)
{
	u8 k;

	for(k = 0; k < 11; k++)
		if(pat[k] != '?' && pat[k] != name[k])
			return 0;
	return 1;
}

static u8
isdots(const struct dirent *e)
{
	return e->name[0] == '.';
}

/* a hidden or a system entry is left out without /H */
static u8
leftout(const struct dirent *e)
{
	return (e->attr & (AttrHid | AttrSys)) && !(opt & OptH);
}

/* the name of an entry, NAME.EXT */
static void
fname(char *out, const u8 *n)
{
	u8 k;

	for(k = 0; k < 8 && n[k] != ' '; k++)
		*out++ = (char)n[k];
	if(n[8] != ' ') {
		*out++ = '.';
		for(k = 8; k < 11 && n[k] != ' '; k++)
			*out++ = (char)n[k];
	}
	*out = 0;
}

/* NAME.EXT -- message: an error with one of the files */
static void
failname(const u8 *n, const char *s)
{
	char b[13];

	fname(b, n);
	puts1(b);
	puts1(" -- ");
	msg(s);
}

/* /P with a command that changes files: NAME.EXT (Y/N)? */
static u8
ask(const u8 *n)
{
	char b[13];
	u8 c;

	if(!(opt & OptP))
		return 1;
	fname(b, n);
	puts1(b);
	puts1(" (Y/N)? ");
	c = getkey();
	putch((char)c);
	crlf();
	return c == 'y' || c == 'Y';
}

/* the entries of l->dir that l->pat and `kind` select (with /S, those of
 * its subdirectories too), each given to `f` with where it is: a
 * non-zero answer stops it all */
typedef u8 (*visit)(struct loc *l, struct dirent *e, u16 index);
static u16 found;
static u8 dots;		/* DIR: "." and ".." too */

static u8
each(struct loc *l, u8 kind, visit f)
{
	struct dirent e;
	u16 i = 0, dir = l->dir;
	u8 r, n;

	while(fs_next(l->dir, &i, &e)) {
		if((e.attr & AttrVol) || !match(l->pat, e.name))
			continue;
		if(leftout(&e))
			continue;
		if(e.attr & AttrDir ? !(kind & Dirs) || (isdots(&e) && !dots) : !(kind & Files))
			continue;
		found++;
		r = f(l, &e, i - 1);
		if(r)
			return r;
	}
	if(!(opt & OptS))
		return 0;
	for(i = 0; fs_next(dir, &i, &e); ) {
		if(!(e.attr & AttrDir) || isdots(&e) || (e.attr & AttrVol))
			continue;
		if(leftout(&e))
			continue;
		n = (u8)strlen(l->path);
		if(n + 13 >= sizeof l->path)
			continue;
		if(n > 1)
			strcat(l->path, "\\");
		fname(l->path + strlen(l->path), e.name);
		l->dir = e.cluster;
		r = each(l, kind, f);
		l->dir = dir;
		l->path[n > 1 ? n : 1] = 0;
		if(r)
			return r;
	}
	return 0;
}

/* -------- DIR, DIRB */

static u8 wide, twocol, bytes, header, col, percol, cols;
static u32 total, kthr;
static u16 nfiles;

/* the DIRK item: DIRK=OFF or 0, the file sizes in bytes; a number, the
 * size in K from which they are shown in K; else from 10K */
static void
dirk(void)
{
	char *v = getenv1("DIRK");
	u32 n = 0;

	kthr = 10240;
	if(bytes) {
		kthr = 0xFFFFFFFF;
		return;
	}
	if(v == 0)
		return;
	if(eq(v, "OFF")) {
		kthr = 0xFFFFFFFF;
		return;
	}
	if(*v < '0' || *v > '9')
		return;
	while(*v >= '0' && *v <= '9')
		n = n * 10 + (u8)(*v++ - '0');
	kthr = n ? n * 1024 : 0xFFFFFFFF;
}

static u8
column(void)
{
	return *(u8 *)0xF3DD - 1;	/* CSRX */
}

/* a number, right-aligned in `width` */
static void
num(u32 v, u8 width)
{
	putnum(v, width);
}

/* a size: in K (rounded) from the threshold up, else in bytes */
static void
size(u32 v, u8 width)
{
	if(v >= kthr) {
		putnum((v + 512) / 1024, width ? width - 1 : 1);
		putch('K');
	} else
		num(v, width);
}

/* "n bytes", "1 byte" or "nK" */
static void
amount(u32 v)
{
	if(v >= kthr || (bytes == 0 && kthr == 0xFFFFFFFF && v >= 1024)) {
		putnum((v + 512) / 1024, 1);
		putch('K');
	} else {
		putnum(v, 1);
		puts1(v == 1 ? " byte" : " bytes");
	}
}

/* the date of an entry as the DATE item orders it (mm-dd-yy by default) */
static void
date(u16 d)
{
	char *f = getenv1("DATE");
	u8 k, part[3], c, n = 0;

	part[0] = 'M', part[1] = 'D', part[2] = 'Y';
	for(; f && *f && n < 3; f++) {
		c = upper(*f);
		if((c == 'Y' || c == 'M' || c == 'D') && (n == 0 || part[n - 1] != c || f[-1] != *f))
			part[n++] = c;
	}
	if(n < 3)
		part[0] = 'M', part[1] = 'D', part[2] = 'Y';
	for(k = 0; k < 3; k++) {
		if(k)
			putch('-');
		if(part[k] == 'Y')
			two(((d >> 9) + 80) % 100);
		else if(part[k] == 'M')
			two(d >> 5 & 15);
		else
			two(d & 31);
	}
}

/* the time: hh:mm and a or p, or 24 hours when the TIME item says 24 */
static void
time1(u16 t)
{
	char *f = getenv1("TIME");
	u8 h = (u8)(t >> 11), h24 = f && f[0] == '2' && f[1] == '4', ap = ' ';

	if(!h24) {
		ap = h < 12 ? 'a' : 'p';
		if(h >= 12)
			h -= 12;
		if(h == 0)
			h = 12;
	}
	putch(h >= 10 ? (char)('0' + h / 10) : ' ');
	putch((char)('0' + h % 10));
	putch(':');
	two(t >> 5 & 63);
	putch((char)ap);
}

static void
volname(u8 d)
{
	struct dirent e;
	u16 i = 0;
	u8 k;

	puts1(" Volume in drive ");
	putch((char)('A' + d));
	puts1(": ");
	while(fs_next(0, &i, &e))
		if(e.attr & AttrVol) {
			puts1("is ");
			for(k = 0; k < 11; k++)
				putch((char)e.name[k]);
			nl();
			return;
		}
	msg("has no name");
}

static void
dirhead(struct loc *l)
{
	if(header == 0) {
		volname(l->drive);
		header = 1;
	}
	if(header == 2 && col) {
		nl();
		col = 0;
	}
	puts1(" Directory of ");
	putch((char)('A' + l->drive));
	putch(':');
	msg(l->path);
	nl();
	header = 2;
}

static u16 lastdir = 0xFFFF;

static u8
dirone(struct loc *l, struct dirent *e, u16 index)
{
	u8 k, c, dir = (e->attr & AttrDir) != 0, start;

	(void)index;
	if(lastdir != l->dir) {
		dirhead(l);
		lastdir = l->dir;
	}
	nfiles++;
	if(!dir)
		total += e->size;
	if(wide) {
		/* NAME    .EXT, a directory in small letters */
		for(k = 0; k < 11; k++) {
			c = e->name[k];
			if(k == 8)
				putch(e->name[8] != ' ' ? '.' : ' ');
			if(dir && c >= 'A' && c <= 'Z')
				c += 32;
			putch((char)c);
		}
		if(++col >= percol) {
			nl();
			col = 0;
		} else
			puts1("    ");
		return 0;
	}
	start = column();
	for(k = 0; k < 11; k++) {
		if(k == 8)
			putch(' ');
		putch((char)e->name[k]);
	}
	putch(e->attr & AttrSys ? 's' : ' ');
	putch(e->attr & AttrHid ? 'h' : ' ');
	putch(e->attr & AttrRO ? 'r' : ' ');
	if(dir)
		puts1(" <dir> ");
	else
		size(e->size, 7);
	if(start + 31 <= cols) {
		if(e->date) {
			putch(' ');
			date(e->date);
		} else
			puts1("         ");
		if(start + 38 <= cols && e->time) {
			putch(' ');
			time1(e->time);
		} else if(twocol)
			puts1("       ");
	}
	if(twocol && col == 0 && start + 80 <= cols + 1) {
		puts1("  ");
		col = 1;
	} else {
		nl();
		col = 0;
	}
	return 0;
}

static void
dir1(u8 b)
{
	struct loc l;
	u8 k, any = 0;
	u32 freeb;

	bytes = b;
	if(!options("W2SPH"))
		return;
	wide = (opt & OptW) != 0;
	twocol = (opt & Opt2) != 0;
	cols = *(u8 *)0xF3B0;			/* LINLEN */
	if(cols < 0x13)
		cols = 0x13;
	percol = (u8)((cols + 3) / 16);
	dirk();
	total = 0;
	nfiles = 0;
	header = 0;
	col = 0;
	lastdir = 0xFFFF;
	for(k = 1; k < nargs || (k == 1 && !any); k++) {
		any = 1;
		if(!locate(k < nargs ? arg[k] : "", &l, 1))
			return;
		found = 0;
		dots = 1;
		each(&l, Both, dirone);
		dots = 0;
		if(found == 0 && lastdir != l.dir) {
			dirhead(&l);
			lastdir = l.dir;
		}
	}
	if(col)
		nl();
	putch(' ');
	amount(total);
	puts1(" in ");
	putnum(nfiles, 1);
	if(nfiles == 1)
		puts1(" file   ");
	else {
		puts1(" files");
		putch('\t');
	}
	freeb = (u32)fs_free() * fs_spc() * SecSize;
	amount(freeb);
	msg(" free");
}

void c_dir(void) { dir1(0); }
void c_dirb(void) { dir1(1); }

/* -------- CD, CDD, MD, RD */

static char lastcwd[64];
static u16 lastcd;

/* the directory `s` as the current one: from the current directory, or
 * from one of the CDPATH list */
static u8
chdir1(const char *s)
{
	char np[64], one[80], *pp;
	u16 d;
	u8 k;

	d = walk(s, np);
	if(d == 0xFFFF && s[0] != '\\' && s[1] != ':') {
		for(pp = getenv1("CDPATH"); pp && *pp; ) {
			for(k = 0; *pp && *pp != ';' && k < 60; )
				one[k++] = *pp++;
			if(*pp == ';')
				pp++;
			if(k == 0)
				continue;
			if(one[k - 1] != '\\')
				one[k++] = '\\';
			one[k] = 0;
			strcat(one, s);
			if(one[1] == ':' && (u8)((one[0] | 32) - 'a') != w->drive)
				continue;
			d = walk(one, np);
			if(d != 0xFFFF)
				break;
		}
	}
	if(d == 0xFFFF) {
		fail("Directory not found");
		return 0;
	}
	strcpy(lastcwd, (char *)w->path);
	lastcd = w->cwd;
	w->cwd = d;
	strcpy((char *)w->path, np);
	return 1;
}

static void
setdrive(u8 d)
{
	if(fs_use(d)) {
		fail("Invalid drive");
		return;
	}
	w->drive = d;
	w->cwd = 0;
	strcpy((char *)w->path, "\\");
}

/* CD [d:][path], CD -: only the current drive keeps a directory, so a
 * path of another drive makes that drive the current one too */
void
c_cd(void)
{
	const char *p = nargs > 1 ? arg[1] : "";
	u8 d = w->drive;

	if(p[0] && p[1] == ':')
		d = (u8)((p[0] | 32) - 'a');
	if(nargs < 2 || (p[2] == 0 && p[1] == ':')) {
		putch((char)('A' + d));
		putch(':');
		msg(d == w->drive ? (char *)w->path : "\\");
		return;
	}
	if(p[0] == '-' && p[1] == 0) {
		char t[64];
		u16 c = w->cwd;

		if(lastcwd[0] == 0)
			return;
		strcpy(t, (char *)w->path);
		w->cwd = lastcd;
		strcpy((char *)w->path, lastcwd);
		lastcd = c;
		strcpy(lastcwd, t);
		return;
	}
	if(d != w->drive)
		setdrive(d);
	if(d == w->drive)
		chdir1(p);
}

/* PUSHD [d:][path]: the current drive and directory go on the stack of
 * w->pushd, and the current ones become those of the path (CDD); with no
 * path, they change places with the top of the stack.  POPD: back to the
 * top, which leaves the stack. */
static u16
pushdlen(void)
{
	char *p = (char *)w->pushd;

	while(*p)
		p += strlen(p) + 1;
	return (u16)(p - (char *)w->pushd);
}

/* the top of the stack, NULL when it is empty */
static char *
pushdtop(void)
{
	char *p = (char *)w->pushd, *last = 0;

	while(*p) {
		last = p;
		p += strlen(p) + 1;
	}
	return last;
}

static u8
pushcur(void)
{
	u16 n = pushdlen();
	char *p = (char *)w->pushd + n;

	if(n + 3 + strlen((char *)w->path) + 1 >= sizeof w->pushd) {
		fail("Directory stack full");
		return 0;
	}
	p[0] = (char)('A' + w->drive);
	p[1] = ':';
	strcpy(p + 2, (char *)w->path);
	p[strlen(p) + 1] = 0;
	return 1;
}

/* go to the drive and directory `d` ("D:\PATH") */
static u8
goto1(const char *d)
{
	u8 dr = (u8)((d[0] | 32) - 'a');

	if(dr != w->drive)
		setdrive(dr);
	return dr == w->drive && chdir1(d);
}

void
c_pushd(void)
{
	char top[68], *t;
	const char *p;
	u8 dr;

	if(nargs < 2) {
		t = pushdtop();
		if(t == 0) {
			fail("Directory stack empty");
			return;
		}
		strcpy(top, t);
		*t = 0;			/* off the stack */
		if(!pushcur())
			return;
		goto1(top);
		return;
	}
	if(!pushcur())
		return;
	t = pushdtop();
	p = arg[1];
	if(p[0] && p[1] == ':') {	/* as CDD: the drive too */
		dr = (u8)((p[0] | 32) - 'a');
		if(dr != w->drive)
			setdrive(dr);
		if(dr != w->drive) {
			*t = 0;		/* it failed: off the stack */
			return;
		}
		if(p[2] == 0)
			return;
	}
	if(!chdir1(p))
		*t = 0;
}

void
c_popd(void)
{
	char top[68], *t = pushdtop();

	if(t == 0) {
		fail("Directory stack empty");
		return;
	}
	strcpy(top, t);
	*t = 0;
	goto1(top);
}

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

/* CDD [d:][path]: the drive becomes the current one too */
void
c_cdd(void)
{
	const char *p = nargs > 1 ? arg[1] : "";

	if(p[0] && p[1] == ':' && (u8)((p[0] | 32) - 'a') != w->drive) {
		setdrive((u8)((p[0] | 32) - 'a'));
		if(p[2] == 0)
			return;
	}
	c_cd();
}

void
c_md(void)
{
	struct loc l;
	u8 k, r;

	if(!options("") || !need(1))
		return;
	for(k = 1; k < nargs; k++) {
		if(!locate(arg[k], &l, 0))
			return;
		r = fs_mkdir(l.dir, l.pat);
		if(r)
			failname(l.pat, fs_error(r));
	}
}

/* everything in the directory `dir`, its subdirectories too */
static u8
wipe(u16 dir)
{
	struct dirent e;
	u16 i = 0, s, o;
	u8 r;

	while(fs_next(dir, &i, &e)) {
		if((e.attr & AttrVol) || isdots(&e))
			continue;
		if(leftout(&e))
			return FsNotEmpty;
		if(e.attr & AttrDir) {
			r = wipe(e.cluster);
			if(r)
				return r;
		}
		fs_where(dir, i - 1, &s, &o);
		fs_freechain(e.cluster);
		e.name[0] = 0xE5;
		if(fs_putent(s, o, &e))
			return FsDisk;
	}
	return fs_flushfat();
}

static u8 rdtree;

static u8
rdone(struct loc *l, struct dirent *e, u16 index)
{
	u8 r;

	(void)index;
	if(!ask(e->name))
		return 0;
	if(rdtree) {
		r = wipe(e->cluster);
		if(r) {
			failname(e->name, fs_error(r));
			return 0;
		}
	}
	r = fs_rmdir(l->dir, e->name);
	if(r)
		failname(e->name, fs_error(r));
	return 0;
}

/* RD path... [/S] [/P] [/H] */
void
c_rd(void)
{
	struct loc l;
	u8 k;
	u16 s;

	if(!options("SPH") || !need(1))
		return;
	s = opt;
	for(k = 1; k < nargs; k++) {
		if(!locate(arg[k], &l, 0))
			return;
		found = 0;
		rdtree = (s & OptS) != 0;
		opt = s & ~OptS;	/* /S: what is inside, not where */
		each(&l, Dirs, rdone);
		opt = s;
		if(found == 0)
			fail("Directory not found");
	}
}

/* -------- DEL, REN, RNDIR, ATTRIB, ATDIR */

static u8
delone(struct loc *l, struct dirent *e, u16 index)
{
	u16 s, o;

	if(!ask(e->name))
		return 0;
	if(e->attr & AttrRO) {
		failname(e->name, "Read only file");
		return 0;
	}
	fs_where(l->dir, index, &s, &o);
	fs_freechain(e->cluster);
	e->name[0] = 0xE5;
	if(fs_putent(s, o, e) || fs_flushfat())
		return FsDisk;
	return 0;
}

/* DEL name... [/S] [/P] [/H] */
void
c_del(void)
{
	struct loc l;
	u8 k, r, c;

	if(!options("SPH") || !need(1))
		return;
	for(k = 1; k < nargs; k++) {
		if(!locate(arg[k], &l, 1))
			return;
		if(!(opt & OptP) && memcmp(l.pat, "???????????", 11) == 0) {
			puts1("Delete all files (Y/N)? ");
			c = getkey();
			putch((char)c);
			crlf();
			if(c != 'y' && c != 'Y')
				continue;
		}
		found = 0;
		r = each(&l, Files, delone);
		if(r)
			failfs(r);
		else if(found == 0)
			fail("File not found");
	}
}

static u8 newpat[11];

/* the new name: ? of the pattern keeps the character of the old one */
static void
newname(u8 *out, const u8 *old)
{
	u8 k;

	for(k = 0; k < 11; k++)
		out[k] = newpat[k] == '?' ? old[k] : newpat[k];
}

static u8
renone(struct loc *l, struct dirent *e, u16 index)
{
	struct dirent x;
	u16 s, o;
	u8 to[11];

	newname(to, e->name);
	if(memcmp(to, e->name, 11) == 0 || !ask(e->name))
		return 0;
	if(fs_find(l->dir, to, &x, &s, &o) == FsOk) {
		failname(e->name, "File exists");
		return 0;
	}
	fs_where(l->dir, index, &s, &o);
	memcpy(e->name, to, 11);
	return fs_putent(s, o, e);
}

static void
ren1(u8 kind)
{
	struct loc l;
	u8 r;

	if(!options("SPH") || !need(2))
		return;
	if(!locate(arg[1], &l, 0))
		return;
	if(!tofcb(arg[2], newpat)) {
		fail("Invalid name");
		return;
	}
	found = 0;
	r = each(&l, kind, renone);
	if(r)
		failfs(r);
	else if(found == 0)
		fail(kind == Dirs ? "Directory not found" : "File not found");
}

void c_ren(void) { ren1(Files); }
void c_rndir(void) { ren1(Dirs); }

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

/* -------- MOVE, MVDIR */

static struct loc to;

static u8
moveone(struct loc *l, struct dirent *e, u16 index)
{
	struct dirent x;
	u16 s, o, ds, dof, c;

	if(!ask(e->name))
		return 0;
	if(fs_find(to.dir, e->name, &x, &ds, &dof) == FsOk) {
		failname(e->name, "File exists");
		return 0;
	}
	if(e->attr & AttrDir)
		/* not into itself or below it */
		for(c = to.dir; c; ) {
			u16 i = 0;
			struct dirent p;

			if(c == e->cluster) {
				failname(e->name, "Invalid directory move");
				return 0;
			}
			if(!fs_next(c, &i, &p) || !fs_next(c, &i, &p))
				break;
			c = p.cluster;	/* the second entry is ".." */
		}
	if(fs_create(to.dir, e->name, &x, &ds, &dof)) {
		failname(e->name, "Disk full");
		return 0;
	}
	if(fs_putent(ds, dof, e))
		return FsDisk;
	fs_where(l->dir, index, &s, &o);
	memcpy(&x, e, sizeof x);
	x.name[0] = 0xE5;
	if(fs_putent(s, o, &x))
		return FsDisk;
	if(e->attr & AttrDir) {		/* its ".." */
		if(fs_readsec(fs_secof(e->cluster), w->sec))
			return FsDisk;
		*(u16 *)(w->sec + 32 + 26) = to.dir;
		if(fs_writesec(fs_secof(e->cluster), w->sec))
			return FsDisk;
	}
	return 0;
}

/* MOVE name... dir [/S] [/P] [/H] */
static void
move1(u8 kind)
{
	struct loc l;
	u8 k, r;
	const char *p;

	if(!options("SPH") || !need(2))
		return;
	to.drive = drivepart(arg[nargs - 1], &p);
	if(to.drive == 0xFF)
		return;
	to.dir = walk(arg[nargs - 1], to.path);
	if(to.dir == 0xFFFF) {
		fail("Directory not found");
		return;
	}
	for(k = 1; k + 1 < nargs; k++) {
		if(!locate(arg[k], &l, kind == Files))
			return;
		if(l.drive != to.drive) {
			fail("Not the same disk");
			return;
		}
		if(l.dir == to.dir && !(opt & OptS))
			continue;
		found = 0;
		r = each(&l, kind, moveone);
		if(r)
			failfs(r);
		else if(found == 0)
			fail(kind == Dirs ? "Directory not found" : "File not found");
	}
}

void c_move(void) { move1(Files); }
void c_mvdir(void) { move1(Dirs); }

/* -------- TYPE */

static u8
typechar(u8 c)
{
	if(!(opt & OptB) && c == 0x1A)
		return 1;
	if(c == '\n') {
		nl();
		return 0;
	}
	if(c == '\r' || c == '\t' || c == 8 || c >= ' ' || (opt & OptB))
		putch((char)c);
	else {
		putch('^');
		putch((char)(c + 64));
	}
	return 0;
}

static u8 typenames;

static u8
typeone(struct loc *l, struct dirent *e, u16 index)
{
	u16 c, b;
	u32 left = e->size;
	u8 k, n;
	char nm[13];

	(void)l, (void)index;
	if(typenames) {
		fname(nm, e->name);
		puts1(nm);
		nl();
		for(n = (u8)strlen(nm); n; n--)
			putch('-');
		nl();
	}
	for(c = e->cluster; c && left; c = fs_nextcl(c))
		for(k = 0; k < fs_spc() && left; k++) {
			if(fs_readsec(fs_secof(c) + k, w->sec))
				return FsDisk;
			for(b = 0; b < SecSize && left; b++, left--)
				if(typechar(w->sec[b])) {
					nl();
					return 0;
				}
		}
	nl();
	return 0;
}

/* TYPE name... [/A] [/B] [/H] [/P] [/S] */
void
c_type(void)
{
	struct loc l;
	u8 k, r;

	if(!options("ABHPS") || !need(1))
		return;
	for(k = 1; k < nargs; k++) {
		if(!locate(arg[k], &l, 0))
			return;
		typenames = (opt & OptS) || wild(l.pat);
		found = 0;
		r = each(&l, Files, typeone);
		if(r)
			failfs(r);
		else if(found == 0)
			fail("File not found");
	}
}

/* -------- COPY, CONCAT */

/* The data goes through the free memory between this program and the work
 * area, out of page 1 where the DOS 1 kernel cannot transfer */
extern char __end[];
static u8 *buf;
static u16 bufsecs;

static u8
setbuf1(void)
{
	u16 start = (u16)__end < 0x8000 ? 0x8000 : ((u16)__end + SecSize - 1) & ~(SecSize - 1);
	u16 top = (u16)w - WORK_ENTRY_SIZE;

	buf = (u8 *)start;
	bufsecs = top > start ? (top - start) / SecSize : 0;
	if(bufsecs > 32)
		bufsecs = 32;
	if(bufsecs == 0) {
		fail("Not enough memory");
		return 0;
	}
	return 1;
}

/* the destination being written */
static struct {
	u8 drive, open;
	u16 dir, sec, off;
	struct dirent e;
	u16 last;		/* its last cluster */
	u8 used;		/* sectors of it used */
	u8 ascii;		/* /A: ^Z ends the source */
} out;

static u8 srcdrive;

/* `n` sectors from the buffer to the end of the destination */
static u8
outwrite(u16 n, u16 bytes)
{
	u16 k, c;
	u8 r = fs_use(out.drive);

	if(r)
		return r;
	for(k = 0; k < n; k++) {
		if(out.last == 0 || out.used == fs_spc()) {
			c = fs_alloc(out.last);
			if(c == 0)
				return FsFull;
			if(out.last == 0)
				out.e.cluster = c;
			out.last = c;
			out.used = 0;
		}
		if(fs_writesec(fs_secof(out.last) + out.used, buf + k * SecSize))
			return FsDisk;
		if(opt & OptV) {
			if(fs_readsec(fs_secof(out.last) + out.used, w->sec) ||
			   memcmp(w->sec, buf + k * SecSize, SecSize))
				return FsDisk;
		}
		out.used++;
	}
	out.e.size += bytes;
	return FsOk;
}

/* bytes of the destination waiting in the buffer for a whole sector
 * (CONCAT and COPY a+b only) */
static u16 partial;

/* the file `e` of the drive `srcdrive` as the whole destination, by
 * whole sectors through the buffer: the last one has what is left */
static u8
append(const struct dirent *e)
{
	u16 c = e->cluster, n, got, k;
	u32 left = e->size;
	u8 r, s = 0;

	while(left && c) {
		r = fs_use(srcdrive);
		if(r)
			return r;
		for(n = 0, got = 0; n < bufsecs && left && c; n++) {
			if(fs_readsec(fs_secof(c) + s, buf + n * SecSize))
				return FsDisk;
			k = left < SecSize ? (u16)left : SecSize;
			got += k;
			left -= k;
			if(++s == fs_spc()) {
				s = 0;
				c = fs_nextcl(c);
			}
		}
		if(out.ascii)
			for(k = 0; k < got; k++)
				if(buf[k] == 0x1A) {
					got = k;
					n = (k + SecSize - 1) / SecSize;
					left = 0;
					break;
				}
		r = outwrite(n, got);
		if(r)
			return r;
	}
	return FsOk;
}

/* The copy is kept simple: a destination is written by whole sectors,
 * and a source that does not end at a sector's end is completed from the
 * next source byte by byte (CONCAT and COPY a+b); only the last sector of
 * the destination is short. */
static u8
appendbytes(const struct dirent *e)
{
	u16 c, b;
	u32 left = e->size;
	u8 k, r;

	for(c = e->cluster; c && left; c = fs_nextcl(c))
		for(k = 0; k < fs_spc() && left; k++) {
			r = fs_use(srcdrive);
			if(r || fs_readsec(fs_secof(c) + k, w->sec))
				return FsDisk;
			for(b = 0; b < SecSize && left; b++, left--) {
				if(out.ascii && w->sec[b] == 0x1A)
					return FsOk;
				buf[partial++] = w->sec[b];
				if(partial == bufsecs * SecSize) {
					r = outwrite(bufsecs, bufsecs * SecSize);
					if(r)
						return r;
					partial = 0;
				}
			}
		}
	return FsOk;
}

/* a new destination file `name` in to.dir (an old one goes first) */
static u8
outopen(const u8 *name, const struct dirent *src)
{
	struct dirent x;
	u16 s, o;
	u8 r;

	r = fs_use(to.drive);
	if(r)
		return r;
	if(fs_find(to.dir, name, &x, &s, &o) == FsOk) {
		if(x.attr & (AttrDir | AttrRO))
			return x.attr & AttrDir ? FsIsDir : FsExists;
		fs_freechain(x.cluster);
		x.name[0] = 0xE5;
		if(fs_putent(s, o, &x))
			return FsDisk;
	}
	r = fs_create(to.dir, name, &out.e, &out.sec, &out.off);
	if(r)
		return r;
	if(!(opt & OptT)) {	/* /T: the current date and time */
		out.e.date = src->date;
		out.e.time = src->time;
	}
	out.drive = to.drive;
	out.dir = to.dir;
	out.last = 0;
	out.used = 0;
	out.open = 1;
	partial = 0;
	return FsOk;
}

static u8
outclose(void)
{
	u8 r;

	out.open = 0;
	if(partial) {
		memset(buf + partial, 0, SecSize - partial);
		r = outwrite(1, partial);
		partial = 0;
		if(r)
			return r;
	}
	r = fs_use(out.drive);
	if(r || fs_putent(out.sec, out.off, &out.e))
		return FsDisk;
	return fs_flushfat();
}

static void
outdrop(void)
{
	if(!out.open)
		return;
	out.open = 0;
	fs_use(out.drive);
	fs_freechain(out.e.cluster);
	fs_flushfat();
}

static u8 cat, destname[11], destwild, ncopied;
static u8 srcdir_same;

static u8
copyone(struct loc *l, struct dirent *e, u16 index)
{
	u8 name[11], r;
	u8 k;

	(void)index;
	if(!ask(e->name))
		return 0;
	if(destwild)
		for(k = 0; k < 11; k++)
			name[k] = destname[k] == '?' ? e->name[k] : destname[k];
	else
		memcpy(name, destname, 11);
	if(l->drive == to.drive && l->dir == to.dir && memcmp(name, e->name, 11) == 0) {
		failname(e->name, "File cannot be copied onto itself");
		return 0;
	}
	if(!cat || !out.open) {
		r = outopen(name, e);
		if(r) {
			failname(name, fs_error(r));
			return 0;
		}
	}
	srcdrive = l->drive;
	r = cat ? appendbytes(e) : append(e);
	if(r) {
		outdrop();
		failname(e->name, fs_error(r));
		return r == FsFull || r == FsDisk ? Stop : 0;
	}
	ncopied++;
	if(!cat) {
		r = outclose();
		if(r) {
			outdrop();
			return r;
		}
	}
	(void)srcdir_same;
	return 0;
}

/* the destination of COPY: a directory (the names stay), or a name in
 * one, ? keeping the characters of each source */
static u8
destination(const char *s)
{
	const char *p;

	if(!locate(s, &to, 1))
		return 0;
	if(memcmp(to.pat, "???????????", 11) == 0) {
		memset(destname, '?', 11);
		destwild = 1;
		return 1;
	}
	(void)p;
	memcpy(destname, to.pat, 11);
	destwild = wild(destname);
	return 1;
}

static void
copy1(u8 concat)
{
	struct loc l;
	u8 k, r = 0, nsrc;
	char *s, *plus;

	if(!options(concat ? "VABHPS" : "TVABHPS") || !need(1) || !setbuf1())
		return;
	if(concat && !need(2))
		return;
	nsrc = nargs > 2 ? nargs - 2 : 1;
	if(!destination(nargs > 2 ? arg[nargs - 1] : ""))
		return;
	cat = concat || chr(arg[1], '+') != 0;
	if(cat && destwild && !concat) {
		/* a+b to a directory: the name of the first one */
		u8 x[11];
		char *q = chr(arg[1], '+');

		*q = 0;
		if(!locate(arg[1], &l, 0))
			return;
		*q = '+';
		for(k = 0; k < 11; k++)
			x[k] = destname[k] == '?' ? l.pat[k] : destname[k];
		memcpy(destname, x, 11);
		destwild = 0;
	}
	out.ascii = (opt & OptA) || (cat && !(opt & OptB));
	out.open = 0;
	ncopied = 0;
	for(k = 1; k <= nsrc; k++)
		for(s = arg[k]; s && *s; s = plus) {
			plus = chr(s, '+');
			if(plus)
				*plus++ = 0;
			if(!locate(s, &l, 1))
				goto end;
			found = 0;
			r = each(&l, Files, copyone);
			if(r) {
				if(r != Stop)
					failfs(r);
				goto end;
			}
			if(found == 0)
				failname(l.pat, "File not found");
		}
end:
	if(out.open) {
		r = outclose();
		if(r) {
			outdrop();
			failfs(r);
		}
	}
	fs_use(w->drive);
}

void c_copy(void) { copy1(0); }
void c_concat(void) { copy1(1); }

/* -------- VOL, FREE */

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

/* -------- PATH, CDPATH */

static u8
same(const char *a, const char *b, u8 n)
{
	u8 k;

	for(k = 0; k < n; k++)
		if(upper(a[k]) != upper(b[k]))
			return 0;
	return 1;
}

/* LIST, LIST + item..., LIST - item...: the item `name` of the environment
 * as a list of directories separated by ; */
static void
list1(const char *name)
{
	char v[LineMax + 1], *p, *q;
	u8 k, add, n;

	p = getenv1(name);
	if(nargs < 2) {
		puts1(name);
		putch('=');
		msg(p ? p : "");
		return;
	}
	if(!eq(arg[1], "+") && !eq(arg[1], "-")) {
		v[0] = 0;
		for(k = 1; k < nargs; k++) {	/* PATH a;b or PATH a b */
			if(k > 1)
				strcat(v, ";");
			strcat(v, arg[k]);
		}
		setenv1(name, v[0] == ';' && v[1] == 0 ? "" : v);
		return;
	}
	add = arg[1][0] == '+';
	strcpy(v, p ? p : "");
	for(k = 2; k < nargs; k++) {
		/* the item goes, wherever it is */
		n = (u8)strlen(arg[k]);
		for(p = v; *p; ) {
			for(q = p; *q && *q != ';'; q++)
				;
			if(q - p == n && same(p, arg[k], n)) {
				if(*q == ';')
					q++;
				else if(p > v)
					p--;
				move(p, q, (u16)strlen(q) + 1);
			} else
				p = *q ? q + 1 : q;
		}
		if(add && strlen(v) + n + 2 < sizeof v) {
			if(v[0])
				strcat(v, ";");
			strcat(v, arg[k]);
		}
	}
	setenv1(name, v);
}

void c_path(void) { list1("PATH"); }
void c_cdpath(void) { list1("CDPATH"); }

/* -------- ECHOS, BEEP, DATE, TIME */

void
c_echos(void)
{
	u8 k;

	for(k = 1; k < nargs; k++) {
		if(k > 1)
			putch(' ');
		puts1(arg[k]);
	}
}

void c_beep(void) { putch(7); }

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
	w->line[0] = 20;
	bdos(0x0A, (u16)w->line, 0);
	crlf();
	w->line[2 + w->line[1]] = 0;
	strcpy(out, (char *)w->line + 2);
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
