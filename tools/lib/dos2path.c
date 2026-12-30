/* The MSX-DOS 2 functions on paths, on a DOS 1 kernel (dos2on1.c), for
 * UNDEL: _PARSE, _PFILE, _GETCD and _FFIRST of one name.  The current
 * directory is that of COMMAND.COM, in its work area. */
#include "dos2on1.h"
#include "dos1work.h"

static byte par[32];		/* _DPARM of the disk */
static byte name[11];

static byte
fatbyte(uint off)		/* a byte of the FAT */
{
	byte *b = D2TOP();

	d2sectors(0x2F, par[0], par[4] + off / 512, 1, b);
	return b[off % 512];
}

/* the cluster after c, 0: none */
static uint
nextcl(uint c)
{
	uint v;

	if(par[28]) {
		v = fatbyte(c * 2);
		v |= (uint)fatbyte(c * 2 + 1) << 8;
		return v >= 0xFFF8 ? 0 : v;
	}
	v = fatbyte(c + c / 2);
	v |= (uint)fatbyte(c + c / 2 + 1) << 8;
	v = c & 1 ? v >> 4 : v & 0xFFF;
	return v >= 0xFF8 ? 0 : v;
}

static byte
upper(byte c)
{
	return c >= 'a' && c <= 'z' ? c - 32 : c;
}

static byte
ends(byte c)
{
	return c == 0 || c == ' ' || c == 9 || c == 13;
}

static byte
slash(byte c)
{
	return c == '\\' || c == '/';
}

/* an item of a path to 8 + 3; what follows it */
static const byte *
item(const byte *p, byte *n)
{
	byte k, i;

	for(k = 0; k < 11; k++)
		n[k] = ' ';
	if(*p == '.') {
		for(k = 0; *p == '.' && k < 2; k++)
			n[k] = *p++;
		return p;
	}
	for(k = 0, i = 8; !ends(*p) && !slash(*p); p++) {
		if(*p == '.') {
			k = 8;
			i = 11;
		} else if(*p == '*') {
			while(k < i)
				n[k++] = '?';
		} else if(k < i)
			n[k++] = upper(*p);
	}
	return p;
}

/* `name` in the directory: its entry in the sector buffer, 0: none */
static byte *
find(uint dir)
{
	byte *b = D2TOP(), *e;
	uint sec, n;
	byte k;

	for(;;) {
		if(dir) {
			if(dir < 2)
				return 0;
			sec = (par[15] | (uint)par[16] << 8) + (dir - 2) * par[3];
			n = par[3];
		} else {
			sec = par[13] | (uint)par[14] << 8;
			n = (par[15] | (uint)par[16] << 8) - sec;
		}
		for(; n; n--, sec++) {
			if(d2sectors(0x2F, par[0], sec, 1, b))
				return 0;
			for(e = b; e < b + 512; e += 32) {
				if(e[0] == 0)
					return 0;
				if(e[0] == 0xE5 || e[11] & 8)
					continue;
				for(k = 0; k < 11 && (name[k] == '?' || name[k] == e[k]); k++)
					;
				if(k == 11)
					return e;
			}
		}
		if(dir == 0 || (dir = nextcl(dir)) == 0)
			return 0;
	}
}

static struct work *
shell(void)
{
	return (struct work *)(*(byte **)6 + WORK_ENTRY_SIZE);
}

static byte
ffirst(const byte *p)
{
	uint dir = 0, de = d2de;
	byte *e, *fib = d2ix, err, attr = 0x10;

	d2l = 0;
	if(p[0] && p[1] == ':') {
		d2l = (p[0] | 32) - 'a' + 1;
		p += 2;
	}
	d2de = (uint)par;
	err = (byte)d2dparm();
	d2de = de;
	if(err)
		return err;
	if(slash(*p))
		p++;
	else if(par[0] == shell()->drive)
		dir = shell()->cwd;
	while(!ends(*p)) {
		if(!(attr & 0x10))
			return ENoDir;
		p = item(p, name);
		if(slash(*p))
			p++;
		if(name[0] == '.' && (name[1] == ' ' || dir == 0))
			continue;
		e = find(dir);
		if(e == 0)
			return ends(*p) ? ENoFile : ENoDir;
		attr = e[11];
		dir = e[26] | (uint)e[27] << 8;
	}
	fib[14] = attr;
	fib[19] = (byte)dir;
	fib[20] = (byte)(dir >> 8);
	return 0;
}

static byte
parse(void)
{
	const byte *p = (byte *)d2de, *last;
	byte f = 0;

	d2c = *(byte *)0xF247 + 1;
	if(p[0] && p[1] == ':') {
		d2c = (p[0] | 32) - 'a' + 1;
		if(d2c == 0 || d2c > 8)
			return EDrive;
		f = 4;
		p += 2;
	}
	for(last = p; !ends(*p); p++) {
		f |= 1;
		if(slash(*p)) {
			f |= 2;
			last = p + 1;
		}
	}
	d2de = (uint)p;
	d2hl = (uint)last;
	if(last[0] == '.')
		f |= last[1] == '.' ? 0xC0 : 0x40;
	else
		for(; last < p; last++)
			if(*last == '.')
				f |= 0x10;
			else {
				f |= f & 0x10 ? 0 : 8;
				if(*last == '*' || *last == '?')
					f |= 0x20;
			}
	d2b = f;
	return 0;
}

uint
d2path(uint fn)
{
	const byte *s;
	byte *d;

	switch(fn) {
	case 0x40:
		return ffirst((byte *)d2de);
	case 0x59:
		d = (byte *)d2de;
		if(d2b == 0 || d2b - 1 == shell()->drive)
			for(s = shell()->path + 1; *s; )
				*d++ = *s++;
		*d = 0;
		return 0;
	case 0x5B:
		return parse();
	case 0x5C:
		d2de = (uint)item((byte *)d2de, (byte *)d2hl);
		return 0;
	}
	return NotMine;
}
