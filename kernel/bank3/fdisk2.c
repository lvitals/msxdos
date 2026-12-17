/* Bank 3 keeps the second part of FDISK (kernel/fdisk, FDISK_PART 2), from
 * FDISK2_IMAGE; FDISK's entry, in bank 5, calls FDISK2_LOAD here to copy it
 * to page 2, where it runs. */
#include "kernel.h"
#include "fdisk/fdisk_mem.h"

__asm
	.text
FDISK2_LOAD_ENTRY:	/* at FDISK2_LOAD */
	ld	hl,FDISK2_IMAGE
	ld	de,FDISK2_ADDR
	ld	bc,FDISK2_SIZE
	ldir
	ret
__endasm;
