#include "tools.h"

__asm
	.text
	jp	START

	.db	13
	.ascii	"Z80MODE - Enable or disable Z80 access mode for a legacy driver"
	.db	13, 10
	.db	13, 10
	.ascii	"By default, MSXDOS will enable the Z80 access mode for all legacy drivers"
	.db	13, 10
	.ascii	"when running on MSX Turbo-R computers. When this mode is enabled, Z80 CPU is"
	.db	13, 10
	.ascii	"switched prior to every access to any drive on the driver. This function"
	.db	13, 10
	.ascii	"allows to disable the Z80 access mode for any legacy driver, so drives on"
	.db	13, 10
	.ascii	"these drivers can be accessed in R800 mode; and to re-enable it."
	.db	13, 10
	.db	13, 10
	.ascii	"Z80 mode applies to legacy drivers only. MSXDOS will never switch to Z80"
	.db	13, 10
	.ascii	"CPU when accessing MSXDOS drivers."
	.db	13, 10
	.db	13, 10
	.ascii	"Note that this program will work on MSX Turbo-R computers only."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: Z80MODE <slot>[-<subslot>]|0 [ON|OFF]"
	.db	13, 10
	.db	13, 10
	.ascii	"If 0 is specified, the primary disk controller slot is assumed"
	.db	13, 10
	.db	0x1A

USAGE_S:
	.ascii	"Z80MODE - Enable or disable Z80 access mode for a legacy driver"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: Z80MODE <slot>[-<subslot>]|0 [ON|OFF]"
	.db	13, 10
	.db	13, 10
	.ascii	"TYPE Z80MODE.COM for more details."
	.db	13, 10
	.db	0

START:
	call	CHK_MSXDOS

	ld	de,L_BUF
	ld	a,1
	call	EXTPAR
	jr	nz,FOUND_PARAMS

	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	5
	ld	b,a
	ld	c,_TERM
	jp	5
FOUND_PARAMS:

/* --- Get slot number */

	ld	hl,L_BUF
	call	GETSLOT
	or	a
	jr	nz,NO_PRIMARY
	ld	a,(0xF348)
NO_PRIMARY:
	ld	(SLOT),a
	ld	a,b
	inc	a
	ld	b,E_IDRVR
	ld	c,_TERM
	jp	nz,5

/* --- Get ON/OFF switch */

	ld	a,2
	ld	de,BUF2
	call	EXTPAR
	jr	c,DO_GET

	ld	hl,BUF2
	call	CHKONOFF

/* --- Set value */

	ld	d,a
	ld	a,(SLOT)
	ld	b,1
	ld	c,_Z80MODE
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

/* --- Get current value and print it */

DO_GET:
	ld	a,(SLOT)
	ld	b,0
	ld	c,_Z80MODE
	call	5
	ld	b,a
	ld	c,_TERM
	jp	nz,5

	push	de
	ld	de,MODE_MSG
	ld	c,_ZSTROUT
	call	5
	ld	de,L_BUF
	ld	c,_ZSTROUT
	call	5
	ld	de,IS_MSG
	ld	c,_ZSTROUT
	call	5

	pop	af
	ld	de,OFF_MSG
	or	a
	jr	z,DO_GET2
	ld	de,ON_MSG
DO_GET2:
	ld	c,_ZSTROUT
	call	5

	ld	b,a
	ld	c,_TERM
	jp	5

MODE_MSG:
	.ascii	"Z80 access mode for driver in slot "
	.db	0
IS_MSG:
	.ascii	" is "
	.db	0
ON_MSG:
	.ascii	"ON"
	.db	13, 10, 0
OFF_MSG:
	.ascii	"OFF"
	.db	13, 10, 0

SLOT:
	.db	0
L_BUF:
BUF2 = L_BUF+16
__endasm;
