/* The entries of bank 1, at KJUMP: what the other banks call here, each
 * one by its B1V_ address (kernel.h), through CALBNK.  MAP_SCAN, DOSINIT,
 * BOOT_MENU and SKIP_FIRM were the start-up from ROM, which this kernel
 * does not have: their places stay, and lead to a RET. */
#include "kernel.h"

__asm
	.text
	jp	B1_NONE	/* MAP_SCAN */
	jp	B1_NONE	/* DOSINIT */
	jp	ROM_MSG
	jp	ERR_MSG
	jp	MAPBIO
	jp	B1_NONE	/* BOOT_MENU */
	jp	B1_NONE	/* SKIP_FIRM */
	jp	SETHOOKS
	jp	DSKERRMSG
	jp	FIND_CMD
	jp	CHK_FDISK
	jp	PRINT_HELP
	jp	INIT_KERNEL_DATA_SEG
	jp	INIT_KERNEL_SOURCE
	jp	INIT_KERNEL
B1_NONE:
	ret
__endasm;
