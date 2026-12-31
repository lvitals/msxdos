/* Commands on directories, and MODE, that are read from the disk when typed
 * (sh2.c): MOVE and MVDIR, RD, PUSHD and POPD. */
#include "cmds.h"

/* -------- MOVE, MVDIR */

static struct loc to;

static u8
moveone(struct loc *l, struct dirent *e, u16 index)
{
	struct dirent x;
	u16 s, o, ds, dof, c;

	if(!ask(e->name))
		return 0;
	if(fs_find(to.dir, e->name, &x, &ds, &dof) == FsOk) {
		failname(e->name, "File exists");
		return 0;
	}
	if(e->attr & AttrDir)
		/* not into itself or below it */
		for(c = to.dir; c; ) {
			u16 i = 0;
			struct dirent p;

			if(c == e->cluster) {
				failname(e->name, "Invalid directory move");
				return 0;
			}
			if(!fs_next(c, &i, &p) || !fs_next(c, &i, &p))
				break;
			c = p.cluster;	/* the second entry is ".." */
		}
	if(fs_create(to.dir, e->name, &x, &ds, &dof)) {
		failname(e->name, "Disk full");
		return 0;
	}
	if(fs_putent(ds, dof, e))
		return FsDisk;
	fs_where(l->dir, index, &s, &o);
	memcpy(&x, e, sizeof x);
	x.name[0] = 0xE5;
	if(fs_putent(s, o, &x))
		return FsDisk;
	if(e->attr & AttrDir) {		/* its ".." */
		if(fs_readsec(fs_secof(e->cluster), wb->sec))
			return FsDisk;
		*(u16 *)(wb->sec + 32 + 26) = to.dir;
		if(fs_writesec(fs_secof(e->cluster), wb->sec))
			return FsDisk;
	}
	return 0;
}

/* MOVE name... dir [/S] [/P] [/H] */
static void
move1(u8 kind)
{
	struct loc l;
	u8 k, r;
	const char *p;

	if(!options("SPH") || !need(2))
		return;
	to.drive = drivepart(arg[nargs - 1], &p);
	if(to.drive == 0xFF)
		return;
	to.dir = walk(arg[nargs - 1], to.path);
	if(to.dir == 0xFFFF) {
		fail("Directory not found");
		return;
	}
	for(k = 1; k + 1 < nargs; k++) {
		if(!locate(arg[k], &l, kind == Files))
			return;
		if(l.drive != to.drive) {
			fail("Not the same disk");
			return;
		}
		if(l.dir == to.dir && !(opt & OptS))
			continue;
		found = 0;
		r = each(&l, kind, moveone);
		if(r)
			failfs(r);
		else if(found == 0)
			fail(kind == Dirs ? "Directory not found" : "File not found");
	}
}

void c_move(void) { move1(Files); }
void c_mvdir(void) { move1(Dirs); }

/* everything in the directory `dir`, its subdirectories too */
static u8
wipe(u16 dir)
{
	struct dirent e;
	u16 i = 0, s, o;
	u8 r;

	while(fs_next(dir, &i, &e)) {
		if((e.attr & AttrVol) || isdots(&e))
			continue;
		if(leftout(&e))
			return FsNotEmpty;
		if(e.attr & AttrDir) {
			r = wipe(e.cluster);
			if(r)
				return r;
		}
		fs_where(dir, i - 1, &s, &o);
		fs_freechain(e.cluster);
		fs_gone(&e);
		if(fs_putent(s, o, &e))
			return FsDisk;
	}
	return fs_flushfat();
}

static u8 rdtree;

static u8
rdone(struct loc *l, struct dirent *e, u16 index)
{
	u8 r;

	(void)index;
	if(!ask(e->name))
		return 0;
	if(rdtree) {
		r = wipe(e->cluster);
		if(r) {
			failname(e->name, fs_error(r));
			return 0;
		}
	}
	r = fs_rmdir(l->dir, e->name);
	if(r)
		failname(e->name, fs_error(r));
	return 0;
}

/* RD path... [/S] [/P] [/H] */
void
c_rd(void)
{
	struct loc l;
	u8 k;
	u16 s;

	if(!options("SPH") || !need(1))
		return;
	s = opt;
	for(k = 1; k < nargs; k++) {
		if(!locate(arg[k], &l, 0))
			return;
		found = 0;
		rdtree = (s & OptS) != 0;
		opt = s & ~OptS;	/* /S: what is inside, not where */
		each(&l, Dirs, rdone);
		opt = s;
		if(found == 0)
			fail("Directory not found");
	}
}

/* PUSHD [d:][path]: the current drive and directory go on the stack of
 * w->pushd, and the current ones become those of the path (CDD); with no
 * path, they change places with the top of the stack.  POPD: back to the
 * top, which leaves the stack. */
static u16
pushdlen(void)
{
	char *p = (char *)w->pushd;

	while(*p)
		p += strlen(p) + 1;
	return (u16)(p - (char *)w->pushd);
}

/* the top of the stack, NULL when it is empty */
static char *
pushdtop(void)
{
	char *p = (char *)w->pushd, *last = 0;

	while(*p) {
		last = p;
		p += strlen(p) + 1;
	}
	return last;
}

static u8
pushcur(void)
{
	u16 n = pushdlen();
	char *p = (char *)w->pushd + n;

	if(n + 3 + strlen((char *)w->path) + 1 >= sizeof w->pushd) {
		fail("Directory stack full");
		return 0;
	}
	where(p);
	p[strlen(p) + 1] = 0;
	return 1;
}

static void
pushd1(void)
{
	char top[68], *t;
	const char *p;
	u8 dr;

	fs_use(w->drive);		/* chdir1() reads it */
	if(nargs < 2) {
		t = pushdtop();
		if(t == 0) {
			fail("Directory stack empty");
			return;
		}
		strcpy(top, t);
		*t = 0;			/* off the stack */
		if(!pushcur())
			return;
		goto1(top);
		return;
	}
	if(!pushcur())
		return;
	t = pushdtop();
	p = arg[1];
	if(p[0] && p[1] == ':') {	/* as CDD: the drive too */
		dr = (u8)((p[0] | 32) - 'a');
		if(dr != w->drive)
			setdrive(dr);
		if(dr != w->drive) {
			*t = 0;		/* it failed: off the stack */
			return;
		}
		if(p[2] == 0)
			return;
	}
	if(!chdir1(p))
		*t = 0;
}

static void
popd1(void)
{
	char top[68], *t = pushdtop();

	fs_use(w->drive);
	if(t == 0) {
		fail("Directory stack empty");
		return;
	}
	strcpy(top, t);
	*t = 0;
	goto1(top);
}

void
c_pushd(void)
{
	char old[67];

	where(old);
	pushd1();
	moved(old);
}

void
c_popd(void)
{
	char old[67];

	where(old);
	popd1();
	moved(old);
}

/* MODE columns [rows]: 80 columns need the VDP of an MSX2 */
void
c_mode(void)
{
	u8 cols, rows = *(u8 *)0xF3B1;		/* CRTCNT */
	u8 slot = *(u8 *)0xFCC1;

	if(!need(1))
		return;
	cols = number(arg[1]);
	if(nargs > 2)
		rows = number(arg[2]);
	if(cols == 0 || cols > 80 || rows == 0 || rows > 26
	    || (cols > 40 && rdslt_bios(0x2D) == 0)) {
		bad("Invalid parameter");
		return;
	}
	*(u8 *)0xF3B1 = rows;
	if(cols > 32) {
		*(u8 *)0xF3AE = cols;		/* LINL40, INITXT */
		slotcall(slot, 0x6C, 0, 0, 0, 0);
	} else {
		*(u8 *)0xF3AF = cols;		/* LINL32, INIT32 */
		slotcall(slot, 0x6F, 0, 0, 0, 0);
	}
}
