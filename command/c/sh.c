/* The command loop of the DOS 1 mode. A typed line is a command of the
 * table, a drive (B:), or the name of a .COM or .BAT file of the current
 * directory or of the root. */
#include "sh.h"
#include "command_version.h"
#include "../../kernel/version.h"
#include <string.h>

/* The DOS 1 part of COMMAND.COM, linked on its own at 0100h and appended
 * to the full interpreter, which moves it here (START, D1_MOVE).  It
 * starts with this header: the jump, the end of the image and where the
 * image is in the file, which D1_MOVE writes. */
__asm
	.text
	.globl	D1_head
D1_head:
	jp	D1_main
	.dw	__load_end
	.dw	0
__endasm;

#define D1_END		(*(u16 *)0x103)
#define D1_OFFSET	(*(u16 *)0x105)

struct work *w;
struct workbuf *wb;

char *arg[12];
u8 nargs;
u8 tmp[11], tmp2[11];

void
err(u8 e)
{
	puts1(fs_error(e));
	crlf();
}

/* the line in wb->line+2 into words; 0 ends each one */
static void
split(char *p)
{
	nargs = 0;
	for(;;) {
		while(*p == ' ' || *p == '\t')
			p++;
		if(*p == 0 || nargs == 12)
			return;
		arg[nargs++] = p;
		while(*p && *p != ' ' && *p != '\t')
			p++;
		if(*p)
			*p++ = 0;
	}
}

static u8
strncmp1(const char *a, const char *b, u8 n)
{
	for(; n; n--, a++, b++) {
		char x = *a >= 'a' && *a <= 'z' ? *a - 32 : *a;
		char y = *b >= 'a' && *b <= 'z' ? *b - 32 : *b;

		if(x != y)
			return 0;
	}
	return 1;
}

static int
atoi1(const char *s)
{
	int v = 0;

	while(*s >= '0' && *s <= '9')
		v = v * 10 + (*s++ - '0');
	return v;
}

static char *
strstr1(char *s, const char *t)
{
	u8 n = (u8)strlen(t);

	for(; *s; s++)
		if(strncmp1(s, t, n))
			return s;
	return 0;
}

static void
strncpy1(char *d, const char *s, u8 n)
{
	while(--n && *s)
		*d++ = *s++;
	*d = 0;
}

static void
memmove1(char *d, const char *s, u16 n)
{
	while(n--)
		*d++ = *s++;
}

u8
eq(const char *a, const char *b)
{
	for(; *a && *b; a++, b++)
		if((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != *b)
			return 0;
	return *a == 0 && *b == 0;
}

u8
need(u8 n)
{
	if(nargs > n)
		return 1;
	puts1("Required parameter missing");
	crlf();
	return 0;
}

static u8
name1(const char *s, u8 *n)
{
	if(tofcb(s, n))
		return 1;
	err(FsBadName);
	return 0;
}


/* a name, maybe after a path: its directory in *dir */
u8
pathname(const char *s, u16 *dir, u8 *n)
{
	char pre[64], np[64];
	const char *last = s, *p;
	u8 k;

	for(p = s; *p; p++)
		if(*p == '\\' || (*p == ':' && p == s + 1))
			last = p + 1;
	*dir = w->cwd;
	if(last != s) {
		k = (u8)(last - s);
		if(k > sizeof pre - 1)
			k = sizeof pre - 1;
		memcpy(pre, s, k);
		pre[k] = 0;
		if(k > 1 && pre[k - 1] == '\\' && pre[k - 2] != ':')
			pre[k - 1] = 0;
		*dir = walk(pre, np);
		if(*dir == 0xFFFF) {
			puts1("Invalid directory");
			crlf();
			return 0;
		}
	}
	return name1(last, n);
}

/* a directory from a path: \, .., names; ~0 if there is none */
u16
walk(const char *p, char *newpath)
{
	u16 d = w->cwd;
	struct dirent e;
	u16 s, o;
	char part[13];
	u8 k, n;

	strcpy(newpath, (char *)w->path);
	if(p[0] && p[1] == ':') {
		if((u8)((p[0] | 32) - 'a') != w->drive) {
			d = 0;		/* only the directory of the current
					 * drive is kept: another starts at
					 * its root */
			strcpy(newpath, "\\");
		}
		p += 2;
	}
	if(*p == '\\') {
		d = 0;
		strcpy(newpath, "\\");
		p++;
	}
	while(*p) {
		for(k = 0; *p && *p != '\\' && k < 12; )
			part[k++] = *p++;
		part[k] = 0;
		if(*p == '\\')
			p++;
		if(k == 0)
			continue;
		if(strcmp(part, ".") == 0)
			continue;
		if(!tofcb(part, tmp) || fs_find(d, tmp, &e, &s, &o) || !(e.attr & AttrDir))
			return 0xFFFF;
		d = e.cluster;
		if(strcmp(part, "..") == 0) {
			n = (u8)strlen(newpath);
			while(n > 1 && newpath[n - 1] != '\\')
				n--;
			newpath[n > 1 ? n - 1 : 1] = 0;
		} else {
			if(newpath[strlen(newpath) - 1] != '\\')
				strcat(newpath, "\\");
			for(k = 0; part[k]; k++)
				if(part[k] >= 'a' && part[k] <= 'z')
					part[k] -= 32;
			strcat(newpath, part);
		}
	}
	return d;
}

static void
prompt(void)
{
	putch((char)('A' + w->drive));
	putch(':');
	puts1((char *)w->path);
	putch('>');
}

void
two(u16 v)
{
	putch((char)('0' + v / 10 % 10));
	putch((char)('0' + v % 10));
}

static void
c_echo(void)
{
	u8 k;

	if(nargs == 2 && eq(arg[1], "OFF")) {
		w->echo = 0;
		return;
	}
	if(nargs == 2 && eq(arg[1], "ON")) {
		w->echo = 1;
		return;
	}
	for(k = 1; k < nargs; k++) {
		puts1(arg[k]);
		if(k + 1 < nargs)
			putch(' ');
	}
	crlf();
}

/* the environment: NAME=VALUE items */
char *
getenv1(const char *name)
{
	char *p = w->env;
	u8 n = (u8)strlen(name);

	for(; *p; p += strlen(p) + 1)
		if(strncmp1(p, name, n) && p[n] == '=')
			return p + n + 1;
	return 0;
}

void
setenv1(const char *name, const char *val)
{
	char *p = w->env, *q;
	u8 n = (u8)strlen(name);
	u16 used;

	for(; *p; p += strlen(p) + 1)
		if(strncmp1(p, name, n) && p[n] == '=') {
			q = p + strlen(p) + 1;
			memmove1(p, q, (u16)(w->env + sizeof w->env - q));
			break;
		}
	if(*val == 0)
		return;
	for(p = w->env; *p; p += strlen(p) + 1)
		;
	used = (u16)(p - w->env);
	if(used + n + strlen(val) + 3 > sizeof w->env) {
		puts1("Out of environment space");
		crlf();
		return;
	}
	strcpy(p, name);
	for(q = p; *q; q++)
		if(*q >= 'a' && *q <= 'z')
			*q -= 32;
	p[n] = '=';
	strcpy(p + n + 1, val);
	p[n + 1 + strlen(val) + 1] = 0;
}

/* SET, SET NAME=VALUE (SET NAME= takes it out) */
static void
setline(char *p)
{
	char *eq;

	while(*p == ' ')
		p++;
	if(*p == 0) {
		for(p = w->env; *p; p += strlen(p) + 1) {
			puts1(p);
			nl();
		}
		return;
	}
	for(eq = p; *eq && *eq != '='; eq++)
		;
	if(*eq == 0) {
		char *v = getenv1(p);

		if(v) {
			puts1(v);
			crlf();
		}
		return;
	}
	*eq = 0;
	while(eq > p && eq[-1] == ' ')
		*--eq = 0;
	setenv1(p, eq + 1 + (eq[1] == 0 ? 0 : 0));
}

static char setbuf[LineMax + 1];

static void
c_set(void)
{
	u8 k;

	setbuf[0] = 0;
	paged(nargs == 2 && eq(arg[1], "/P"));
	if(nargs == 2 && eq(arg[1], "/P"))
		nargs = 1;
	for(k = 1; k < nargs; k++) {
		if(k > 1)
			strcat(setbuf, " ");
		strcat(setbuf, arg[k]);
	}
	setline(setbuf);
}

static void c_rem(void) { }
static void c_cls(void) { putch(12); }
/* VER: what the system that runs says of itself, as the full COMMAND.COM
 * shows it: the MSX generation from MSXVER (002Dh of the BIOS ROM), the
 * CPU (GETCPU on a turbo R, a Z80 on the others), the kernel and the
 * MSX-DOS API from _DOSVER - which only this system's kernel has in its
 * MSX-DOS 1 mode, the others of DOS 1 do not -, and the
 * version of this program from its build.  (The BIOS has no version of
 * its own to show: MSXVER is the generation.) */
u8 rdslt_bios(u16 addr);
u8 rdslt(u8 slot, u16 addr);
u8 getcpu(void);
void dosver(void);
extern u16 dv_bc, dv_ix, dv_iy;

__asm
	.text
	.globl	rdslt_bios, rdslt, getcpu, dosver, dv_bc, dv_ix, dv_iy
; u8 rdslt_bios(u16 addr): the byte at addr in the slot of the BIOS
rdslt_bios:
	pop	de
	pop	hl
	push	hl
	push	de
	ld	a,(0xFCC1)	; EXPTBL: the slot of the BIOS
	jr	rdslt_a

; u8 rdslt(u8 slot, u16 addr): the byte at addr in a slot
rdslt:
	pop	de
	pop	bc		; C := the slot
	pop	hl
	push	hl
	push	bc
	push	de
	ld	a,c
rdslt_a:
	call	0x000C		; RDSLT
	ei
	ld	l,a
	ld	h,0
	ret

; u8 getcpu(void): GETCPU of a turbo R BIOS
getcpu:
	push	ix
	push	iy
	ld	iy,(0xFCC0)	; IYh := the slot of the BIOS
	ld	ix,0x0183	; GETCPU
	call	0x001C		; CALSLT
	ei
	pop	iy
	pop	ix
	ld	l,a
	ld	h,0
	ret

; void dosver(void): _DOSVER with the magic numbers
dosver:
	push	ix
	push	iy
	ld	b,0x5A
	ld	hl,0x1234
	ld	de,0xABCD
	ld	ix,0
	ld	c,0x6F
	call	5
	ld	(dv_bc),bc
	ld	(dv_ix),ix
	ld	(dv_iy),iy
	pop	iy
	pop	ix
	ret
dv_bc:	.dw	0
dv_ix:	.dw	0
dv_iy:	.dw	0
__endasm;

static void
dec(u8 v)
{
	putnum(v, 1);
}

extern u16 d1kernel;	/* the DOS 1 kernel of this system, a page; 0: the
			 * one of the Disk ROM */

static void
c_ver(void)
{
	static const char *const gens[] = { "MSX1", "MSX2", "MSX2+", "MSX turboR" };
	static const char *const cpus[] = { "Z80", "R800-ROM", "R800-RAM" };
	u8 g = rdslt_bios(0x2D), c = 0, k;
	u8 dos2 = *(u8 *)0xF313 != 0, asks = dos2;	/* DOS_VER */

	/* A DOS 1 kernel does not check the function number: _DOSVER is
	 * asked only of one known to have it, the kernel of this system in
	 * its MSX-DOS 1 mode, whose banks all say "DOS3" at 407Bh of the
	 * master disk ROM (its slot at F348h) */
	if(!dos2) {
		for(k = 0; k < 4 && rdslt(*(u8 *)0xF348, 0x407B + k) == (u8)"DOS3"[k]; k++)
			;
		asks = k == 4;
	}

	puts1("MSX-DOS System Information");
	crlf();
	crlf();
	puts1("Hardware:");
	crlf();
	puts1("  MSX    : ");
	puts1(g < 4 ? gens[g] : "Unknown");
	crlf();
	puts1("  CPU    : ");
	if(g >= 3)
		c = getcpu();
	puts1(g < 3 ? "Z80" : c < 3 ? cpus[c] : "Unknown");
	crlf();
	crlf();
	puts1("Operating System:");
	crlf();
	puts1("  Kernel : ");
	if(asks)
		dosver();
	if(d1kernel) {		/* the same system, its DOS 1 kernel */
		dec(MAIN_MSXDOS_VERSION);
		putch('.');
		dec(SEC_MSXDOS_VERSION_HIGH);
		puts1(" (MSX-DOS 1 mode)");
	} else if(asks && dv_ix >> 8 == 1) {
		dec((u8)dv_ix);
		putch('.');
		dec((u8)(dv_iy >> 8));
		if((u8)dv_iy) {
			putch('.');
			dec((u8)dv_iy);
		}
		if(!dos2)
			puts1(" (MSX-DOS 1 mode)");
	} else
		puts1("Not available");
	crlf();
	puts1("  DOS API: MSX-DOS ");
	if(asks) {
		dec((u8)(dv_bc >> 8));
		putch('.');
		putch((char)('0' + (dv_bc >> 4 & 15)));
		putch((char)('0' + (dv_bc & 15)));
	} else
		putch('1');
	crlf();
	puts1("  Shell  : " COMMAND_VERSION);
	crlf();
	crlf();
	puts1("TYPE COMMAND.COM for more details");
	crlf();
}

static void
c_pause(void)
{
	u8 k;

	if(nargs > 1) {
		for(k = 1; k < nargs; k++) {
			puts1(arg[k]);
			putch(' ');
		}
		crlf();
	}
	puts1("Press any key to continue ");
	getkey();
	crlf();
}

/* BASIC does not return through the C call frame.  Page 1 contains DOS RAM
 * while COMMAND.COM is running, so the Disk ROM must be restored before its
 * warm entry at 4022h is used.  This is the same transition used by the full
 * command interpreter and by MSXDOS.SYS on an error path. */
void basic_go(void);
void d1vectors(void);
/* BASIC [file]: the Disk ROM enters BASIC as from DOS, running the file
 * named in the command tail at 0080h, if any */
static void
c_basic(void)
{
	u8 *t = (u8 *)0x81;
	u8 k;

	for(k = 1; k < nargs; k++) {
		const char *a = arg[k];

		if(k > 1)
			*t++ = ' ';
		while(*a && t < (u8 *)0xFF)
			*t++ = (u8)*a++;
	}
	*(u8 *)0x80 = (u8)(t - (u8 *)0x81);
	*t = 0;
	basic_go();
}

__asm
	.text
	.globl	basic_go
basic_go:
	ld	sp,0xF51F	; safe BIOS work-area stack
	call	bas_rom
	ld	a,0xFF		; NOTFIRST: DOS has started, so the Disk ROM
	ld	(0xF340),a	; enters BASIC as from DOS, without the
				; first-boot AUTOEXEC.BAS and date prompt
	ld	hl,0x4022	; BASENT in the Disk ROM
	push	hl		; the RET from $DOSON enters the newly mapped ROM
	jp	0xF368		; this code itself disappears with page 1 RAM
bas_rom:
	ld	hl,(d1kernel)	; our DOS 1 kernel gives the disks back
	ld	a,h
	or	a
	ret	z
	ld	l,9		; D1K_REMOVE (sys/sys.h)
	jp	(hl)
	.globl	d1kernel, d1vectors
; void d1vectors(void): its error routines, not the ones of the last program
d1vectors:
	ld	hl,(d1kernel)
	ld	l,15		; D1K_VECTORS
	jp	(hl)
d1kernel:
	.dw	0
__endasm;

static void c_shift(void);
static void c_end(void);

static const struct {
	const char *name;
	void (*f)(void);
} cmds[] = {
	{ "DIR", c_dir }, { "DIRB", c_dirb }, { "CD", c_cd }, { "CHDIR", c_cd },
	{ "CDD", c_cdd }, { "MD", c_md }, { "MKDIR", c_md },
	{ "RD", c_rd }, { "RMDIR", c_rd }, { "REN", c_ren }, { "RENAME", c_ren },
	{ "RNDIR", c_rndir }, { "DEL", c_del }, { "ERASE", c_del },
	{ "ERA", c_del }, { "TYPE", c_type }, { "COPY", c_copy },
	{ "CONCAT", c_concat }, { "MOVE", c_move }, { "MVDIR", c_mvdir },
	{ "ATTRIB", c_attrib }, { "ATDIR", c_atdir }, { "VOL", c_vol },
	{ "FREE", c_free }, { "PATH", c_path }, { "CDPATH", c_cdpath },
	{ "CLS", c_cls }, { "MODE", c_mode }, { "VER", c_ver },
	{ "ECHO", c_echo }, { "ECHOS", c_echos }, { "REM", c_rem },
	{ "PAUSE", c_pause }, { "BASIC", c_basic }, { "SET", c_set },
	{ "BEEP", c_beep }, { "DATE", c_date }, { "TIME", c_time },
	{ "SHIFT", c_shift }, { "END", c_end }, { "EXIT", c_end },
	{ "PUSHD", c_pushd }, { "POPD", c_popd }, { "COLOR", c_color },
	{ "FORMAT", c_format }, { "VERIFY", c_verify }, { "HERTZ", c_hertz },
	{ "RESET", c_reset }, { "MEM", c_mem }, { "MEMORY", c_mem },
};

/* the code that loads a program over this one and runs it: HL = the
 * list (drive, sectors per cluster, then the first sector of each
 * cluster, ended by 0). It does not depend on where it is. */
__asm
	.text
loader:
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	inc	hl
	ld	de,0x100
ld_next:
	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,d
	or	e
	jr	z,ld_run
	ex	(sp),hl		; HL = where, (SP) = the list
	push	de		; the sector
	push	bc
	push	hl
	ex	de,hl
	ld	c,0x1A		; there
	call	5
	pop	hl
	pop	bc
	pop	de
	push	bc
	push	hl
	ld	l,c		; the drive
	ld	h,b		; a cluster of sectors
	ld	c,0x2F
	call	5
	pop	hl
	pop	bc
	ld	a,b		; on by the cluster: 2 pages of 256
	add	a,a		; bytes a sector
	add	a,h
	ld	h,a
	ex	de,hl
	pop	hl
	jr	ld_next
ld_run:
	pop	de
	ld	de,0x80
	ld	c,0x1A
	call	5
	ld	sp,(6)		; its stack: the end of its memory
	ld	hl,0
	push	hl
	jp	0x100
loader_end:

	.globl	runloader
; void runloader(u8 *code, u16 *list, u16 sp)
runloader:
	pop	bc
	pop	de		; the code
	pop	hl		; HL = the list
	pop	bc
	ex	de,hl
	push	hl
	pop	ix		; the code
	ld	h,b
	ld	l,c
	ld	sp,hl
	ex	de,hl
	jp	(ix)
	.globl	loader_start, loader_stop
loader_start	= loader
loader_stop	= loader_end
__endasm;

extern u8 loader_start[], loader_stop[];
void runloader(u8 *code, u16 *list, u16 sp);

static u8 batch(const struct dirent *e, u16 dir);

/* run NAME.COM or NAME.BAT (NAME.EXT as it is) of the current directory
 * or of the root */
static u8
findprog(struct dirent *e, u16 *dir)
{
	static const char ext[2][4] = { "COM", "BAT" };
	u8 hadext = tmp[8] != ' ', d, x;
	u16 s, o;

	for(d = 0; d < 2; d++) {
		*dir = d ? 0 : w->cwd;
		if(d && w->cwd == 0)
			break;
		for(x = 0; x < 2; x++) {
			if(!hadext)
				memcpy(tmp + 8, ext[x], 3);
			else if(x)
				break;
			if(fs_find(*dir, tmp, e, &s, &o) == FsOk && !(e->attr & AttrDir))
				return 1;
		}
		if(!hadext)
			memset(tmp + 8, ' ', 3);
	}
	return 0;
}

/* pathname, with the drive of the path in use */
static u8
progpath(const char *s, u16 *dir)
{
	u8 r = fs_use(s[1] == ':' ? (u8)((s[0] | 32) - 'a') : w->drive);

	if(r) {
		puts1("*** ");
		puts1(fs_error(r));
		crlf();
		return 0;
	}
	return pathname(s, dir, tmp);
}

static u8
program(void)
{
	struct dirent e;
	u16 c, n = 1, dir, *list;
	u8 k, *t;

	{
		const char *p, *last = arg[0];

		for(p = arg[0]; *p; p++)
			if(*p == '\\' || *p == ':')
				last = p + 1;
		if(last != arg[0]) {
			/* a path: only there */
			u16 d;
			u16 s, o;

			if(!progpath(arg[0], &d))
				return 1;
			if(tmp[8] == ' ')
				memcpy(tmp + 8, "COM", 3);
			if(fs_find(d, tmp, &e, &s, &o) || (e.attr & AttrDir)) {
				memcpy(tmp + 8, "BAT", 3);
				if(fs_find(d, tmp, &e, &s, &o) || (e.attr & AttrDir))
					return 0;
			}
			dir = d;
		} else if(!tofcb(arg[0], tmp) || !findprog(&e, &dir)) {
			/* the directories of PATH, one by one */
			char *pp = getenv1("PATH"), one[LineMax + 1];
			u8 k2;
			u16 d2, s2, o2;

			for(;;) {
				if(pp == 0 || *pp == 0)
					return 0;
				for(k2 = 0; *pp && *pp != ';' && k2 < 60; )
					one[k2++] = *pp++;
				if(*pp == ';')
					pp++;
				if(k2 == 0)
					continue;
				if(one[k2 - 1] != '\\')
					one[k2++] = '\\';
				one[k2] = 0;
				strcat(one, arg[0]);
				if(!progpath(one, &d2))
					continue;
				if(tmp[8] == ' ')
					memcpy(tmp + 8, "COM", 3);
				if(fs_find(d2, tmp, &e, &s2, &o2) == FsOk && !(e.attr & AttrDir)) {
					dir = d2;
					break;
				}
				memcpy(tmp + 8, "BAT", 3);
				if(fs_find(d2, tmp, &e, &s2, &o2) == FsOk && !(e.attr & AttrDir)) {
					dir = d2;
					break;
				}
			}
		}
	}
	if(tmp[8] == 'B')
		return batch(&e, dir);
	/* the command line, from after the name, to 0080h */
	t = (u8 *)0x81;
	for(k = 1; k < nargs; k++) {
		*t++ = ' ';
		strcpy((char *)t, arg[k]);
		t += strlen(arg[k]);
	}
	*(u8 *)0x80 = (u8)(t - (u8 *)0x81);
	*t = 0;
	/* the clusters, and room for the program and a little stack below
	 * the DOS entry */
	if(e.size > (u32)(*(u16 *)6 - 0x100 - 128)) {
		puts1("Not enough memory");
		crlf();
		return 1;
	}
	/* the program may be read over everything of this one: the list and
	 * the loader are out of its way */
	list = (u16 *)LoadList;
	list[0] = (u16)fs_spc() << 8 | fs_drive();
	for(c = e.cluster; c && n < MaxClusters - 1; c = fs_nextcl(c))
		list[n++] = fs_secof(c);
	list[n] = 0;
	memcpy(list + MaxClusters, loader_start,
	       (u16)(loader_stop - loader_start));
	bdos(0x0E, w->drive, 0);	/* its default drive */
	runloader((u8 *)(list + MaxClusters), list, LoadStack);
	return 1;
}

static void run(char *line);
static u8 batchline(char *out);
static u8 eq1(const char *line, const char *word);

/* a line of a batch file: %0 to %9 by the words it was started with */
static void
expand(char *out, const char *in)
{
	u8 k;
	char *a, *end = out + LineMax;

	while(*in && out < end) {
		if(*in == '%' && in[1] >= '0' && in[1] <= '9') {
			k = (u8)(in[1] - '0');
			in += 2;
			if(k >= w->batch.nargs)
				continue;
			for(a = (char *)w->batch.args; k; k--)
				a += strlen(a) + 1;
			while(*a && out < end)
				*out++ = *a++;
			continue;
		}
		*out++ = *in++;
	}
	*out = 0;
}

/* the next line of the batch file; 0 at its end */
static u8
readline1(char *out)
{
	struct dirent e;
	u16 s, o, c, pos = w->batch.pos, k;
	char raw[LineMax + 1];
	u8 n = 0, b;

	if(fs_find(w->batch.dir, w->batch.name, &e, &s, &o))
		return 0;
	for(;;) {
		if(pos >= e.size)
			break;
		c = e.cluster;
		for(k = pos / (fs_spc() * SecSize); k && c; k--)
			c = fs_nextcl(c);
		if(c == 0)
			break;
		fs_readsec(fs_secof(c) + (u8)(pos / SecSize % fs_spc()), wb->sec);
		b = wb->sec[pos % SecSize];
		pos++;
		if(b == 0x1A)
			break;
		if(b == '\n')
			break;
		if(b != '\r' && n < LineMax)
			raw[n++] = (char)b;
	}
	if(n == 0 && pos >= e.size) {
		w->batch.pos = pos;
		return 0;
	}
	raw[n] = 0;
	w->batch.pos = pos;
	expand(out, raw);
	return 1;
}

static u8
batchline(char *out)
{
	u8 r;

	if(fs_use(w->batch.drive))
		return 0;
	r = readline1(out);
	fs_use(w->drive);
	return r;
}

static u8
batch(const struct dirent *e, u16 dir)
{
	u8 k, *a = w->batch.args;

	memcpy(w->batch.name, e->name, 11);
	w->batch.dir = dir;
	w->batch.drive = fs_drive();
	w->batch.pos = 0;
	for(k = 0; k < nargs && a + strlen(arg[k]) + 1 < w->batch.args + sizeof w->batch.args; k++) {
		strcpy((char *)a, arg[k]);
		a += strlen(arg[k]) + 1;
	}
	/* Only advertise arguments that were actually saved.  Otherwise an
	 * expansion of the first omitted %n walks beyond the argument area. */
	w->batch.nargs = k;
	w->batch.magic = BatchMagic;
	w->gosubs = 0;
	w->iffdepth = w->iffskip = 0;
	return 1;
}

/* SHIFT [/n]: %n goes, the ones after it move down (%0 by default) */
static void
c_shift(void)
{
	u8 n = 0, k, *a = w->batch.args, *b;
	u16 len;

	if(w->batch.magic != BatchMagic)
		return;
	if(nargs > 1) {
		if(arg[1][0] != '/' || arg[1][1] < '0' || arg[1][1] > '9') {
			puts1("*** Invalid parameter");
			crlf();
			return;
		}
		n = (u8)atoi1(arg[1] + 1);
	}
	if(n >= w->batch.nargs)
		return;
	for(k = 0; k < n; k++)
		a += strlen((char *)a) + 1;
	b = a + strlen((char *)a) + 1;
	len = (u16)(w->batch.args + sizeof w->batch.args - b);
	memmove1((char *)a, (char *)b, len);
	w->batch.nargs--;
}

/* END, EXIT: the batch file stops here */
static void
c_end(void)
{
	w->batch.magic = 0;
}

/* the words arg[from..] as one line again */
static void
rest(char *out, u8 from)
{
	u8 k;

	*out = 0;
	for(k = from; k < nargs; k++) {
		if(k > from)
			strcat(out, " ");
		strcat(out, arg[k]);
	}
}

/* GOTO: the batch file goes on after the line ":label" */
static void
c_goto(void)
{
	char want[LineMax + 1], line[LineMax + 1];

	if(w->batch.magic != BatchMagic || !need(1))
		return;
	strcpy(want, arg[1][0] == ':' ? arg[1] + 1 : arg[1]);
	w->batch.pos = 0;
	while(batchline(line)) {
		char *p = line;

		while(*p == ' ')
			p++;
		if(*p == ':' && eq1(p + 1, want))
			return;
	}
	puts1("Label not found");
	crlf();
	w->batch.magic = 0;
}

/* a condition of IF and IFF from arg[*k]: [NOT] EXIST name | ERRORLEVEL n
 * | a==b, joined by AND, OR or XOR, and an optional THEN after them; 1 or
 * 0, and 0xFF (said) when it is not one */
static u8
cond(u8 *k)
{
	u8 yes = 0, one, not, op = 0;
	char *eqs;
	struct dirent e;
	u16 d, s, o;

	fs_setdrive(w->drive);
	for(;;) {
		not = 0;
		if(*k < nargs && eq(arg[*k], "NOT"))
			not = 1, (*k)++;
		if(*k + 1 < nargs && eq(arg[*k], "EXIST")) {
			one = fs_mount() == FsOk && pathname(arg[*k + 1], &d, tmp) &&
				fs_find(d, tmp, &e, &s, &o) == FsOk;
			*k += 2;
		} else if(*k + 1 < nargs && eq(arg[*k], "ERRORLEVEL")) {
			one = 0 >= atoi1(arg[*k + 1]);	/* a DOS 1 kernel has no codes */
			*k += 2;
		} else if(*k < nargs && (eqs = strstr1(arg[*k], "==")) != 0) {
			*eqs = 0;
			one = strcmp(arg[*k], eqs + 2) == 0;
			*eqs = '=';
			(*k)++;
		} else if(*k + 2 < nargs && strcmp(arg[*k + 1], "==") == 0) {
			one = strcmp(arg[*k], arg[*k + 2]) == 0;
			*k += 3;
		} else {
			puts1("*** Syntax error");
			crlf();
			return 0xFF;
		}
		one ^= not;
		yes = op == 0 ? one : op == 1 ? yes & one : op == 2 ? yes | one : yes ^ one;
		if(*k < nargs && eq(arg[*k], "AND"))
			op = 1;
		else if(*k < nargs && eq(arg[*k], "OR"))
			op = 2;
		else if(*k < nargs && eq(arg[*k], "XOR"))
			op = 3;
		else
			break;
		(*k)++;
	}
	if(*k < nargs && eq(arg[*k], "THEN"))
		(*k)++;
	return yes;
}

/* IF condition [THEN] command */
static void
c_if(void)
{
	u8 k = 1, yes = cond(&k);
	char cmd[LineMax + 1];

	if(yes == 1 && k < nargs) {
		rest(cmd, k);
		run(cmd);
	}
}

/* IFF condition [THEN]: the lines up to ELSE or ENDIFF run when it is
 * true, the ones from ELSE to ENDIFF when not; the blocks nest */
static void
c_iff(void)
{
	u8 k = 1, yes;

	if(w->iffdepth == 8) {
		puts1("*** Too many nested IFF");
		crlf();
		return;
	}
	yes = cond(&k);
	if(yes == 0xFF)
		return;
	w->iffdepth++;
	if(!yes)
		w->iffskip = w->iffdepth;
}

/* while lines are skipped only the block structure counts: 1 when the
 * line is taken by it */
static u8
iffline(void)
{
	if(eq(arg[0], "IFF")) {
		if(w->iffskip) {
			if(w->iffdepth < 8)
				w->iffdepth++;
			return 1;
		}
		c_iff();
		return 1;
	}
	if(eq(arg[0], "ELSE")) {
		if(w->iffdepth == 0)
			return 1;
		if(w->iffskip == 0)
			w->iffskip = w->iffdepth;
		else if(w->iffskip == w->iffdepth)
			w->iffskip = 0;
		return 1;
	}
	if(eq(arg[0], "ENDIFF")) {
		if(w->iffdepth == 0)
			return 1;
		if(w->iffskip == w->iffdepth)
			w->iffskip = 0;
		w->iffdepth--;
		return 1;
	}
	if(eq(arg[0], "THEN"))
		return 1;
	return w->iffskip != 0;
}

/* GOSUB label: the batch file goes on after it, and RETURN comes back */
static void
c_gosub(void)
{
	u16 pos = w->batch.pos;

	if(w->batch.magic != BatchMagic || !need(1))
		return;
	if(w->gosubs == sizeof w->gosub / sizeof w->gosub[0]) {
		puts1("*** Too many nested GOSUB");
		crlf();
		return;
	}
	c_goto();
	if(w->batch.magic == BatchMagic)
		w->gosub[w->gosubs++] = pos;
}

static void
c_return(void)
{
	if(w->batch.magic != BatchMagic)
		return;
	if(w->gosubs == 0) {
		puts1("*** RETURN without GOSUB");
		crlf();
		return;
	}
	w->batch.pos = w->gosub[--w->gosubs];
}

/* FOR %x IN (a b c) DO command: the command once for each item, %x
 * (%%x in a batch file) being it */
static void
c_for(void)
{
	char var[4], set[LineMax + 1], cmd[LineMax + 1], one[LineMax + 1];
	char *p, *q, *item;
	u8 k, d;

	if(nargs < 6 || !eq(arg[2], "IN")) {
		puts1("Syntax error");
		crlf();
		return;
	}
	strncpy1(var, arg[1][1] == '%' ? arg[1] + 1 : arg[1], sizeof var);
	set[0] = 0;
	for(k = 3; k < nargs && !eq(arg[k], "DO"); k++) {
		if(set[0])
			strcat(set, " ");
		strcat(set, arg[k]);
	}
	if(k >= nargs - 1 || set[0] != '(') {
		puts1("Syntax error");
		crlf();
		return;
	}
	d = k + 1;
	rest(cmd, d);
	for(p = set + 1; *p; ) {
		while(*p == ' ' || *p == ',' || *p == ')')
			p++;
		if(*p == 0)
			break;
		item = p;
		while(*p && *p != ' ' && *p != ',' && *p != ')')
			p++;
		if(*p)
			*p++ = 0;
		/* the command with the variable as the item */
		one[0] = 0;
		for(q = cmd; *q; ) {
			if(q[0] == '%' && q[1] == '%' && q[2] == var[1] && var[0] == '%') {
				strcat(one, item);
				q += 3;
			} else if(q[0] == var[0] && q[1] == var[1]) {
				strcat(one, item);
				q += 2;
			} else {
				char c[2] = { *q++, 0 };

				strcat(one, c);
			}
		}
		run(one);
	}
}

static void
run(char *line)
{
	u8 k;

	split(line);
	if(nargs == 0 || arg[0][0] == ':' || iffline())
		return;
	if(eq(arg[0], "GOSUB")) {
		c_gosub();
		return;
	}
	if(eq(arg[0], "RETURN")) {
		c_return();
		return;
	}
	if(eq(arg[0], "IF")) {
		c_if();
		return;
	}
	if(eq(arg[0], "FOR")) {
		c_for();
		return;
	}
	if(eq(arg[0], "GOTO")) {
		c_goto();
		return;
	}
	if(arg[0][1] == ':' && arg[0][2] == 0) {
		fs_setdrive((u8)((arg[0][0] | 32) - 'a'));
		if(fs_mount())
			fs_setdrive(0);
		w->drive = fs_drive();
		w->cwd = 0;
		strcpy((char *)w->path, "\\");
		return;
	}
	fs_setdrive(w->drive);	/* a command may leave another in use */
	if(fs_mount()) {
		puts1("Disk error");
		crlf();
		return;
	}
	for(k = 0; k < sizeof cmds / sizeof cmds[0]; k++)
		if(eq(arg[0], cmds[k].name)) {
			cmds[k].f();
			return;
		}
	if(!program()) {
		puts1("Bad command or file name");
		crlf();
	}
}

static u8
eq1(const char *line, const char *word)
{
	for(; *word; word++, line++)
		if((*line >= 'a' && *line <= 'z' ? *line - 32 : *line) != *word)
			return 0;
	return *line == 0 || *line == ' ' || *line == '=';
}

/* CONFIG.SYS of the boot disk, once: REM, ECHO, and what only a DOS 2
 * kernel has, which is taken and does nothing here */
static void
config(void)
{
	struct dirent e;
	u16 s, o;
	char line[LineMax + 1];

	tofcb("CONFIG.SYS", tmp);
	if(fs_mount() || fs_find(0, tmp, &e, &s, &o))
		return;
	memcpy(w->batch.name, tmp, 11);
	w->batch.dir = 0;
	w->batch.drive = fs_drive();
	w->batch.pos = 0;
	w->batch.nargs = 0;
	while(batchline(line)) {
		char *p = line;

		while(*p == ' ')
			p++;
		if(*p == 0 || eq1(p, "REM"))
			continue;
		if(eq1(p, "ECHO")) {
			puts1(p + 5 <= p + strlen(p) ? p + 5 : "");
			crlf();
			continue;
		}
		if(eq1(p, "SET")) {
			setline(p + 3);
			continue;
		}
		if(eq1(p, "PATH")) {
			char *v = p + 4;

			while(*v == ' ' || *v == '=')
				v++;
			setenv1("PATH", v);
			continue;
		}
		if(eq1(p, "BUFFERS") || eq1(p, "FILES") || eq1(p, "SHELL") || eq1(p, "DEVICE"))
			continue;
		puts1("CONFIG.SYS: unrecognized: ");
		puts1(p);
		crlf();
	}
}

void shell(void);
void start1(void);

void
shell(void)
{
	u8 first = *(u8 *)0x80 == 0xFF;
	char line[LineMax + 1];

	if(w->cwdmagic != CwdMagic || first) {
		w->cwd = 0;
		strcpy((char *)w->path, "\\");
		w->cwdmagic = CwdMagic;
		w->echo = 1;
		w->batch.magic = 0;
		w->iffdepth = w->iffskip = 0;
		w->pushd[0] = 0;
		w->env[0] = 0;
		w->drive = bdos(0x19, 0, 0);
	}
	fs_setdrive(w->drive);	/* the one of w->cwd */
	if(first) {
		config();
		tofcb("AUTOEXEC.BAT", tmp);
		{
			struct dirent e;
			u16 s, o;

			nargs = 1;
			arg[0] = "AUTOEXEC";
			if(fs_mount() == FsOk && fs_find(0, tmp, &e, &s, &o) == FsOk)
				batch(&e, 0);
		}
	}
	for(;;) {
		if(w->batch.magic == BatchMagic) {
			if(fs_mount() == FsOk && batchline(line)) {
				if(w->echo && line[0] != '@' && w->iffskip == 0) {
					prompt();
					puts1(line);
					crlf();
				}
				run(line[0] == '@' ? line + 1 : line);
				continue;
			}
			w->batch.magic = 0;
			w->iffdepth = w->iffskip = 0;
		}
		prompt();
		wb->line[0] = LineMax;
		bdos(0x0A, (u16)wb->line, 0);
		crlf();
		wb->line[2 + wb->line[1]] = 0;
		strcpy(line, (char *)wb->line + 2);
		run(line);
	}
}

/* START comes here: the work area at the top of the TPA, which (0006h)
 * gives, kept out of the reach of the programs (the DOS entry at 0005h
 * jumps through its first bytes, and (0006h) then points there).  It has
 * to be above all of COMMAND.COM too, or loading it again after a
 * program would overwrite the work area. */
__asm
	.text
	.globl	D1_main, main
D1_main:
main:			; the support routines of the compiler name it
	ld	hl,__load_end	; the variables of the C code start at zero
clr:
	ld	de,__end
	ld	a,l
	cp	e
	jr	nz,clr1
	ld	a,h
	cp	d
	jr	z,clr2
clr1:
	ld	(hl),0
	inc	hl
	jr	clr
clr2:
	call	start1
	jp	0
__endasm;

/* The warm start (0000h) of the DOS 1 mode, copied to w->reload: it reads
 * the DOS 1 part of COMMAND.COM again, to 0100h, if the file is still the
 * one last read whole (same size, date and time), and starts it; otherwise
 * it gives (0006h) and 0000h back to the system, whose warm start reads all
 * of the file (that also overwrites the work area, which START makes
 * again).  0080h = FEh tells the shell it came this way.  The FCB is in
 * wb->sec, free by then.  The operands at RL_* are patched; the rest does
 * not depend on where it is. */
void reload_code(void);
extern u8 reload_end[], rl_kernel[], rl_warm[], rl_sp[], rl_fcb[];
extern u8 rl_name_op[], rl_stamp[], rl_off[], rl_len[], rl_name[];

__asm
	.text
	.globl	reload_code, reload_end, rl_kernel, rl_warm, rl_sp, rl_fcb
	.globl	rl_name_op, rl_stamp, rl_off, rl_len, rl_name
reload_code:
	jr	rl_go
rl_fail:
	.db	0x21		; ld hl,the kernel entry
rl_kernel:
	.dw	0
	ld	(6),hl
	.db	0x21		; ld hl,the warm start replaced
rl_warm:
	.dw	0
	ld	(1),hl
	jp	(hl)
rl_go:
	.db	0x31		; ld sp,the stack of the shell
rl_sp:
	.dw	0
	ld	e,0		; the default drive, which a program may
	ld	c,0x0E		; have changed: that of COMMAND.COM
	call	5
	.db	0xDD, 0x21	; ld ix,the FCB
rl_fcb:
	.dw	0
	push	ix
	pop	hl
	ld	b,37
rl_clr:
	ld	(hl),0		; drive 0: the default one
	inc	hl
	djnz	rl_clr
	push	ix
	pop	de
	inc	de
	.db	0x21		; ld hl,rl_name in w->reload
rl_name_op:
	.dw	0
	ld	c,11
	ldir
	push	ix
	pop	de
	push	ix		; (a DOS 1 kernel may not keep IX)
	ld	c,0x0F		; open
	call	5
	pop	ix
	inc	a
	jr	z,rl_fail
	push	ix
	pop	de
	ld	hl,16
	add	hl,de
	ex	de,hl		; DE := size, date and time
	.db	0x21		; ld hl,w->stamp: as they were
rl_stamp:
	.dw	0
	ld	b,8
rl_cmp:
	ld	a,(de)
	cp	(hl)
	jr	nz,rl_fail
	inc	hl
	inc	de
	djnz	rl_cmp
	ld	(ix+14),1	; one-byte records
	ld	(ix+15),0
	.db	0x21		; ld hl,the offset of the part
rl_off:
	.dw	0
	ld	(ix+33),l
	ld	(ix+34),h
	ld	de,0x100
	push	ix
	ld	c,0x1A		; set DTA
	call	5
	pop	ix
	push	ix
	pop	de
	.db	0x21		; ld hl,its length
rl_len:
	.dw	0
	ld	c,0x27		; random block read
	call	5
	or	a
	jr	nz,rl_fail
	ld	a,(0xF342)	; RAMAD1: RAM in page 1, as the
	ld	h,0x40		; warm start of MSXDOS.SYS leaves it
	call	0x24
	ei
	ld	a,0xFE
	ld	(0x80),a
	jp	0x100
rl_name:
	.ascii	"COMMAND COM"
reload_end:
__endasm;

#define RL(op)	(*(u16 *)(w->reload + ((op) - (u8 *)reload_code)))

/* the warm start that reads only this part, on a DOS 1 kernel; `kernel`
 * is the entry 0005h had before the shell */
static void
mkreload(u16 kernel)
{
	u16 n = (u16)(reload_end - (u8 *)reload_code);

	if(n > sizeof w->reload || *(u8 *)0xF313)
		return;		/* a DOS 2 kernel ends programs its own way */
	if(*(u8 *)0x80 != 0xFE) {
		/* read whole: what the file is now */
		memset(wb->sec, 0, 37);
		memcpy(wb->sec + 1, "COMMAND COM", 11);
		if(bdos(0x0F, (u16)wb->sec, 0) == 0)
			memcpy(w->stamp, wb->sec + 16, 8);
		else
			memset(w->stamp, 0xFF, 8);
		w->d1off = D1_OFFSET;
	}
	memcpy(w->reload, (u8 *)reload_code, n);
	if(*(u16 *)1 != (u16)w->reload)
		w->oldwarm = *(u16 *)1;
	RL(rl_kernel) = kernel;
	RL(rl_warm) = w->oldwarm;
	RL(rl_sp) = (u16)(wb->stack + sizeof wb->stack);
	RL(rl_fcb) = (u16)wb->sec;
	RL(rl_name_op) = (u16)(w->reload + (rl_name - (u8 *)reload_code));
	RL(rl_stamp) = (u16)w->stamp;
	RL(rl_off) = w->d1off;
	RL(rl_len) = D1_END - 0x100;
	*(u16 *)1 = (u16)w->reload;
}

/* go on in shell() with SP at `top` */
void onstack(u8 *top);

extern char __end[];	/* the first byte after COMMAND.COM (linker) */

__asm
	.text
	.globl	onstack
onstack:
	pop	hl
	pop	hl		; the new top
	ld	sp,hl
	call	shell
	jp	0
__endasm;

/* the DOS entry of the programs (see WORK_ENTRY_HEAD), at `e`, for the
 * kernel entry `kernel` */
static void
mkentry(u8 *e, u16 kernel, u8 *top)
{
	static const u8 code[42] = {
		0xF5,			/* push af */
		0x79,			/* ld a,c */
		0xB7,			/* or a */
		0x28, 0x23,		/* jr z,warm */
		0xFE, 0x62,		/* cp 62h */
		0x28, 0x1F,		/* jr z,warm */
		0xED, 0x73, 0, 0,	/* ld (save),sp */
		0x3A, 0, 0,		/* ld a,(save+1) */
		0xFE, 0x80,		/* cp 80h */
		0x30, 0x10,		/* jr nc,keep: a stack in page 2 or 3 */
		0xF1,			/* pop af */
		0xED, 0x73, 0, 0,	/* ld (save),sp */
		0x31, 0, 0,		/* ld sp,bdosstack top */
		0xCD, 0, 0,		/* call kernel */
		0xED, 0x7B, 0, 0,	/* ld sp,(save) */
		0xC9,			/* ret */
		0xF1,			/* keep: pop af */
		0xC3, 0, 0,		/* jp kernel */
		0xF1,			/* warm: pop af */
		0xC7			/* rst 0 */
	};
	u16 save = (u16)e + sizeof code;

	memcpy(e, code, sizeof code);
	*(u16 *)(e + 11) = save;
	*(u16 *)(e + 14) = save + 1;
	*(u16 *)(e + 23) = save;
	*(u16 *)(e + 26) = (u16)top;
	if(d1kernel)
		e[18] = 0x18;	/* jr keep: it has its own stack */
	*(u16 *)(e + WORK_ENTRY_KERNEL) = kernel;
	*(u16 *)(e + 33) = save;
	*(u16 *)(e + 38) = kernel;
}

void
start1(void)
{
	static const u8 head[WORK_ENTRY_LEN] = WORK_ENTRY_HEAD;
	u8 *j = *(u8 **)6;

	/* the DOS entry of the programs: the ends of a program (functions
	 * 00h and 62h) are the warm start of MSXDOS.SYS, which loads this
	 * program again; the kernel here does not know them, or ends a
	 * program the way of a system that is not this one */
	u8 *e = j;

	if(memcmp(j, head, WORK_ENTRY_LEN) == 0)	/* again */
		j = *(u8 **)(j + WORK_ENTRY_KERNEL);
	else
		e = 0;
	if(memcmp((u8 *)((u16)j & 0xFF00), "MSXD1K", 6) == 0) {
		d1kernel = (u16)j & 0xFF00;
		d1vectors();
	}
	if(e == 0) {
		u8 *top = (u8 *)((u16)j & 0xFF00);

		e = top;
		if(d1kernel == 0)
			e -= BDOSSTACK;
		e = (u8 *)((u16)(e - sizeof(struct work) - WORK_ENTRY_SIZE) & 0xFFF0);
		mkentry(e, (u16)j, top);
		*(u8 *)5 = 0xC3;		/* 0005h: jp there */
		*(u8 **)6 = e;
	}
	w = (struct work *)(e + WORK_ENTRY_SIZE);
	wb = (struct workbuf *)(e - sizeof(struct workbuf));
	if((u8 *)wb < (u8 *)__end) {
		puts1("Not enough memory");	/* reloading COMMAND.COM */
		crlf();				/* would lose the work area */
	} else
		mkreload((u16)j);
	onstack(wb->stack + sizeof wb->stack);
}
