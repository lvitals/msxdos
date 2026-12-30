/* What the two parts of the DOS 1 mode share: the resident one (sh.c) and the
 * one of the commands that are read from COMMAND.COM when typed (sh2.c). */
#include "sh.h"
#include <string.h>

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

/* a line into words; 0 ends each one */
void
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

u8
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

void
memmove1(char *d, const char *s, u16 n)
{
	if(d > s) {
		while(n--)
			d[n] = s[n];
		return;
	}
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

/* a table of NAME=VALUE items, the environment or the aliases, of 256 bytes */
char *
item(char *p, const char *name)
{
	u8 n = (u8)strlen(name);

	for(; *p; p += strlen(p) + 1)
		if(strncmp1(p, name, n) && p[n] == '=')
			return p + n + 1;
	return 0;
}

char *
getenv1(const char *name)
{
	return item(w->env, name);
}

void
setitem(char *tab, const char *name, const char *val)
{
	char *p = tab, *q;
	u8 n = (u8)strlen(name);
	u16 used;

	for(; *p; p += strlen(p) + 1)
		if(strncmp1(p, name, n) && p[n] == '=') {
			q = p + strlen(p) + 1;
			memmove1(p, q, (u16)(tab + sizeof w->env - q));
			break;
		}
	if(*val == 0)
		return;
	for(p = tab; *p; p += strlen(p) + 1)
		;
	used = (u16)(p - tab);
	if(used + n + strlen(val) + 3 > sizeof w->env) {
		puts1(tab == w->env ? "Out of environment space" : "Too many aliases");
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

void
setenv1(const char *name, const char *val)
{
	setitem(w->env, name, val);
}

__asm
	.text
	.globl	rdslt_bios, rdslt, slotcall, slota, slotcf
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

; u16 slotcall(slot, addr, a, de, hl, bc): a routine of a ROM.  HL, and
; carry and A in slotcf and slota
slotcall:
	push	ix
	push	iy
	ld	ix,0
	add	ix,sp
	ld	a,(ix+6)
	push	af
	pop	iy
	ld	l,(ix+8)
	ld	h,(ix+9)
	push	hl
	ld	a,(ix+10)
	ld	e,(ix+12)
	ld	d,(ix+13)
	ld	l,(ix+14)
	ld	h,(ix+15)
	ld	c,(ix+16)
	ld	b,(ix+17)
	pop	ix
	call	0x001C		; CALSLT
	ei
	ld	(slota),a
	ld	a,0
	rla
	ld	(slotcf),a
	pop	iy
	pop	ix
	ret
slota:	.db	0
slotcf:	.db	0

__endasm;

void
line(const char *s)
{
	puts1(s);
	crlf();
}

u8
bad(const char *s)
{
	puts1("*** ");
	line(s);
	return 0;
}

/* the number `s`, 0xFF: it is not one up to 254 */
u8
number(const char *s)
{
	u16 v = 0;

	if(*s == 0)
		return 0xFF;
	for(; *s; s++) {
		if(*s < '0' || *s > '9')
			return 0xFF;
		v = v * 10 + (*s - '0');
		if(v > 254)
			return 0xFF;
	}
	return (u8)v;
}

void
nokeys(void)
{
	u8 *j = *(u8 **)6;

	if(WORK_ENTRY(j) != j && j[8])
		return;		/* they come from a file: redir.c, `in` */
	while(bdos(11, 0, 0))
		getkey();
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

/* pathname, with the drive of the path in use */
u8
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

static u8 lines, paging;

void
paged(u8 on)
{
	paging = on;
	lines = 0;
}

/* a new line; with /P a full screen waits for a key */
void
nl(void)
{
	crlf();
	if(paging && ++lines >= *(u8 *)0xF3B1 - 1) {	/* CRTCNT */
		puts1("Press any key to continue ");
		getkey();
		crlf();
		lines = 0;
	}
}

void
two(u16 v)
{
	putch((char)('0' + v / 10 % 10));
	putch((char)('0' + v % 10));
}

/* the DOS entry of the programs (see WORK_ENTRY_HEAD), at `e`, for the
 * kernel entry `kernel`; `top` is its stack */
void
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
	if(top == 0)
		e[18] = 0x18;	/* jr keep: our kernel has its own stack */
	*(u16 *)(e + WORK_ENTRY_KERNEL) = kernel;
	*(u16 *)(e + 33) = save;
	*(u16 *)(e + 38) = kernel;
}

/* the character 92, the yen sign of a Japanese machine, as a backslash, or as
 * the ROM has it: in the patterns of SCREEN 0 and 1 */
void
yenpat(u8 on)
{
	static const u8 slash[8] = { 0, 0, 128, 64, 32, 16, 8, 0 };
	u8 k, mode = *(u8 *)0xFCAF;		/* SCRMOD */
	u16 to = *(u16 *)(mode ? 0xF3C1 : 0xF3B7);

	if(mode > 1)
		return;
	for(k = 0; k < 8; k++)
		wb->sec[k] = on ? slash[k] : rdslt(*(u8 *)0xF91F, *(u16 *)0xF920 + 92 * 8 + k);
	slotcall(*(u8 *)0xFCC1, 0x5C, 0, to + 92 * 8, (u16)wb->sec, 8);
}
