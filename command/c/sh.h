/* The commands of COMMAND.COM when the kernel is a DOS 1 one (an MSX
 * with no memory mapper), or one that is not of this system: written in
 * C, with their own FAT12 so that they have directories.
 *
 * A DOS 1 kernel runs with its ROM in page 1: nothing given to it may be
 * at 4000h-7FFFh. The code is there; every buffer it hands to the
 * kernel is in the work area (struct work, struct workbuf), high in page 2
 * or 3, below the kernel. */
#ifndef SH_H
#define SH_H

typedef unsigned char u8;
typedef unsigned int u16;
typedef unsigned long u32;

#include "dos1work.h"

extern struct work *w;
extern struct workbuf *wb;

/* bdos.c: the DOS through 0005h; A comes back, and HL in bdos_hl */
u8 bdos(u8 fn, u16 de, u16 hl);
u8 bdos2(u8 fn, u16 de, u16 hl, u8 b);
extern u16 bdos_hl, bdos_de, bdos_bc;
void putch(char c);
void puts1(const char *s);
void putnum(u32 v, u8 width);
void crlf(void);
u8 getkey(void);

/* fs.c: FAT12 on the disk of the current drive */
struct dirent {
	u8 name[11];
	u8 attr;
	u8 rsv[10];
	u16 time, date;
	u16 cluster;
	u32 size;
};
#define AttrDir		0x10
#define AttrVol		0x08

u8 fs_mount(void);
u8 fs_drive(void);
void fs_setdrive(u8 d);
u8 fs_find(u16 dir, const u8 *name, struct dirent *e, u16 *sec, u16 *off);
u8 fs_next(u16 dir, u16 *index, struct dirent *e);
u8 fs_mkdir(u16 dir, const u8 *name);
u8 fs_rmdir(u16 dir, const u8 *name);
u8 fs_rename(u16 dir, const u8 *from, const u8 *to);
u8 fs_delete(u16 dir, const u8 *name);
u8 fs_create(u16 dir, const u8 *name, struct dirent *e, u16 *sec, u16 *off);
u8 fs_read(u16 cluster, u16 n, u8 *buf);
u16 fs_secof(u16 cluster);
u16 fs_clof(u16 sec);
void fs_cut(u16 cluster, u8 all);
void fs_stamp(struct dirent *e);
u8 fs_where1(u16 dir, const u8 *name, u16 *sec, u16 *off);
u16 fs_nextcl(u16 cluster);
u16 fs_alloc(u16 after);
u8 fs_freechain(u16 cluster);
u8 fs_writesec(u16 sec, const u8 *buf);
u8 fs_readsec(u16 sec, u8 *buf);
u8 fs_flushfat(void);
void fs_gone(struct dirent *e);
u8 fs_wipe(void);
u8 fs_putent(u16 sec, u16 off, const struct dirent *e);
u16 fs_spc(void);
u16 fs_free(void);
const char *fs_error(u8 e);
enum { FsOk, FsNotFound, FsExists, FsFull, FsNotEmpty, FsNotDir, FsIsDir, FsDisk, FsBadName, FsFormat };

u8 fs_use(u8 d);
u8 fs_where(u16 dir, u16 index, u16 *sec, u16 *off);

/* sh.c: the words of the command line, and what the commands share */
extern char *arg[];
extern u8 nargs;
extern u8 tmp[11], tmp2[11];
void err(u8 e);
u8 eq(const char *a, const char *b);
u8 need(u8 n);
u16 walk(const char *p, char *newpath);
u8 pathname(const char *s, u16 *dir, u8 *n);
void two(u16 v);
char *getenv1(const char *name);
void setenv1(const char *name, const char *val);
char *item(char *tab, const char *name);
void setitem(char *tab, const char *name, const char *val);
void split(char *line);
u8 strncmp1(const char *a, const char *b, u8 n);
void memmove1(char *d, const char *s, u16 n);
void line(const char *s);	/* and a new line */
u8 bad(const char *s);		/* an error: 0 */
u8 number(const char *s);
void nokeys(void);		/* what was typed before goes */
u8 progpath(const char *s, u16 *dir);

/* util.c: a byte and a routine of a ROM, with its carry and A */
u8 rdslt_bios(u16 addr);
u8 rdslt(u8 slot, u16 addr);
u16 slotcall(u8 slot, u16 addr, u16 a, u16 de, u16 hl, u16 bc);
extern u8 slota, slotcf;

/* redir.c, hooks.c */
u8 redir_begin(const char *in, const char *out, u8 app, u8 del);
void redir_end(void);
u8 hooks(void);
void setbufs(u8 n);
void mkentry(u8 *e, u16 kernel, u8 *top);	/* util.c */

/* cmd1.c: the commands on files, with the options of the full COMMAND.COM */
void c_dir(void), c_dirb(void), c_cd(void), c_cdd(void), c_md(void);
void c_rd(void), c_ren(void), c_rndir(void), c_del(void), c_type(void);
void c_copy(void), c_concat(void), c_move(void), c_mvdir(void);
void c_attrib(void), c_atdir(void), c_vol(void), c_free(void);
void c_path(void), c_cdpath(void), c_echos(void), c_beep(void);
void c_date(void), c_time(void), c_pushd(void), c_popd(void), c_color(void);
void nl(void);			/* a new line, paged by /P */
void paged(u8 on);

void c_verify(void), c_mode(void), c_reset(void);

/* cmd2.c, cmd3.c: those of sh2.c */
void c_format(void), c_hertz(void), c_mem(void);
void c_assign(void), c_boot(void), c_buffers(void), c_drvinfo(void);
void c_dskchk(void), c_history(void), c_lock(void), c_aliasfile(void);
void c_ver(void), c_yenslash(void);
void yenpat(u8 on);		/* util.c */

/* name.c */
u8 tofcb(const char *s, u8 *name);	/* "NAME.EXT" to 8 + 3; 0 if bad */
void showname(const u8 *name);

#endif
