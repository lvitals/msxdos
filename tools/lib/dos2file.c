/* The MSX-DOS 2 functions on files, on a DOS 1 kernel (dos2on1.c), for the
 * tools that open files by handle: the kernel has only FCBs and the root, so
 * they are made with the FAT code of COMMAND.COM (command/c/fs.c).  Its two
 * sectors are below the one of dos2on1.c: a tool leaves the last 1536 bytes
 * of the TPA (tools/clib/crt0.c does it).
 *
 * The current directory is that of COMMAND.COM, in its work area.  What it
 * does not do: files longer than 32 MB, volumes with 32-bit sector numbers,
 * and the devices other than NUL, that are only known by name. */
#include "sh.h"
#include "dos2on1.h"
#include <string.h>

struct work *w;
struct workbuf *wb;

enum {
	MaxFiles = 6,
	First = 5,		/* the first handle: 0 to 4 are the console... */
	/* errors */
	EDisk = 0xFD, EName = 0xDA, EPath = 0xD9, ELong = 0xD8, EFull = 0xD4,
	EDup = 0xD3, EReadOnly = 0xD1, ENotEmpty = 0xD0, EDot = 0xCE,
	ESystem = 0xCD, EIsDir = 0xCC, EExists = 0xCB, EOpen = 0xCA,
	EEnd = 0xC7, ENoHandle = 0xC4, EHandle = 0xC3, EDevice = 0xC1,
	ECluster = 0xB0, EBadCom = 0x8F,
	/* a FIB: what MSX-DOS 2 documents, and ours */
	FName = 1, FAttr = 14, FTime = 15, FDate = 17, FCluster = 19,
	FSize = 21, FDrive = 25,
	FDir = 26, FIndex = 28, FWant = 30, FPattern = 31, FSec = 42, FOff = 44
};

struct file {
	u8 used, dirty, ro, nul, process;
	u8 drive;
	u16 sec, off;		/* where its entry is */
	struct dirent e;
	u32 pos;
	u16 cl, idx;		/* a cluster of it, 0: none, and which one */
};

static struct file files[MaxFiles];
static u8 process;
static u8 drv;			/* of the last path */
static u16 dir;
static char where[68];		/* that directory, as _WPATH gives it */
static char lastname[14];
static u8 name[11];

static u8
code(u8 e)
{
	static const u8 c[] = {
		0, ENoFile, EExists, EFull, ENotEmpty, ENoDir, EIsDir, EDisk,
		EName, ENotDos
	};

	return c[e];
}

/* a tool in assembly does not clear its variables */
static u8 fresh = 1;

static u8
upper(u8 c)
{
	return c >= 'a' && c <= 'z' ? c - 32 : c;
}

static u8
ends(u8 c)
{
	return c <= ' ';
}

static u8
slash(u8 c)
{
	return c == '\\' || c == '/';
}

/* a drive in use; the first free sector of the FAT of the other is lost
 * with it, not the changes */
static u8
use(u8 d)
{
	if(d > 7)
		return EDrive;
	return code(fs_use(d));
}

/* one name of a path, to `name` and to `text`; what follows it */
static const u8 *
part(const u8 *p, char *text, u8 *bad)
{
	u8 k = 0;

	while(!ends(*p) && !slash(*p)) {
		if(k < 13)
			text[k++] = (char)upper(*p);
		p++;
	}
	text[k < 13 ? k : 12] = 0;
	*bad = k > 12;
	if(k == 0) {
		memset(name, '?', 11);
		return p;
	}
	if(!tofcb(text, name))
		*bad = 1;
	return p;
}

/* one directory down (or up) */
static u8
down(const char *text)
{
	struct dirent e;
	u16 s, o;
	u8 k;

	if(text[0] == '.' && text[1] == 0)
		return 0;
	if(text[0] == '.' && dir == 0)
		return ENoDir;
	if(fs_find(dir, name, &e, &s, &o) || !(e.attr & AttrDir))
		return ENoDir;
	dir = e.cluster;
	k = (u8)strlen(where);
	if(text[0] == '.') {
		while(k && where[k - 1] != '\\')
			k--;
		where[k ? k - 1 : 0] = 0;
		return 0;
	}
	if(k + strlen(text) > 62)
		return ELong;
	if(k)
		where[k++] = '\\';
	strcpy(where + k, text);
	return 0;
}

/* the drive and the directory of a path; its last item in `name` (all ?, if
 * there is none) */
static u8
locate(const u8 *p)
{
	u8 e, bad;

	drv = w->drive;
	if(p[0] && p[1] == ':') {
		drv = (p[0] | 32) - 'a';
		p += 2;
	}
	e = use(drv);
	if(e)
		return e;
	dir = 0;
	where[0] = 0;
	if(slash(*p))
		p++;
	else if(drv == w->drive) {
		dir = w->cwd;
		strcpy(where, (char *)w->path + 1);
	}
	for(;;) {
		p = part(p, lastname, &bad);
		if(bad)
			return EName;
		if(!slash(*p))
			return 0;
		p++;
		e = down(lastname);
		if(e)
			return e;
	}
}

static u8
isdevice(void)
{
	static const char dev[5][4] = { "NUL", "CON", "PRN", "LST", "AUX" };
	u8 k;

	for(k = 0; k < 5; k++)
		if(strcmp(lastname, dev[k]) == 0)
			return k + 1;
	return 0;
}

static void
fibname(u8 *to, const u8 *n)
{
	u8 k;

	for(k = 0; k < 8 && n[k] != ' '; k++)
		*to++ = n[k];
	if(n[8] != ' ') {
		*to++ = '.';
		for(k = 8; k < 11 && n[k] != ' '; k++)
			*to++ = n[k];
	}
	*to = 0;
}

static void
fill(u8 *fib, const struct dirent *e, u16 sec, u16 off)
{
	fib[0] = 0xFF;
	fibname(fib + FName, e->name);
	fib[FAttr] = e->attr;
	memcpy(fib + FTime, &e->time, 4);	/* and the date */
	memcpy(fib + FCluster, &e->cluster, 6);	/* and the size */
	fib[FDrive] = drv + 1;
	*(u16 *)(fib + FDir) = dir;
	*(u16 *)(fib + FSec) = sec;
	*(u16 *)(fib + FOff) = off;
	fibname((u8 *)lastname, e->name);
}

static u8
fnext(u8 *fib)
{
	struct dirent e;
	u16 sec, off, i;
	u8 k, r;

	drv = fib[FDrive] - 1;
	r = use(drv);
	if(r)
		return r;
	dir = *(u16 *)(fib + FDir);
	i = *(u16 *)(fib + FIndex);
	while(fs_next(dir, &i, &e)) {
		if(e.attr & AttrVol) {
			if(fib[FWant] != AttrVol || e.attr == 0x0F)
				continue;
		} else if(fib[FWant] == AttrVol || (e.attr & 0x16 & ~fib[FWant]))
			continue;
		for(k = 0; k < 11; k++)
			if(fib[FPattern + k] != '?' && fib[FPattern + k] != e.name[k])
				break;
		if(k < 11)
			continue;
		*(u16 *)(fib + FIndex) = i;
		fs_where(dir, i - 1, &sec, &off);
		fill(fib, &e, sec, off);
		return 0;
	}
	return ENoFile;
}

/* the directory of a FIB, and the name `n` in it, or that of a path */
static u8
target(const u8 *p, const u8 *n)
{
	u8 bad;

	if(*p != 0xFF)
		return locate(p);
	if(!(p[FAttr] & AttrDir))
		return ENoDir;
	drv = p[FDrive] - 1;
	dir = *(u16 *)(p + FCluster);
	part(n, lastname, &bad);
	return bad ? EName : use(drv);
}

static u8
ffirst(const u8 *p, const u8 *n, u8 want, u8 *fib)
{
	u8 e = target(p, n);

	if(e)
		return e;
	if(isdevice()) {
		memset(fib, 0, 64);
		fib[0] = 0xFF;
		strcpy((char *)fib + FName, lastname);
		fib[FAttr] = 0x80;
		return 0;
	}
	*(u16 *)(fib + FDir) = dir;
	*(u16 *)(fib + FIndex) = 0;
	fib[FWant] = want;
	memcpy(fib + FPattern, name, 11);
	fib[FDrive] = drv + 1;
	return fnext(fib);
}

/* whether the entry at sec and off is of an open file */
static u8
isopen(u16 sec, u16 off)
{
	u8 k;

	for(k = 0; k < MaxFiles; k++)
		if(files[k].used && !files[k].nul && files[k].drive == drv
		    && files[k].sec == sec && files[k].off == off)
			return 1;
	return 0;
}

/* a file goes, with its entry in *e */
static u8
gone(struct dirent *e, u16 sec, u16 off)
{
	if(fs_freechain(e->cluster))
		return EDisk;
	fs_gone(e);
	return code(fs_putent(sec, off, e));
}

/* a new entry: `want` are its attributes, and with bit 7 an old file is an
 * error */
static u8
fnew(const u8 *p, const u8 *n, u8 want, u8 *fib)
{
	struct dirent e;
	u16 sec, off;
	u8 r, k, old[11];

	r = target(p, n);
	if(r)
		return r;
	if(isdevice())
		return EDevice;
	/* the ? are of the name in the FIB */
	for(k = 0; k < 11; k++)
		if(name[k] == '?')
			break;
	if(k < 11) {
		memcpy(old, name, 11);
		if(!tofcb((char *)fib + FName, name))
			return EName;
		for(k = 0; k < 11; k++)
			if(old[k] != '?')
				name[k] = old[k];
	}
	if(name[0] == '.')
		return EDot;
	for(k = 0; k < 11; k++)
		if(name[k] == '?')
			return EName;
	if(fs_find(dir, name, &e, &sec, &off) == FsOk) {
		fill(fib, &e, sec, off);
		if(e.attr & AttrDir)
			return EIsDir;
		if(want & AttrDir || want & 0x80)
			return EExists;
		if(e.attr & 4)
			return ESystem;
		if(e.attr & 1)
			return EReadOnly;
		if(isopen(sec, off))
			return EOpen;
		r = gone(&e, sec, off);
		if(r)
			return r;
	}
	if(want & AttrDir) {
		r = fs_mkdir(dir, name);
		if(r == FsOk && fs_find(dir, name, &e, &sec, &off))
			r = FsDisk;
		if(r == FsOk && (want & 7))
			e.attr |= want & 7;
	} else {
		r = fs_create(dir, name, &e, &sec, &off);
		e.attr = 0x20 | want & 7;
	}
	if(r)
		return code(r);
	if(fs_putent(sec, off, &e) || fs_flushfat())
		return EDisk;
	fill(fib, &e, sec, off);
	return 0;
}

/* the entry that a path or a FIB names */
static u8
entry(const u8 *p, struct dirent *e, u16 *sec, u16 *off)
{
	u8 r;

	if(*p == 0xFF) {
		drv = p[FDrive] - 1;
		dir = *(u16 *)(p + FDir);
		*sec = *(u16 *)(p + FSec);
		*off = *(u16 *)(p + FOff);
		r = use(drv);
		if(r)
			return r;
		if(fs_readsec(*sec, wb->sec))
			return EDisk;
		memcpy(e, wb->sec + *off, 32);
		return e->name[0] == 0xE5 || e->name[0] == 0 ? ENoFile : 0;
	}
	r = locate(p);
	if(r)
		return r;
	for(r = 0; r < 11; r++)
		if(name[r] == '?')
			return EName;
	return code(fs_find(dir, name, e, sec, off));
}

static u8
open(const u8 *p, u8 mode)
{
	struct file *f;
	u8 k, r;

	for(k = 0; k < MaxFiles && files[k].used; k++)
		;
	if(k == MaxFiles)
		return ENoHandle;
	f = &files[k];
	memset(f, 0, sizeof *f);
	if(*p != 0xFF || p[FAttr] == 0x80) {
		if(*p == 0xFF)
			strcpy(lastname, (char *)p + FName);
		else if((r = locate(p)) != 0)
			return r;
		k = isdevice();
		if(k > 1)
			return EDevice;
		f->nul = k;
	}
	if(!f->nul) {
		r = entry(p, &f->e, &f->sec, &f->off);
		if(r)
			return r;
		if(f->e.attr & (AttrDir | AttrVol))
			return EIsDir;
		f->ro = f->e.attr & 1 | mode & 1;
		f->drive = drv;
	}
	f->process = process;
	f->used = 1;
	d2b = (u8)(f - files) + First;
	return 0;
}

static struct file *
handle(void)
{
	struct file *f;

	if((u8)(d2b - First) >= MaxFiles)
		return 0;
	f = &files[d2b - First];
	return f->used ? f : 0;
}

/* the entry of a file, as it is now, to the disk */
static u8
ensure(struct file *f)
{
	u8 r;

	if(f->nul || !f->dirty)
		return 0;
	r = use(f->drive);
	if(r == 0)
		r = code(fs_putent(f->sec, f->off, &f->e));
	if(r == 0)
		r = code(fs_flushfat());
	if(r == 0)
		f->dirty = 0;
	return r;
}

static u8
closeall(u8 from)
{
	u8 k, r = 0, e;

	for(k = 0; k < MaxFiles; k++)
		if(files[k].used && files[k].process >= from) {
			e = ensure(&files[k]);
			if(e)
				r = e;
			files[k].used = 0;
		}
	return r;
}

/* f->cl := the cluster `idx` of the file, a new one if `grow` */
static u8
seekcl(struct file *f, u16 idx, u8 grow)
{
	u16 c;

	if(f->cl == 0 || idx < f->idx) {
		f->idx = 0;
		f->cl = f->e.cluster;
		if(f->cl == 0) {
			if(!grow)
				return EEnd;
			f->cl = f->e.cluster = fs_alloc(0);
			if(f->cl == 0)
				return EFull;
			f->dirty = 1;
		}
	}
	while(f->idx < idx) {
		c = fs_nextcl(f->cl);
		if(c == 0) {
			if(!grow)
				return EEnd;
			c = fs_alloc(f->cl);
			if(c == 0)
				return EFull;
			f->dirty = 1;
		}
		f->cl = c;
		f->idx++;
	}
	return 0;
}

/* n bytes between the file and p; HL := those that were */
static u8
transfer(struct file *f, u8 *p, u16 n, u8 write)
{
	u16 off, k, cs, sec, done = 0;
	u32 left;
	u8 r = 0, in, q;

	d2hl = 0;
	if(f->nul) {
		d2hl = write ? n : 0;
		return write || n == 0 ? 0 : EEnd;
	}
	if(write && f->ro)
		return EReadOnly;
	r = use(f->drive);
	if(r)
		return r;
	if(!write) {
		left = f->pos < f->e.size ? f->e.size - f->pos : 0;
		if(left == 0)
			return n ? EEnd : 0;
		if(n > left)
			n = (u16)left;
	}
	cs = fs_spc();
	while(n) {
		sec = (u16)(f->pos >> 9);
		off = (u16)f->pos & 511;
		r = seekcl(f, sec / cs, write);
		if(r)
			break;
		in = (u8)(sec % cs);
		sec = fs_secof(f->cl) + in;
		if(off == 0 && n >= SectorSize) {
			/* whole sectors, and the clusters that follow on
			 * the disk */
			k = cs - in;
			while(k < n / SectorSize && k < 64) {
				u16 c = f->cl;

				if(seekcl(f, f->idx + 1, write))
					break;
				if(f->cl != c + 1) {
					f->idx--;
					f->cl = c;
					break;
				}
				k += cs;
			}
			if(k > n / SectorSize)
				k = n / SectorSize;
			r = d2sectors(write ? 0x30 : 0x2F, f->drive, sec, (u8)k, p);
			if(r)
				break;
			k *= SectorSize;
		} else {
			k = SectorSize - off;
			if(k > n)
				k = n;
			q = write && off == 0 && f->pos + k >= f->e.size;
			if(!q && fs_readsec(sec, wb->sec)) {
				r = EDisk;
				break;
			}
			if(write) {
				memcpy(wb->sec + off, p, k);
				if(fs_writesec(sec, wb->sec)) {
					r = EDisk;
					break;
				}
			} else
				memcpy(p, wb->sec + off, k);
		}
		p += k;
		n -= k;
		done += k;
		f->pos += k;
		if(write) {
			f->dirty = 1;
			f->e.attr |= 0x20;
			if(f->pos > f->e.size)
				f->e.size = f->pos;
		}
	}
	d2hl = done;
	if(write && r == 0 && f->dirty) {	/* the time of the last write */
		bdos(0x2A, 0, 0);
		f->e.date = (bdos_hl - 1980) << 9 | (bdos_de >> 8) << 5 | (bdos_de & 31);
		bdos(0x2C, 0, 0);
		f->e.time = (bdos_hl >> 8) << 11 | (bdos_hl & 63) << 5 | (bdos_de >> 8) / 2;
	}
	return r;
}

static u8
seek(struct file *f)
{
	u32 v = (u32)d2de << 16 | d2hl;

	if(d2a == 1)
		v += f->pos;
	else if(d2a == 2)
		v += f->e.size;
	f->pos = v;
	d2hl = (u16)v;
	d2de = (u16)(v >> 16);
	return 0;
}

static u8
delete(const u8 *p)
{
	struct dirent e;
	u16 sec, off;
	u8 r = entry(p, &e, &sec, &off);

	if(r)
		return r;
	if(e.name[0] == '.')
		return EDot;
	if(e.attr & 1)
		return EReadOnly;
	if(isopen(sec, off))
		return EOpen;
	if(!(e.attr & AttrDir))
		return gone(&e, sec, off);
	return code(fs_rmdir(dir, e.name));
}

static u8
rename(const u8 *p, const u8 *to)
{
	struct dirent e;
	u16 sec, off;
	u8 r = entry(p, &e, &sec, &off), bad;

	if(r)
		return r;
	if(isopen(sec, off))
		return EOpen;
	part(to, lastname, &bad);
	for(r = 0; r < 11; r++)
		if(name[r] == '?')
			name[r] = e.name[r];
	if(bad || name[0] == '.')
		return EName;
	r = fs_rename(dir, e.name, name);
	return r == FsExists ? EDup : code(r);
}

static u8
parse(void)
{
	const u8 *p = (u8 *)d2de, *last;
	u8 f = 0;

	d2c = w->drive + 1;
	if(p[0] && p[1] == ':') {
		d2c = (p[0] | 32) - 'a' + 1;
		if(d2c == 0 || d2c > 8)
			return EDrive;
		f = 4;
		p += 2;
	}
	for(last = p; !ends(*p); p++) {
		f |= 1;
		if(slash(*p)) {
			f |= 2;
			last = p + 1;
		}
	}
	d2de = (u16)p;
	d2hl = (u16)last;
	if(last[0] == '.')
		f |= last[1] == '.' ? 0xC0 : 0x40;
	else
		for(; last < p; last++)
			if(*last == '.')
				f |= 0x10;
			else {
				f |= f & 0x10 ? 0 : 8;
				if(*last == '*' || *last == '?')
					f |= 0x20;
			}
	d2b = f;
	return 0;
}

/* the whole path of what was last searched */
static u8
wholepath(char *to)
{
	strcpy(to, where);
	if(where[0])
		strcat(to, "\\");
	d2hl = (u16)to + strlen(to);
	strcat(to, lastname);
	return 0;
}

/* the entry of a cluster in the FAT: CONCLUS asks for it */
static u8
cluster(void)
{
	u8 *b = (u8 *)d2hl;
	u16 c = d2de, n;
	u8 r = use(d2a - 1);

	if(r)
		return r;
	if(c < 2)
		return ECluster;
	n = fs_nextcl(c);
	memset(b, 0, 16);
	*(u16 *)(b + 8) = n ? n : 0xFFFF;
	if(n == 0)
		b[11] = 8;		/* the last one of its file */
	return 0;
}

u16
d2file(u16 fn)
{
	struct file *f = 0;
	struct dirent e;
	u16 sec, off;
	u8 r;
	u8 *b;
	static u8 fib[64];
	static const u8 entryhead[] = WORK_ENTRY_HEAD;

	if(fresh) {
		if(memcmp(WORK_ENTRY(*(u8 **)6), entryhead, WORK_ENTRY_LEN))
			return EBadCom;
		memset(files, 0, sizeof files);
		process = 0;
		fresh = 0;
	}
	w = (struct work *)(WORK_ENTRY(*(u8 **)6) + WORK_ENTRY_SIZE);
	wb = (struct workbuf *)(D2TOP() - 1024);
	switch(fn) {
	case 0x45: case 0x46: case 0x48: case 0x49: case 0x4A:
	case 0x52: case 0x55: case 0x56:
		f = handle();
		if(f == 0)
			return EHandle;
	}
	switch(fn) {
	case 0x0A:			/* a line: not in page 1 */
		b = D2TOP();
		b[0] = *(u8 *)d2de;
		d2call(0x0A, (u16)b);
		memcpy((u8 *)d2de + 1, b + 1, b[1] + 2);
		return 0;
	case 0x40:
		return ffirst((u8 *)d2de, (u8 *)d2hl, d2b, d2ix);
	case 0x41:
		return fnext(d2ix);
	case 0x42:
		return fnew((u8 *)d2de, (u8 *)d2hl, d2b, d2ix);
	case 0x43:
		return open((u8 *)d2de, d2a);
	case 0x44:
		fib[FName] = 0;
		r = fnew((u8 *)d2de, (u8 *)d2hl, d2b, fib);
		if(r || (d2b & AttrDir))
			return r;
		return open(fib, 0);
	case 0x45:
		r = ensure(f);
		f->used = 0;
		return r;
	case 0x46:
		return ensure(f);
	case 0x48:
		return transfer(f, (u8 *)d2de, d2hl, 0);
	case 0x49:
		return transfer(f, (u8 *)d2de, d2hl, 1);
	case 0x4A:
		return seek(f);
	case 0x4D:
		return delete((u8 *)d2de);
	case 0x4E:
		return rename((u8 *)d2de, (u8 *)d2hl);
	case 0x50:
		r = entry((u8 *)d2de, &e, &sec, &off);
		if(r)
			return r;
		if(d2a == 1) {
			e.attr = e.attr & AttrDir | d2l & 0x27;
			r = code(fs_putent(sec, off, &e));
		}
		d2hl = d2hl & 0xFF00 | e.attr;
		return r;
	case 0x52:
		f->used = 0;
		if(f->nul)
			return 0;
		drv = f->drive;
		r = use(drv);
		return r ? r : gone(&f->e, f->sec, f->off);
	case 0x55:
		if(d2a == 1) {
			f->e.attr = d2l & 0x27;
			f->dirty = 1;
			r = ensure(f);
			if(r)
				return r;
		}
		d2hl = d2hl & 0xFF00 | f->e.attr;
		return 0;
	case 0x56:
		if(d2a == 1) {
			f->e.time = (u16)d2ix;
			f->e.date = d2hl;
			f->dirty = 1;
			return ensure(f);
		}
		d2de = f->e.time;
		d2hl = f->e.date;
		return 0;
	case 0x58:
		d2b = *(u8 *)0xF30D;
		return 0;
	case 0x59:
		strcpy((char *)d2de, d2b == 0 || d2b - 1 == w->drive ? (char *)w->path + 1 : "");
		return 0;
	case 0x5B:
		return parse();
	case 0x5E:
		return wholepath((char *)d2de);
	case 0x5F:
		return code(fs_flushfat());
	case 0x60:
		d2b = process++;
		return 0;
	case 0x61:
		r = closeall(d2b + 1);
		process = d2b;
		return r;
	case 0x62:
		return closeall(0);
	case 0x6A:			/* no assignments here */
		d2de = d2de & 0xFF | (u16)d2b << 8;
		return 0;
	case 0x6B:			/* only %PARAMETERS% */
		b = (u8 *)d2de;
		r = *(u8 *)0x80;
		memcpy(b, (u8 *)0x81, r);
		b[r] = 0;
		return 0;
	case 0x7E:
		return cluster();
	}
	return NotMine;
}
