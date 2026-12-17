#include "kernel.h"

__asm
	.text
/* Jump table to routines called from outside this bank. */
/* Must be the first module of the bank after the header and the routines */
/* of the compiler, at KJUMP, and match the definition in data.h. */

	jp	Q_SETUP_GHOST_DOS2
	jp	Q_SETUP_GHOST_DOS1
	jp	Q_GHOST_PROMPT_DOS2
	jp	Q_PRINT_KERNEL_MSG
	jp	Q_F_FORMAT
	jp	Q_UNDO_GHOST_DRVTBL
	jp	Q_FMT_PRINT_AND_CHOOSE
	jp	Q_DSK_CHOICE_BUF
	jp	Q_CIDRIVER
	jp	Q_CUDRIVER
	jp	Q_PS_BOOT
	jp	Q_PS_GET_EMU
	jp	Q_F_PSOPS
	jp	Q_CBOOTKEYS
	jp	Q_CEMUKILL
	jp	Q_CALL_EXTRA
	jp	Q_CSETSCREEN
	jp	Q_PS_SCREEN
	jp	Q_F_FMT
	jp	Q_NEW_UPB6
	jp	Q_F_BFIN
	jp	Q_CN_LINE6
	jp	Q_P3_BUILD
	jp	Q_P3_SIZE
	jp	Q_P3_ROM_SIZE
__endasm;
