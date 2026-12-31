/* The commands on files and directories of the DOS 1 mode, with the
 * syntax and the options of the full COMMAND.COM (docs/en/internals/shell-commands.md):
 * DIR and DIRB, CD and CDD, MD, REN and RNDIR, DEL, TYPE, COPY,
 * CONCAT, FREE, PATH and CDPATH, and the small ones of the
 * console: ECHOS and BEEP.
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
#include "cmds.h"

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

/* CD [d:][path]: only the current drive keeps a directory, so a path of
 * another drive makes that drive the current one too, and CD - goes back to
 * the drive before too */
void
c_cd(void)
{
	const char *p = nargs > 1 ? arg[1] : "";
	char old[67];
	u8 d = w->drive;

	if(p[0] && p[1] == ':')
		d = (u8)((p[0] | 32) - 'a');
	if(nargs < 2 || (p[2] == 0 && p[1] == ':')) {
		putch((char)('A' + d));
		putch(':');
		msg(d == w->drive ? (char *)w->path : "\\");
		return;
	}
	where(old);
	if(p[0] == '-' && p[1] == 0) {
		char t[67];

		if(w->last[0] == 0)
			return;
		strcpy(t, w->last);
		goto1(t);
	} else {
		if(d != w->drive)
			setdrive(d);
		if(d == w->drive)
			chdir1(p);
	}
	moved(old);
}

/* CDD [d:][path]: the drive becomes the current one too */
void
c_cdd(void)
{
	const char *p = nargs > 1 ? arg[1] : "";
	char old[67];

	where(old);
	if(p[0] && p[1] == ':' && p[2] == 0) {
		if((u8)((p[0] | 32) - 'a') != w->drive)
			setdrive((u8)((p[0] | 32) - 'a'));
		else
			c_cd();
		moved(old);
	} else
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

/* -------- DEL, REN, RNDIR */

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
	fs_gone(e);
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

static struct loc to;		/* of COPY */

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
			if(fs_readsec(fs_secof(c) + k, wb->sec))
				return FsDisk;
			for(b = 0; b < SecSize && left; b++, left--)
				if(typechar(wb->sec[b])) {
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
	u16 start = (u16)__end < 0x8000 ? 0x8000 : (u16)__end;
	u16 top = *(u16 *)6 < (u16)wb ? *(u16 *)6 : (u16)wb;	/* redir.c */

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
			if(fs_readsec(fs_secof(out.last) + out.used, wb->sec) ||
			   memcmp(wb->sec, buf + k * SecSize, SecSize))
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
			if(r || fs_readsec(fs_secof(c) + k, wb->sec))
				return FsDisk;
			for(b = 0; b < SecSize && left; b++, left--) {
				if(out.ascii && wb->sec[b] == 0x1A)
					return FsOk;
				buf[partial++] = wb->sec[b];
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
		fs_gone(&x);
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

/* -------- ECHOS, BEEP */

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

/* -------- the machine */

/* void c_reset(void) */
__asm
	.text
	.globl	c_reset
; void c_reset(void)
c_reset:
	ld	iy,(0xFCC0)
	ld	sp,0xF51F
	ld	ix,0
	jp	0x001C
__endasm;
