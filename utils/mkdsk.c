/* mkdsk: an MSX floppy disk image (FAT12, 9 sectors per track; 720 KB
 * double sided or 360 KB single sided) holding the given files, a FAT16
 * disk of 32 MB without partitions, or a disk with a partition table.
 *
 *   mkdsk -o out.dsk [-size 360|720|32768 | -part MB] [-boot file]
 *         [-mbr file] [-label NAME] [-d DIR] [-lfn NAME] [-n NAME]
 *         [-hole NAME MB] file...
 *
 * -part MB     a disk of MB megabytes with an MBR and one active FAT16
 *              partition from sector 1 to its end (at most 4 GB), as
 *              FDISK makes it: 512 root entries and the smallest cluster
 *              that keeps 65524 clusters at most.  The blocks after the
 *              files are not written (a sparse file).
 * -boot file   the boot sector (512 bytes or less); the disk parameters
 *              are written over its offsets 0Bh to 1Dh (to 3Dh in a
 *              partition). Without it the disk has no boot code.
 * -mbr file    with -part, the code of the MBR (440 bytes or less), which
 *              the boot firmware runs; without it the MBR has none.
 * -label NAME  the volume name.
 * -d DIR       the files that follow go into the directory DIR of the
 *              root, created when it is not there; -d / goes back to
 *              the root.
 * -lfn NAME    the next file has NAME as its VFAT long name too, as a PC
 *              writes it (for the tests).
 * -n NAME      the next file is stored as NAME.
 * -hole NAME MB  a file of MB megabytes, whose blocks are not written; the
 *              last one, as the files after it would write them.
 *
 * Each file is stored under its name in 8.3 form, in upper case. The
 * image depends only on the arguments: every entry has the same date. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	SecSize = 512,
	ResSectors = 1,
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
static unsigned FatSectors = 3, Sides = 2, Media = 0xF9;
static unsigned SecPerClus = 2, RootEntries = 112, Fat16;
static unsigned long Start;		/* sector of the filesystem in the image */
static unsigned long DiskSectors;	/* of the whole image, with -part */
static unsigned long Used;		/* sectors of the filesystem in memory */
#define RootSector	(ResSectors + Fats * FatSectors)
#define RootSectors	((RootEntries * 32 + SecSize - 1) / SecSize)
#define DataSector	(RootSector + RootSectors)
#define Clusters	((Sectors - DataSector) / SecPerClus)
#define ClusSize	(SecSize * SecPerClus)
#define EntPerClus	(ClusSize / EntSize)
#define EndOfChain	(Fat16 ? 0xFFFFU : 0xFFFU)

static unsigned char *disk;
static unsigned next = 2;		/* first free cluster */
static Dir dirs[MaxDirs];		/* dirs[0] is the root */
static int ndirs = 1;

static const char usage[] =
	"usage: mkdsk -o out.dsk [-size 360|720|32768 | -part MB] [-boot file] [-mbr file] [-label NAME] [-d DIR] [-lfn NAME] [-n NAME] [-hole NAME MB] file...";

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

/* The disk parameters of this geometry, in the boot sector */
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
		if(clus <= 65524)
			return;
	}
	die("-part: %s", "more than 4 GB");
}

/* The sectors of the filesystem up to sector n, in memory */
static void
need(unsigned long n)
{
	unsigned long m = Used ? Used : 1;

	if(n <= Used)
		return;
	while(m < n)
		m *= 2;
	if(m > Sectors)
		m = Sectors;
	disk = realloc(disk, m * SecSize);
	if(disk == NULL)
		die("out of memory (%s)", "image");
	memset(disk + Used * SecSize, 0, (m - Used) * SecSize);
	Used = m;
}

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
	put16(b + 0x16, FatSectors);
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
		b[0x24] = 0x80;
		b[0x26] = 0x29;
		memcpy(b + 0x2B, "NO NAME    ", 11);
		memcpy(b + 0x36, "FAT16   ", 8);
	}
}

static void
setfat(unsigned cluster, unsigned value)
{
	int f;

	for(f = 0; f < Fats; f++) {
		unsigned char *fat = disk + (ResSectors + f * FatSectors) * SecSize;
		unsigned char *p;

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

	if(Fat16)
		return fat[c * 2] | (unsigned)fat[c * 2 + 1] << 8;
	p = fat + c * 3 / 2;
	return c & 1 ? (p[0] >> 4) | (p[1] << 4) : p[0] | ((p[1] & 0x0F) << 8);
}

static unsigned char *
cluster(unsigned c)
{
	unsigned long s = DataSector + (unsigned long)(c - 2) * SecPerClus;

	need(s + SecPerClus);
	return disk + s * SecSize;
}

/* A free cluster, marked as the end of its chain */
static unsigned
alloc(const char *what)
{
	unsigned c = next++;

	if(c >= (unsigned long)Clusters + 2)
		die("disk full ('%s')", what);
	setfat(c, EndOfChain);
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
	put16(ent + 26, first);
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
	}
	setentry(newentry(d, name), fn, AttrArchive, first, (long)size);
}

int
main(int argc, char **argv)
{
	const char *out = NULL, *boot = NULL, *mbrcode = NULL, *label = NULL, *name = NULL, *lfn = NULL;
	Dir *cur = &dirs[0];
	FILE *f;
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
		}else if(!strcmp(argv[i], "-part") && i + 1 < argc) {
			long mb = atol(argv[++i]);

			if(mb < 1 || mb > 1048576)
				die("-part '%s': the size in megabytes", argv[i]);
			DiskSectors = (unsigned long)mb * 2048;
			Start = 1;
			/* at most 65524 clusters of 64 KB: 8387617 sectors */
			fat16geometry(DiskSectors - Start > 8387617UL ? 8387617UL : DiskSectors - Start);
		}else
			break;
	}
	if(out == NULL)
		die("no output (%s)", usage);
	need(DataSector);

	if(boot != NULL) {
		long n;
		unsigned char *b = readfile(boot, &n);

		if(n > SecSize)
			die("'%s': more than 512 bytes", boot);
		memcpy(disk, b, (size_t)n);
		free(b);
		if(Start)	/* the DOS 4 BPB of a partition: nothing else */
			memset(disk + 0x1E, 0, 0x3E - 0x1E);
	}else{
		disk[0] = 0xEB;
		disk[1] = 0xFE;
		disk[2] = 0x90;
		memcpy(disk + 3, "MSXDOS  ", 8);
		disk[0x1E] = 0xC9;		/* boot code: ret */
	}
	if(Start) {			/* a partition: a boot sector of a PC */
		disk[510] = 0x55;
		disk[511] = 0xAA;
	}
	setbpb(disk);
	setfat(0, 0xF00 | Media);
	setfat(1, EndOfChain);

	if(label != NULL) {
		char ln[11];
		int k;

		memset(ln, ' ', 11);
		for(k = 0; k < 11 && label[k]; k++)
			ln[k] = (char)toupper((unsigned char)label[k]);
		setentry(newentry(&dirs[0], label), ln, AttrLabel, 0, 0);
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
		}
		else if(argv[i][0] == '-')
			die("unknown option '%s'", argv[i]);
		else{
			addfile(cur, argv[i], name, lfn);
			name = lfn = NULL;
		}
	}

	f = fopen(out, "wb");
	if(f == NULL)
		die("cannot write '%s'", out);
	if(Start) {
		/* the MBR: one active partition, FAT16 with LBA (0Eh) */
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
		e[4] = 0x0E;
		put32(e + 8, Start);
		put32(e + 12, Sectors);
		mbr[510] = 0x55;
		mbr[511] = 0xAA;
		if(fwrite(mbr, 1, SecSize, f) != SecSize)
			die("cannot write '%s'", out);
	}
	/* what is in memory, then the image is extended to its size */
	if(fwrite(disk, 1, (size_t)Used * SecSize, f) != (size_t)Used * SecSize)
		die("cannot write '%s'", out);
	if(Start + Used < (DiskSectors ? DiskSectors : Sectors)) {
		if(fseek(f, (long)((DiskSectors ? DiskSectors : Sectors) * SecSize - 1), SEEK_SET) != 0 ||
		   fputc(0, f) == EOF)
			die("cannot write '%s'", out);
	}
	if(fclose(f) != 0)
		die("cannot write '%s'", out);
	return 0;
}
