/* HELP [subject]: shows a topic of HELP.LIB (made by dostool helplib), or
 * the file subject.HLP, both in the directory of the HELP item (without the
 * item, HELP of drive A:).  With no subject, the topic INDEX.
 *
 * It runs on both kernels.  On a DOS 1 one, which knows only the root
 * directory, it reads the disk with the code of the DOS 1 mode of
 * COMMAND.COM (command/c/fs.c), from the work area of that shell, as XDIR
 * does.  Built by the Makefile (make tools). */
#include <string.h>
#include "asmcall.h"
#include "types.h"
#include "dos_functions.h"
#include "dos_errors.h"
#include "sh.h"

enum {
	TopicLen = 9,
	HeadSize = 11,		/* signature, topics, size of the dictionary */
	EntrySize = 16,
	StackRoom = 1024
};

struct topic {
	u8 name[TopicLen];
	u16 at;				/* where the packed text is, */
	u8 athigh;			/* in three bytes */
	u16 packed, size;
};

struct work *w;			/* of COMMAND.COM in the DOS 1 mode */
struct workbuf *wb;		/* where fs.c works */

extern u8 __end[];		/* the free memory */

static Z80_registers r;
static u8 dos1;
static u8 err;			/* of the last reading */
static u8 *top;			/* the end of the free memory */
static u8 handle;		/* MSX-DOS 2: the file being read, */
static struct dirent file;	/* DOS 1: its directory entry, */
static u16 cursec;		/* the sector in wb->sec */
static u8 paging, lines;
static char path[80];
static struct topic t;

static u8
dos(u8 fn)
{
	DosCall(fn, &r, REGS_ALL, REGS_ALL);
	return r.Bytes.A;
}

static char
upper(char c)
{
	return c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
}

/* ---- the files */

static u8
open1(char *p)
{
	char part[13];
	u8 pat[11], k;
	u16 dir = 0, sec, off;

	if(p[0] && p[1] == ':') {
		k = (u8)(upper(p[0]) - 'A');
		p += 2;
	} else
		k = w->drive;
	bdos(_LOGIN, 0, 0);
	if(k >= 8 || !(bdos_hl & 1 << k))
		return _IDRV;
	fs_setdrive(k);
	if(fs_mount())
		return _DISK;
	if(k == w->drive && *p != '\\')
		dir = w->cwd;
	for(;;) {
		if(*p == '\\')
			p++;
		for(k = 0; *p && *p != '\\'; p++)
			if(k < sizeof part - 1)
				part[k++] = *p;
		part[k] = 0;
		if(!tofcb(part, pat) || fs_find(dir, pat, &file, &sec, &off))
			return _NOFIL;
		if(*p == 0)
			return file.attr & AttrDir ? _NOFIL : 0;
		if(!(file.attr & AttrDir))
			return _NODIR;
		dir = file.cluster;
	}
}

static u8
open(void)
{
	if(dos1) {
		cursec = 0;
		return open1(path);
	}
	r.Words.DE = (int)path;
	r.Bytes.A = 1;			/* only to read */
	if(dos(_OPEN))
		return r.Bytes.A;
	handle = r.Bytes.B;
	return 0;
}

static u16
read1(u32 at, u16 n, u8 *to)
{
	u16 sec = (u16)(at / SecSize), off = (u16)at % SecSize, c, k, got = 0;

	if(at >= file.size)
		return 0;
	if(n > file.size - at)
		n = (u16)(file.size - at);
	for(c = file.cluster; c && sec >= fs_spc(); sec -= fs_spc())
		c = fs_nextcl(c);
	while(n && c) {
		k = fs_secof(c) + sec;
		if(k != cursec) {
			cursec = 0;
			if(fs_readsec(k, wb->sec)) {
				err = _DISK;
				return got;
			}
			cursec = k;
		}
		k = SecSize - off;
		if(k > n)
			k = n;
		memcpy(to, wb->sec + off, k);
		to += k;
		got += k;
		n -= k;
		off = 0;
		if(++sec == fs_spc()) {
			sec = 0;
			c = fs_nextcl(c);
		}
	}
	return got;
}

/* up to `n` bytes from the byte `at` of the file: how many there were */
static u16
readat(u32 at, u16 n, u8 *to)
{
	err = 0;
	if(n == 0)
		return 0;
	if(dos1)
		return read1(at, n, to);
	r.Bytes.B = handle;
	r.Words.HL = (int)(u16)at;
	r.Words.DE = (int)(u16)(at >> 16);
	r.Bytes.A = 0;
	if((err = dos(_SEEK)) != 0)
		return 0;
	r.Bytes.B = handle;
	r.Words.DE = (int)to;
	r.Words.HL = (int)n;
	if((err = dos(_READ)) != 0) {
		if(err == _EOF)
			err = 0;
		return 0;
	}
	return (u16)r.Words.HL;
}

/* ---- the screen */

__asm
	.text
	.globl	mode40
; void mode40(void): the text screen of 40 columns (LINL40, INITXT)
mode40:
	push	ix
	push	iy
	ld	a,40
	ld	(0xF3AE),a
	ld	iy,(0xFCC0)	; IYh: the slot of the BIOS
	ld	ix,0x6C
	call	0x1C
	ei
	pop	iy
	pop	ix
	ret
__endasm;

void mode40(void);

/* whether the output is the screen: only it stops at each page */
static u8
onscreen(void)
{
	if(dos1)
		return 1;
	r.Bytes.B = 1;
	r.Bytes.A = 0;
	return dos(_IOCTL) == 0 && (r.Bytes.E & 0x82) == 0x82;
}

/* a character of the text, that ends its lines with only LF; the key of a
 * full page is asked for when there is more to show */
static void
show(u8 c)
{
	if(paging && lines >= *(u8 *)0xF3B1 - 1) {	/* CRTCNT */
		puts1("Press any key to continue ");
		bdos(_INNOE, 0, 0);
		crlf();
		lines = 0;
	}
	if(c == '\n') {
		crlf();
		lines++;
	} else
		putch((char)c);
}

/* ---- the topics */

/* the packed text at `p` to `o`, up to `end`.  00h-7Fh: that many bytes and
 * one more; 80h-BFh: a copy of 3 to 66 bytes from 1 to 256 bytes before;
 * C0h-FFh: the same, with the distance in two bytes */
static void
unpack(const u8 *p, u8 *o, const u8 *end)
{
	const u8 *from;
	u8 k, n;

	while(o < end) {
		k = *p++;
		if(k < 0x80) {
			n = k + 1;
			from = p;
			p += n;
		} else {
			n = (k & 0x3F) + 3;
			from = o - *p++;
			if(k & 0x40)
				from -= (u16)*p++ << 8;
			else
				from--;
		}
		do
			*o++ = *from++;
		while(--n);
	}
}

/* the topic from the library just opened */
static u8
topic(const char *subject)
{
	u8 head[HeadSize], name[TopicLen], k;
	u16 dict, n;
	u8 *p;

	memset(name, ' ', sizeof name);
	for(k = 0; subject[k]; k++) {
		if(k == TopicLen)
			return _NOHELP;
		name[k] = (u8)upper(subject[k]);
	}
	if(readat(0, HeadSize, head) != HeadSize || memcmp(head, "MSXHLP\x1A\x01", 8))
		return err ? err : _NOHELP;
	for(k = 0; ; k++) {
		if(k == head[8])
			return _NOHELP;
		if(readat(HeadSize + (u16)k * EntrySize, EntrySize, (u8 *)&t) != EntrySize)
			return err ? err : _NOHELP;
		if(memcmp(t.name, name, TopicLen) == 0)
			break;
	}
	/* the dictionary, which the copies reach, and the text after it; the
	 * packed one at the end of the memory */
	dict = head[9] | (u16)head[10] << 8;
	if((u32)dict + t.size + t.packed > (u16)(top - __end))
		return _NORAM;
	p = top - t.packed;
	if(readat(HeadSize + (u16)head[8] * EntrySize, dict, __end) != dict
	    || readat((u32)t.athigh << 16 | t.at, t.packed, p) != t.packed)
		return err ? err : _NOHELP;
	unpack(p, __end + dict, __end + dict + t.size);
	for(p = __end + dict, n = t.size; n; n--)
		show(*p++);
	return 0;
}

/* the file just opened, up to its end or a Ctrl+Z */
static u8
text(void)
{
	u32 at = 0;
	u16 n, k;

	while((n = readat(at, SecSize, __end)) != 0) {
		for(k = 0; k < n; k++) {
			if(__end[k] == 0x1A)
				return 0;
			if(__end[k] != '\r')
				show(__end[k]);
		}
		at += n;
	}
	return err;
}

/* the HELP item, to path[] */
static void
helpdir(void)
{
	const char *p;

	if(!dos1) {
		r.Words.HL = (int)"HELP";
		r.Words.DE = (int)path;
		r.Bytes.B = sizeof path - 14;
		if(dos(_GENV))
			path[0] = 0;
	} else
		for(p = w->env; *p; p += strlen(p) + 1)
			if(memcmp(p, "HELP=", 5) == 0 && strlen(p) < sizeof path - 14)
				strcpy(path, p + 5);
	if(path[0] == 0)
		strcpy(path, "A:\\HELP");
}

static u8
help(const char *subject)
{
	u8 e, k;

	helpdir();
	k = (u8)strlen(path);
	if(path[k - 1] != '\\' && path[k - 1] != ':')
		path[k++] = '\\';
	strcpy(path + k, "HELP.LIB");
	e = open();
	if(e == 0)
		e = topic(subject);
	if(e != _NOHELP && e != _NOFIL && e != _NODIR)
		return e;
	for(e = 0; subject[e]; e++)
		if(e == 8 || subject[e] == '\\' || subject[e] == ':' || subject[e] == '.'
		    || subject[e] == '*' || subject[e] == '?')
			return _NOHELP;
	strcpy(path + k, subject);
	strcat(path, ".HLP");
	e = open();
	if(e == 0)
		return text();
	return e == _NOFIL || e == _NODIR ? _NOHELP : e;
}

/* whether COMMAND.COM runs in its DOS 1 mode */
static u8
shell1(void)
{
	static const u8 entry[] = WORK_ENTRY_HEAD;
	u8 *j = *(u8 **)6;

	if(memcmp(WORK_ENTRY(j), entry, WORK_ENTRY_LEN))
		return 0;
	w = (struct work *)(WORK_ENTRY(j) + WORK_ENTRY_SIZE);
	/* above this stack (crt0.c); fs.c uses only its two sectors */
	wb = (struct workbuf *)(j - 512 - 2 * SecSize);
	return w->cwdmagic == CwdMagic && w->drive < 8;
}

int
main(char **argv, int argc)
{
	u8 e;

	if(*(u8 *)0xF313 == 0) {	/* the version of the kernel */
		dos1 = 1;
		if(!shell1()) {
			puts1("*** Wrong version of COMMAND.COM\r\n");
			return 0;
		}
		top = (u8 *)wb - StackRoom;
	} else
		top = *(u8 **)6 - StackRoom;
	paging = onscreen();
	if(paging && *(u8 *)0xF3B0 < 40)	/* LINLEN */
		mode40();
	e = help(argc ? argv[0] : "INDEX");
	if(e == 0) {
		crlf();
		return 0;
	}
	if(!dos1)
		return e;		/* COMMAND.COM says what it is */
	puts1(e == _NOHELP ? "*** File for HELP not found"
	      : e == _NORAM ? "*** Not enough memory" : "*** Disk error");
	crlf();
	return 0;
}
