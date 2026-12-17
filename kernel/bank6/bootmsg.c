#include "kernel.h"

__asm
	.globl	Q_PRINT_KERNEL_MSG
	.text
/* Local EQUs */

/* CALSLT = 0x1C: in the headers */

/* BUF = 0xF55E: in the headers */
/* LINL40 = 0xF3AE: in the headers */

/* PRINT_KERNEL_MSG - Print kernel initialization status message */
/* Called from bank 0 via C4PBK (with bank 6 flag). */

/* Input: C = type: */
/* 0 = "Initializing msxdos kernel at [slot ]X: <name>" */
/* (40-col: no "slot", name on 2nd line; 80-col: all on one line) */
/* 1 = "Skipping msxdos kernel at slot X" */
/* 2 = "Driver initialization OK" */
/* 3 = "Driver initialization failed!" */
/* 4 = "msxdos kernel version X.Y.Z, Press N to show the boot menu" */
/* B = slot number (used for types 0 and 1) */

Q_PRINT_KERNEL_MSG:

	ld	a,c
	or	a
	jr	z,PKM_INITIALIZING
	dec	a
	jr	z,PKM_SKIPPING
	dec	a
	jr	z,PKM_INIT_OK
	dec	a
	jr	z,PKM_INIT_FAILED
/* Type 4: version + press N to show boot menu */
	ld	de,STR_MSXDOS_VERSION
	jp	PKM_PRINT_STR

PKM_INIT_FAILED:
	ld	de,STR_DRV_INIT_FAILED
	jp	PKM_PRINT_STR

PKM_INIT_OK:
	ld	de,STR_DRV_INIT_OK
	jp	PKM_PRINT_STR

PKM_SKIPPING:
	ld	de,STR_SKIPPING_MSXDOS
	call	PKM_PRINT_STR
	call	PKM_PRINT_SLOT
	call	PKM_PRINT_CRLF
	jr	PKM_CRLF

PKM_INITIALIZING:
	push	bc
	ld	de,STR_INITIALIZING_MSXDOS
	call	PKM_PRINT_STR
	ld	a,(LINL40)
	cp	80
	jr	z,PKM_INIT_80

/* 40-col: no "slot" word, name on next line indented 4 spaces */
	pop	bc
	push	bc
	call	PKM_PRINT_SLOT
	call	PKM_PRINT_CRLF
	ld	b,4
PKM_INIT_SPC:
	ld	a,32
	rst	0x18
	djnz	PKM_INIT_SPC
	ld	d,33	/* Max name length for 40-col */
	jr	PKM_INIT_QUERY

PKM_INIT_80:
/* 80-col: "slot " prefix, name on same line after ": " */
	ld	de,STR_SLOT_SPACE
	call	PKM_PRINT_STR
	pop	bc
	push	bc
	call	PKM_PRINT_SLOT
	ld	a,58
	rst	0x18
	ld	a,32
	rst	0x18
	ld	d,32	/* Max name length for 80-col */

PKM_INIT_QUERY:
/* Query driver name via CALSLT + CALDRV */
	pop	bc
	ld	hl,DRIVER_DRIVER_QUERY_ENTRY
	ld	(BK4_ADD),hl
	push	bc
	pop	iy	/* IYh = slot for CALSLT */

	ld	a,DRIVER_QUERY_GET_STRING
	ld	b,DRIVER_QUERY_STR_DRIVER_NAME
/* D already set (33 or 32) */
	ld	hl,BUF
	ld	ix,CALDRV
	call	CALSLT
	ei

/* Check result */
	ld	de,BUF
	or	a
	jr	z,PKM_PRINT_NAME
	cp	DRIVER_RESULT_TRUNCATED_STRING
	jr	z,PKM_TRUNCATED
	ld	de,STR_UNNAMED_DRIVER
	jr	PKM_PRINT_NAME

PKM_TRUNCATED:
	ld	de,BUF
	call	PKM_PRINT_STR
	ld	de,STR_3_DOTS

PKM_PRINT_NAME:
	call	PKM_PRINT_STR

PKM_CRLF:
	call	PKM_PRINT_CRLF
	ld	a,(LINL40)
	cp	80
	ret	z
PKM_PRINT_CRLF:
	ld	a,13
	rst	0x18
	ld	a,10
	rst	0x18
	ret

/* --- Print null-terminated string at DE */

PKM_PRINT_STR:
	ld	a,(de)
	or	a
	ret	z
	rst	0x18
	inc	de
	jr	PKM_PRINT_STR

/* --- Print slot number from B */
/* Format: X or X-Y for expanded slots */

PKM_PRINT_SLOT:
	ld	a,b
	push	af
	and	3
	add	a,48
	rst	0x18
	pop	af
	bit	7,a
	ret	z
	push	af
	ld	a,45
	rst	0x18
	pop	af
	rrca
	rrca
	and	3
	add	a,48
	rst	0x18
	ret
__endasm;

/* The messages. The version line goes on into the boot menu hint. */
#define STR_(x)	#x
#define STR(x)	STR_(x)

static const char STR_INITIALIZING_MSXDOS[] = "\r=== Initializing MSXDOS kernel at ";
static const char STR_SLOT_SPACE[] = "slot ";
static const char STR_SKIPPING_MSXDOS[] = "\r-=- Skipping MSXDOS kernel at slot ";
static const char STR_DRV_INIT_OK[] = "\r\n--- Driver initialization OK\r\n\n";
static const char STR_DRV_INIT_FAILED[] = "\r\n*** Driver initialization failed!\r\n\n";
static const char STR_UNNAMED_DRIVER[] = "(Unnamed driver)";
static const char STR_3_DOTS[] = "...";
static const char STR_MSXDOS_VERSION[] =
	"MSXDOS kernel version " STR(MAIN_MSXDOS_VERSION) "." STR(SEC_MSXDOS_VERSION_HIGH)
#if SEC_MSXDOS_VERSION_LOW > 0
	"." STR(SEC_MSXDOS_VERSION_LOW)
#endif
#if ALPHA > 0
	" alpha " STR(ALPHA) " "
#endif
#if BETA > 0
	" beta " STR(BETA) " "
#endif
#if RC > 0
	" RC " STR(RC) " "
#endif
#if RR > 0
	"r" STR(RR) " "
#endif
	"\r\n\n"
	"Press N to show the boot menu\r\n\n";
