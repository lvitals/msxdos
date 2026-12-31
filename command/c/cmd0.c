/* The names, the options and the messages of the commands on files, for both
 * parts of the DOS 1 mode. */
#include "cmds.h"

u16 opt;
static const char optnames[] = "ABHPSTVW2";

/* what the small C library of the tools does not have */
char *
chr(const char *s, char c)
{
	for(; *s; s++)
		if(*s == c)
			return (char *)s;
	return 0;
}

u8
wild(const u8 *n)
{
	u8 k;

	for(k = 0; k < 11; k++)
		if(n[k] == '?')
			return 1;
	return 0;
}

void
move(char *d, const char *s, u16 n)
{
	if(d < s)
		while(n--)
			*d++ = *s++;
	else
		while(n--)
			d[n] = s[n];
}

void
msg(const char *s)
{
	puts1(s);
	nl();
}

/* *** and the message, as the full COMMAND.COM shows an error */
void
fail(const char *s)
{
	puts1("*** ");
	msg(s);
}

void
failfs(u8 e)
{
	fail(fs_error(e));
}

u8
upper(char c)
{
	return (u8)(c >= 'a' && c <= 'z' ? c - 32 : c);
}

/* the /X options of the line, out of arg[]: 0 (said why) for one that is
 * not in `valid`.  An option may follow a word with no space: DIR/W */
u8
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
u8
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
u8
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

u8
match(const u8 *pat, const u8 *name)
{
	u8 k;

	for(k = 0; k < 11; k++)
		if(pat[k] != '?' && pat[k] != name[k])
			return 0;
	return 1;
}

u8
isdots(const struct dirent *e)
{
	return e->name[0] == '.';
}

/* a hidden or a system entry is left out without /H */
u8
leftout(const struct dirent *e)
{
	return (e->attr & (AttrHid | AttrSys)) && !(opt & OptH);
}

/* the name of an entry, NAME.EXT */
void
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
void
failname(const u8 *n, const char *s)
{
	char b[13];

	fname(b, n);
	puts1(b);
	puts1(" -- ");
	msg(s);
}

/* /P with a command that changes files: NAME.EXT (Y/N)? */
u8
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
u16 found;
u8 dots;		/* DIR: "." and ".." too */

u8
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

/* the date of an entry as the DATE item orders it (mm-dd-yy by default) */
void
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
void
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

void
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

/* CD, and PUSHD of the second part */
/* the current drive and directory: "D:\PATH" */
void
where(char *s)
{
	s[0] = (char)('A' + w->drive);
	s[1] = ':';
	strcpy(s + 2, (char *)w->path);
}

/* after a change of directory: `old`, where() before it, is what CD - goes
 * back to.  In the work area: PUSHD and POPD are in the other part */
void
moved(const char *old)
{
	char now[67];

	where(now);
	if(strcmp(old, now))
		strcpy(w->last, old);
}

/* the directory `s` as the current one: from the current directory, or
 * from one of the CDPATH list */
u8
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
	w->cwd = d;
	strcpy((char *)w->path, np);
	return 1;
}

void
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

/* go to the drive and directory `d` ("D:\PATH") */
u8
goto1(const char *d)
{
	u8 dr = (u8)((d[0] | 32) - 'a');

	if(dr != w->drive)
		setdrive(dr);
	return dr == w->drive && chdir1(d);
}
