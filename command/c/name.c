/* File names: typed ones to the 8 + 3 of a directory entry, and back. */
#include "sh.h"
#include <string.h>

static u8
strchr1(const char *set, char c)
{
	for(; *set; set++)
		if(*set == c)
			return 1;
	return 0;
}

static u8
upper(u8 c)
{
	return c >= 'a' && c <= 'z' ? c - 32 : c;
}

/* "NAME.EXT" (and "*", "?") to 11 characters; 0 when it is not a name */
u8
tofcb(const char *s, u8 *name)
{
	u8 k = 0, lim = 8;

	memset(name, ' ', 11);
	if(s[0] == '.' && (s[1] == 0 || (s[1] == '.' && s[2] == 0))) {
		name[0] = '.';
		if(s[1])
			name[1] = '.';
		return 1;
	}
	for(; *s; s++) {
		if(*s == '.') {
			if(lim == 11)
				return 0;
			k = 8;
			lim = 11;
			continue;
		}
		if(*s == '*') {
			while(k < lim)
				name[k++] = '?';
			continue;
		}
		if(*s <= ' ' || strchr1("\\/:;,=+<>|\"[]", *s))
			return 0;
		if(k == lim)
			return 0;
		name[k++] = upper((u8)*s);
	}
	return name[0] != ' ';
}

void
showname(const u8 *name)
{
	u8 k;

	for(k = 0; k < 8 && name[k] != ' '; k++)
		putch((char)name[k]);
	if(name[8] != ' ') {
		putch('.');
		for(k = 8; k < 11 && name[k] != ' '; k++)
			putch((char)name[k]);
	}
}
