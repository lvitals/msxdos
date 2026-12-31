/* The second part of the DOS 1 mode, after the first in COMMAND.COM: the
 * commands seldom used, which would take memory from the others.  The warm
 * start of the shell reads it to 0100h instead of the first one (farload() in
 * sh.c), with the line at 0081h and the work area as it was; at its end the
 * first one is read again. */
#include "sh.h"
#include <string.h>

void start2(void);

__asm
	.text
	.globl	D2_head, main
D2_head:
main:
	ld	hl,__load_end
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
	call	start2
	jp	0
	.globl	onstack2
onstack2:
	pop	hl
	pop	hl
	ld	sp,hl
	call	command2
	jp	0
__endasm;

void onstack2(u8 *top);

static const struct {
	const char *name;
	void (*f)(void);
} cmds[] = {
	{ "FORMAT", c_format }, { "HERTZ", c_hertz }, { "MEM", c_mem },
	{ "MEMORY", c_mem }, { "ASSIGN", c_assign }, { "BOOT", c_boot },
	{ "BUFFERS", c_buffers }, { "DRVINFO", c_drvinfo },
	{ "DSKCHK", c_dskchk }, { "HISTORY", c_history }, { "LOCK", c_lock },
	{ "ALIAS", c_aliasfile }, { "ATTRIB", c_attrib }, { "ATDIR", c_atdir },
	{ "VOL", c_vol }, { "DATE", c_date }, { "TIME", c_time },
	{ "VER", c_ver }, { "COLOR", c_color }, { "FREE", c_free },
	{ "VERIFY", c_verify }, { "YENSLASH", c_yenslash },
	{ "RD", c_rd }, { "RMDIR", c_rd }, { "PUSHD", c_pushd },
	{ "POPD", c_popd }, { "MODE", c_mode }, { "MOVE", c_move },
	{ "MVDIR", c_mvdir },
};

void
command2(void)
{
	u8 k;

	split((char *)0x81);
	if(nargs == 0)
		return;
	fs_setdrive(w->drive);
	for(k = 0; k < sizeof cmds / sizeof cmds[0]; k++)
		if(eq(arg[0], cmds[k].name))
			cmds[k].f();
	fs_flushfat();
}

void
start2(void)
{
	u8 *e = WORK_ENTRY(*(u8 **)6);

	w = (struct work *)(e + WORK_ENTRY_SIZE);
	wb = (struct workbuf *)(e - sizeof(struct workbuf));
	/* the next warm start is that of the shell */
	*(u16 *)(w->reload + w->rlpart[0]) = w->d1off;
	*(u16 *)(w->reload + w->rlpart[1]) = w->d1len;
	w->reload[w->rlpart[2]] = 0;
	onstack2(wb->stack + sizeof wb->stack);
}
