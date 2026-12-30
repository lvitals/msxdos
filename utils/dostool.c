/* dostool: the file work of the msxdos build, so that it needs only make
 * and alefc
 *
 *   dostool mkdir dir...           make each directory and its parents
 *   dostool rm path...             remove files and directory trees
 *   dostool cp src dest            copy a file, with its permissions
 *   dostool cat -o out file...     join the files into one
 *   dostool same a b               exit 0 when the two files are equal;
 *                                  otherwise say where they differ
 *   dostool max bytes file         exit 0 when the file is not longer
 *   dostool fill bytes file [byte] create a deterministic test file, or one
 *                                  of that byte only
 *   dostool pad file bytes byte    extend the file to that size with the
 *                                  byte (an error if it is longer)
 *   dostool bitrev in out          write in with the order of the bits of
 *                                  each byte reversed (D0 as D7, ...): a
 *                                  flash image for a programmer, for a
 *                                  board wired that way
 *   dostool sparse megabytes file  create a disk image of that size, all
 *                                  zeros, without writing its blocks
 *   dostool fatcheck image [n]     validate FAT12/16/32 and print free KB;
 *                                  on a disk with an MBR, its partition
 *                                  n (default 1): the primary ones, then
 *                                  those of the extended partition
 *   dostool fatbreak image         damage the FAT32 volume of the first
 *                                  partition for a test of CHKDSK: lost
 *                                  clusters, a wrong FSInfo, FATs that
 *                                  differ and, in the root, F1.TXT (size),
 *                                  F2.TXT (chain), F3.TXT (first cluster),
 *                                  F4.TXT and F5.TXT (cross linked), SUB
 *                                  ("..") and BADDIR (no ".")
 *   dostool run seconds cmd arg... run a command and kill it when it
 *                                  takes longer; its exit status
 *   dostool xref map prefix file...
 *                                  exit 0 when no file names, outside
 *                                  comments, strings and .globl, a global
 *                                  that the link map gives to an object
 *                                  whose name starts with prefix;
 *                                  otherwise list where
 *   dostool below map name size limit
 *                                  exit 0 when the symbol name of the link
 *                                  map ends (its address plus size) at
 *                                  limit or below; otherwise say where
 *   dostool keys frames script     print the fMSX -keys script with every
 *                                  frame number put that many later
 *   dostool cut in offset len out  write len bytes of in, from offset, to
 *                                  out (the bytes past the end of in are
 *                                  missing from out)
 *   dostool cbytes name in out     write the bytes of in as a C array
 *                                  named name (and name_size), for a
 *                                  program to include
 *   dostool relocs a b out         a, a program linked at a page, and the
 *                                  places to correct when it is moved: the
 *                                  bytes that are one more in b, linked at
 *                                  the page after it.  out is the size (a
 *                                  word), a, and the distance from each of
 *                                  them to the next, a byte, 0 at the end;
 *                                  255 only goes on, with no correction
 *   dostool helplib out file...    the help library of the HELP command
 *                                  (HELP.LIB): one topic a text file,
 *                                  named after it, compressed
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>

enum { MaxPath = 4096 };

static const char *cmd;

static void
fail(const char *what, const char *path)
{
	fprintf(stderr, "dostool %s: %s: %s\n", cmd, path, what ? what : strerror(errno));
	exit(1);
}

static void
makedir(const char *dir)
{
	char path[MaxPath];
	size_t i, n = strlen(dir);
	struct stat st;

	if(n == 0 || n >= sizeof path)
		fail("bad name", dir);
	memcpy(path, dir, n + 1);
	for(i = 1; i <= n; i++) {
		if(path[i] != '/' && path[i] != '\0')
			continue;
		path[i] = '\0';
		if(mkdir(path, 0777) != 0 && errno != EEXIST)
			fail(NULL, path);
		if(i < n)
			path[i] = '/';
	}
	if(stat(dir, &st) != 0 || !S_ISDIR(st.st_mode))
		fail("not a directory", dir);
}

static void
removetree(const char *path)
{
	struct stat st;
	DIR *d;
	struct dirent *e;

	if(lstat(path, &st) != 0) {
		if(errno == ENOENT)
			return;
		fail(NULL, path);
	}
	if(!S_ISDIR(st.st_mode)) {
		if(unlink(path) != 0)
			fail(NULL, path);
		return;
	}
	d = opendir(path);
	if(d == NULL)
		fail(NULL, path);
	while((e = readdir(d)) != NULL) {
		char sub[MaxPath];

		if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		if(strlen(path) + strlen(e->d_name) + 2 > sizeof sub)
			fail("name too long", path);
		sprintf(sub, "%s/%s", path, e->d_name);
		removetree(sub);
	}
	closedir(d);
	if(rmdir(path) != 0)
		fail(NULL, path);
}

/* Append the file `src` to the open file `out` */
static void
append(FILE *out, const char *src, const char *dest)
{
	static char buf[65536];
	FILE *in = fopen(src, "rb");
	size_t n;

	if(in == NULL)
		fail(NULL, src);
	while((n = fread(buf, 1, sizeof buf, in)) > 0)
		if(fwrite(buf, 1, n, out) != n)
			fail(NULL, dest);
	if(ferror(in))
		fail(NULL, src);
	fclose(in);
}

static void
join(const char *dest, char **src, int n)
{
	FILE *out = fopen(dest, "wb");
	int i;

	if(out == NULL)
		fail(NULL, dest);
	for(i = 0; i < n; i++)
		append(out, src[i], dest);
	if(fclose(out) != 0)
		fail(NULL, dest);
}

static void
copy(const char *src, const char *dest)
{
	struct stat st;
	char *one[1];

	one[0] = (char *)src;
	if(stat(src, &st) != 0)
		fail(NULL, src);
	join(dest, one, 1);
	if(chmod(dest, st.st_mode & 0777) != 0)
		fail(NULL, dest);
}

static void
pad(const char *path, long len, int byte)
{
	FILE *f = fopen(path, "ab");
	long n;

	if(f == NULL || fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0)
		fail(NULL, path);
	if(n > len) {
		fprintf(stderr, "dostool pad: %s has %ld bytes, more than %ld\n", path, n, len);
		exit(1);
	}
	for(; n < len; n++)
		if(fputc(byte, f) == EOF)
			fail(NULL, path);
	if(fclose(f) != 0)
		fail(NULL, path);
}

static void
sparse(const char *path, long mb)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if(fd < 0 || ftruncate(fd, (off_t)mb * 1024 * 1024) != 0 || close(fd) != 0)
		fail(NULL, path);
}

static void
fill(const char *path, long len, int byte)
{
	unsigned char buf[4096];
	FILE *f;
	long done;
	size_t i;

	for(i = 0; i < sizeof buf; i++)
		buf[i] = byte < 0 ? (unsigned char)(i * 37 + 11) : (unsigned char)byte;
	f = fopen(path, "wb");
	if(f == NULL)
		fail(NULL, path);
	for(done = 0; done < len; ) {
		size_t n = (size_t)(len - done);

		if(n > sizeof buf)
			n = sizeof buf;
		if(fwrite(buf, 1, n, f) != n)
			fail(NULL, path);
		done += (long)n;
	}
	if(fclose(f) != 0)
		fail(NULL, path);
}

static unsigned char *
slurp(const char *path, long *len)
{
	FILE *f = fopen(path, "rb");
	unsigned char *buf;
	long n;

	if(f == NULL)
		fail(NULL, path);
	if(fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
		fail(NULL, path);
	buf = malloc(n ? (size_t)n : 1);
	if(buf == NULL)
		fail("out of memory", path);
	if(n && fread(buf, 1, (size_t)n, f) != (size_t)n)
		fail(NULL, path);
	fclose(f);
	*len = n;
	return buf;
}

/* len bytes of in from offset, to out; fewer if in ends first */
static void
bitrev(const char *in, const char *out)
{
	long n, i;
	unsigned char *b = slurp(in, &n);
	FILE *f;

	for(i = 0; i < n; i++) {
		unsigned v = b[i], r = 0;
		int k;

		for(k = 0; k < 8; k++, v >>= 1)
			r = (r << 1) | (v & 1);
		b[i] = (unsigned char)r;
	}
	f = fopen(out, "wb");
	if(f == NULL || fwrite(b, 1, (size_t)n, f) != (size_t)n || fclose(f) != 0)
		fail(NULL, out);
	free(b);
}

static void
cut(const char *in, long offset, long len, const char *out)
{
	unsigned char *buf;
	long n;
	FILE *f;

	buf = slurp(in, &n);
	if(offset > n)
		offset = n;
	if(len > n - offset)
		len = n - offset;
	f = fopen(out, "wb");
	if(f == NULL)
		fail(NULL, out);
	if(len && fwrite(buf + offset, 1, (size_t)len, f) != (size_t)len)
		fail(NULL, out);
	if(fclose(f) != 0)
		fail(NULL, out);
	free(buf);
}

static void
relocs(const char *in, const char *in2, const char *out)
{
	unsigned char *a, *b;
	long n, n2, i, last = -1;
	FILE *f;

	a = slurp(in, &n);
	b = slurp(in2, &n2);
	if(n != n2 || n > 0xFFFF)
		fail("not the same program", in2);
	f = fopen(out, "wb");
	if(f == NULL)
		fail(NULL, out);
	putc((int)(n & 255), f);
	putc((int)(n >> 8), f);
	fwrite(a, 1, (size_t)n, f);
	for(i = 0; i < n; i++) {
		if(a[i] == b[i])
			continue;
		if((unsigned char)(a[i] + 1) != b[i]) {
			fclose(f);
			remove(out);
			fail("not the high byte of an address", in2);
		}
		for(; i - last > 254; last += 255)
			putc(255, f);
		putc((int)(i - last), f);
		last = i;
	}
	putc(0, f);
	if(fclose(f) != 0)
		fail(NULL, out);
	free(a);
	free(b);
}

static void
cbytes(const char *name, const char *in, const char *out)
{
	unsigned char *buf;
	long n, i;
	FILE *f;

	buf = slurp(in, &n);
	f = fopen(out, "w");
	if(f == NULL)
		fail(NULL, out);
	fprintf(f, "/* %s, made by dostool cbytes */\n", in);
	fprintf(f, "#define %s_size %ld\nstatic const unsigned char %s[%ld] = {", name, n, name, n);
	for(i = 0; i < n; i++)
		fprintf(f, "%s0x%02X,", i % 12 ? " " : "\n\t", buf[i]);
	fprintf(f, "\n};\n");
	if(fclose(f) != 0)
		fail(NULL, out);
	free(buf);
}

/* In blocks: the images of the cards have up to 20 GB */
static int
same(const char *a, const char *b)
{
	static unsigned char ba[1 << 20], bb[1 << 20];
	FILE *fa, *fb;
	size_t na, nb, i, n;
	long pos = 0;
	struct stat sa, sb;

	if((fa = fopen(a, "rb")) == NULL || fstat(fileno(fa), &sa) != 0)
		fail(NULL, a);
	if((fb = fopen(b, "rb")) == NULL || fstat(fileno(fb), &sb) != 0)
		fail(NULL, b);
	do {
		na = fread(ba, 1, sizeof ba, fa);
		nb = fread(bb, 1, sizeof bb, fb);
		if(ferror(fa) || ferror(fb))
			fail(NULL, ferror(fa) ? a : b);
		n = na < nb ? na : nb;
		if(memcmp(ba, bb, n) != 0) {
			for(i = 0; ba[i] == bb[i]; i++)
				;
			fprintf(stderr, "dostool same: %s and %s differ at byte %ld (%02X, %02X)\n",
				a, b, pos + (long)i, ba[i], bb[i]);
			return 1;
		}
		pos += (long)n;
	} while(na == sizeof ba && nb == sizeof bb);
	fclose(fa);
	fclose(fb);
	if(na != nb) {
		fprintf(stderr, "dostool same: %s has %ld bytes, %s has %ld\n",
			a, (long)sa.st_size, b, (long)sb.st_size);
		return 1;
	}
	return 0;
}

typedef struct Fat Fat;
struct Fat {
	const char *path;
	unsigned char *disk, *fat, *used;
	long len;
	unsigned reserved, nfats, spf, rootents, rootsec, rootsecs;
	unsigned spc, datasec, clusters, fat16;
	unsigned fat32, root;		/* root: its first cluster in FAT32 */
};

static unsigned
le16(const unsigned char *p)
{
	return p[0] | (unsigned)p[1] << 8;
}

static unsigned long
le32(const unsigned char *p)
{
	return le16(p) | (unsigned long)le16(p + 2) << 16;
}

static unsigned
fatentry(Fat *f, unsigned c)
{
	unsigned o, v;

	if(f->fat32)			/* the top 4 bits are reserved */
		return (unsigned)le32(f->fat + c * 4UL) & 0x0FFFFFFF;
	if(f->fat16) {
		o = c * 2;
		return le16(f->fat + o);
	}
	o = c + c / 2;
	v = le16(f->fat + o);
	return c & 1 ? v >> 4 : v & 0xFFF;
}

static int
iseof(Fat *f, unsigned c)
{
	return c >= (f->fat32 ? 0x0FFFFFF8U : f->fat16 ? 0xFFF8U : 0xFF8U);
}

static void checkdir(Fat *, unsigned, unsigned);

static void
chain(Fat *f, unsigned first, unsigned bytes, int directory)
{
	unsigned c = first, n = 0, need;

	need = (unsigned)((bytes + f->spc * 512UL - 1) / (f->spc * 512));
	while(c >= 2 && c < f->clusters + 2) {
		unsigned next;

		if(f->used[c])
			fail("crossed or cyclic cluster chain", f->path);
		f->used[c] = 1;
		n++;
		next = fatentry(f, c);
		if(iseof(f, next))
			break;
		if(next < 2 || next >= f->clusters + 2)
			fail("invalid cluster chain", f->path);
		c = next;
	}
	if(first && (first < 2 || first >= f->clusters + 2))
		fail("invalid first cluster", f->path);
	if(!directory && n != need)
		fail("file size does not match cluster chain", f->path);
}

static void
entries(Fat *f, const unsigned char *p, unsigned count, unsigned depth)
{
	unsigned i;

	if(depth > 32)
		fail("directory nesting too deep", f->path);
	for(i = 0; i < count; i++, p += 32) {
		unsigned first, size;

		if(p[0] == 0)
			return;
		if(p[0] == 0xE5 || p[11] == 0x0F || (p[11] & 0x08))
			continue;
		if(p[0] == '.' && (p[1] == ' ' || p[1] == '.'))
			continue;
		first = le16(p + 26);
		if(f->fat32)
			first |= le16(p + 20) << 16;
		size = (unsigned)le32(p + 28);
		if(p[11] & 0x10)
			checkdir(f, first, depth + 1);
		else
			chain(f, first, size, 0);
	}
}

static void
checkdir(Fat *f, unsigned first, unsigned depth)
{
	unsigned c = first;

	chain(f, first, 0, 1);
	while(c >= 2 && c < f->clusters + 2) {
		unsigned long sec = f->datasec + (unsigned long)(c - 2) * f->spc;
		unsigned next = fatentry(f, c);

		entries(f, f->disk + sec * 512, f->spc * 16, depth);
		if(iseof(f, next))
			break;
		c = next;
	}
}

/* The start, in bytes, of partition n of the disk at d (an MBR): the
 * primary partitions in order, then the logical ones of the extended
 * partition, following its chain of EBRs; -1 if there is none */
static long
partstart(const unsigned char *d, long len, int n)
{
	long ext = 0, ebr;
	int i;

	for(i = 0; i < 4; i++) {
		const unsigned char *e = d + 446 + 16 * i;

		if(e[4] == 0x05 || e[4] == 0x0F)
			ext = (long)le32(e + 8) * 512;
		else if(e[4] != 0 && --n == 0)
			return (long)le32(e + 8) * 512;
	}
	for(ebr = ext; ext != 0 && ebr + 512 <= len; ) {
		const unsigned char *e = d + ebr + 446;

		if(e[4] != 0 && --n == 0)
			return ebr + (long)le32(e + 8) * 512;
		if(e[16 + 4] == 0)
			break;
		ebr = ext + (long)le32(e + 16 + 8) * 512;
	}
	return -1;
}

/* The boot sector of a FAT32 volume, its copy and the FSInfo */
static void
fat32check(Fat *f)
{
	const unsigned char *b = f->disk, *i;
	unsigned info = le16(b + 0x30), copy = le16(b + 0x32);

	if(f->rootents != 0 || le16(b + 0x2A) != 0)
		fail("invalid FAT32 boot sector", f->path);
	f->root = (unsigned)le32(b + 0x2C);
	if(f->root < 2 || f->root >= f->clusters + 2)
		fail("invalid root cluster", f->path);
	if(copy != 0 && copy != 0xFFFF && (copy >= f->reserved || memcmp(b, b + copy * 512, 512)))
		fail("the copy of the boot sector differs", f->path);
	if(info != 0 && info != 0xFFFF) {
		i = b + info * 512;
		if(info >= f->reserved || le32(i) != 0x41615252UL || le32(i + 484) != 0x61417272UL ||
		   le16(i + 510) != 0xAA55)
			fail("invalid FSInfo sector", f->path);
	}
}

static int
fatcheck(const char *path, int part)
{
	Fat f;
	unsigned total, i, freec = 0;
	unsigned char *image;
	struct stat st;
	int fd;
	long size;

	memset(&f, 0, sizeof f);
	f.path = path;
	/* mapped, not read: a disk image may have gigabytes */
	if((fd = open(path, O_RDONLY)) < 0 || fstat(fd, &st) < 0)
		fail(strerror(errno), path);
	size = st.st_size;
	image = size > 0 ? mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
	close(fd);
	if(image == MAP_FAILED)
		fail("cannot map the image", path);
	f.disk = image;
	f.len = size;
	if(f.len >= 512 && le16(f.disk + 11) != 512 && f.disk[510] == 0x55 && f.disk[511] == 0xAA) {
		long start = partstart(f.disk, f.len, part);

		if(start <= 0 || start >= f.len)
			fail("no such partition", path);
		f.disk += start;
		f.len -= start;
	} else if(part != 1)
		fail("no partition table", path);
	if(f.len < 512 || le16(f.disk + 11) != 512 || f.disk[13] == 0)
		fail("invalid boot sector", path);
	f.spc = f.disk[13];
	f.reserved = le16(f.disk + 14);
	f.nfats = f.disk[16];
	f.rootents = le16(f.disk + 17);
	total = le16(f.disk + 19);
	if(total == 0)
		total = (unsigned)le32(f.disk + 32);
	f.spf = le16(f.disk + 22);
	if(f.spf == 0)
		f.spf = (unsigned)le32(f.disk + 36);
	if(f.nfats == 0 || f.spf == 0 || total == 0 || (long)total * 512 > f.len)
		fail("invalid FAT geometry", path);
	f.rootsec = f.reserved + f.nfats * f.spf;
	f.rootsecs = (f.rootents * 32 + 511) / 512;
	f.datasec = f.rootsec + f.rootsecs;
	if(total <= f.datasec)
		fail("invalid data area", path);
	f.clusters = (total - f.datasec) / f.spc;
	f.fat16 = f.clusters >= 4085;
	f.fat32 = f.clusters >= 65525;
	if(f.fat32 != (le16(f.disk + 22) == 0))
		fail("the FAT type does not match the cluster count", path);
	if(((unsigned long)f.clusters + 2) * (f.fat32 ? 8 : f.fat16 ? 4 : 3) > f.spf * 1024UL)
		fail("the FAT is too small", path);
	if(f.fat32)
		fat32check(&f);
	f.fat = f.disk + (long)f.reserved * 512;
	if(f.fat32 && (f.disk[0x28] & 0x80)) {	/* only one FAT is active */
		if((f.disk[0x28] & 15U) >= f.nfats)
			fail("no such active FAT", path);
		f.fat += (f.disk[0x28] & 15L) * f.spf * 512;
	}else for(i = 1; i < f.nfats; i++)
		if(memcmp(f.fat, f.fat + (long)i * f.spf * 512, f.spf * 512L))
			fail("FAT copies differ", path);
	/* entry 0 holds the media byte, entry 1 the end of a chain */
	if((fatentry(&f, 0) & 0xFF) != f.disk[21] || fatentry(&f, 1) == 0)
		fail("bad FAT entries 0 and 1", path);
	f.used = calloc(f.clusters + 2, 1);
	if(f.used == NULL)
		fail("out of memory", path);
	if(f.fat32)
		checkdir(&f, f.root, 0);
	else
		entries(&f, f.disk + (long)f.rootsec * 512, f.rootents, 0);
	for(i = 2; i < f.clusters + 2; i++) {
		unsigned v = fatentry(&f, i);

		if(v == 0)
			freec++;
		else if(!f.used[i])
			fail("lost cluster", path);
	}
	if(f.fat32) {
		unsigned info = le16(f.disk + 0x30), n = 0xFFFFFFFFU;

		if(info != 0 && info != 0xFFFF)
			n = (unsigned)le32(f.disk + info * 512 + 488);
		if(n != 0xFFFFFFFFU && n != freec)
			fail("wrong free cluster count in the FSInfo", path);
	}
	printf("%s: FAT%u, %lu KB free, %u clusters\n", path,
	       f.fat32 ? 32 : f.fat16 ? 16 : 12, (unsigned long)freec * f.spc / 2, f.clusters);
	free(f.used);
	munmap(image, size);
	return 0;
}

static void
put16(unsigned char *p, unsigned v)
{
	p[0] = v & 255;
	p[1] = v >> 8 & 255;
}

static void
put32(unsigned char *p, unsigned v)
{
	put16(p, v);
	put16(p + 2, v >> 16);
}

static int
fatbreak(const char *path)
{
	static const char *names[] = {
		"F1      TXT", "F2      TXT", "F3      TXT", "F4      TXT",
		"F5      TXT", "SUB        ", "BADDIR     "
	};
	unsigned char *image, *d, *fat, *data, *e, *entry[7];
	unsigned spf, spc, last, lost, c, i, k, first[7];
	struct stat st;
	int fd;

	if((fd = open(path, O_RDWR)) < 0 || fstat(fd, &st) < 0)
		fail(strerror(errno), path);
	image = mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if(image == MAP_FAILED)
		fail("cannot map the image", path);
	d = image + partstart(image, st.st_size, 1);
	if(d < image || le16(d + 11) != 512 || le16(d + 22) != 0)
		fail("no FAT32 volume", path);
	spc = d[13];
	spf = (unsigned)le32(d + 36);
	fat = d + le16(d + 14) * 512;
	data = fat + d[16] * (size_t)spf * 512;
	last = (unsigned)((le32(d + 32) - (data - d) / 512) / spc) + 1;
#define CLU(c)	(data + ((size_t)(c) - 2) * spc * 512)
#define SET(c, v)	(put32(fat + (size_t)(c) * 4, v), put32(fat + (size_t)spf * 512 + (size_t)(c) * 4, v))
	for(k = 0; k < 7; k++) {
		entry[k] = NULL;
		for(c = (unsigned)le32(d + 44); c >= 2 && c <= last; c = (unsigned)le32(fat + (size_t)c * 4))
			for(e = CLU(c), i = 0; i < spc * 16; i++, e += 32)
				if(!memcmp(e, names[k], 11))
					entry[k] = e;
		if(entry[k] == NULL)
			fail(names[k], path);
		first[k] = (unsigned)(le16(entry[k] + 20) << 16 | le16(entry[k] + 26));
	}
	lost = last - 300;
	SET(lost, lost + 1);			/* a chain */
	SET(lost + 1, lost + 2);
	SET(lost + 2, 0x0FFFFFFF);
	SET(lost + 10, lost + 11);		/* a loop */
	SET(lost + 11, lost + 10);
	SET(lost + 20, 2);			/* and one to the root */
	put32(entry[0] + 28, 100000);
	SET(first[1] + 1, last + 5);
	put16(entry[2] + 20, 0x0777);
	SET(first[3], first[4] + 1);
	put16(CLU(first[5]) + 32 + 26, 9);
	CLU(first[6])[0] = 'A';
	put32(fat + (size_t)spf * 512 + 5000 * 4, 77);
	put32(d + le16(d + 48) * 512 + 488, 1234);
	munmap(image, st.st_size);
	return 0;
}

static pid_t child;

static void
ontime(int sig)
{
	(void)sig;
	kill(child, SIGKILL);
}

static int
run(int seconds, char **argv)
{
	int status;

	child = fork();
	if(child < 0)
		fail(NULL, argv[0]);
	if(child == 0) {
		execvp(argv[0], argv);
		fail(NULL, argv[0]);
	}
	signal(SIGALRM, ontime);
	alarm((unsigned)seconds);
	while(waitpid(child, &status, 0) < 0)
		if(errno != EINTR)
			fail(NULL, argv[0]);
	if(WIFSIGNALED(status)) {
		fprintf(stderr, "dostool run: %s: killed (signal %d)\n", argv[0], WTERMSIG(status));
		return 1;
	}
	return WEXITSTATUS(status);
}

/* the globals of the objects named prefix... in a link map, whose lines are
 * "address kind global name (object.o)" */
static char **xnames;
static int nxnames;

static void
xrefnames(const char *map, const char *prefix)
{
	long n;
	char *t = slurp(map, &n), *p, *e, name[128], obj[128];

	for(p = t; p < t + n; p = e + 1) {
		for(e = p; e < t + n && *e != '\n'; e++)
			;
		*e = 0;
		if(sscanf(p, "%*s %*s global %127s (%127[^)])", name, obj) == 2 &&
		   !strncmp(obj, prefix, strlen(prefix))) {
			xnames = realloc(xnames, (nxnames + 1) * sizeof *xnames);
			xnames[nxnames++] = strdup(name);
		}
	}
	free(t);
}

/* below: the symbol `name` of the map, `size` bytes, must end at `limit`
 * or before */
static int
below(const char *map, const char *name, long size, long limit)
{
	long n, addr;
	char *t = slurp(map, &n), *p, *e, sym[128];
	int r = -1;

	for(p = t; p < t + n && r < 0; p = e + 1) {
		for(e = p; e < t + n && *e != '\n'; e++)
			;
		*e = 0;
		if(sscanf(p, "%lx %*s %*s %127s", &addr, sym) == 2 && !strcmp(sym, name)) {
			r = addr + size > limit;
			if(r)
				fprintf(stderr, "%s: %s ends at %04lXh, past %04lXh\n",
				    map, name, addr + size, limit);
		}
	}
	free(t);
	if(r < 0)
		fprintf(stderr, "%s: no %s\n", map, name);
	return r != 0;
}

static int
isxname(const char *w, int len)
{
	int i;

	for(i = 0; i < nxnames; i++)
		if((int)strlen(xnames[i]) == len && !strncmp(xnames[i], w, len))
			return 1;
	return 0;
}

#define IDCHAR(c) (((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z') || \
		   ((c) >= '0' && (c) <= '9') || (c) == '_')

/* the uses of those names in a source: what is not a comment, a string or
 * a .globl line */
static int
xreffile(const char *path)
{
	long n, i, line = 1, start;
	char *t = slurp(path, &n);
	int bad = 0, globl = 0, bol = 1;

	for(i = 0; i < n; ) {
		if(bol) {
			long j = i;

			while(j < n && (t[j] == ' ' || t[j] == '\t'))
				j++;
			globl = !strncmp(t + j, ".globl", 6);
			bol = 0;
		}
		if(t[i] == '\n') {
			line++, i++, bol = 1;
		}else if(t[i] == '/' && i + 1 < n && t[i + 1] == '*') {
			for(i += 2; i < n && !(t[i] == '*' && i + 1 < n && t[i + 1] == '/'); i++)
				if(t[i] == '\n')
					line++;
			i += 2;
		}else if(t[i] == ';') {
			while(i < n && t[i] != '\n')
				i++;
		}else if(t[i] == '"') {
			for(i++; i < n && t[i] != '"' && t[i] != '\n'; i++)
				;
			i++;
		}else if(IDCHAR(t[i]) && !(t[i] >= '0' && t[i] <= '9')) {
			for(start = i; i < n && IDCHAR(t[i]); i++)
				;
			if(!globl && isxname(t + start, (int)(i - start))) {
				fprintf(stderr, "%s:%ld: %.*s\n", path, line, (int)(i - start), t + start);
				bad = 1;
			}
		}else
			i++;
	}
	free(t);
	return bad;
}

/* the -keys script of fMSX, "frame:key,frame:key...", each frame put n
 * frames later */
static void
shiftkeys(long n, const char *script)
{
	const char *p = script;
	char *end;
	long f;

	while(*p) {
		f = strtol(p, &end, 10);
		if(end == p || *end != ':')
			fail("keys", script);
		printf("%s%ld", p == script ? "" : ",", f + n);
		for(p = end; *p && *p != ','; p++)
			putchar(*p);
		if(*p == ',')
			p++;
	}
	putchar('\n');
}

/* The help library that the HELP command of COMMAND.COM reads (copy.c,
 * HLPLIB). Each text file is a topic, named after the file (FOO.txt is
 * HELP FOO, at most 9 letters): ASCII, lines of 39 characters at most so
 * that they fit a screen of 40 columns, which HELP sets up. The file:
 *
 *   0   "MSXHLP" 1Ah 1     the signature and the version
 *   8   n                  the number of topics, 1 byte
 *   9   d                  the size of the dictionary, 2 bytes
 *   11  n entries of 16:   the name (9 bytes, blanks after it), where its
 *                          text starts (3 bytes), its packed size and its
 *                          size (2 bytes each)
 *       the dictionary     d bytes of text, as it is
 *       the packed texts
 *
 * The text has LF line ends (HELP writes CR LF). It is packed as tokens:
 * 00h-7Fh, that many plus one literal bytes follow; 80h-BFh, a copy of
 * (token & 3Fh) + 3 bytes from the byte after it plus one bytes back in
 * the text; C0h-FFh, the same with two bytes back (low first). HELP has
 * the dictionary right before the text it unpacks, so that the copies
 * reach into it: the lines that more than one topic has (the most bytes
 * saved first), HLP_DICT bytes at most. */

#define HLP_MAXTEXT 16384	/* the buffer of HELP, in the smallest TPA */
#define HLP_DICT 4096
#define HLP_HEAD 11
#define HLP_ENTRY 16

static long
hlp_match(const unsigned char *t, long n, long at, long *off)
{
	long best = 0, from, len, max = n - at;

	if(max > 66)
		max = 66;
	for(from = at - 1; from >= 0 && at - from <= 65535; from--) {
		for(len = 0; len < max && t[from + len] == t[at + len]; len++)
			;
		if(len > best || (len == best && len && at - from <= 256 && *off > 256)) {
			best = len;
			*off = at - from;
		}
	}
	return best;
}

/* The gain of a copy of len bytes from off back: what it saves */
static long
hlp_gain(long len, long off)
{
	if(len < 3 || (off > 256 && len < 4))
		return 0;
	return len - (off <= 256 ? 2 : 3);
}

/* Pack t[start..n), with t[0..start) before it (the dictionary) */
static long
hlp_pack(const unsigned char *t, long start, long n, unsigned char *out)
{
	long at = start, o = 0, lit = -1, len, off = 0, len2, off2 = 0;

	while(at < n) {
		off = 65536;
		len = hlp_match(t, n, at, &off);
		if(hlp_gain(len, off) && at + 1 < n) {	/* lazily: a better one after it? */
			off2 = 65536;
			len2 = hlp_match(t, n, at + 1, &off2);
			if(hlp_gain(len2, off2) > hlp_gain(len, off) + 1)
				len = 0;
		}
		if(!hlp_gain(len, off)) {
			if(lit < 0 || out[lit] == 0x7F) {
				lit = o;
				out[o++] = 0xFF;	/* a new run */
			}
			out[lit]++;
			out[o++] = t[at++];
			continue;
		}
		lit = -1;
		if(off <= 256) {
			out[o++] = 0x80 | (unsigned char)(len - 3);
			out[o++] = (unsigned char)(off - 1);
		} else {
			out[o++] = 0xC0 | (unsigned char)(len - 3);
			out[o++] = (unsigned char)off;
			out[o++] = (unsigned char)(off >> 8);
		}
		at += len;
	}
	return o;
}

/* The check of the packed text: unpacked as HELP does */
static int
hlp_unpack_same(const unsigned char *p, long np, const unsigned char *t, long start, long n)
{
	unsigned char *u = malloc((size_t)n + 1);
	long i = 0, o = start, len, off;
	int ok;

	memcpy(u, t, (size_t)start);
	while(i < np && o < n) {
		if(p[i] < 0x80) {
			len = p[i++] + 1;
			while(len--)
				u[o++] = p[i++];
		} else {
			len = (p[i] & 0x3F) + 3;
			if(p[i++] & 0x40) {
				off = p[i] | p[i + 1] << 8;
				i += 2;
			} else
				off = p[i++] + 1;
			while(len--) {
				u[o] = u[o - off];
				o++;
			}
		}
	}
	ok = i == np && o == n && !memcmp(u, t, (size_t)n);	/* (n: with the start) */
	free(u);
	return ok;
}

/* The lines of the topics that are in more than one, the most bytes
 * saved first, up to HLP_DICT bytes */
struct hlp_line { const unsigned char *s; long len, topics, last; };

static int
hlp_bysaving(const void *a, const void *b)
{
	const struct hlp_line *x = a, *y = b;
	long sx = (x->topics - 1) * x->len, sy = (y->topics - 1) * y->len;

	return sx < sy ? 1 : sx > sy ? -1 : 0;
}

static long
hlp_dict(unsigned char **text, long *size, int n, unsigned char *dict)
{
	struct hlp_line *l = NULL;
	long nl = 0, cap = 0, i, j, a, d = 0;
	int k;

	for(k = 0; k < n; k++)
		for(a = 0; a < size[k]; a = i + 1) {
			for(i = a; i < size[k] && text[k][i] != '\n'; i++)
				;
			if(i - a < 8)
				continue;
			for(j = 0; j < nl; j++)
				if(l[j].len == i - a && !memcmp(l[j].s, text[k] + a, (size_t)(i - a)))
					break;
			if(j == nl) {
				if(nl == cap)
					l = realloc(l, (size_t)(cap = cap * 2 + 64) * sizeof *l);
				l[nl].s = text[k] + a;
				l[nl].len = i - a;
				l[nl].topics = 0;
				l[nl].last = -1;
				nl++;
			}
			if(l[j].last != k) {
				l[j].topics++;
				l[j].last = k;
			}
		}
	qsort(l, (size_t)nl, sizeof *l, hlp_bysaving);
	for(j = 0; j < nl && l[j].topics > 1; j++)
		if(d + l[j].len + 1 <= HLP_DICT) {
			memcpy(dict + d, l[j].s, (size_t)l[j].len);
			d += l[j].len;
			dict[d++] = '\n';
		}
	free(l);
	return d;
}

static void
helplib(const char *outpath, char **files, int n)
{
	unsigned char *head, **packed, **text, *dict, *both;
	long *psize, *tsize, at, len, i, j, line, col, d;
	const char *base, *dot;
	FILE *f;
	int k;

	if(n > 255)
		fail("more than 255 topics", outpath);
	head = calloc(HLP_HEAD + (size_t)n * HLP_ENTRY, 1);
	packed = calloc((size_t)n, sizeof *packed);
	text = calloc((size_t)n, sizeof *text);
	psize = calloc((size_t)n, sizeof *psize);
	tsize = calloc((size_t)n, sizeof *tsize);
	dict = malloc(HLP_DICT);
	memcpy(head, "MSXHLP\x1A\x01", 8);
	head[8] = (unsigned char)n;
	for(k = 0; k < n; k++) {
		base = strrchr(files[k], '/');
		base = base ? base + 1 : files[k];
		dot = strrchr(base, '.');
		len = dot ? dot - base : (long)strlen(base);
		if(len < 1 || len > 9)
			fail("the name of a topic has 1 to 9 letters", files[k]);
		memset(head + HLP_HEAD + k * HLP_ENTRY, ' ', 9);
		for(i = 0; i < len; i++)
			head[HLP_HEAD + k * HLP_ENTRY + i] = (unsigned char)toupper((unsigned char)base[i]);
		text[k] = slurp(files[k], &len);
		for(i = j = 0, line = 1, col = 0; i < len; i++) {	/* no CR */
			if(text[k][i] == '\r')
				continue;
			if(text[k][i] == '\n') {
				line++;
				col = 0;
			} else if(text[k][i] < ' ' || text[k][i] > '~') {
				fprintf(stderr, "dostool helplib: %s:%ld: not a printable ASCII character\n", files[k], line);
				exit(1);
			} else if(++col > 39) {
				fprintf(stderr, "dostool helplib: %s:%ld: longer than 39 columns\n", files[k], line);
				exit(1);
			}
			text[k][j++] = text[k][i];
		}
		while(j && text[k][j - 1] == '\n')	/* HELP ends the last line */
			j--;
		tsize[k] = j;
	}
	d = hlp_dict(text, tsize, n, dict);
	head[9] = (unsigned char)d;
	head[10] = (unsigned char)(d >> 8);
	at = HLP_HEAD + (long)n * HLP_ENTRY + d;
	for(k = 0; k < n; k++) {
		if(d + tsize[k] > HLP_MAXTEXT)
			fail("longer than the buffer of HELP", files[k]);
		both = malloc((size_t)(d + tsize[k]) + 1);
		memcpy(both, dict, (size_t)d);
		memcpy(both + d, text[k], (size_t)tsize[k]);
		packed[k] = malloc((size_t)tsize[k] * 2 + 16);
		psize[k] = hlp_pack(both, d, d + tsize[k], packed[k]);
		if(!hlp_unpack_same(packed[k], psize[k], both, d, d + tsize[k]))
			fail("packed wrong (a bug of dostool)", files[k]);
		if(d + tsize[k] + psize[k] > HLP_MAXTEXT)
			fail("longer than the buffer of HELP, packed and unpacked", files[k]);
		free(both);
		head[HLP_HEAD + k * HLP_ENTRY + 9] = (unsigned char)at;
		head[HLP_HEAD + k * HLP_ENTRY + 10] = (unsigned char)(at >> 8);
		head[HLP_HEAD + k * HLP_ENTRY + 11] = (unsigned char)(at >> 16);
		head[HLP_HEAD + k * HLP_ENTRY + 12] = (unsigned char)psize[k];
		head[HLP_HEAD + k * HLP_ENTRY + 13] = (unsigned char)(psize[k] >> 8);
		head[HLP_HEAD + k * HLP_ENTRY + 14] = (unsigned char)tsize[k];
		head[HLP_HEAD + k * HLP_ENTRY + 15] = (unsigned char)(tsize[k] >> 8);
		at += psize[k];
	}
	if((f = fopen(outpath, "wb")) == NULL)
		fail(NULL, outpath);
	fwrite(head, 1, HLP_HEAD + (size_t)n * HLP_ENTRY, f);
	fwrite(dict, 1, (size_t)d, f);
	for(k = 0; k < n; k++)
		fwrite(packed[k], 1, (size_t)psize[k], f);
	if(fclose(f) != 0)
		fail(NULL, outpath);
}

int
main(int argc, char **argv)
{
	int i;

	if(argc < 2) {
		fprintf(stderr, "usage: dostool mkdir|rm|cp|cat|same|max|fill|pad|bitrev|sparse|fatcheck|fatbreak|run|xref|below|keys|cut|cbytes|relocs|helplib ...\n");
		return 1;
	}
	cmd = argv[1];
	if(!strcmp(cmd, "mkdir")) {
		for(i = 2; i < argc; i++)
			makedir(argv[i]);
	}else if(!strcmp(cmd, "rm")) {
		for(i = 2; i < argc; i++)
			removetree(argv[i]);
	}else if(!strcmp(cmd, "cp") && argc == 4) {
		copy(argv[2], argv[3]);
	}else if(!strcmp(cmd, "cat") && argc >= 5 && !strcmp(argv[2], "-o")) {
		join(argv[3], &argv[4], argc - 4);
	}else if(!strcmp(cmd, "same") && argc == 4) {
		return same(argv[2], argv[3]);
	}else if(!strcmp(cmd, "max") && argc == 4 && atol(argv[2]) > 0) {
		long n;

		free(slurp(argv[3], &n));
		if(n > atol(argv[2])) {
			fprintf(stderr, "dostool max: %s has %ld bytes, the most is %s\n", argv[3], n, argv[2]);
			return 1;
		}
	}else if(!strcmp(cmd, "fill") && (argc == 4 || argc == 5) && atol(argv[2]) >= 0) {
		fill(argv[3], atol(argv[2]), argc == 5 ? (int)strtol(argv[4], NULL, 0) : -1);
	}else if(!strcmp(cmd, "pad") && argc == 5 && atol(argv[3]) >= 0) {
		pad(argv[2], atol(argv[3]), (int)strtol(argv[4], NULL, 0) & 0xFF);
	}else if(!strcmp(cmd, "bitrev") && argc == 4) {
		bitrev(argv[2], argv[3]);
	}else if(!strcmp(cmd, "sparse") && argc == 4 && atol(argv[2]) > 0) {
		sparse(argv[3], atol(argv[2]));
	}else if(!strcmp(cmd, "helplib") && argc >= 4) {
		helplib(argv[2], &argv[3], argc - 3);
	}else if(!strcmp(cmd, "fatbreak") && argc == 3) {
		return fatbreak(argv[2]);
	}else if(!strcmp(cmd, "fatcheck") && (argc == 3 || (argc == 4 && atoi(argv[3]) > 0))) {
		return fatcheck(argv[2], argc == 4 ? atoi(argv[3]) : 1);
	}else if(!strcmp(cmd, "run") && argc >= 4 && atoi(argv[2]) > 0) {
		return run(atoi(argv[2]), &argv[3]);
	}else if(!strcmp(cmd, "cut") && argc == 6 && atol(argv[3]) >= 0 && atol(argv[4]) >= 0) {
		cut(argv[2], strtol(argv[3], NULL, 0), strtol(argv[4], NULL, 0), argv[5]);
	}else if(!strcmp(cmd, "cbytes") && argc == 5) {
		cbytes(argv[2], argv[3], argv[4]);
	}else if(!strcmp(cmd, "relocs") && argc == 5) {
		relocs(argv[2], argv[3], argv[4]);
	}else if(!strcmp(cmd, "keys") && argc == 4) {
		shiftkeys(atol(argv[2]), argv[3]);
	}else if(!strcmp(cmd, "below") && argc == 6) {
		return below(argv[2], argv[3], strtol(argv[4], NULL, 0), strtol(argv[5], NULL, 0));
	}else if(!strcmp(cmd, "xref") && argc >= 4) {
		int bad = 0;

		xrefnames(argv[2], argv[3]);
		for(i = 4; i < argc; i++)
			bad |= xreffile(argv[i]);
		return bad;
	}else{
		fprintf(stderr, "usage: dostool mkdir dir... | rm path... | cp src dest | cat -o out file... | same a b | max bytes file | fill bytes file [byte] | fatcheck image | fatbreak image | run seconds cmd... | xref map prefix file... | below map name size limit | keys frames script | cut in offset len out | cbytes name in out | relocs a b out | helplib out file...\n");
		return 1;
	}
	return 0;
}
