/* mkdsk: an MSX floppy disk image (FAT12, 9 sectors per track; 720 KB
 * double sided or 360 KB single sided) holding the given files, a FAT16
 * disk of 32 MB without partitions, or a disk with a partition table and a
 * FAT16 or FAT32 partition.
 *
 *   mkdsk -o out.dsk [-size 360|720|32768 | -disk MB | -part MB |
 *         [-clus N] -part32 MB] [-boot file] [-mbr file] [-label NAME]
 *         [-d DIR] [-lfn NAME] [-n NAME] [-hole NAME MB] [-at N] file...
 *
 * -disk MB     a FAT16 disk of MB megabytes (33 to 2047) without partitions.
 *              A Nextor ROM starts it through the file NEXTOR.SYS.  It has
 *              32767 clusters at most, so CHKDSK has memory for them.
 * -part MB     a disk of MB megabytes with an MBR and one active FAT16
 *              partition from sector 1 to its end (at most 4 GB), as
 *              FDISK makes it: 512 root entries and the smallest cluster
 *              that keeps 65524 clusters at most.  The blocks after the
 *              files are not written (a sparse file).
 * -part32 MB   the same with a FAT32 partition: 32 reserved sectors, the
 *              FSInfo in sector 1 and the copy of the boot sector in 6,
 *              the root in cluster 2, and the cluster size of a PC.
 *              Its -boot is the one of FAT32 (boot/boot32.c).
 * -clus N      before -part32: N sectors per cluster, a power of 2.
 * -badinfo     with -part32, the FSInfo has a free cluster count and a next
 *              cluster that can not be true.
 * -fat1        with -part32, the mirroring of the FAT is off and the second
 *              one is active; the first one is left empty.
 * -boot file   the boot sector (512 bytes or less); the disk parameters
 *              are written over its offsets 0Bh to 1Dh (to 3Dh in a
 *              partition, 59h in FAT32). Without it the disk has no boot code.
 * -mbr file    with -part, the code of the MBR (440 bytes or less), which
 *              the boot firmware runs; without it the MBR has none.
 * -label NAME  the volume name.
 * -d DIR       the files that follow go into the directory DIR of the
 *              root, created when it is not there; -d / goes back to
 *              the root.
 * -lfn NAME    the next file has NAME as its VFAT long name too, as a PC
 *              writes it (for the tests).
 * -n NAME      the next file is stored as NAME.
 * -hole NAME MB  a file of MB megabytes, whose blocks are not written: they
 *              are zero, but for its position in the file at the start of
 *              every 16 MB (4 bytes, the low one first).
 * -at N        with -part32, the next file or directory takes its
 *              clusters from N on, to test the high ones.
 *
 * Each file is stored under its name in 8.3 form, in upper case. The
 * image depends only on the arguments: every entry has the same date. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	SecSize = 512,
	Fats = 2,
	EntSize = 32,
	MaxDirs = 32,

	AttrLabel = 0x08,
	AttrDir = 0x10,
	AttrArchive = 0x20,
	AttrLongName = 0x0F,

	Date = (1 << 5) | 1,		/* 1980-01-01 */
};

typedef struct Dir Dir;
struct Dir {
	char name[11];
	unsigned first;			/* first cluster; 0 is the root */
	unsigned last;			/* last cluster of the chain */
	int entries;
};

/* the geometry: 720 KB (default) or 360 KB */
static unsigned long Sectors = 1440;
static unsigned ResSectors = 1;
static unsigned FatSectors = 3, Sides = 2, Media = 0xF9;
static unsigned SecPerClus = 2, RootEntries = 112, Fat16, Fat32;
static unsigned long ClusUsed;		/* clusters in use */
static unsigned long Start;		/* sector of the filesystem in the image */
static unsigned long DiskSectors;	/* of the whole image, with -part */
static int badinfo, fat1;		/* -badinfo, -fat1 */
static int bigdisk;			/* -disk */
static unsigned char **clus;		/* the data clusters written so far */
#define RootSector	(ResSectors + (unsigned long)Fats * FatSectors)
#define RootSectors	((RootEntries * 32 + SecSize - 1) / SecSize)
#define DataSector	(RootSector + RootSectors)
#define Clusters	((Sectors - DataSector) / SecPerClus)
#define ClusSize	(SecSize * SecPerClus)
#define EntPerClus	(ClusSize / EntSize)
#define EndOfChain	(Fat32 ? 0x0FFFFFFFU : Fat16 ? 0xFFFFU : 0xFFFU)

static unsigned char *disk;		/* up to the first data sector */
static unsigned next = 2;		/* first free cluster */
static Dir dirs[MaxDirs];		/* dirs[0] is the root */
static int ndirs = 1;

static const char usage[] =
	"usage: mkdsk -o out.dsk [-size 360|720|32768 | -disk MB | -part MB | [-clus N] -part32 MB] [-boot file] [-mbr file] [-label NAME] [-d DIR] [-lfn NAME] [-n NAME] [-hole NAME MB] [-at N] file...";

static void
die(const char *fmt, const char *arg)
{
	fprintf(stderr, "mkdsk: ");
	fprintf(stderr, fmt, arg);
	fprintf(stderr, "\n");
	exit(1);
}

static unsigned char *
readfile(const char *path, long *len)
{
	FILE *f;
	unsigned char *buf;
	long n;

	f = fopen(path, "rb");
	if(f == NULL)
		die("cannot open '%s'", path);
	if(fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
		die("cannot read '%s'", path);
	buf = malloc(n ? (size_t)n : 1);
	if(buf == NULL)
		die("out of memory for '%s'", path);
	if(n && fread(buf, 1, (size_t)n, f) != (size_t)n)
		die("cannot read '%s'", path);
	fclose(f);
	*len = n;
	return buf;
}

static void
put16(unsigned char *p, unsigned v)
{
	p[0] = v & 0xFF;
	p[1] = (v >> 8) & 0xFF;
}

static void
put32(unsigned char *p, unsigned long v)
{
	put16(p, v & 0xFFFF);
	put16(p + 2, (v >> 16) & 0xFFFF);
}

/* The FAT16 geometry of a partition of n sectors */
static void
fat16geometry(unsigned long n)
{
	unsigned long clus;

	Sectors = n;
	RootEntries = 512;
	Media = 0xF0;
	Sides = 0;
	Fat16 = 1;
	for(SecPerClus = 1; SecPerClus <= 128; SecPerClus *= 2) {
		for(FatSectors = 1; ; FatSectors++) {
			clus = (n - ResSectors - Fats * FatSectors - RootSectors) / SecPerClus;
			if((clus + 2) * 2 <= (unsigned long)FatSectors * SecSize)
				break;
		}
		if(clus <= (bigdisk ? 32767 : 65524))
			return;
	}
	die("-part: %s", "more than 4 GB");
}

/* The FAT32 geometry of a partition of n sectors, with the cluster size
 * that a PC gives it, or with clusters of `spc` sectors */
static void
fat32geometry(unsigned long n, unsigned spc)
{
	unsigned long c;

	if(spc == 0)
		spc = n <= 532480UL ? 1 : n <= 16777216UL ? 8 : n <= 33554432UL ? 16 : n <= 67108864UL ? 32 : 64;
	Sectors = n;
	ResSectors = 32;
	RootEntries = 0;
	Media = 0xF8;
	Sides = 0;
	Fat16 = 0;
	Fat32 = 1;
	SecPerClus = spc;
	/* the FATs hold an entry for each cluster that is left */
	c = (n - ResSectors) / SecPerClus + 2;
	FatSectors = (unsigned)((c * 4 + SecSize - 1) / SecSize);
	while(FatSectors > 1) {
		c = (n - ResSectors - Fats * (FatSectors - 1UL)) / SecPerClus;
		if((c + 2) * 4 > (FatSectors - 1UL) * SecSize)
			break;
		FatSectors--;
	}
	if(Clusters < 65525)
		die("-part32: %s", "less than 65525 clusters is not FAT32");
	if(Clusters > 0x0FFFFFF5UL)
		die("-part32: %s", "too many clusters");
}

/* The FSInfo sector: how many clusters are free, and the next one */
static void
fsinfo(unsigned char *b)
{
	put32(b, 0x41615252UL);
	put32(b + 484, 0x61417272UL);
	put32(b + 488, badinfo ? 0x12345678UL : Clusters - ClusUsed);
	put32(b + 492, badinfo ? 0x12345678UL : next);
	put16(b + 510, 0xAA55);
}

/* The disk parameters of this geometry, in the boot sector */
static void
setbpb(unsigned char *b)
{
	put16(b + 0x0B, SecSize);
	b[0x0D] = SecPerClus;
	put16(b + 0x0E, ResSectors);
	b[0x10] = Fats;
	put16(b + 0x11, RootEntries);
	put16(b + 0x13, Sectors < 65536 ? Sectors : 0);
	b[0x15] = Media;
	put16(b + 0x16, Fat32 ? 0 : FatSectors);
	put16(b + 0x18, 9);		/* sectors per track */
	put16(b + 0x1A, Sides);
	put16(b + 0x1C, 0);		/* hidden sectors */
	/* The MSX floppy BPB ends at 1Dh and its boot code starts at 1Eh.
	 * Only the FAT16 image uses the four-byte fields that follow. */
	if(Sectors >= 65536) {
		put16(b + 0x1E, 0);
		put16(b + 0x20, Sectors & 0xFFFF);
		put16(b + 0x22, Sectors >> 16);
	}
	if(Start) {
		/* a partition, as FDISK makes it: the sectors per track and
		 * heads are 0 (no CHS), and the DOS 2.20 fields follow */
		put16(b + 0x18, 0);
		put32(b + 0x1C, 0);
		put32(b + 0x20, Sectors);
	}
	if(Start || bigdisk) {
		b[0x24] = 0x80;
		b[0x26] = 0x29;
		memcpy(b + 0x2B, "NO NAME    ", 11);
		memcpy(b + 0x36, "FAT16   ", 8);
	}
	if(Fat32) {
		memset(b + 0x1E, 0, 0x5A - 0x1E);
		put32(b + 0x20, Sectors);
		put32(b + 0x24, FatSectors);
		put32(b + 0x2C, dirs[0].first);
		put16(b + 0x28, fat1 ? 0x81 : 0);	/* the active FAT */
		put16(b + 0x30, 1);		/* FSInfo */
		put16(b + 0x32, 6);		/* copy of the boot sector */
		b[0x40] = 0x80;
		b[0x42] = 0x29;
		put32(b + 0x43, 0x4D534446UL);	/* serial number */
		memcpy(b + 0x47, "NO NAME    ", 11);
		memcpy(b + 0x52, "FAT32   ", 8);
	}
}

static void
setfat(unsigned cluster, unsigned value)
{
	int f;

	for(f = fat1; f < Fats; f++) {
		unsigned char *fat = disk + (ResSectors + (unsigned long)f * FatSectors) * SecSize;
		unsigned char *p;

		if(Fat32) {
			put32(fat + cluster * 4UL, value);
			continue;
		}
		if(Fat16) {
			p = fat + cluster * 2;
			put16(p, value);
			continue;
		}
		p = fat + cluster * 3 / 2;

		if(cluster & 1) {
			p[0] = (unsigned char)((p[0] & 0x0F) | ((value << 4) & 0xF0));
			p[1] = (unsigned char)(value >> 4);
		}else{
			p[0] = (unsigned char)value;
			p[1] = (unsigned char)((p[1] & 0xF0) | ((value >> 8) & 0x0F));
		}
	}
}

static unsigned
getfat(unsigned c)
{
	unsigned char *fat = disk + ResSectors * SecSize;
	unsigned char *p;

	if(Fat32) {
		p = fat + c * 4UL;
		return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)(p[3] & 0x0F) << 24;
	}
	if(Fat16)
		return fat[c * 2] | (unsigned)fat[c * 2 + 1] << 8;
	p = fat + c * 3 / 2;
	return c & 1 ? (p[0] >> 4) | (p[1] << 4) : p[0] | ((p[1] & 0x0F) << 8);
}

static unsigned char *
cluster(unsigned c)
{
	if(clus[c] == NULL) {
		clus[c] = calloc(1, ClusSize);
		if(clus[c] == NULL)
			die("out of memory (%s)", "image");
	}
	return clus[c];
}

/* A free cluster, marked as the end of its chain */
static unsigned
alloc(const char *what)
{
	unsigned c = next++;

	if(c >= (unsigned long)Clusters + 2)
		die("disk full ('%s')", what);
	if(getfat(c) != 0)
		die("-at: clusters already in use ('%s')", what);
	setfat(c, EndOfChain);
	ClusUsed++;
	return c;
}

/* "dir/name.ext" -> "NAME    EXT" */
static void
dosname(const char *path, char out[11])
{
	const char *base = strrchr(path, '/');
	int i, j;

	base = base ? base + 1 : path;
	memset(out, ' ', 11);
	for(i = 0, j = 0; base[j] && base[j] != '.' && i < 8; j++)
		out[i++] = (char)toupper((unsigned char)base[j]);
	while(base[j] && base[j] != '.')
		j++;
	if(base[j] == '.')
		for(j++, i = 8; base[j] && i < 11; j++)
			out[i++] = (char)toupper((unsigned char)base[j]);
}

static void
setentry(unsigned char *ent, const char name[11], int attr, unsigned first, long size)
{
	memcpy(ent, name, 11);
	ent[11] = (unsigned char)attr;
	put16(ent + 22, 0);		/* time */
	put16(ent + 24, Date);
	put16(ent + 26, first & 0xFFFF);
	if(Fat32)
		put16(ent + 20, first >> 16);
	put16(ent + 28, (unsigned)(size & 0xFFFF));
	put16(ent + 30, (unsigned)((size >> 16) & 0xFFFF));
}

/* The next free entry of a directory; a directory other than the root
 * grows by one cluster when it is full */
static unsigned char *
newentry(Dir *d, const char *what)
{
	int n = d->entries++;

	if(d->first == 0) {
		if(n >= RootEntries)
			die("root directory full ('%s')", what);
		return disk + RootSector * SecSize + n * EntSize;
	}
	if(n && n % EntPerClus == 0) {
		unsigned c = alloc(what);

		setfat(d->last, c);
		d->last = c;
	}
	return cluster(d->last) + n % EntPerClus * EntSize;
}

static int
samename(Dir *d, const char name[11])
{
	int i;

	for(i = 0; i < d->entries; i++) {
		unsigned char *ent;

		if(d->first == 0)
			ent = disk + RootSector * SecSize + i * EntSize;
		else{
			unsigned c = d->first;
			int k;

			for(k = i / (int)EntPerClus; k > 0; k--)
				c = getfat(c);
			ent = cluster(c) + i % EntPerClus * EntSize;
		}
		if(memcmp(ent, name, 11) == 0)
			return 1;
	}
	return 0;
}

/* The directory `name` of the root, created when it is not there */
static Dir *
subdir(const char *name)
{
	char dn[11];
	Dir *d;
	int i;
	static const char dot[11] = ".          ", dotdot[11] = "..         ";

	dosname(name, dn);
	if(dn[0] == ' ')
		die("-d '%s': not a directory name", name);
	for(i = 1; i < ndirs; i++)
		if(memcmp(dirs[i].name, dn, 11) == 0)
			return &dirs[i];
	if(ndirs >= MaxDirs)
		die("too many directories ('%s')", name);
	if(samename(&dirs[0], dn))
		die("'%s' is already a file", name);
	d = &dirs[ndirs++];
	memcpy(d->name, dn, 11);
	d->first = d->last = alloc(name);
	d->entries = 0;
	setentry(newentry(&dirs[0], name), dn, AttrDir, d->first, 0);
	setentry(newentry(d, name), dot, AttrDir, d->first, 0);
	setentry(newentry(d, name), dotdot, AttrDir, 0, 0);
	return d;
}

/* The entries of a VFAT long name, before the entry of the file fn */
static void
longname(Dir *d, const char *name, const char fn[11])
{
	static const unsigned char pos[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
	int len = (int)strlen(name), n = (len + 12) / 13, i, k;
	unsigned char sum = 0;

	for(i = 0; i < 11; i++)
		sum = (unsigned char)(((sum & 1) << 7) + (sum >> 1) + (unsigned char)fn[i]);
	for(i = n; i > 0; i--) {
		unsigned char *ent = newentry(d, name);

		memset(ent, 0, EntSize);
		ent[0] = (unsigned char)(i == n ? i | 0x40 : i);
		ent[11] = AttrLongName;
		ent[13] = sum;
		for(k = 0; k < 13; k++) {
			int c = (i - 1) * 13 + k;

			put16(ent + pos[k], c < len ? (unsigned char)name[c] : c == len ? 0 : 0xFFFF);
		}
	}
}

static void
addfile(Dir *d, const char *path, const char *name, const char *lfn)
{
	char fn[11];
	long n, done;
	unsigned char *data;
	unsigned first = 0, prev = 0;

	dosname(name ? name : path, fn);
	if(fn[0] == ' ')
		die("'%s': not a file name", name ? name : path);
	if(samename(d, fn))
		die("'%s': name already on the disk", name ? name : path);
	data = readfile(path, &n);
	for(done = 0; done < n; done += ClusSize) {
		long k = n - done < ClusSize ? n - done : ClusSize;
		unsigned c = alloc(path);

		if(prev)
			setfat(prev, c);
		else
			first = c;
		prev = c;
		memcpy(cluster(c), data + done, (size_t)k);
	}
	free(data);
	if(lfn != NULL)
		longname(d, lfn, fn);
	setentry(newentry(d, path), fn, AttrArchive, first, n);
}

static void
addhole(Dir *d, const char *name, long mb)
{
	char fn[11];
	unsigned long n, size = (unsigned long)mb << 20;
	unsigned first = 0, prev = 0;

	dosname(name, fn);
	if(mb < 1 || mb > 4095)
		die("-hole '%s': from 1 to 4095 megabytes", name);
	for(n = 0; n < size; n += ClusSize) {
		unsigned c = alloc(name);

		if(prev)
			setfat(prev, c);
		else
			first = c;
		prev = c;
		if(n != 0 && (n & 0xFFFFFF) == 0)
			cluster(c)[3] = (unsigned char)(n >> 24);
	}
	setentry(newentry(d, name), fn, AttrArchive, first, (long)size);
}

int
main(int argc, char **argv)
{
	const char *out = NULL, *boot = NULL, *mbrcode = NULL, *label = NULL, *name = NULL, *lfn = NULL;
	Dir *cur = &dirs[0];
	FILE *f;
	unsigned spc = 0;
	unsigned long k;
	int i;

	/* the options of the image come before the first file */
	for(i = 1; i < argc; i++) {
		if(!strcmp(argv[i], "-o") && i + 1 < argc)
			out = argv[++i];
		else if(!strcmp(argv[i], "-boot") && i + 1 < argc)
			boot = argv[++i];
		else if(!strcmp(argv[i], "-mbr") && i + 1 < argc)
			mbrcode = argv[++i];
		else if(!strcmp(argv[i], "-label") && i + 1 < argc)
			label = argv[++i];
		else if(!strcmp(argv[i], "-size") && i + 1 < argc) {
			i++;
			if(!strcmp(argv[i], "360") || !strcmp(argv[i], "360K")) {
				Sectors = 720;
				FatSectors = 2;
				Sides = 1;
				Media = 0xF8;
			}else if(!strcmp(argv[i], "32768") || !strcmp(argv[i], "32768K") ||
			         !strcmp(argv[i], "32M")) {
				Sectors = 65536;
				FatSectors = 64;
				SecPerClus = 4;
				RootEntries = 512;
				Sides = 16;
				Media = 0xF8;
				Fat16 = 1;
			}else if(strcmp(argv[i], "720") && strcmp(argv[i], "720K"))
				die("-size '%s': 360, 720 or 32768", argv[i]);
		}else if(!strcmp(argv[i], "-disk") && i + 1 < argc) {
			long mb = atol(argv[++i]);

			if(mb < 33 || mb > 2047)
				die("-disk '%s': from 33 to 2047 megabytes", argv[i]);
			bigdisk = 1;
			fat16geometry((unsigned long)mb * 2048);
			Sides = 16;
		}else if(!strcmp(argv[i], "-part") && i + 1 < argc) {
			long mb = atol(argv[++i]);

			if(mb < 1 || mb > 1048576)
				die("-part '%s': the size in megabytes", argv[i]);
			DiskSectors = (unsigned long)mb * 2048;
			Start = 1;
			/* at most 65524 clusters of 64 KB: 8387617 sectors */
			fat16geometry(DiskSectors - Start > 8387617UL ? 8387617UL : DiskSectors - Start);
		}else if(!strcmp(argv[i], "-clus") && i + 1 < argc) {
			spc = (unsigned)atoi(argv[++i]);
			if(spc < 1 || spc > 128 || (spc & (spc - 1)))
				die("-clus '%s': a power of 2 up to 128", argv[i]);
		}else if(!strcmp(argv[i], "-part32") && i + 1 < argc) {
			long mb = atol(argv[++i]);

			if(mb < 1 || mb > 2097151)
				die("-part32 '%s': the size in megabytes", argv[i]);
			DiskSectors = (unsigned long)mb * 2048;
			Start = 1;
			fat32geometry(DiskSectors - Start, spc);
		}else if(!strcmp(argv[i], "-badinfo"))
			badinfo = 1;
		else if(!strcmp(argv[i], "-fat1"))
			fat1 = 1;
		else
			break;
	}
	if(out == NULL)
		die("no output (%s)", usage);
	disk = calloc(DataSector, SecSize);
	clus = calloc(Clusters + 2, sizeof *clus);
	if(disk == NULL || clus == NULL)
		die("out of memory (%s)", "image");

	if(boot != NULL) {
		long n;
		unsigned char *b = readfile(boot, &n);

		if(n > SecSize)
			die("'%s': more than 512 bytes", boot);
		memcpy(disk, b, (size_t)n);
		free(b);
		if(Fat32 && disk[1] != 0x58)
			die("'%s': not the boot sector of FAT32", boot);
		if(Start && !Fat32)	/* the DOS 4 BPB of a partition: nothing else */
			memset(disk + 0x1E, 0, 0x3E - 0x1E);
	}else{
		disk[0] = 0xEB;
		disk[1] = 0xFE;
		disk[2] = 0x90;
		memcpy(disk + 3, "MSXDOS  ", 8);
		disk[Fat32 ? 0x5A : 0x1E] = 0xC9;	/* boot code: ret */
	}
	if(Start) {			/* a partition: a boot sector of a PC */
		disk[510] = 0x55;
		disk[511] = 0xAA;
	}
	setfat(0, (Fat32 ? 0x0FFFFF00U : 0xF00) | Media);
	setfat(1, EndOfChain);
	if(Fat32)
		dirs[0].first = dirs[0].last = alloc("root directory");
	setbpb(disk);

	if(label != NULL) {
		char ln[11];
		int k;

		memset(ln, ' ', 11);
		for(k = 0; k < 11 && label[k]; k++)
			ln[k] = (char)toupper((unsigned char)label[k]);
		setentry(newentry(&dirs[0], label), ln, AttrLabel, 0, 0);
		if(Fat32)		/* a PC keeps the two the same */
			memcpy(disk + 0x47, ln, 11);
	}

	for(; i < argc; i++) {
		if(!strcmp(argv[i], "-d") && i + 1 < argc) {
			i++;
			cur = strcmp(argv[i], "/") ? subdir(argv[i]) : &dirs[0];
		}else if(!strcmp(argv[i], "-n") && i + 1 < argc)
			name = argv[++i];
		else if(!strcmp(argv[i], "-lfn") && i + 1 < argc)
			lfn = argv[++i];
		else if(!strcmp(argv[i], "-hole") && i + 2 < argc) {
			addhole(cur, argv[i + 1], atol(argv[i + 2]));
			i += 2;
		}else if(!strcmp(argv[i], "-at") && i + 1 < argc) {
			next = (unsigned)strtoul(argv[++i], NULL, 0);
			if(!Fat32 || next < 2 || next >= Clusters + 2)
				die("-at '%s': not a cluster of a FAT32 partition", argv[i]);
		}
		else if(argv[i][0] == '-')
			die("unknown option '%s'", argv[i]);
		else{
			addfile(cur, argv[i], name, lfn);
			name = lfn = NULL;
		}
	}

	if(Fat32) {
		fsinfo(disk + SecSize);
		put16(disk + 2 * SecSize + 510, 0xAA55);
		memcpy(disk + 6 * SecSize, disk, 3 * SecSize);
	}

	f = fopen(out, "wb");
	if(f == NULL)
		die("cannot write '%s'", out);
	if(Start) {
		/* the MBR: one active partition with LBA, FAT16 (0Eh) or FAT32 */
		unsigned char mbr[SecSize], *e = mbr + 446;

		memset(mbr, 0, sizeof mbr);
		if(mbrcode != NULL) {
			long n;
			unsigned char *b = readfile(mbrcode, &n);

			if(n > 440)
				die("'%s': more than 440 bytes", mbrcode);
			memcpy(mbr, b, (size_t)n);
			free(b);
		}
		e[0] = 0x80;
		e[4] = Fat32 ? 0x0C : 0x0E;
		put32(e + 8, Start);
		put32(e + 12, Sectors);
		mbr[510] = 0x55;
		mbr[511] = 0xAA;
		if(fwrite(mbr, 1, SecSize, f) != SecSize)
			die("cannot write '%s'", out);
	}
	/* the system area and the clusters written, in an image extended to
	 * its size first (its last byte is in no cluster in memory, or is
	 * written again with it) */
	if(fwrite(disk, SecSize, DataSector, f) != DataSector)
		die("cannot write '%s'", out);
	if(fseek(f, (long)((DiskSectors ? DiskSectors : Sectors) * SecSize - 1), SEEK_SET) != 0 ||
	   fputc(0, f) == EOF)
		die("cannot write '%s'", out);
	for(k = 2; k < Clusters + 2; k++) {
		if(clus[k] == NULL)
			continue;
		if(fseek(f, (long)((Start + DataSector + (k - 2) * SecPerClus) * SecSize), SEEK_SET) != 0 ||
		   fwrite(clus[k], 1, ClusSize, f) != ClusSize)
			die("cannot write '%s'", out);
	}
	if(fclose(f) != 0)
		die("cannot write '%s'", out);
	return 0;
}
