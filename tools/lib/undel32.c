/* UNDEL on a FAT32 volume.  Every copy of a FAT32 FAT is up to date, so
 * the chain of a deleted file is lost: what is left is the directory
 * entry, with the first cluster and the size.  The file is taken as if it
 * had been in one piece, up to the first cluster that is in use now; if
 * that is before its end, the file is recovered shorter.  Of two files
 * that want the same cluster, the newest one gets it. */
#include "dos2on1.h"

struct item {
	ulong	sec;		/* of the directory entry */
	ulong	time;		/* 0: done */
	uint	off;
};

/* tools/undel.c */
extern ulong CUR_SEC;
extern byte SEARCH_PAT[], undel_name[], BUFFER[], __end[];
extern uint TPA_TOP;
extern ulong SRCH_DIR_32;		/* 0: the root */

byte *u32buf;			/* where rd32 reads and wr32 writes */
byte u32msg;
byte u32item[12];		/* a name, from +1 on */
void u32rd(void), u32wr(void);	/* the sector CUR_SEC, in u32buf */
void u32hdr(void), u32name(void), u32print(void), u32crlf(void), u32flush(void);

#define SZA	7		/* the numbers of the messages */
#define REN	8
#define INV	9
#define DIRM	10
#define FULLM	6

static byte *fat, dirty;	/* the buffer of a sector of the FAT */
static ulong fatsec, fatstart, fatsize, data, last, root;
static uint fsinfo;
static byte nfats, spc, shift;

static ulong
get4(const byte *p)
{
	return *(const ulong *)p;
}

static void
rd(ulong s, byte *b)
{
	CUR_SEC = s;
	u32buf = b;
	u32rd();
}

static void
wr(ulong s, byte *b)
{
	CUR_SEC = s;
	u32buf = b;
	u32wr();
}

static void
flush(void)
{
	ulong s = fatsec;
	byte i;

	if(dirty)
		for(i = 0; i < nfats; i++) {
			wr(s, fat);
			s += fatsize;
		}
	dirty = 0;
}

/* the entry of a cluster in the FAT */
static ulong *
entry(ulong c)
{
	ulong s = fatstart + (c >> 7);

	if(s != fatsec) {
		flush();
		rd(s, fat);
		fatsec = s;
	}
	return (ulong *)fat + ((byte)c & 127);
}

static ulong
next(ulong c)
{
	return *entry(c) & 0x0FFFFFFFUL;
}

static ulong
sector(ulong c)
{
	return data + ((c - 2) << shift);
}

/* The directory being read: a cluster, and a sector of it in BUFFER */
static ulong dclu, dsec;
static byte dleft;
static uint doff;

static void
dstart(void)
{
	dclu = SRCH_DIR_32 ? SRCH_DIR_32 : root;
	dsec = sector(dclu);
	dleft = spc;
	doff = 0;
	rd(dsec, BUFFER);
}

/* the next entry, 0: the end of the directory */
static byte *
dnext(void)
{
	byte *e;

	if(doff == 512) {
		doff = 0;
		dsec++;
		if(--dleft == 0) {
			dclu = next(dclu);
			if(dclu < 2 || dclu > last)
				return 0;
			dsec = sector(dclu);
			dleft = spc;
		}
		rd(dsec, BUFFER);
	}
	e = BUFFER + doff;
	doff += 32;
	return *e ? e : 0;
}

static byte
match(const byte *n, const byte *pat)
{
	byte i, c;

	for(i = 0; i < 11; i++) {
		c = n[i];
		if(i == 0 && c == 5)
			c = 0xE5;
		if(pat[i] != '?' && pat[i] != c)
			return 0;
	}
	return 1;
}

/* is there a file with this name? */
static byte
exists(const byte *n)
{
	byte *e;

	dstart();
	while((e = dnext()) != 0)
		if(*e != 0xE5 && !(e[11] & 8) && match(e, n))
			return 1;
	return 0;
}

static void
copy(byte *d, const byte *s, byte n)
{
	while(n--)
		*d++ = *s++;
}

static void
print(byte n)
{
	u32msg = n;
	u32print();
}

/* BUFFER has the first sector of a directory? (c: its cluster) */
static byte
isdir(ulong c)
{
	if(BUFFER[0] != '.' || BUFFER[1] != ' ' || BUFFER[32] != '.' || BUFFER[33] != '.')
		return 0;
	return *(uint *)(BUFFER + 26) == (uint)c && *(uint *)(BUFFER + 20) == (uint)(c >> 16);
}

static byte done;

/* recovers the file; the number of clusters */
static ulong
recover(struct item *it)
{
	static byte e[32];
	ulong c, n, size, k = 0;
	byte i, adj = 0, bad = 0;

	rd(it->sec, BUFFER);
	copy(e, BUFFER + it->off, 32);
	e[0] = e[12];
	e[12] = 0;
	c = (ulong)(*(uint *)(e + 20) & 0xFFF) << 16 | *(uint *)(e + 26);
	size = get4(e + 28);
	n = 0;
	if(e[11] & 0x10)
		n = 1;
	else if(size)
		n = ((size - 1) >> 9 >> shift) + 1;
	if(n) {
		if(c < 2)
			return 0;
		while(k < n && c + k <= last && next(c + k) == 0)
			k++;
		if(k == 0)
			return 0;	/* in use: nothing to recover */
		if(k < n) {
			size = k << shift << 9;
			*(ulong *)(e + 28) = size;
			adj = 1;
		}
		if(e[11] & 0x10) {
			rd(sector(c), BUFFER);
			bad = !isdir(c);
		}
	} else {
		*(uint *)(e + 20) = 0;
		*(uint *)(e + 26) = 0;
	}
	done = 1;
	u32hdr();
	copy(u32item + 1, e, 11);
	u32name();
	if(bad) {
		print(INV);
		u32crlf();
		return 0;
	}
	if(exists(e)) {
		do {
			for(i = 7; ++undel_name[i] > '9'; i--)
				undel_name[i] = '0';
		} while(exists(undel_name));
		copy(e, undel_name, 11);
		print(REN);
		copy(u32item + 1, e, 11);
		u32name();
	}
	if(adj)
		print(SZA);
	if(e[11] & 0x10)
		print(DIRM);
	u32crlf();
	for(n = 0; n < k; n++) {	/* the FAT, and then the entry */
		ulong *p = entry(c + n);

		*p = (*p & 0xF0000000UL) | (n + 1 == k ? 0x0FFFFFFFUL : c + n + 1);
		dirty = 1;
	}
	flush();
	rd(it->sec, BUFFER);
	copy(BUFFER + it->off, e, 32);
	wr(it->sec, BUFFER);
	return k;
}

/* the error code */
byte
undel32(void)
{
	struct item *list, *p, *end, *best;
	ulong used = 0;
	byte *e;

	u32flush();
	rd(0, BUFFER);
	spc = BUFFER[13];
	for(shift = 0; !(spc >> shift & 1); shift++)
		;
	fatstart = *(uint *)(BUFFER + 14);
	nfats = BUFFER[16];
	fatsize = get4(BUFFER + 36);
	root = get4(BUFFER + 44);
	fsinfo = *(uint *)(BUFFER + 48);
	data = fatstart;
	for(shift = 0; shift < nfats; shift++)
		data += fatsize;
	for(shift = 0; !(spc >> shift & 1); shift++)
		;
	last = ((get4(BUFFER + 32) - data) >> shift) + 1;
	if(BUFFER[40] & 0x80) {		/* only one FAT is in use */
		for(nfats = BUFFER[40] & 15; nfats; nfats--)
			fatstart += fatsize;
		nfats = 1;
	}
	fat = __end;
	list = (struct item *)(__end + 512);

	end = list;
	dstart();
	while((e = dnext()) != 0) {
		static byte n[11];

		if(*e != 0xE5 || (e[11] & 8) || (e[12] <= ' ' && e[12] != 5))
			continue;	/* (deleted by another system: no name) */
		copy(n, e, 11);
		n[0] = e[12];
		if(n[0] == '.' || !match(n, SEARCH_PAT))
			continue;
		if((uint)(end + 1) > TPA_TOP) {
			print(FULLM);
			break;
		}
		end->sec = dsec;
		end->off = (uint)(e - BUFFER);
		end->time = get4(e + 22) + 1;
		end++;
	}
	for(;;) {
		ulong k;

		best = 0;
		for(p = list; p != end; p++)
			if(p->time && (best == 0 || p->time >= best->time))
				best = p;
		if(best == 0)
			break;
		best->time = 0;
		k = recover(best);
		used += k;
	}
	if(used && fsinfo && fsinfo != 0xFFFF) {	/* the number of free clusters */
		rd(fsinfo, BUFFER);
		if(get4(BUFFER + 484) == 0x61417272UL && get4(BUFFER + 488) != 0xFFFFFFFFUL) {
			*(ulong *)(BUFFER + 488) -= used;
			wr(fsinfo, BUFFER);
		}
	}
	return done ? 0 : ENoFile;
}
