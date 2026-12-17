#include "tools.h"

__asm
	.text
	jp	START

	.db	13
	.ascii	"SYSVER - Change the MSXDOS.SYS version number"
	.db	13, 10
	.db	13, 10
	.ascii	"Some command line programs will refuse to work if the MSXDOS.SYS version"
	.db	13, 10
	.ascii	"is too small. This program allows to change the MSXDOS.SYS version"
	.db	13, 10
	.ascii	"reported by the system (the value returned in DE by the DOSVER function call)."
	.db	13, 10
	.ascii	"The value displayed by the VER command will not change."
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: SYSVER <major version number>.<minor version number>"
	.db	13, 10
	.db	0x1A

USAGE_S:
	.ascii	"SYSVER - Change the MSXDOS.SYS version number"
	.db	13, 10
	.db	13, 10
	.ascii	"Usage: SYSVER <major version number>.<minor version number>"
	.db	13, 10
	.db	13, 10
	.ascii	"TYPE SYSVER.COM for more details."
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
	ld	de,CURVER_S
	ld	c,_ZSTROUT
	call	5

	call	GET_VER_ADD
	ld	a,(ix+1)
	call	PRINT_DIGIT
	ld	e,46
	call	PRINT_CHAR
	ld	a,(ix)
	rrca
	rrca
	rrca
	rrca
	and	15
	call	PRINT_DIGIT
	ld	a,(ix)
	and	15
	call	PRINT_DIGIT
	ld	e,13
	call	PRINT_CHAR
	ld	e,10
	call	PRINT_CHAR

	xor	a
	ld	c,_TERM
	jp	5
FOUND_PARAMS:

	ld	a,(L_BUF)
	call	PARSE_DIGIT
	jp	c,BAD_PARAM
	ld	d,a

	ld	a,(L_BUF+1)
	cp	46
	jp	nz,BAD_PARAM

	ld	a,(L_BUF+2)
	call	PARSE_DIGIT
	jp	c,BAD_PARAM
	rlca
	rlca
	rlca
	rlca
	and	240
	ld	e,a

	ld	a,(L_BUF+3)
	call	PARSE_DIGIT
	jp	c,BAD_PARAM
	or	e
	ld	e,a

	call	GET_VER_ADD
	ld	(ix),e
	ld	(ix+1),d

	ld	de,OK_S
	ld	c,_ZSTROUT
	call	5

	xor	a
	ld	c,_TERM
	jp	5

	ret

/* Get in IX the address of MSXDOS.SYS version */
GET_VER_ADD:
	ld	ix,(0x1)
	ld	bc,0x32
	add	ix,bc
	ret

/* Print 1 digit number passed in A */
PRINT_DIGIT:
	add	a,48
	ld	e,a
	ld	c,_CONOUT
	call	5
	ret

/* Print char passed in E */
PRINT_CHAR:
	ld	c,_CONOUT
	jp	5

/* Parse number passed in ASCII in A, return it in A */
/* Returns Cy=1 if no valid number */

PARSE_DIGIT:
	cp	48
	ret	c
	cp	57+1
	ccf
	ret	c
	sub	48
	ret

BAD_PARAM:
	ld	de,USAGE_S
	ld	c,_ZSTROUT
	call	5

	ld	b,E_IPARM
	ld	c,_TERM
	jp	5

OK_S:
	.ascii	"MSXDOS.SYS version changed successfully."
	.db	13, 10, 0

CURVER_S:
	.db	13, 10
	.ascii	"Current MSXDOS.SYS version: "
	.db	0

L_BUF:
__endasm;
