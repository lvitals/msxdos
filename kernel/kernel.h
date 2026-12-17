/* What every module of the kernel shares: the banks, the header of a
 * bank, the constants and the fixed data. Plain numbers, so that the
 * __asm blocks can use them too. */
#ifndef KERNEL_H
#define KERNEL_H

#include "const.h"
#include "data.h"
#include "kvar.h"
#include "version.h"
#include "sdk.h"
#include "kernel_install.h"
#include "memmodel.h"
#include "kcore.h"

/* the banks of the kernel, 16 KB each, seen at 4000h-7FFFh; bank 3 keeps the part of FDISK that runs in page 2 */
#define B_MAIN		0	/* header, start-up, Disk BASIC, BDOS entry */
#define B_INIT		1	/* initialization, messages */
#define B_KERNEL	2	/* file system */
#define B_FDISK2	3	/* FDISK, the part copied to page 2 */
#define B_FCB		4	/* FCB functions, environment, clock, devices */
#define B_FDISK		5	/* partition editor (CALL FDISK) */
#define B_FORMAT	6	/* format, line editor, persistent storage */
#define KERNEL_BANKS	7	/* the driver starts at bank DV_BANK */

/* the header, the same in every bank */
#define K_SIZE		0x40FE	/* number of kernel banks */
#define BNK_ID		0x40FF	/* number of this bank */
#define CHGBNK_SIZE	0x30	/* bank switching code, at CHGBNK */
/* after the header, in every bank: the routines the compiler calls (rt.c);
 * then, in banks 4 and 6, the jump table of the bank (data.h) */
#define KRT		0x4100
#define KRT_SIZE	0x40
#define KJUMP		0x4140
#define CUR_BANK	BNK_ID
/* the end of bank 0, up to CHGBNK: COMMON_INIT, the fixed entry that every
 * bootstrap calls (commoninit.c, at 7ED0h by kernel.mem) */
#define COMMON_INIT_AREA	0x7ED0
#define COMMON_INIT_AREA_SIZE	0x100

/* the entries of bank 1 (bank1/jump.c), three bytes each from KJUMP: a
 * bank calls one with CALBNK, A = B_INIT and IX = its B1V_ address. Bank
 * 0 has at the same addresses the calls that do that (bank0/init.c), so
 * there the plain name is the entry. */
#define B1V_MAP_SCAN	0x4140	/* (ROM start-up: a RET) */
#define B1V_DOSINIT	0x4143	/* (ROM start-up: a RET) */
#define B1V_ROM_MSG	0x4146
#define B1V_ERR_MSG	0x4149
#define B1V_MAPBIO	0x414C
#define B1V_BOOT_MENU	0x414F	/* (ROM start-up: a RET) */
#define B1V_SKIP_FIRM	0x4152	/* (ROM start-up: a RET) */
#define B1V_SETHOOKS	0x4155
#define B1V_DSKERRMSG	0x4158
#define B1V_FIND_CMD	0x415B
#define B1V_CHK_FDISK	0x415E
#define B1V_PRINT_HELP	0x4161
#define B1V_INIT_KDATA	0x4164	/* A = page-2 work segment to initialize */
#define B1V_INIT_KSOURCE 0x4167	/* HL = resident block-source record */
#define B1V_INIT_KERNEL	0x416A	/* HL = KINI descriptor */
#define B1V_COUNT	15

#ifdef BANK
#if BANK == B_MAIN
#define ROM_MSG	B1V_ROM_MSG
#define ERR_MSG	B1V_ERR_MSG
#define MAPBIO	B1V_MAPBIO
#define SETHOOKS	B1V_SETHOOKS
#define DSKERRMSG	B1V_DSKERRMSG
#define FIND_CMD	B1V_FIND_CMD
#define CHK_FDISK	B1V_CHK_FDISK
#define PRINT_HELP	B1V_PRINT_HELP
#define INIT_KDATA	B1V_INIT_KDATA
#define INIT_KSOURCE	B1V_INIT_KSOURCE
#define INIT_KERNEL	B1V_INIT_KERNEL
#endif
#endif

/*
 * The C functions of the kernel take their first arguments in registers
 * (BC, DE, HL), n of them:
 *	KCALL(2) int f(int a, int b);
 * and one of another bank is called through a jump of this bank's own,
 * which CALBNK carries out (BC, DE and HL go through it untouched, and so
 * does the result in HL; IX, the frame of the C function that calls, goes
 * in HL' as CALBNK wants and comes back as it was):
 *	KCALL(2) int far_f(int a, int b);
 *	KFAR(f, B_KERNEL)
 * far_f(1, 2) then calls f in bank B_KERNEL and comes back to this bank.
 */
#define KCALL(n)	__attribute__((regparm(n)))
#define KFAR_(name, bank)	__asm__(".text\nfar_" #name ":\n\tpush ix\n\texx\n\tpop hl\n\texx\n" \
	"\tld a," #bank "\n\tld ix," #name "\n\tjp 0x4042\n");
#define KFAR(name, bank)	KFAR_(name, bank)

#endif
