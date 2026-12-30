/* The entry of bank 5, at KJUMP (4140h): CALL FDISK comes here through
 * CALBNK from bank 0 (dskbasic.c).  Bank 3 copies the second part of FDISK
 * to page 2 (fdisk_mem.h); then main runs, with the BIOS in page 0, the
 * stack of BASIC and the variables in page 2, which nothing but FDISK's own
 * code initializes. */
#include "rom_bank_header.h"
#include "fdisk_mem.h"

__asm
	.text
	.globl	FDISK_ENTRY
FDISK_ENTRY:
	ld	(fdiskRequest),hl	/* What CALL FDISK asks (dskbasic.c). */
	ld	hl,0x10000-FDISK_STACK	/* The stack of BASIC must be above */
	add	hl,sp	/* the variables, with room for FDISK. */
	jr	nc,fdisk_nomem
	ld	de,__end+FDISK_PARTITIONS
	or	a
	sbc	hl,de
	jr	c,fdisk_nomem
	ld	a,3	/* Bank 3: the second part to page 2. */
	ld	ix,FDISK2_LOAD
	call	CALBNK
	jp	main
fdisk_nomem:
	ld	hl,fdisk_nomem_msg
fdisk_nomem_loop:
	ld	a,(hl)
	or	a
	ret	z
	call	0x00A2	/* CHPUT */
	inc	hl
	jr	fdisk_nomem_loop
fdisk_nomem_msg:
	.ascii	"Not enough memory for FDISK"
	.db	13,10,0
__endasm;
