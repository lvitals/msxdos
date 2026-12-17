#include "kernel.h"

__asm
	.globl	PRINT_HELP
	.text
/* Help texts of the CALL commands, printed when a command that needs */
/* parameters is run without them, and the list printed by CALL MSXDOS. */
/* The commands are in banks 4 and 6, which can run BDOS function code, */
/* so the texts live here to keep that space free. */
/* The handlers call PRINT_HELP through the BPROC vector in bank.inc */
/* (CALBNK with A=B.INIT, IX=B1V_PRINT_HELP). */

/* Print a CALL command help text. */
/* Input: E = help text number (HLP_xxx in const.inc) */
/* Modifies: AF, BC, DE, HL */

PRINT_HELP:
	ld	hl,HELP_TEXTS
	inc	e
PH_SKIP:
	dec	e
	jr	z,PRINT_TEXT
	xor	a
	ld	b,a
	ld	c,a
	cpir	/* Skip to the next text */
	jr	PH_SKIP

/* Print a zero-terminated help text. */

/* Special character codes: */
/* 1: 80 columns: print 1 space then skip spaces. 40 columns: print new line. */
/* 2: 80 columns: skip spaces (no leading space). 40 columns: print new line. */
/* 3: 80 columns: nothing. 40 columns: print "Press any key to continue...", */
/* wait for key, erase the message line, then continue printing. */

/* Input: HL = pointer to string. */
/* Modifies: AF, HL */

/* LINL40 = 0xF3AE: in the headers */
/* CHGET = 0x9F: in the headers */

PRINT_TEXT:
	ld	a,(LINL40)
	cp	41
	jr	c,PCH_40

PCH_80:
	ld	a,(hl)
	inc	hl
	or	a
	ret	z
	cp	4
	jr	nc,PCH_80DO
	cp	3
	jr	z,PCH_80	/* Code 3: no-op in 80-col */
	cp	1
	ld	a,32
	call	z,0x18
PCH_80NS:
	ld	a,(hl)
	inc	hl
	or	a
	ret	z	/* String ends with code 1/2 + only spaces */
	cp	32
	jr	z,PCH_80NS
PCH_80DO:
	rst	0x18
	jr	PCH_80

PCH_40:
	ld	a,(hl)
	inc	hl
	or	a
	ret	z
	cp	4
	jr	nc,PCH_40_DO
	cp	3
	jr	z,PCH_40_PAUSE
/* Codes 1 and 2: new line */
	ld	a,13
	rst	0x18
	ld	a,10
PCH_40_DO:
	rst	0x18
	jr	PCH_40

PCH_40_PAUSE:
	push	hl	/* Save string pointer */
	ld	hl,PCH_PAUSE_MSG
PCH_40_PMSG:
	ld	a,(hl)
	or	a
	jr	z,PCH_40_WAIT
	rst	0x18
	inc	hl
	jr	PCH_40_PMSG
PCH_40_WAIT:
	call	CHGET	/* Wait for key press */
/* Erase the message: CR + ESC K (VT52 erase to end of line) */
	ld	a,13
	rst	0x18
	ld	a,27
	rst	0x18
	ld	a,75
	rst	0x18
	pop	hl	/* Restore string pointer */
	jr	PCH_40
__endasm;

static const char PCH_PAUSE_MSG[] =
	"Press any key to continue..."
	/* The texts, zero-terminated and in the order of the HLP_xxx numbers. */
	/* See PRINT_TEXT for the meaning of the codes 1 to 3. */;

static const char HELP_TEXTS[] =
	/* HLP_MAPDRV (0) */
	"CALL MAPDRV[L](<drive>[,<partition>\002"
	"  [,<device>[,<slot>[,<segment>]]]])\r\n"
	"CALL MAPDRV[L](<drive>,<filename>\002"
	"  [,<flags>])\r\n"
	"\r\n"
	"<drive>: \"A:\" to \"H:\" or 1 to 8,\001"
	"         or 0 for default drive\r\n"
	"<partition>: >=1: partition number\r\n"
	"             0: device sector zero\r\n"
	"             -1: unmap drive\r\n"
	"             -2: automatic mapping\r\n"
	"             -3: don't set partition\r\n"
	"<device>: device number (1-255)\r\n"
	"<slot>: of driver, main + 4*sub, or\001"
	"        0 for primary controller\r\n"
	"<segment>: RAM driver segment\001"
	"           (FFh or omit for ROM)\r\n"
	"\r\n"
	"<filename>: full path of file to mount\r\n"
	"<flags>: 1 for read-only mount mode\001"
	"         0 for default (read/write)\r\n"
	"\r\n"
	"\003"
	"MAPDRVL locks drive after mapping\001"
	"      (not available in MSX-DOS 1 mode)\r\n"
	"Default <partition>: automatic mapping\r\n"
	"Default <device>, <slot>:\001"
	"  the ones already mapped\r\n"
	"\000"
	/* HLP_USR (1) */
	"CALL USR(<run address>\002"
	"         [,<registers address>])\r\n"
	"\r\n"
	"<run address>: Address of code to run\r\n"
	"<registers address>: Address of a\001"
	"      12-byte buffer for Z80 registers\r\n"
	"\r\n"
	"CALL USR(-1) does nothing.\001"
	"Use it together with ON ERROR GOTO\r\n"
	"to detect MSXDOS from BASIC.\r\n"
	"\r\n"
	"Registers buffer is read before\001"
	"and updated after execution\r\n"
	"\r\n"
	"Order of registers in buffer:\r\n"
	"F, A, C, B, E, D, L, H,\001"
	"IXl, IXh, IYl, IYh\000"
	/* HLP_LOCKDRV (2) */
	"CALL LOCKDRV(<drive>[,<action>])\r\n"
	"\r\n"
	"<drive>: \"A:\" to \"H:\" or 1 to 8,\001"
	"         or 0 for default drive\r\n"
	"<action>: 0 to unlock, non-0 to lock,\001"
	"          omit to show current status\000"
	/* HLP_CHDRV (3) */
	"CALL CHDRV(<drive>)\r\n"
	"\r\n"
	"<drive>: \"A:\" to \"H:\" or 1 to 8\000"
	/* HLP_UDRIVER (4) */
	"UDRIVER(<slot>,<seg>[,<flags>])\r\n"
	"\r\n"
	"<flags>: 2 for silent mode\r\n"
	"\000"
	/* HLP_IDRIVER (5) */
	"IDRIVER(<file>[,<flags>[,<data>\002"
	"  [,<data>...]]])\r\n"
	"IDRIVER(<file>,<flags>,<pointer>\002"
	"  ,<length>)\r\n"
	"\r\n"
	"<data>: initialization bytes/words\r\n"
	"<pointer>, <length>: init data area\r\n"
	"<flags>: the sum of zero or more of:\r\n"
	"  1: Map drive after install\r\n"
	"  2: Silent mode\r\n"
	"  4: Use <pointer>,<length> syntax\r\n"
	"\000"
	/* HLP_BOOTKEYS (6) */
	"BOOTKEYS([<keys>])\r\n"
	"\r\n"
	"Set the boot keys whose meaning is\001"
	"inverted, in the persistent storage.\r\n"
	"\r\n"
	"<keys>: sum of 2 4 8 16 32 64 128 for\001"
	"the keys 1 to 7,\r\n"
	"&H1000 for SHIFT, &H2000 for CTRL.\r\n"
	"-1: not set, use the ones in the ROM.\r\n"
	"-2 or nothing: show the current state.\r\n"
	"\000"
	/* HLP_SETSCREEN (7) */
	"SETSCREEN([<items>])\r\n"
	"\r\n"
	"Keep the screen parameters in the\001"
	"persistent storage.\r\n"
	"They are applied at boot time.\r\n"
	"\r\n"
	"1: store the current parameters,\001"
	"as SET SCREEN, SET ADJUST, SET BEEP.\r\n"
	"-1: remove the stored parameters.\r\n"
	"0 or nothing: show what's stored.\r\n"
	"\000"
	/* HLP_MSXDOS (8) */
	"\r\n"
	"Available MSXDOS CALL commands:\r\n"
	"\r\n"
	"_BOOTKEYS()\r\n"
	"_CHDRV (same as MSX-DOS 2,\001"
	"        but works in DOS 1 mode)\r\n"
	"_CURDRV\r\n"
	"_DRIVERS\r\n"
	"_DRVINFO\r\n"
	"_EMUKILL\r\n"
	"_FDISK[(\"<command>\")]\r\n"
	"_IDRIVER()\r\n"
	"_LOCKDRV() *\r\n"
	"_MAPDRV()\r\n"
	"_MAPDRVL() *\r\n"
	"_SETSCREEN()\r\n"
	"_UDRIVER()\r\n"
	"_USR()\r\n"
	"\r\n"
	"Commands with * are not available\001"
	"in MSX-DOS 1 mode.\r\n"
	"\r\n"
	"\003"
	"Commands with () accept parameters.\r\n"
	"Invoke them without parameters\001"
	"for parameter usage information.";
