/* CHKDSK on a FAT32 volume.  A bit for each cluster does not fit in memory
 * on every volume, so the volume is checked in windows of as many clusters
 * as there is memory for: for each one, the directories are walked (which
 * says which of its clusters are in a file) and then its part of the FAT
 * is read (which says which other ones are not free: the lost ones).  A
 * window holds some 250000 clusters: as many as a volume that FDISK has
 * made up to 8 GB, and one of 32 GB has 1 million.
 *
 * Unlike on FAT12 and FAT16, with /F each correction is written at once. */
#include "dos2on1.h"

/* tools/chkdsk.c */
extern ulong CUR_SEC;
extern byte OPTIONS, PROG_PCT, BUFFER[], __end[];
extern uint TPA_TOP;

byte *c32buf;			/* c32rd and c32wr: the sectors from CUR_SEC */
byte c32n;			/* c32rd: how many; and the argument of others */
ulong c32num;
void c32rd(void), c32wr(void);
void c32msg(void);		/* message c32n */
void c32qmsg(void);		/* c32n, or the next one without /F */
void c32err(void);		/* the warning of the first error */
void c32chr(void), c32show(void), c32clear(void), c32collect(void);
void c32yn(void);		/* c32n := 1 for yes, 0 for no */
void c32time(void);		/* c32num := the date and time of now */
/* c32n := how many entries of the FAT are 0 from c32buf on, c32n at most */
void c32zero(void);
void c32same(void);		/* are the 512 bytes at c32buf and c32buf2 the same? */
byte *c32buf2;
byte *c32map, c32bit;		/* a bit of the map */
uint c32len;
void c32run(void), c32used(void), c32fill(void);
void c32empty(void);		/* c32n := 1 if the 512 bytes at c32buf are 0 */

#define NUL	1		/* the numbers of the messages */
#define NOFL	8
#define CVD	12
#define CRD	14
#define VRT	16
#define VDUP	18
#define IENT	20
#define ICLU	22
#define ALOC	24
#define LST1	26
#define LST2	28
#define CONV	30
#define RFNM	32
#define DRF1	34
#define DRF2	35
#define QXL	37
#define XLK1	38
#define XLK2	39
#define TOT	40
#define AVL	41
#define FRED	42
#define IN	44
#define LST	46
#define BAD	48
#define RES	49
#define RCV	50
#define USER	52
#define SYS	54
#define HID	56
#define DIRS	58
#define COPIES	66
#define FREE	68

#define EOC	0x0FFFFFFFUL
#define FIX	(OPTIONS & 1)
#define DEPTH	32
#define XLINKS	16
#define CHUNK	8		/* sectors of the FAT in each read of scan */
#define AHEAD	4		/* and of entry, when they are read in order */

/* a directory being walked, and the name of the entry it is at */
struct level {
	ulong	first;		/* its first cluster */
	ulong	clu;
	ulong	left;		/* clusters after it: a chain may loop */
	byte	sec;		/* the sector of the cluster */
	uint	off;
	byte	name[12];	/* and the attributes */
};

struct count { ulong clusters; uint files; };

static struct level level[DEPTH], *lv;
static struct count user, sys, hid, dirs;
static ulong bad, reserved, lost, avail, freed, saved, chains, savedfiles;
static ulong fatstart, fatsize, data, last, root;
static uint fsinfo;
static byte nfats, spc, shift;

static byte *fat, *chunk, *copy2;
static byte dirty;		/* 1 + the sector of fat to be written */
static ulong fatsec, fatbase;	/* the first sector in fat, and its cluster */
static uint fatspan;		/* the clusters in fat */

static byte *map;		/* the clusters in use, of the window */
static ulong mapsize;		/* clusters it can hold */
static ulong wlow, wcount;
static byte *ref;		/* chainwork: the clusters another one leads to */

static byte quiet;		/* errors reported already */
static byte copies, label;	/* the copies of the FAT differ; a label seen */
static ulong lostlow, losthigh;
static byte group32[256], gshift;	/* the parts of the FAT with lost clusters */
static ulong xlink[XLINKS];	/* the clusters of more than one file */
static byte xlinks, xmany, xlook;

static ulong
get4(const byte *p)
{
	return *(const ulong *)p;
}

static void
rd(ulong s, byte *b, byte n)
{
	CUR_SEC = s;
	c32buf = b;
	c32n = n;
	c32rd();
}

static void
wr(ulong s, byte *b)
{
	if(!FIX)
		return;
	CUR_SEC = s;
	c32buf = b;
	c32wr();
}

static void
chr(byte c)
{
	c32n = c;
	c32chr();
}

static void
msg(byte n)
{
	c32n = n;
	c32msg();
}

static void
qmsg(byte n)
{
	c32n = n;
	c32qmsg();
}

static void
crlf(void)
{
	chr(13);
	chr(10);
}

/* n, in w columns at least */
static void
number(ulong n, byte w)
{
	static byte d[11];
	byte i = 0;

	do {
		d[i++] = (byte)(n % 10) + '0';
		n /= 10;
	} while(n);
	while(w > i) {
		chr(' ');
		w--;
	}
	while(i)
		chr(d[--i]);
}

/* the size of n clusters */
static void
kbytes(ulong n, byte w)
{
	byte half = 0;

	if(spc == 1) {
		half = (byte)n & 1;
		n >>= 1;
	} else
		n <<= shift - 1;
	number(n, w);
	if(half) {
		chr('.');
		chr('5');
	}
	chr('K');
	if(spc == 1 && !half) {
		chr(' ');
		chr(' ');
	}
}

static void
flush(void)
{
	ulong s = fatsec + dirty - 1;
	byte i;

	if(dirty)
		for(i = 0; i < nfats; i++) {
			wr(s, fat + ((uint)(dirty - 1) << 9));
			s += fatsize;
		}
	dirty = 0;
}

/* the entry of a cluster in the FAT */
static ulong *
entry(ulong c)
{
	ulong o = c - fatbase, s;
	byte n = 1;

	if(o >= fatspan) {
		flush();
		s = c >> 7;
		if(o == fatspan && fatsize - s >= AHEAD)
			n = AHEAD;
		fatsec = fatstart + s;
		fatbase = s << 7;
		fatspan = (uint)n << 7;
		rd(fatsec, fat, n);
		o = c - fatbase;
	}
	return (ulong *)fat + (uint)o;
}

static ulong
next(ulong c)
{
	return *entry(c) & EOC;
}

/* (without /F the change stays in the buffer until another sector) */
static void
setnext(ulong c, ulong n)
{
	ulong *p = entry(c);
	byte s = (byte)((uint)(c - fatbase) >> 7) + 1;

	if(dirty != s)
		flush();
	*p = (*p & 0xF0000000UL) | n;
	dirty = s;
}

static ulong
sector(ulong c)
{
	return data + ((c - 2) << shift);
}

/* 1: the cluster is in the window and its bit was set already; it is set */
static byte
mark(byte *m, ulong c)
{
	ulong o = c - wlow;
	byte b;

	if(o >= wcount)
		return 0;
	b = 1 << ((byte)o & 7);
	m += (uint)(o >> 3);
	if(*m & b)
		return 1;
	*m |= b;
	return 0;
}

/* is it in the window, and its bit clear? */
static byte
isclear(byte *m, ulong c)
{
	ulong o = c - wlow;

	return o < wcount && !(m[(uint)(o >> 3)] >> ((byte)o & 7) & 1);
}

/* c32map and c32bit := the bit of a cluster of the window */
static void
at(ulong c)
{
	c -= wlow;
	c32map = map + (uint)(c >> 3);
	c32bit = 1 << ((byte)c & 7);
}

static byte
valid(ulong c)
{
	return c >= 2 && c <= last;
}

/* the name of the entry of a level, or the volume name */
static void
name(const byte *n)
{
	byte i, c;

	for(i = 0; i < 11; i++) {
		c = n[i];
		if(n[11] & 8) {
			chr(c);
			continue;
		}
		if(i == 0 && c == 5)
			c = 0xE5;
		if(i == 8 && c != ' ')
			chr('.');
		if(c != ' ')
			chr(c);
	}
}

static byte group;		/* a blank line before the first path */

static void
path(void)
{
	struct level *p;

	c32clear();
	if(!group)
		crlf();
	group = 1;
	for(p = level; p <= lv; p++) {
		chr('\\');
		name(p->name);
	}
	crlf();
}

static void
error(byte n)
{
	if(quiet)
		return;
	c32err();
	path();
	qmsg(n);
}

/* The sector of the entry of the level, in BUFFER; 0: the end */
static byte
readdir(void)
{
	rd(sector(lv->clu) + lv->sec, BUFFER, 1);
	return 1;
}

static void
writedir(void)
{
	wr(sector(lv->clu) + lv->sec, BUFFER);
}

static void
startdir(ulong c, ulong n)
{
	lv->left = n;
	lv->first = lv->clu = c;
	lv->sec = 0;
	lv->off = 0;
	readdir();
}

/* on to the entry that follows; 0: there is none */
static byte
step(void)
{
	ulong n;

	lv->off += 32;
	if(lv->off != 512)
		return 1;
	lv->off = 0;
	if(++lv->sec == spc) {
		n = next(lv->clu);
		if(!valid(n) || --lv->left == 0) {
			lv->off = 512 - 32;	/* (it stays at the last one) */
			lv->sec--;
			return 0;
		}
		lv->sec = 0;
		lv->clu = n;
	}
	return readdir();
}

static byte
listed(ulong c)
{
	byte i;

	for(i = 0; i < xlinks; i++)
		if(xlink[i] == c)
			return 1;
	return 0;
}

static ulong length;		/* the clusters of the chain */

/* Follows the chain of the entry at e.  1: it is cross linked */
static byte
chain(byte *e)
{
	ulong c, n;
	byte i, k;

	length = 0;
	c = (ulong)(*(uint *)(e + 20) & 0xFFF) << 16 | *(uint *)(e + 26);
	if(c == 0)
		return 0;
	if(!valid(c)) {
		*(uint *)(e + 20) = 0;
		*(uint *)(e + 26) = 0;
		writedir();
		error(IENT);
		return 0;
	}
	for(;;) {
		/* those that go on in this sector of the FAT, at once */
		i = 127 - ((byte)c & 127);
		c32buf = (byte *)entry(c);
		if(xlook) {
			for(k = 0; k < xlinks; k++)
				if(xlink[k] - c < i)
					i = (byte)(xlink[k] - c);
			c32bit = 0;
		} else if(c - wlow < wcount) {
			if(wlow + wcount - c < i)
				i = (byte)(wlow + wcount - c);
			at(c);
		} else {
			if(wlow - c < i)	/* (before the window) */
				i = (byte)(wlow - c);
			c32bit = 0;
		}
		if(i) {
			c32num = c;
			c32n = i;
			c32run();
			c += c32n;
			length += c32n;
		}
		if(xlook) {
			if(listed(c)) {
				path();
				msg(XLK1);
				number(c, 0);
				msg(XLK2);
				return 1;
			}
		} else if(mark(map, c)) {
			if(xlinks == XLINKS)
				xmany = 1;
			else if(!listed(c))
				xlink[xlinks++] = c;
			return 1;
		}
		if(++length > last)
			return 1;	/* a loop, out of the window */
		n = next(c);
		if(!valid(n))
			break;
		c = n;
	}
	if(n < 0x0FFFFFF8UL) {
		if(FIX)
			setnext(c, EOC);
		error(ICLU);
	}
	return 0;
}

static void
add(struct count *n)
{
	if(quiet)
		return;
	n->files++;
	n->clusters += length;
}

static ulong first;		/* the first cluster of the entry */

/* The "." and ".." of the directory in BUFFER.  0: it is not one */
static byte
dots(ulong parent)
{
	byte i, *e = BUFFER, wrong = 0;

	if(e[0] != '.' || e[32] != '.' || e[33] != '.')
		return 0;
	for(i = 1; i < 11; i++)
		if(e[i] != ' ' || (i > 1 && e[i + 32] != ' '))
			return 0;
	if(!(e[11] & e[43] & 0x10))
		return 0;
	if(*(uint *)(e + 26) != (uint)first || *(uint *)(e + 20) != (uint)(first >> 16)) {
		*(uint *)(e + 26) = (uint)first;
		*(uint *)(e + 20) = (uint)(first >> 16);
		wrong = 1;
	}
	if(parent == root)
		parent = 0;
	if(*(uint *)(e + 58) != (uint)parent || *(uint *)(e + 52) != (uint)(parent >> 16)) {
		*(uint *)(e + 58) = (uint)parent;
		*(uint *)(e + 52) = (uint)(parent >> 16);
		wrong = 1;
	}
	if(wrong) {
		wr(sector(first), BUFFER);
		error(CRD);
	}
	return 1;
}

static void
checksize(byte *e)
{
	ulong size = get4(e + 28);

	if(size)
		size = ((size - 1) >> 9 >> shift) + 1;
	if(size == length)
		return;
	size = length << shift;
	*(ulong *)(e + 28) = size & 0xFF800000UL ? 0xFFFFFFFFUL : size << 9;
	writedir();
	error(ALOC);
}

static void
kill(byte *e, byte n)
{
	*e = 0xE5;
	writedir();
	error(n);
}

/* The directories, all of them: the clusters of the window that are in use
 * go into map.  The errors are reported unless quiet.  With xlook, only
 * the files that have one of the clusters of xlink are listed. */
static void
walk(void)
{
	struct level *p;
	byte *e, a, i, x;

	lv = level;
	startdir(root, last);
	for(;;) {
		e = BUFFER + lv->off;
		if(*e == 0) {
up:
			if(lv == level)
				return;
			lv--;
			readdir();
			goto on;
		}
		a = e[11];
		if(*e == 0xE5 || (a & 0x3F) == 0x0F)
			goto on;
		for(i = 0; i < 12; i++)
			lv->name[i] = e[i];
		if(e[0] == '.' && lv != level && (e[1] == ' ' || (e[1] == '.' && e[2] == ' ')))
			goto on;	/* dots has seen it */
		if(a & 8) {
			if(xlook)
				goto on;
			if(lv != level)
				kill(e, VRT);
			else if(label & 1)
				kill(e, VDUP);
			label |= 1;
			goto on;
		}
		x = chain(e);
		if(!xlook)
			add(a & 0x10 ? &dirs : a & 4 ? &sys : a & 2 ? &hid : &user);
		if(a & 0x10) {
			if(x && length == 0)
				goto on;	/* walked where it was first */
			first = (ulong)(*(uint *)(e + 20) & 0xFFF) << 16 | *(uint *)(e + 26);
			for(p = level; p <= lv; p++)
				if(p->first == first)
					goto on;
			if(valid(first)) {
				ulong parent = lv->first;

				rd(sector(first), BUFFER, 1);
				if(xlook || dots(parent)) {
					if(lv != level + DEPTH - 1) {
						lv++;
						startdir(first, length);
						continue;
					}
					readdir();
					goto on;
				}
				readdir();
			}
			if(xlook)
				goto on;
			e[11] = 0x20;	/* not a directory */
			writedir();
			error(CVD);
		}
		if(!x && !xlook)
			checksize(e);
on:
		if(!step())
			goto up;
	}
}

static void
window(ulong low, ulong count)
{
	wlow = low;
	wcount = last + 1 - low;
	if(wcount > count)
		wcount = count;
	c32map = map;
	c32len = (uint)(wcount >> 3) + 2;
	c32fill();
	label = 0;
	length = 0;
	/* the root is a directory too */
	for(low = root; valid(low) && !mark(map, low); low = next(low))
		if(++length > last)
			break;
	add(&dirs);
	walk();
}

/* one percent more every pstep sectors of the FAT */
static ulong pstep, pnext;

static void
percent(ulong s)
{
	if(pnext == 0)
		pstep = fatsize / 100 + 1;
	else if(s < pnext)
		return;
	else if(PROG_PCT < 99)
		PROG_PCT++;
	pnext += pstep;
	c32show();
}

/* there is a lost cluster in this part of the FAT */
static void
hit(ulong c)
{
	uint g = (uint)(c >> gshift);

	group32[g >> 3] |= 1 << ((byte)g & 7);
}

/* c, or the start of the next part with lost clusters */
static ulong
skip(ulong c)
{
	uint g = (uint)(c >> gshift), end = (uint)(last >> gshift);

	if(c > last || group32[g >> 3] >> ((byte)g & 7) & 1)
		return c;
	do {
		g++;
		if(((byte)g & 7) == 0)
			while(g <= end && group32[g >> 3] == 0)
				g += 8;
	} while(g <= end && !(group32[g >> 3] >> ((byte)g & 7) & 1));
	return (ulong)g << gshift;
}

/* The part of the FAT of the window: what is not in map, and the copies */
static void
scan(void)
{
	ulong s, t, c = wlow, v, end = wlow + wcount;
	uint zeros = 0;
	byte i, n, k, empty[CHUNK];
	ulong *p;

	s = c >> 7;
	while(c < end) {
		percent(s);
		n = CHUNK;
		v = (end - c + 127) >> 7;
		if(v < n)
			n = (byte)v;
		rd(fatstart + s, chunk, n);
		for(i = 0; i < n; i++) {
			c32buf = chunk + ((uint)i << 9);
			c32empty();
			empty[i] = c32n;
		}
		t = fatstart + s;
		for(k = 1; k < nfats; k++) {
			t += fatsize;
			rd(t, copy2, n);
			for(i = 0; i < n; i++) {
				c32buf = copy2 + ((uint)i << 9);
				c32n = 0;
				if(empty[i])
					c32empty();
				else {
					c32buf2 = chunk + ((uint)i << 9);
					c32same();
				}
				if(!c32n) {
					copies = 1;
					wr(t + i, chunk + ((uint)i << 9));
				}
			}
		}
		for(i = 0; i < n; i++) {
			if(empty[i]) {
				k = 128;
				if(end - c < k)
					k = (byte)(end - c);
				zeros += k;
				c += k;
				continue;
			}
			k = 0;
			if(c == 0) {
				k = 2;
				c = 2;
			}
			p = (ulong *)(chunk + ((uint)i << 9)) + k;
			while(k < 128) {
				c32buf = (byte *)p;
				c32n = 128 - k;
				if(end - c < c32n)
					c32n = (byte)(end - c);
				if(c32n == 0)
					break;
				c32zero();
				k += c32n;
				p += c32n;
				c += c32n;
				zeros += c32n;
				if(k == 128 || c >= end)
					break;
				at(c);		/* and those in use */
				c32n = 128 - k;
				if(end - c < c32n)
					c32n = (byte)(end - c);
				c32used();
				if(c32n) {
					k += c32n;
					p += c32n;
					c += c32n;
					continue;
				}
				v = *p++ & EOC;
				if(v == 0)
					zeros++;
				else {
					if(v == 0x0FFFFFF7UL)
						bad++;
					else if(v >= 0x0FFFFFF0UL && v < 0x0FFFFFF7UL)
						reserved++;
					else {
						if(lost++ == 0) {
							lostlow = c;
							hit(c);
						} else if((uint)(c >> 7) != (uint)(losthigh >> 7))
							hit(c);
						losthigh = c;
					}
				}
				k++;
				c++;
			}
		}
		avail += zeros;
		zeros = 0;
		s += n;
	}
}

/* is it a lost cluster? */
static byte
islost(ulong c)
{
	ulong v;

	if(!isclear(map, c))
		return 0;
	v = next(c);
	return v != 0 && (v < 0x0FFFFFF0UL || v > 0x0FFFFFF7UL);
}

/* the first lost cluster of the window from c on, or the end of it */
static ulong
findlost(ulong c)
{
	ulong end = wlow + wcount;
	byte n;

	for(;;) {
		c = skip(c);
		if(c >= end)
			return end;
		n = 128 - ((byte)c & 127);
		if(end - c < n)
			n = (byte)(end - c);
		c32buf = (byte *)entry(c);
		c32n = n;
		c32zero();
		if(c32n == 0) {
			at(c);
			c32n = n;
			c32used();
			if(c32n == 0) {
				if(islost(c))
					return c;
				c32n = 1;
			}
		}
		c += c32n;
	}
}

static byte file[12];		/* FILE0000CHK, and its attributes */

/* The lost chain from c as a file of the root.  0: there is no room */
static byte
newfile(ulong c, ulong n)
{
	byte *e, i, at;
	ulong t;

	lv = level;
	startdir(root, last);
	for(;;) {			/* the last number in use */
		e = BUFFER + lv->off;
		if(*e == 0)
			break;
		for(at = 0; at < 11 && (e[at] == file[at] || (at > 3 && at < 8)); at++)
			;
		if(at == 11)
			for(i = 4; i < 8; i++)
				if(e[i] != file[i]) {
					if(e[i] > file[i])
						for(i = 4; i < 8; i++)
							file[i] = e[i];
					break;
				}
		if(!step())
			break;
	}
	for(i = 7; ++file[i] > '9'; i--)
		file[i] = '0';
	startdir(root, last);
	for(;;) {
		e = BUFFER + lv->off;
		if(*e == 0 || *e == 0xE5)
			break;
		if(!step())
			return 0;
	}
	for(i = 0; i < 32; i++)
		e[i] = i < 11 ? file[i] : 0;
	e[11] = 0x20;
	c32time();
	*(ulong *)(e + 22) = c32num;
	*(uint *)(e + 20) = (uint)(c >> 16);
	*(uint *)(e + 26) = (uint)c;
	t = n << shift;
	*(ulong *)(e + 28) = t & 0xFF800000UL ? 0xFFFFFFFFUL : t << 9;
	writedir();
	c32clear();
	chr('\\');
	name(file);
	qmsg(RFNM);
	kbytes(n, 0);
	crlf();
	return 1;
}

static byte dirfull;

/* The lost chain from c: its clusters go into map, and its end is made one */
static void
lostchain(ulong c, byte save)
{
	ulong f = c, n = 0, v;

	for(;;) {
		mark(map, c);
		n++;
		v = next(c);
		if(!islost(v))
			break;
		c = v;
	}
	chains++;
	if(!save)
		return;
	if(v < 0x0FFFFFF8UL && FIX)
		setnext(c, EOC);
	if(dirfull)
		return;
	flush();
	if(!newfile(f, n)) {
		dirfull = 1;
		msg(DRF1);
		msg(DRF2 + 1);
		return;
	}
	savedfiles++;
	saved += n;
	lost -= n;
}

/* The lost clusters of the window: how many chains they are, or each one to
 * a file.  First those that no other one leads to, and then loops. */
static void
chainwork(byte save)
{
	ulong c, end = wlow + wcount;

	c32map = ref;
	c32len = (uint)(wcount >> 3) + 2;
	c32fill();
	for(c = findlost(wlow); c < end; c = findlost(c + 1))
		mark(ref, next(c));
	for(c = findlost(wlow); c < end; c = findlost(c + 1))
		if(isclear(ref, c))
			lostchain(c, save);
	for(c = findlost(wlow); c < end; c = findlost(c + 1))
		lostchain(c, save);
}

/* All of them, with two maps: a chain that goes from a window to another
 * counts as two. */
static void
allchains(byte save)
{
	ulong c;

	chains = 0;
	ref = map + (uint)(mapsize >> 4) + 2;
	for(c = lostlow; c <= losthigh; c = skip(c + wcount)) {
		window(c, mapsize >> 1);
		chainwork(save);
	}
}

static void
recover(void)
{
	ulong c, n;

	c32err();
	crlf();
	quiet = 1;
	allchains(0);
	number(lost, 0);
	msg(lost == 1 ? LST1 : LST1 + 1);
	number(chains, 0);
	msg(chains == 1 ? LST2 : LST2 + 1);
	do {
		msg(chains == 1 ? CONV : CONV + 1);
		c32yn();
	} while(c32n > 1);
	if(c32n) {
		crlf();
		allchains(1);
		return;
	}
	c32collect();
	for(c = lostlow; c <= losthigh; c = skip(c + wcount)) {
		window(c, mapsize);
		for(n = findlost(c); n < c + wcount; n = findlost(n + 1))
			setnext(n, 0);
	}
	freed = lost;
	if(FIX)
		avail += lost;
	lost = 0;
}

/* the FSInfo, once everything else is right */
static void
info(void)
{
	byte ok;

	if(fsinfo == 0 || fsinfo == 0xFFFF)
		return;
	rd(fsinfo, BUFFER, 1);
	ok = get4(BUFFER) == 0x41615252UL && get4(BUFFER + 484) == 0x61417272UL &&
	     *(uint *)(BUFFER + 510) == 0xAA55;
	if(ok && get4(BUFFER + 488) == avail)
		return;
	if(!ok || get4(BUFFER + 488) != 0xFFFFFFFFUL) {	/* (not known is right) */
		c32err();
		c32clear();
		crlf();
		qmsg(FREE);
	}
	*(ulong *)BUFFER = 0x41615252UL;
	*(ulong *)(BUFFER + 484) = 0x61417272UL;
	*(ulong *)(BUFFER + 488) = avail;
	if(!ok)
		*(ulong *)(BUFFER + 492) = 0xFFFFFFFFUL;
	*(uint *)(BUFFER + 510) = 0xAA55;
	wr(fsinfo, BUFFER);
}

/* "nK in n files": the message m, and for the files k, or the next one */
static void
line(ulong n, byte m, ulong files, byte k)
{
	if(n == 0 && files == 0 && m != AVL)
		return;
	kbytes(n, 8);
	if(k == 0 || m == IN)
		msg(m);
	else
		qmsg(m);
	if(k) {
		number(files, 0);
		msg(files == 1 ? k : k + 1);
	}
}

void
chkdsk32(void)
{
	ulong c;
	byte i;

	rd(0, BUFFER, 1);
	spc = BUFFER[13];
	for(shift = 0; !(spc >> shift & 1); shift++)
		;
	fatstart = *(uint *)(BUFFER + 14);
	nfats = BUFFER[16];
	fatsize = get4(BUFFER + 36);
	root = get4(BUFFER + 44);
	fsinfo = *(uint *)(BUFFER + 48);
	data = fatstart;
	for(i = 0; i < nfats; i++)
		data += fatsize;
	last = ((get4(BUFFER + 32) - data) >> shift) + 1;
	if(BUFFER[40] & 0x80) {		/* only one FAT is in use */
		for(i = BUFFER[40] & 15; i; i--)
			fatstart += fatsize;
		nfats = 1;
	}
	for(i = 0; i < 11; i++)
		file[i] = "FILE0000CHK"[i];
	for(gshift = 7; last >> gshift >= 2048; gshift++)
		;
	/* The FAT is read at the top of the memory, and not across C000h: what
	 * goes to page 1, where the driver is, or to two pages goes through
	 * another buffer, sector by sector. */
	copy2 = (byte *)0xC000;
	if(TPA_TOP < 0xC000 + CHUNK * 512)
		copy2 -= CHUNK * 512;
	chunk = copy2 - CHUNK * 512;
	fat = chunk - AHEAD * 512;
	map = __end;
	mapsize = (ulong)((uint)(fat - map - 4) & 0xFFF0) << 3;

	PROG_PCT = 0;
	for(c = 0; c <= last; c += wcount) {
		window(c, mapsize);
		flush();
		scan();
		quiet = 1;
	}
	c32clear();
	if(copies) {
		c32err();
		crlf();
		qmsg(COPIES);
	}
	if(lost)
		recover();
	c32collect();
	flush();
	if(xlinks) {
		group = 0;
		xlook = 1;
		walk();
		if(xmany)
			msg(QXL);
	}
	info();
	c32clear();
	crlf();
	line(last - 1, TOT, 0, 0);
	line(bad, BAD, 0, 0);
	line(reserved, RES, 0, 0);
	if(freed) {
		kbytes(freed, 8);
		qmsg(FRED);
	}
	if(savedfiles) {
		kbytes(saved, 8);
		qmsg(IN);
		number(savedfiles, 0);
		msg(savedfiles == 1 ? RCV : RCV + 1);
	}
	if(lost) {
		kbytes(lost, 8);
		qmsg(LST);
	}
	line(user.clusters, IN, user.files, USER);
	line(sys.clusters, IN, sys.files, SYS);
	line(hid.clusters, IN, hid.files, HID);
	line(dirs.clusters, IN, dirs.files, DIRS);
	line(avail, AVL, 0, 0);
	crlf();
}
