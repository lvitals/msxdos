/* The command loop of the DOS 1 mode. A typed line is a command of the
 * table, a drive (B:), or the name of a .COM or .BAT file of the current
 * directory or of the root. */
#include "sh.h"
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

extern char __end[];	/* the first byte after COMMAND.COM (linker) */
extern u16 d1kernel;	/* the DOS 1 kernel of this system, a page; 0: the
			 * one of the Disk ROM */

#define D1_END		(*(u16 *)0x103)
#define D1_OFFSET	(*(u16 *)0x105)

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
prompt(void)
{
	putch((char)('A' + w->drive));
	putch(':');
	puts1((char *)w->path);
	putch('>');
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

#define setbuf	((char *)SetLine)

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
	((void (*)(void))w->undo)();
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
static void farload(void);
static void c_end(void);
static void c_alias(void), c_input(void), c_inkey(void);

static const struct {
	const char *name;
	void (*f)(void);
} cmds[] = {
	{ "DIR", c_dir }, { "DIRB", c_dirb }, { "CD", c_cd }, { "CHDIR", c_cd },
	{ "CDD", c_cdd }, { "MD", c_md }, { "MKDIR", c_md },
	{ "REN", c_ren }, { "RENAME", c_ren },
	{ "RNDIR", c_rndir }, { "DEL", c_del }, { "ERASE", c_del },
	{ "ERA", c_del }, { "TYPE", c_type }, { "COPY", c_copy },
	{ "CONCAT", c_concat },
	{ "PATH", c_path }, { "CDPATH", c_cdpath },
	{ "CLS", c_cls },
	{ "ECHO", c_echo }, { "ECHOS", c_echos }, { "REM", c_rem },
	{ "PAUSE", c_pause }, { "BASIC", c_basic }, { "SET", c_set },
	{ "BEEP", c_beep },
	{ "SHIFT", c_shift }, { "END", c_end }, { "EXIT", c_end },
	{ "RESET", c_reset }, { "ALIAS", c_alias },
	{ "INPUT", c_input }, { "INKEY", c_inkey },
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

enum { NameMax = 64 };		/* of a redirection */

/* the name in tmp has an extension, and not that of a program */
static u8
notprog(void)
{
	return tmp[8] != ' ' && memcmp(tmp + 8, "COM", 3) && memcmp(tmp + 8, "BAT", 3);
}

/* NAME.COM or NAME.BAT of the current directory or of the root */
static u8
findprog(struct dirent *e, u16 *dir)
{
	static const char ext[2][4] = { "COM", "BAT" };
	u8 hadext = tmp[8] != ' ', d, x;
	u16 s, o;

	if(notprog())
		return 0;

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
			if(notprog())
				return 0;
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
char *chr(const char *s, char c);	/* cmd0.c */
static void rest(char *out, u8 from);

/* the quote at `s` has its pair: what follows that one, or `s` */
static const char *
quoted(const char *s)
{
	const char *e;

	if(*s == '"' || *s == '\'')
		for(e = s + 1; *e; e++)
			if(*e == *s)
				return e + 1;
	return s;
}

/* a line: %0 to %9 by the words the batch file was started with, %NAME% by
 * the value of that item (nothing, without one), and %% is a %.  ALIAS keeps
 * what is between quotes */
static void
expand(char *out, const char *in, u8 inbatch)
{
	u8 k, keep;
	char *a, *end = out + LineMax;
	const char *q;
	char name[32];

	for(q = in; *q == ' ' || *q == '@'; q++)
		;
	keep = eq1(q, "ALIAS");
	while(*in && out < end) {
		if(keep) {
			q = quoted(in);
			while(in < q && out < end)
				*out++ = *in++;
			if(*in == 0 || out == end)
				break;
		}
		if(*in == '%' && in[1] == '%') {
			*out++ = '%';
			in += 2;
			continue;
		}
		if(*in == '%') {
			for(q = in + 1, k = 0; *q > ' ' && *q != '%' && !chr(",;=()<>|^\"", *q) && k < 31; )
				name[k++] = *q++;
			name[k] = 0;
			if(k && *q == '%' && (name[0] < '0' || name[0] > '9' || !inbatch)) {
				in = q + 1;
				for(a = getenv1(name); a && *a && out < end; )
					*out++ = *a++;
				continue;
			}
		}
		if(inbatch && *in == '%' && in[1] >= '0' && in[1] <= '9') {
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
	strcpy(out, raw);
	return 1;
}

static u8
batchline(char *out)
{
	char raw[LineMax + 1];
	u8 r;

	if(fs_use(w->batch.drive))
		return 0;
	r = readline1(raw);
	fs_use(w->drive);
	if(r)
		expand(out, raw, 1);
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
/* the words from `from` to the one before `to` as one text again, in place */
static char *
join(u8 from, u8 to)
{
	char *p = arg[from], *end = arg[to - 1] + strlen(arg[to - 1]);

	for(; p != end; p++)
		if(*p == 0)
			*p = ' ';
	return arg[from];
}

/* FOR %a IN (items) DO command.  Nothing big on the stack: the command may be
 * a program, which needs it. */
static void
c_for(void)
{
	char *const one = (char *)LINE;
	char var[4], c, *p, *q, *item, *cmd, *name = arg[1];
	u8 k, d;

	for(k = 3; k < nargs && !eq(arg[k], "DO"); k++)
		;
	if(k < 4 || k + 1 >= nargs || !eq(arg[2], "IN") || arg[3][0] != '(') {
		puts1("Syntax error");
		crlf();
		return;
	}
	strncpy1(var, name[1] == '%' ? name + 1 : name, sizeof var);
	cmd = join(k + 1, nargs);
	p = join(3, k) + 1;
	while(chr(" ,)", *p))
		p++;
	while(*p) {
		item = p;
		while(!chr(" ,)", *p) && *p)
			p++;
		while(chr(" ,)", *p))
			*p++ = 0;
		/* the command with the variable as the item */
		d = 0;
		for(q = cmd; *q && d < LineMax; ) {
			k = q[0] == '%' && q[1] == '%' && var[0] == '%' && q[2] == var[1];
			if(k || (q[0] == var[0] && q[1] == var[1])) {
				q += k + 2;
				for(k = 0; item[k] && d < LineMax; k++)
					one[d++] = item[k];
			} else
				one[d++] = *q++;
		}
		one[d] = 0;
		/* The rest of the loop waits in w->next, as what follows ^: a
		 * program, or a command of the second part, does not come back
		 * here.  Not with < or >, whose files are for all of it. */
		q = w->next;
		d = (u8)(strlen(name) + strlen(p) + strlen(cmd) + 14);
		if(*p && !*(char *)InName && !*(char *)OutName
		    && d + strlen(q) < sizeof w->next) {
			c = *q;
			memmove1(q + d, q, strlen(q) + 1);
			strcpy(q, "^FOR ");
			strcat(q, name);
			strcat(q, " IN (");
			strcat(q, p);
			strcat(q, " DO ");
			strcat(q, cmd);
			q[d] = c;
			p = "";
		}
		run(one);
	}
}

/* A command that is not kept here (sh2.c): the warm start reads that part of
 * COMMAND.COM instead of this one, and this one again at its end.  The line
 * is at 0081h. */
static const char *const others[] = {
	"FORMAT", "HERTZ", "MEM", "MEMORY", "ASSIGN", "BOOT", "BUFFERS",
	"DRVINFO", "DSKCHK", "HISTORY", "LOCK", "ATTRIB", "ATDIR", "VOL",
	"DATE", "TIME", "VER", "COLOR", "FREE", "VERIFY", "YENSLASH",
	"RD", "RMDIR", "PUSHD", "POPD", "MODE", "MOVE", "MVDIR"
};

static void
far(void)
{
	char *p = (char *)0x81;
	u8 k;

	if(!w->reload[0]) {
		bad("Not enough memory");
		return;
	}
	*p = 0;
	for(k = 0; k < nargs; k++) {
		if(strlen(p) + strlen(arg[k]) > 120)
			break;
		if(k)
			strcat(p, " ");
		strcat(p, arg[k]);
	}
	farload();
}

static void run(char *line);

/* NAME.EXT with an alias .EXT: its value runs with the line */
static u8
extension(void)
{
	static u8 busy;		/* not from what it runs */
	char line[LineMax + 1], *p, *dot = 0, *v;

	for(p = arg[0]; *p; p++)
		if(*p == '.')
			dot = p;
		else if(*p == '\\')
			dot = 0;
	if(busy || dot == 0 || (v = item(w->alias, dot)) == 0)
		return 0;
	rest(line, 0);
	if(strlen(v) + strlen(line) + 1 > LineMax)
		return 0;
	memmove1(line + strlen(v) + 1, line, strlen(line) + 1);
	memcpy(line, v, strlen(v));
	line[strlen(v)] = ' ';
	busy = 1;
	run(line);
	busy = 0;
	return 1;
}

/* where `line` ends for the character `set` has, out of quotes; 0: nowhere */
static char *
cut(char *line, const char *set)
{
	const char *q;

	while(*line) {
		q = quoted(line);
		if(q != line) {
			line = (char *)q;
			continue;
		}
		if(chr(set, *line))
			return line;
		line++;
	}
	return 0;
}

/* <name, >name and >>name out of the line; 0 (said): there is no name */
static u8
redirs(char *line, char *in, char *out, u8 *app)
{
	char *p, *q, *to;
	u8 k;

	while((p = cut(line, "<>")) != 0) {
		q = p + 1;
		to = in;
		if(*p == '>') {
			to = out;
			*app = *q == '>';
			if(*app)
				q++;
		}
		while(*q == ' ')
			q++;
		for(k = 0; *q && !chr(" <>|^", *q); q++)
			if(k < NameMax - 1)
				to[k++] = *q;
		to[k] = 0;
		if(k == 0) {
			bad("Invalid filename");
			return 0;
		}
		*p = ' ';
		memmove1(p + 1, q, strlen(q) + 1);
	}
	return 1;
}

/* the value of the alias that starts `line`, with the arguments it asks for;
 * its commands are not aliases any more.  0: there is none */
static u8
unalias(char *line, char *out)
{
	char *v, *o = out, *p, *end = out + LineMax - 1;
	u8 k, all;

	v = getenv1("ALIAS");
	if(v && eq(v, "OFF"))
		return 0;
	strcpy(out, line);
	split(out);
	if(nargs == 0 || arg[0][0] == '.' || (v = item(w->alias, arg[0])) == 0)
		return 0;
	split(line);			/* the words, out of the way */
	*o++ = '@';
	while(*v && o < end) {
		if(*v == '%' && ((v[1] >= '1' && v[1] <= '9') || v[1] == '&')) {
			k = 1;
			if(*++v != '&') {
				k = *v++ - '0';
				all = *v == '&';
			} else
				all = 1;
			if(all)
				v++;
			for(; k < nargs; k++) {
				for(p = arg[k]; *p && o < end; )
					*o++ = *p++;
				if(!all)
					break;
				if(o < end)
					*o++ = ' ';
			}
			continue;
		}
		*o++ = *v++;
		if(o[-1] == '^' || o[-1] == '|')
			*o++ = '@';
	}
	*o = 0;
	return 1;
}

/* the file of a pipe */
static void
pipename(char *s, u8 n)
{
	char *t = getenv1("TEMP");

	*s = 0;
	if(t && *t && strlen(t) < 40) {
		strcpy(s, t);
		if(s[strlen(s) - 1] == '\\')
			s[strlen(s) - 1] = 0;
	}
	strcat(s, n ? "\\PIPE1.$$$" : "\\PIPE0.$$$");
}

/* a whole line, already expanded: its commands, one by one.  What is after ^
 * or | waits in w->next, as a program does not come back here.  With `piped`,
 * the file of the last one is read */
static void
exec(char *line, u8 piped)
{
	char *const in = (char *)InName, *const out = (char *)OutName;
	char *const text = (char *)TextLine;
	char *p, c = 0;
	u8 app = 0, plain = 0, redir;

	in[0] = out[0] = 0;
	w->next[0] = 0;
	while(*line == ' ')
		line++;
	if(*line == '@') {
		plain = 1;
		line++;
	}
	if(*line == ':' || eq1(line, "REM") || w->iffskip) {
		run(line);
		return;
	}
	p = getenv1("REDIR");
	redir = !(p && eq(p, "OFF"));
	for(;;) {
		p = eq1(line, "ALIAS") ? 0 : cut(line, redir ? "^|" : "^");
		if(p) {
			c = *p;
			*p++ = 0;
			if(strlen(p) + strlen(w->next) + 2 > sizeof w->next) {
				bad("Command too long");
				w->next[0] = 0;
				return;
			}
			memmove1(w->next + strlen(p) + 1, w->next, strlen(w->next) + 1);
			memcpy(w->next + 1, p, strlen(p));
			w->next[0] = c;
		}
		if(redir && !redirs(line, in, out, &app)) {
			w->next[0] = 0;
			return;
		}
		if(plain || !unalias(line, text))
			break;
		line = text + 1;
		plain = 1;
	}
	if(piped)
		pipename(in, w->pipe);
	if(c == '|' && w->next[0] == '|') {
		w->pipe ^= 1;
		pipename(out, w->pipe);
		app = 0;
	}
	if(in[0] || out[0]) {
		if(!redir_begin(in, out, app, piped)) {
			w->next[0] = 0;
			return;
		}
	}
	run(line);
	redir_end();
}

static void
remember(const char *s)
{
	char *p, *last = 0;
	u16 n = strlen(s) + 1, used;

	for(p = w->hist; *p; p += strlen(p) + 1)
		last = p;
	if(n == 1 || (last && strcmp(last, s) == 0))
		return;
	used = p - w->hist;
	while(used + n + 1 > sizeof w->hist) {		/* the oldest one goes */
		p = w->hist + strlen(w->hist) + 1;
		used -= p - w->hist;
		memmove1(w->hist, p, used + 1);
	}
	strcpy(w->hist + used, s);
	w->hist[used + n] = 0;
}

/* The line being typed: its text, its length, where the cursor is, and the
 * names found by TAB: where they start in the line (cycle: TAB was the last
 * key), their drive and directory, the next entry and what to look for. */
static char *ed;
static u8 edlen, edpos, cycle, tabpos, tabdrv, tabpat[11];
static u16 tabdir, tabidx;
#define Cstyle	(*(u8 *)0xFCAA)		/* the cursor: 0 = block, 1 = underline */

static void
back(u8 n)
{
	while(n--)
		putch(29);
}

/* `s` in place of the line from `at`, which is not after the cursor */
static void
put(u8 at, const char *s)
{
	u8 old = edlen, k;

	back(edpos - at);
	for(edlen = at; *s && edlen < LineMax; edlen++)
		ed[edlen] = *s++;
	ed[edlen] = 0;
	edpos = edlen;
	puts1(ed + at);
	if(old <= edlen)
		return;
	old -= edlen;
	for(k = old; k; k--)
		putch(' ');
	back(old);
}

/* TAB, the first one: the directory and the name to look for, from the word
 * that ends at the cursor; what follows it goes */
static u8
tabstart(void)
{
	char pre[64], np[64], *s, *last, *q;
	u8 k;

	put(edpos, "");
	for(s = ed + edpos; s != ed && !chr(" +^<>|['\"", s[-1]); s--)
		;
	tabdrv = w->drive;
	last = s;
	if(s[0] && s[1] == ':') {
		tabdrv = (u8)((s[0] | 32) - 'a');
		if(tabdrv > 7)
			return 0;
		last += 2;
	}
	for(q = last; *q; q++)
		if(*q == '\\')
			last = q + 1;
	k = (u8)(last - s);
	if(k >= sizeof pre)
		return 0;
	memcpy(pre, s, k);
	pre[k] = 0;
	fs_setdrive(tabdrv);		/* the disk may be another one */
	if(fs_mount())
		return 0;
	tabdir = walk(pre, np);
	if(tabdir == 0xFFFF)
		return 0;
	k = (u8)strlen(last);
	if(k > 12)
		return 0;
	strcpy(pre, last);
	strcpy(pre + k, chr(last, '.') ? "*" : "*.*");
	tabpos = (u8)(last - ed);
	tabidx = 0;
	return tofcb(pre, tabpat);
}

/* TAB: the next name, and round to the first one after the last */
static void
tab(void)
{
	char name[14];
	u8 *p, k, n, round = 0;
	u16 sec, off, have = 0;

	if(cycle ? fs_use(tabdrv) : !tabstart())
		goto none;
	for(;;) {
		p = 0;
		if(fs_where(tabdir, tabidx, &sec, &off) == FsOk) {
			if(sec != have && fs_readsec(sec, wb->sec))
				goto none;
			have = sec;
			p = wb->sec + off;
		}
		if(p == 0 || p[0] == 0) {	/* the end */
			if(round++ || tabidx == 0)
				goto none;
			tabidx = 0;
			continue;
		}
		tabidx++;
		if(p[0] == 0xE5 || p[0] == '.' || (p[11] & AttrVol))
			continue;
		for(k = 0; k < 11 && (tabpat[k] == '?' || tabpat[k] == p[k]); k++)
			;
		if(k == 11)
			break;
	}
	for(k = n = 0; k < 11; k++) {
		if(k == 8 && p[8] != ' ')
			name[n++] = '.';
		if(p[k] != ' ')
			name[n++] = (char)p[k];
	}
	if(p[11] & AttrDir)
		name[n++] = '\\';
	name[n] = 0;
	put(tabpos, name);
	cycle = 1;
	return;
none:
	putch(7);
	cycle = 0;
}

/* A line typed.  The one of the kernel (BDOS 0Ah) knows neither the history
 * nor the disk. */
static void
askline(char *line)
{
	char *p, *cur;
	u8 k, shown = 0;		/* a line of the history, as it is */

	ed = line;
	line[0] = 0;
	edlen = edpos = cycle = 0;
	for(p = w->hist; *p; p += strlen(p) + 1)
		;
	cur = p;			/* past the newest */
	for(;;) {
		k = getkey();
		if(k == 9) {
			tab();
			shown = 0;
			continue;
		}
		cycle = 0;
		if(k == 13)
			break;
		if(k == 30 || k == 31) {
			if(k == 30) {
				if(cur == w->hist)
					continue;
				for(p = w->hist; p + strlen(p) + 1 != cur; p += strlen(p) + 1)
					;
				cur = p;
			} else if(*cur)
				cur += strlen(cur) + 1;
			put(0, cur);
			shown = 1;
			continue;
		}
		if(k == 28) {
			if(edpos < edlen)
				putch(ed[edpos++]);
			continue;
		}
		if(k == 29) {
			if(edpos) {
				back(1);
				edpos--;
			}
			continue;
		}
		if(k == 11) {
			back(edpos);
			edpos = 0;
			continue;
		}
		if(k == 18) {
			Cstyle = !Cstyle;
			continue;
		}
		shown = 0;
		if(k == 27 || k == 24 || k == 21) {
			put(0, "");
			continue;
		}
		if(k == 8) {
			if(edpos == 0)
				continue;
			back(1);
			edpos--;
			k = 127;
		}
		if(k == 127) {
			if(edpos == edlen)
				continue;
			memmove1(ed + edpos, ed + edpos + 1, edlen - edpos);
			edlen--;
			puts1(ed + edpos);
			putch(' ');
			back(edlen - edpos + 1);
			continue;
		}
		if(k < ' ')
			continue;
		if(edpos == edlen || Cstyle) {
			if(edlen == LineMax) {
				putch(7);
				continue;
			}
			memmove1(ed + edpos + 1, ed + edpos, edlen - edpos + 1);
			edlen++;
		}
		ed[edpos] = (char)k;
		puts1(ed + edpos);
		edpos++;
		back(edlen - edpos);
	}
	Cstyle = 0;
	puts1(ed + edpos);
	crlf();
	fs_setdrive(w->drive);
	if(!shown)
		remember(line);
}

/* ALIAS [name [=] value], /R, /S file, /L file */
static void
c_alias(void)
{
	char v[LineMax + 1], *p, *q, c;
	u8 k = 2;

	if(nargs == 1 || eq(arg[1], "/P")) {
		paged(nargs > 1);
		for(p = w->alias; *p; p += strlen(p) + 1) {
			puts1(p);
			nl();
		}
		return;
	}
	if(eq(arg[1], "/R")) {
		w->alias[0] = 0;
		return;
	}
	if(arg[1][0] == '/') {
		far();
		return;
	}
	for(p = arg[1]; *p && *p != '='; p++)
		;
	c = *p;
	*p = 0;
	rest(v, 2);
	p++;
	if(c == '=' && *p) {		/* NAME=VALUE */
		memmove1(v + strlen(p) + 1, v, strlen(v) + 1);
		memcpy(v, p, strlen(p));
		v[strlen(p)] = nargs > 2 ? ' ' : 0;
	}
	for(q = v; *q == ' '; q++)
		;
	if(*q == '=' && c != '=') {
		c = '=';
		for(q++; *q == ' '; q++)
			;
	}
	if(c != '=' && *q == 0) {
		p = item(w->alias, arg[1]);
		if(p) {
			puts1(p);
			crlf();
		}
		return;
	}
	(void)k;
	if(quoted(q) != q && *quoted(q) == 0) {
		q[strlen(q) - 1] = 0;
		q++;
	}
	setitem(w->alias, arg[1], q);
}

/* INPUT [text] %%name, INKEY [text] %%name [flags]: 1 does not wait, 2 empties
 * the buffer of the keyboard, 4 is the code of the key */
static void
ask(u8 key)
{
	u8 k, n, f = 0, c = 0;
	char *name;
	static const char hex[] = "0123456789ABCDEF";
	char v[LineMax + 1];

	n = nargs - 1;
	if(key && nargs > 2 && arg[n][0] != '%') {
		f = number(arg[n]);
		n--;
	}
	if(nargs < 2 || arg[n][0] != '%' || arg[n][1] == 0 || f > 7) {
		bad(nargs < 2 ? "Missing parameter" : "Invalid parameter");
		return;
	}
	name = arg[n] + 1;
	for(k = 1; k < n; k++) {
		puts1(arg[k]);
		putch(' ');
	}
	v[0] = 0;
	if(!key) {
		LINE[0] = LineMax;
		LINE[1] = 0;
		LINE[2] = 0;
		bdos(0x0A, (u16)LINE, 0);
		LINE[2 + LINE[1]] = 0;
		strcpy(v, (char *)LINE + 2);
		crlf();
	} else {
		if(!(f & 1))
			nokeys();
		if(!(f & 1) || bdos(11, 0, 0))
			c = getkey();
		v[0] = c;
		v[1] = 0;
		if(c && (f & 4)) {
			v[0] = hex[c >> 4];
			v[1] = hex[c & 15];
			v[2] = 0;
		} else if(c) {
			putch(c);
			crlf();
		}
		if(f & 2)
			nokeys();
	}
	setenv1(name, v);
}

static void c_input(void) { ask(0); }
static void c_inkey(void) { ask(1); }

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
	for(k = 0; k < sizeof others / sizeof others[0]; k++)
		if(eq(arg[0], others[k])) {
			far();
			return;
		}
	if(!program() && !extension()) {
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
	char line[LineMax + 1], raw[LineMax + 1];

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
		w->alias[0] = w->alias[1] = 0;
		w->hist[0] = w->next[0] = w->last[0] = 0;
		w->pipe = w->yen = w->boot = 0;
	}
	redir_end();			/* those of a program that ended */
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
		if(w->next[0]) {		/* the rest of the last line */
			u8 piped = w->next[0] == '|';

			strcpy(line, w->next + 1);
			exec(line, piped);
			continue;
		}
		if(w->batch.magic == BatchMagic) {
			if(fs_mount() == FsOk && batchline(line)) {
				if(w->echo && line[0] != '@' && w->iffskip == 0) {
					prompt();
					puts1(line);
					crlf();
				}
				exec(line[0] == '@' ? line + 1 : line, 0);
				continue;
			}
			w->batch.magic = 0;
			w->iffdepth = w->iffskip = 0;
		}
		if(w->yen)
			yenpat(1);
		prompt();
		askline(raw);
		expand(line, raw, 0);
		exec(line, 0);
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
extern u8 rl_name_op[], rl_stamp[], rl_off[], rl_len[], rl_name[], rl_drv[], rl_asg[], rl_undo[], rl_offh[];

__asm
	.text
	.globl	reload_code, reload_end, rl_kernel, rl_warm, rl_sp, rl_fcb
	.globl	rl_name_op, rl_stamp, rl_off, rl_len, rl_name, rl_drv, rl_asg, rl_undo, rl_offh
reload_code:
	jr	rl_go
rl_fail:
	.db	0xCD		; call w->undo
rl_undo:
	.dw	0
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
	.db	0x3E		; ld a,the drive of COMMAND.COM (BOOT)
rl_drv:
	.db	0
	push	af
	.db	0x32		; ld (nn),a: no ASSIGN for it
rl_asg:
	.dw	0
	ld	c,0x0D
	call	5
	pop	de
	ld	e,d		; the default one, which a program may
	ld	c,0x0E		; have changed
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
	jr	nz,rl_open
rl_f2:
	jr	rl_fail		; (too far from the ones below)
rl_open:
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
	jr	nz,rl_f2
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
	.db	0xDD, 0x36, 35	; ld (ix+35),n: its high byte
rl_offh:
	.db	0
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
	jr	nz,rl_f2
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
	static u8 *const fix[] = { rl_sp, rl_fcb, rl_name_op, rl_stamp, rl_asg, rl_undo };
	u16 n = (u16)(reload_end - (u8 *)reload_code);
	u8 k;

	w->reload[0] = 0;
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
	*(u8 *)&RL(rl_drv) = w->boot;
	RL(rl_asg) = (u16)w->hooks + 2 + w->boot;
	RL(rl_undo) = (u16)w->undo;
	RL(rl_kernel) = kernel;
	RL(rl_warm) = w->oldwarm;
	RL(rl_sp) = (u16)(wb->stack + sizeof wb->stack);
	RL(rl_fcb) = (u16)wb->sec;
	RL(rl_name_op) = (u16)(w->reload + (rl_name - (u8 *)reload_code));
	RL(rl_stamp) = (u16)w->stamp;
	RL(rl_off) = w->d1off;
	RL(rl_len) = D1_END - 0x100;
	*(u16 *)1 = (u16)w->reload;
	for(k = 0; k < sizeof w->rlfix; k++)
		w->rlfix[k] = (u8)(fix[k] - (u8 *)reload_code);
	w->rlpart[0] = (u8)(rl_off - (u8 *)reload_code);
	w->rlpart[1] = (u8)(rl_len - (u8 *)reload_code);
	w->rlpart[2] = (u8)(rl_offh - (u8 *)reload_code);
	w->d1len = D1_END - 0x100;
}

/* the other part of COMMAND.COM: from the end of this one to that of the
 * file */
static void
farload(void)
{
	u16 off = w->d1off + (u16)__end - 0x100;	/* (its variables are
						 * in the file) */

	RL(rl_off) = off;
	*(u8 *)&RL(rl_offh) = off < w->d1off;
	RL(rl_len) = *(u16 *)w->stamp - off;
	((void (*)(void))w->reload)();
}

/* go on in shell() with SP at `top` */
void onstack(u8 *top);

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

void
start1(void)
{
	static const u8 head[WORK_ENTRY_LEN] = WORK_ENTRY_HEAD;
	u8 *j = *(u8 **)6, *block = j, fresh = 0;

	/* the DOS entry of the programs: the ends of a program (functions
	 * 00h and 62h) are the warm start of MSXDOS.SYS, which loads this
	 * program again; the kernel here does not know them, or ends a
	 * program the way of a system that is not this one */
	u8 *e;

	j = WORK_ENTRY(j);		/* the files of the last command are
					 * still open: redir.c */
	if(j == block)
		block = 0;
	e = j;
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
		mkentry(e, (u16)j, d1kernel ? 0 : top);
		*(u8 *)5 = 0xC3;		/* 0005h: jp there */
		*(u8 **)6 = e;
		fresh = 1;
	}
	w = (struct work *)(e + WORK_ENTRY_SIZE);
	w->d1top = (u16)__end;
	if(fresh)
		w->khooks = w->nbufs = w->boot = 0, w->undo[0] = 0xC9;	/* ret */
	w->d1kernel = d1kernel;
	if(w->khooks)
		w->hooks[2 + w->boot] = w->assign[w->boot];	/* reload */
	if(w->nbufs)				/* no disk is known now */
		((void (*)(void))((u8 *)w + sizeof *w + 3))();
	wb = (struct workbuf *)(e - sizeof(struct workbuf));
	if((u8 *)wb < (u8 *)__end) {
		puts1("Not enough memory");	/* reloading COMMAND.COM */
		crlf();				/* would lose the work area */
	} else
		mkreload((u16)j);
	onstack(wb->stack + sizeof wb->stack);
}
