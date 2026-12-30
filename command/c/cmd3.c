/* More commands of the DOS 1 mode that are not kept in memory (sh2.c): those
 * of the drives, ASSIGN, BOOT, DRVINFO, LOCK, DSKCHK and BUFFERS, HISTORY and
 * the files of ALIAS. */
#include "sh.h"
#include <string.h>

#define NDRIVES	(*(u8 *)0xF347)

/* the drive `s`, 0 = A:, 0xFF (said): it is not one */
static u8
drivearg(const char *s)
{
	u8 d = (u8)((s[0] | 32) - 'a');

	if(s[0] && s[1] == ':' && s[2] == 0 && d < NDRIVES && d < 8)
		return d;
	bad("Invalid drive");
	return 0xFF;
}

/* ON or OFF: 1, 0, 0xFF (said) for something else */
static u8
onoff(const char *s)
{
	if(eq(s, "ON"))
		return 1;
	if(eq(s, "OFF"))
		return 0;
	bad("Invalid parameter");
	return 0xFF;
}

static void
letter(u8 d)
{
	putch('A' + d);
	putch(':');
}

/* ASSIGN [d: [d:]] */
void
c_assign(void)
{
	u8 a, b;

	if(!hooks())
		return;
	if(nargs < 2) {
		for(a = 0; a < 8; a++)
			w->assign[a] = a;
	} else {
		a = drivearg(arg[1]);
		if(a == 0xFF)
			return;
		if(nargs == 2) {
			letter(a);
			putch('=');
			letter(w->assign[a]);
			crlf();
			return;
		}
		b = drivearg(arg[2]);
		if(b == 0xFF)
			return;
		w->assign[a] = b;
	}
	hooks();
	bdos(13, 0, 0);
	/* the current directory was one of the other disk */
	w->cwd = 0;
	strcpy((char *)w->path, "\\");
}

/* BOOT [d:]: the drive COMMAND.COM is read from again.  It has to be the same
 * one: only a part of it is read */
void
c_boot(void)
{
	struct dirent e;
	u16 s, o;
	u8 d, r, *p;

	if(nargs < 2) {
		letter(w->boot);
		crlf();
		return;
	}
	d = drivearg(arg[1]);
	if(d == 0xFF)
		return;
	r = fs_use(d);
	if(r == FsOk)
		r = fs_find(0, (const u8 *)"COMMAND COM", &e, &s, &o);
	if(r) {
		bad(fs_error(r));
		return;
	}
	if(memcmp(&e.size, w->stamp, 4)) {
		bad("Wrong version of COMMAND.COM");
		return;
	}
	w->boot = d;
	/* mkreload() does not read it again: size, date and time of the FCB */
	memcpy(w->stamp + 4, &e.date, 2);
	memcpy(w->stamp + 6, &e.time, 2);
	/* and the operands of the warm start that this command ends with: after
	 * its jump, ld sp,nn - ld a,n - push af - ld (nn),a */
	p = w->reload + 2 + w->reload[1];
	p[4] = d;
	*(u16 *)(p + 7) = (u16)w->hooks + 2 + d;
}

/* DRVINFO */
void
c_drvinfo(void)
{
	const u8 *t;
	u8 d, p, k;

	for(d = 0; d < NDRIVES && d < 8; d++) {
		letter(d);
		p = w->khooks ? w->assign[d] : d;
		if(p != d) {
			puts1(" is ");
			letter(p);
			puts1(" (ASSIGN),");
		}
		t = (const u8 *)0xFB21;		/* DRVTBL: drives and slot */
		for(k = 0; k < 4 && p >= t[0]; k++, t += 2)
			p -= t[0];
		puts1(" unit ");
		putnum(p, 1);
		puts1(" of the Disk ROM in slot ");
		putnum(t[1] & 3, 1);
		if(t[1] & 0x80) {
			putch('-');
			putnum(t[1] >> 2 & 3, 1);
		}
		if(w->khooks && (w->hooks[0] >> d & 1))
			puts1(", locked");
		crlf();
	}
}

/* LOCK [d: [ON|OFF]] */
void
c_lock(void)
{
	u8 d, v, any = 0;

	if(!hooks())
		return;
	if(nargs < 2) {
		for(d = 0; d < 8; d++)
			if(w->hooks[0] >> d & 1) {
				letter(d);
				putch(' ');
				any = 1;
			}
		line(any ? "" : "No drives are locked");
		return;
	}
	d = drivearg(arg[1]);
	if(d == 0xFF)
		return;
	if(nargs == 2) {
		letter(d);
		line(w->hooks[0] >> d & 1 ? " is locked" : " is not locked");
		return;
	}
	v = onoff(arg[2]);
	if(v == 1)
		w->hooks[0] |= 1 << d;
	else if(v == 0)
		w->hooks[0] &= ~(1 << d);
}

/* DSKCHK [ON|OFF] */
void
c_dskchk(void)
{
	u8 v;

	if(!hooks())
		return;
	if(nargs < 2) {
		puts1("DSKCHK=");
		line(w->hooks[1] ? "OFF" : "ON");
		return;
	}
	v = onoff(arg[1]);
	if(v != 0xFF)
		w->hooks[1] = !v;
}

/* BUFFERS [[=] n]: sectors kept besides those of the kernel */
void
c_buffers(void)
{
	u8 n, k = 1;
	const char *s;

	if(!hooks())
		return;
	if(nargs > 2 && eq(arg[1], "="))
		k = 2;
	if(nargs < 2) {
		puts1("BUFFERS=");
		putnum(w->nbufs, 1);
		crlf();
		return;
	}
	s = arg[k];
	if(*s == '=')
		s++;
	n = number(s);
	if(n == 0xFF || (u8 *)w - WORK_ENTRY_SIZE != *(u8 **)6) {
		bad("Invalid parameter");
		return;
	}
	setbufs(n);
}

/* HISTORY [/D] [/P] */
void
c_history(void)
{
	const char *p;

	if(nargs > 1 && eq(arg[1], "/D")) {
		w->hist[0] = 0;
		return;
	}
	if(nargs > 1 && !eq(arg[1], "/P")) {
		bad("Invalid parameter");
		return;
	}
	paged(nargs > 1);
	for(p = w->hist; *p; p += strlen(p) + 1) {
		puts1(p);
		nl();
	}
}

/* ALIAS /S file, ALIAS /L file: NAME=VALUE lines */
void
c_aliasfile(void)
{
	struct dirent e;
	u16 dir, s, o, c, n;
	u8 r, save = eq(arg[1], "/S");
	char *p = w->alias, *q;
	static char text[SecSize];

	if(nargs != 3 || (!save && !eq(arg[1], "/L"))) {
		bad("Invalid parameter");
		return;
	}
	if(!progpath(arg[2], &dir))
		return;
	r = fs_find(dir, tmp, &e, &s, &o);
	if(!save) {
		if(r || (e.attr & AttrDir)) {
			bad("File not found");
			return;
		}
		if(e.size >= SecSize || !e.cluster) {
			bad("Invalid file");
			return;
		}
		if(fs_readsec(fs_secof(e.cluster), (u8 *)text)) {
			bad(fs_error(FsDisk));
			return;
		}
		text[(u16)e.size] = 0;
		w->alias[0] = 0;
		for(p = text; *p && *p != 0x1A; p = q) {
			for(q = p; *q && *q != '\r' && *q != '\n'; q++)
				;
			while(*q == '\r' || *q == '\n')
				*q++ = 0;
			for(n = 0; p[n] && p[n] != '='; n++)
				;
			if(n && p[n]) {
				p[n] = 0;
				setitem(w->alias, p, p + n + 1);
			}
		}
		return;
	}
	n = 0;
	for(; *p; p++) {
		while(*p)
			text[n++] = *p++;
		text[n++] = '\r';
		text[n++] = '\n';
	}
	if(r == FsOk)
		r = fs_delete(dir, tmp);
	else
		r = FsOk;
	if(r == FsOk)
		r = fs_create(dir, tmp, &e, &s, &o);
	if(r == FsOk && n) {
		c = fs_alloc(0);
		if(c == 0)
			r = FsFull;
		else {
			r = fs_writesec(fs_secof(c), (u8 *)text);
			e.cluster = c;
			e.size = n;
		}
	}
	if(r == FsOk)
		r = fs_putent(s, o, &e);
	if(r == FsOk)
		r = fs_flushfat();
	if(r)
		bad(fs_error(r));
}
