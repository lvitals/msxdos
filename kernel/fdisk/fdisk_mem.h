/* Where FDISK lives (kernel/fdisk, banks 5 and 3).  The same numbers are in
 * kernel/fdisk/fdisk.mem and kernel/kernel.mem, which cannot include this.
 *
 *   bank 5, 4140h-7FCFh  FDISK_PART 1: the entry (entry.c), the screens,
 *                        printf and the routines of the compiler
 *   bank 3, 4100h        FDISK2_LOAD, which copies to page 2
 *   bank 3, 4140h        FDISK_PART 2 (filesystem, partitions, driver
 *                        calls) with libc and AsmCall, linked to run at
 *                        FDISK2_ADDR, FDISK2_SIZE bytes at most
 *   page 2, FDISK_RAM    the variables, up to __end, and the
 *                        table of the partitions
 *
 * Page 2 is the program area of BASIC: CALL FDISK runs only with no
 * program, and does NEW after it.  The variables take some 10.4 KB, and so
 * end near BF00h, below the stack of BASIC on every machine with the kernel
 * (C213h on an MSX1 with 128 KB); the entry checks it. */
#ifndef FDISK_MEM_H
#define FDISK_MEM_H

#define FDISK2_LOAD	0x4100
#define FDISK2_IMAGE	0x4140
#define FDISK2_ADDR	0x8020
#define FDISK2_SIZE	0x1600
#define FDISK_RAM	0x9620
#define FDISK_PARTITIONS 0xA00	/* after __end, the table of partitions */
#define FDISK_STACK	0x200	/* left free below the stack of BASIC */

#endif
