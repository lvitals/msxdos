/* Bank switching, the last 48 bytes of every bank (7FD0h): the bank in
 * A; only AF may change. The canonical image keeps the one of an ASCII
 * 16 KB mapper; IO.SYS replaces it in every copy of a bank in
 * RAM by a jump to its RAM_CHGBNK, so this code never runs. */
#include "kernel.h"

__asm
	.text
chgbnk:
	ld	(0x6000),a
	ret
	.org	CHGBNK_SIZE, 0xFF
__endasm;
