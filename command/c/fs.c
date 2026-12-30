/* FAT12 and FAT16 on a disk, by its sectors (BDOS 2Fh and 30h), for the
 * commands of the DOS 1 mode: the DOS 1 kernel only knows the root
 * directory. A directory is named by its first cluster; 0 is the root.
 * The FAT is read a sector at a time, when it is needed (one of FAT16
 * is up to 128 KB); the sector numbers are of 16 bits, as the BDOS
 * takes them, so a volume is of 32 MB at most. */
#include "sh.h"
#include <string.h>

static u8 drive;		/* 0 = A: */
static u8 mounted = 0xFF;	/* the drive whose FAT is in wb->fat */
static u8 spc, nfats, fatdirty, fat16;
static u16 fatsec = 0xFFFF;	/* the sector of the FAT in wb->fat */
static u16 reserved, rootents, spf, rootsec, datasec, nclus;

/* 2Fh/30h succeed when the carry is clear. A is not a success code: the
 * Disk ROM returns whatever DSKIO left in A, and a driver that does not
 * zero it leaves the unit number. Unit 0 (A:) looks like success; unit 1
 * (B:) is 1, which is not an error. */
static u8 volid, freeing;	/* fs_flushfat */
static u8 clean;	/* where the boot sector says what follows was not
			 * done yet: 0, it was, or there is no such thing */
static u8 absio(u8 fn, u16 de, u16 hl);

__asm
	.text
	.globl	absio
absio:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	c,(ix+4)
	ld	e,(ix+6)
	ld	d,(ix+7)
	ld	l,(ix+8)
	ld	h,(ix+9)
	xor	a
	push	iy
	call	5
	pop	iy
	jr	c,absio_err
	ld	hl,0
	pop	ix
	ret
absio_err:
	or	a
	jr	nz,absio_a
	ld	a,0xFF
absio_a:
	ld	l,a
	ld	h,0
	pop	ix
	ret
__endasm;

static u8
rw(u8 fn, u16 sec, u8 n, const u8 *buf)
{
	bdos(0x1A, (u16)buf, 0);		/* the transfer address */
	return absio(fn, sec, (u16)n << 8 | drive);
}

u8 fs_readsec(u16 sec, u8 *buf) { return rw(0x2F, sec, 1, buf) ? FsDisk : FsOk; }
u8 fs_writesec(u16 sec, const u8 *buf) { return rw(0x30, sec, 1, buf) ? FsDisk : FsOk; }

u8 fs_drive(void) { return drive; }

void
fs_setdrive(u8 d)
{
	drive = d;
	mounted = 0xFF;
}

/* read the boot sector and the FAT; a new disk, or one taken out and put
 * back, is read again on every command */
u8
fs_mount(void)
{
	u8 *b = wb->sec;

	bdos(0x0D, 0, 0);	/* the kernel writes and drops what it keeps */
	if(fs_readsec(0, b))
		return FsDisk;
	if((b[11] | (u16)b[12] << 8) != SecSize || b[13] == 0)
		return FsFormat;
	spc = b[13];
	reserved = b[14] | (u16)b[15] << 8;
	nfats = b[16];
	rootents = b[17] | (u16)b[18] << 8;
	spf = b[22] | (u16)b[23] << 8;
	if(spf == 0 || (b[19] | b[20]) == 0)	/* 32-bit sector counts: no */
		return FsFormat;
	volid = nfats > 1 && ((b[32] == 'V' && b[33] == 'O' && b[34] == 'L')
		|| (b[38] & 0xFE) == 0x28) && b[39] != 0xFF;
	clean = b[32] == 'V' ? 38 : 37;
	if(!volid || b[clean])
		clean = 0;
	rootsec = reserved + nfats * spf;
	datasec = rootsec + (rootents * 32 + SecSize - 1) / SecSize;
	nclus = ((b[19] | (u16)b[20] << 8) - datasec) / spc + 2;
	fat16 = nclus > 4086;
	fatsec = 0xFFFF;
	mounted = drive;
	fatdirty = 0;
	return FsOk;
}

u16 fs_spc(void) { return spc; }

/* the byte `off` of the sector `sec` of the FAT, in wb->fat */
static u8 *
fatbyte(u16 sec, u16 off)
{
	sec += off / SecSize;
	if(sec != fatsec) {
		fs_flushfat();
		if(rw(0x2F, reserved + sec, 1, wb->fat))
			return 0;
		fatsec = sec;
	}
	return wb->fat + off % SecSize;
}

static u16
fatget(u16 c)
{
	u8 *p;
	u16 o, v;

	if(fat16) {
		p = fatbyte(c >> 8, (c & 255) * 2);
		return p ? p[0] | (u16)p[1] << 8 : 0xFFFF;
	}
	o = c + c / 2;
	p = fatbyte(0, o);
	if(p == 0)
		return 0xFFF;
	v = p[0];
	p = fatbyte(0, o + 1);		/* maybe in the next sector */
	v |= (u16)(p ? p[0] : 0) << 8;
	return c & 1 ? v >> 4 : v & 0xFFF;
}

static void
fatset(u16 c, u16 v)
{
	u8 *p;
	u16 o;

	if(fat16) {
		p = fatbyte(c >> 8, (c & 255) * 2);
		p[0] = (u8)v;
		p[1] = (u8)(v >> 8);
		fatdirty = 1;
		return;
	}
	o = c + c / 2;
	p = fatbyte(0, o);
	*p = c & 1 ? (u8)((*p & 0x0F) | (v << 4)) : (u8)v;
	fatdirty = 1;
	p = fatbyte(0, o + 1);
	*p = c & 1 ? (u8)(v >> 4) : (u8)((*p & 0xF0) | (v >> 8 & 0x0F));
	fatdirty = 1;
}

/* the FAT sector in wb->fat to the disk, in every copy of the FAT.  What
 * frees clusters leaves the last copy as it was when the disk has a volume
 * id, as MSX-DOS 2 does: UNDEL finds there the chain of a deleted file */
u8
fs_flushfat(void)
{
	u8 k;

	if(!fatdirty || fatsec == 0xFFFF)
		return FsOk;
	fatdirty = 0;
	for(k = 0; k < nfats - freeing; k++)
		if(rw(0x30, reserved + k * spf + fatsec, 1, wb->fat))
			return FsDisk;
	bdos(0x0D, 0, 0);
	return FsOk;
}

/* an empty disk: its FATs, with only what says the format, and its root */
u8
fs_wipe(void)
{
	u8 media;
	u16 s;

	if(fs_readsec(reserved, wb->sec))
		return FsDisk;
	media = wb->sec[0];
	fatdirty = 0;
	fatsec = 0xFFFF;
	for(s = reserved; s < datasec; s++) {
		memset(wb->sec, 0, SecSize);
		if(s < rootsec && (s - reserved) % spf == 0) {
			wb->sec[0] = media;
			wb->sec[1] = wb->sec[2] = 0xFF;
			if(fat16)
				wb->sec[3] = 0xFF;
		}
		if(fs_writesec(s, wb->sec))
			return FsDisk;
	}
	bdos(0x0D, 0, 0);
	mounted = 0xFF;
	return FsOk;
}

u16 fs_secof(u16 c) { return datasec + (c - 2) * spc; }
u16 fs_clof(u16 sec) { return (sec - datasec) / spc + 2; }

/* the next cluster of a chain; 0 at its end */
u16
fs_nextcl(u16 c)
{
	u16 n = fatget(c);

	return n >= (fat16 ? 0xFFF8 : 0xFF8) || n < 2 ? 0 : n;
}

u16
fs_free(void)
{
	u16 c, n = 0;

	for(c = 2; c < nclus; c++)
		if(fatget(c) == 0)
			n++;
	return n;
}

/* a free cluster, made the end of a chain (after `after`, if not 0) */
u16
fs_alloc(u16 after)
{
	u16 c, start;

	/* Sequential files normally want the cluster after the last one.  Starting
	 * every search at 2 made an N-cluster copy quadratic; wrap once so a
	 * fragmented disk still uses every free cluster. */
	start = after >= 2 && after + 1 < nclus ? after + 1 : 2;
	c = start;
	do {
		if(fatget(c) == 0) {
			fatset(c, fat16 ? 0xFFFF : 0xFFF);
			if(after)
				fatset(after, c);
			return c;
		}
		c++;
		if(c >= nclus)
			c = 2;
	} while(c != start);
	return 0;
}

/* the chain ends at c, or with `all` is all free: clusters that were never
 * used, so there is nothing here for UNDEL */
void
fs_cut(u16 c, u8 all)
{
	u16 n;

	if(!all) {
		n = fs_nextcl(c);
		if(n)
			fatset(c, fat16 ? 0xFFFF : 0xFFF);
		c = n;
	}
	for(; c; c = n) {
		n = fs_nextcl(c);
		fatset(c, 0);
	}
}

u8
fs_freechain(u16 c)
{
	u16 n;
	u8 r = fs_flushfat();

	if(r)
		return r;
	freeing = volid;
	while(c >= 2 && c < (fat16 ? 0xFFF8 : 0xFF8)) {
		n = fatget(c);
		fatset(c, 0);
		c = n;
	}
	r = fs_flushfat();
	freeing = 0;
	if(r == 0 && clean) {		/* there is something for UNDEL */
		fatsec = 0xFFFF;
		r = fs_readsec(0, wb->fat);
		wb->fat[clean] = 1;
		if(r == 0)
			r = fs_writesec(0, wb->fat);
		clean = 0;
	}
	return r;
}

/* the sector `index` of a directory: 0 past its end */
static u16
dirsec(u16 dir, u16 index)
{
	if(dir == 0)
		return index < rootents / 16 ? rootsec + index : 0;
	while(index >= spc) {
		dir = fs_nextcl(dir);
		if(dir == 0)
			return 0;
		index -= spc;
	}
	return fs_secof(dir) + index;
}

/* where the entry `index` of a directory is */
u8
fs_where(u16 dir, u16 index, u16 *sec, u16 *off)
{
	*sec = dirsec(dir, index / 16);
	*off = index % 16 * 32;
	return *sec ? FsOk : FsNotFound;
}

/* the drive `d` for what follows: the FAT of the one in use is written
 * first, and the other is read */
u8
fs_use(u8 d)
{
	u8 r;

	if(d == mounted)
		return FsOk;
	r = fs_flushfat();
	if(r)
		return r;
	fs_setdrive(d);
	return fs_mount();
}

/* the entry `*index` of a directory, and on to the next one in use: 0
 * at the end */
u8
fs_next(u16 dir, u16 *index, struct dirent *e)
{
	u16 s;
	u8 *p;

	for(;;) {
		s = dirsec(dir, *index / 16);
		if(s == 0 || fs_readsec(s, wb->sec))
			return 0;
		p = wb->sec + (*index % 16) * 32;
		(*index)++;
		if(p[0] == 0)
			return 0;
		if(p[0] == 0xE5)
			continue;
		memcpy(e, p, 32);
		return 1;
	}
}

/* where the entry of a file is; its sector stays in wb->sec */
u8
fs_where1(u16 dir, const u8 *name, u16 *sec, u16 *off)
{
	struct dirent e;

	return fs_find(dir, name, &e, sec, off);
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

/* the entry `name` (? matches any character); where it is */
u8
fs_find(u16 dir, const u8 *name, struct dirent *e, u16 *sec, u16 *off)
{
	u16 i = 0;

	while(fs_next(dir, &i, e))
		if(!(e->attr & AttrVol) && match(name, e->name)) {
			*sec = dirsec(dir, (i - 1) / 16);
			*off = (i - 1) % 16 * 32;
			return FsOk;
		}
	return FsNotFound;
}

u8
fs_putent(u16 sec, u16 off, const struct dirent *e)
{
	if(fs_readsec(sec, wb->sec))
		return FsDisk;
	memcpy(wb->sec + off, e, 32);
	return fs_writesec(sec, wb->sec) ? FsDisk : FsOk;
}

static void
zerocl(u16 c)
{
	u16 k;

	memset(wb->sec, 0, SecSize);
	for(k = 0; k < spc; k++)
		fs_writesec(fs_secof(c) + k, wb->sec);
}

/* a free entry of a directory (a subdirectory grows by a cluster) */
static u8
freeslot(u16 dir, u16 *sec, u16 *off)
{
	u16 i, s, last = dir, c;
	u8 k;

	for(i = 0;; i++) {
		s = dirsec(dir, i);
		if(s == 0)
			break;
		if(fs_readsec(s, wb->sec))
			return FsDisk;
		for(k = 0; k < 16; k++)
			if(wb->sec[k * 32] == 0 || wb->sec[k * 32] == 0xE5) {
				*sec = s;
				*off = k * 32;
				return FsOk;
			}
	}
	if(dir == 0)
		return FsFull;
	while((c = fs_nextcl(last)) != 0)
		last = c;
	c = fs_alloc(last);
	if(c == 0)
		return FsFull;
	zerocl(c);
	*sec = fs_secof(c);
	*off = 0;
	return FsOk;
}

/* the date and time of now, as a directory entry keeps them */
void
fs_stamp(struct dirent *e)
{
	bdos(0x2A, 0, 0);		/* HL = year, D = month, E = day */
	e->date = (u16)((bdos_hl - 1980) << 9 | (bdos_de >> 8) << 5 | (bdos_de & 31));
	bdos(0x2C, 0, 0);		/* H = hours, L = minutes, D = seconds */
	e->time = (u16)((bdos_hl >> 8) << 11 | (bdos_hl & 63) << 5 | (bdos_de >> 8) / 2);
}

u8
fs_create(u16 dir, const u8 *name, struct dirent *e, u16 *sec, u16 *off)
{
	u8 r;
	struct dirent old;

	if(fs_find(dir, name, &old, sec, off) == FsOk)
		return FsExists;
	r = freeslot(dir, sec, off);
	if(r)
		return r;
	memset(e, 0, sizeof *e);
	memcpy(e->name, name, 11);
	e->attr = 0x20;		/* archive, as the DOS 2 kernel does */
	fs_stamp(e);
	return FsOk;
}

u8
fs_mkdir(u16 dir, const u8 *name)
{
	struct dirent e, d;
	u16 sec, off, c;
	u8 r;

	r = fs_create(dir, name, &e, &sec, &off);
	if(r)
		return r;
	c = fs_alloc(0);
	if(c == 0)
		return FsFull;
	zerocl(c);
	/* "." and ".." */
	memset(&d, 0, sizeof d);
	memset(d.name, ' ', 11);
	d.name[0] = '.';
	d.attr = AttrDir;
	d.cluster = c;
	d.date = e.date;
	memcpy(wb->sec, &d, 32);
	d.name[1] = '.';
	d.cluster = dir;
	memcpy(wb->sec + 32, &d, 32);
	if(fs_writesec(fs_secof(c), wb->sec))
		return FsDisk;
	e.attr = AttrDir;
	e.cluster = c;
	r = fs_putent(sec, off, &e);
	return r ? r : fs_flushfat();
}

/* a deleted entry keeps the first letter of its name, as on MSX-DOS 2: UNDEL
 * puts it back */
void
fs_gone(struct dirent *e)
{
	e->rsv[0] = e->name[0];
	e->name[0] = 0xE5;
}

u8
fs_rmdir(u16 dir, const u8 *name)
{
	struct dirent e, x;
	u16 sec, off, i = 0;

	if(fs_find(dir, name, &e, &sec, &off))
		return FsNotFound;
	if(!(e.attr & AttrDir))
		return FsNotDir;
	while(fs_next(e.cluster, &i, &x))
		if(x.name[0] != '.')
			return FsNotEmpty;
	fs_freechain(e.cluster);
	fs_gone(&e);
	if(fs_putent(sec, off, &e))
		return FsDisk;
	return fs_flushfat();
}

u8
fs_rename(u16 dir, const u8 *from, const u8 *to)
{
	struct dirent e;
	u16 sec, off, s2, o2;

	if(fs_find(dir, to, &e, &s2, &o2) == FsOk)
		return FsExists;
	if(fs_find(dir, from, &e, &sec, &off))
		return FsNotFound;
	memcpy(e.name, to, 11);
	return fs_putent(sec, off, &e);
}

u8
fs_delete(u16 dir, const u8 *name)
{
	struct dirent e;
	u16 sec, off;
	u8 any = 0;

	while(fs_find(dir, name, &e, &sec, &off) == FsOk) {
		if(e.attr & AttrDir)
			return FsIsDir;
		fs_freechain(e.cluster);
		fs_gone(&e);
		if(fs_putent(sec, off, &e))
			return FsDisk;
		any = 1;
	}
	if(!any)
		return FsNotFound;
	return fs_flushfat();
}

const char *
fs_error(u8 e)
{
	static const char *const m[] = {
		"", "File not found", "File exists", "Disk full",
		"Directory not empty", "Not a directory", "Is a directory",
		"Disk error", "Invalid name", "Unknown disk format"
	};

	return e < sizeof m / sizeof m[0] ? m[e] : "Error";
}
