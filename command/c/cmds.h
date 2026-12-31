/* What the commands on files share: cmd0.c, for cmd1.c, cmd4.c and cmd5.c */
#ifndef CMDS_H
#define CMDS_H

#include "sh.h"
#include <string.h>

enum {
	OptA = 1, OptB = 2, OptH = 4, OptP = 8, OptS = 16, OptT = 32,
	OptV = 64, OptW = 128, Opt2 = 256
};

extern u16 opt;		/* the options of the line */

enum { Files = 1, Dirs = 2, Both = 3 };
enum { Stop = 0xFF };	/* each() stops, the error already shown */
#define AttrRO		0x01
#define AttrHid		0x02
#define AttrSys		0x04
#define AttrArc		0x20

/* the place a name selects: a drive, a directory and the 8 + 3 of the
 * names in it, ? for any character */
struct loc {
	u8 drive;
	u16 dir;
	u8 pat[11];
	char path[64];		/* the directory, \ ... */
};

typedef u8 (*visit)(struct loc *l, struct dirent *e, u16 index);
extern u16 found;	/* what each() found */
extern u8 dots;

char *chr(const char *s, char c);
u8 wild(const u8 *n);
void move(char *d, const char *s, u16 n);
void msg(const char *s);
void fail(const char *s);
void failfs(u8 e);
u8 upper(char c);
u8 options(const char *valid);
u8 drivepart(const char *s, const char **rest);
u8 locate(const char *s, struct loc *l, u8 contents);
u8 match(const u8 *pat, const u8 *name);
u8 isdots(const struct dirent *e);
u8 leftout(const struct dirent *e);
void fname(char *out, const u8 *n);
void failname(const u8 *n, const char *s);
u8 ask(const u8 *n);
u8 each(struct loc *l, u8 kind, visit f);
void date(u16 d);
void time1(u16 t);
void volname(u8 d);
u8 chdir1(const char *s);
void setdrive(u8 d);
u8 goto1(const char *d);
void where(char *s);
void moved(const char *old);

#endif
