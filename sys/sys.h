/* What the modules of IO.SYS share. The file is, in this order: the
 * loader (reloc.c), transient overlay installer (overlay.c), the system twice
 * (sys.c built as the copies REF and REAL) and the messages (messages.c). The loader finds the bytes that
 * differ between the two copies - the high bytes of addresses - and
 * moves the second copy to the top of the memory with them corrected. */
#ifndef SYS_H
#define SYS_H

#include "const.h"
#include "data.h"
#include "sdk.h"
#include "kernel_install.h"

/* How many mapper records the kernel has room for: a turbo R with an
 * external mapper has two, and four cover any real machine.  They live at the
 * top of the kernel's page-3 area (KERNEL_MAP_RECORDS), in what the area
 * keeps beyond the kernel's own need, so they take no TPA. */
#define IO_MAP_RECORDS	4
#define IO_MAP_RECORDS_SIZE	(IO_MAP_RECORDS*8+1)

/* How much page 3 below the resident image is kept for the kernel's stacks,
 * RAM resident code, BDOS_GO buffers, the RAM disk DPB and the DPBs of the
 * drives the disk ROMs leave without one: what they need (2711 bytes) in
 * whole pages, so that the TPA can end right below it. */
#define IO_P3_AREA_SIZE	2816	/* eleven pages; no parentheses, see KHR_SIZE */
/* What of it the kernel may use: the mapper records take the rest. */
#define IO_P3_CAPACITY	IO_P3_AREA_SIZE-IO_MAP_RECORDS_SIZE	/* (see above) */

/* Variables of the resident part that the loader reads too, as offsets from
 * BIOS_TAB, its first byte (a page start). */
#define IO_TPA_PAGE	-471	/* Page of the BDOS jump block at 0005h. */
#define IO_KIS		-502	/* KERNEL_INSTALL_STATE */
#define IO_VAR_PAGES	2	/* Pages of variables below BIOS_TAB (VARP). */

/* The loading feedback after "Starting MSX-DOS": the resident part has only
 * a door to it (messages.c, RD_FEED, with RD_CODE at RDS_CODE); its code
 * (overlay.c, RD_IMAGE) is put by the installer at the top of the TPA, in
 * page 3, while the start lasts, so that it costs no TPA.  What changes -
 * the dots and the spinner after them - is only on the screen, read again
 * at every step: page 3 is for a while a copy in another segment, at the
 * start on 128 KiB, and a variable there would be two.  These are offsets
 * from RD_IMAGE of what does not change once set. */
#define RDS_CODE	2	/* RD_CODE in RD_FEED: RD_IMAGE's copy; 0: none */
#define RDO_CHARS	2	/* the spinner: - \ | / */
#define RDO_BASE	6	/* VRAM address of the first dot; 0: none */
#define RDO_ROOM	8	/* cells of its row from there on */
#define RDO_WIDTH	9	/* LINLEN: the cells of the next rows */
#define RDO_SKIP	10	/* row length - LINLEN: past the margins */
#define RDO_ROWS	11	/* rows the dots may go down */
#define RDO_REQ		12	/* (the read of COMMAND.COM) */
#define RDO_GOT		14
#define RDO_STUB	16	/* where RD_CODE is */
#define RDO_X		18	/* CSRX and CSRY at RDO_BASE */
#define RDO_Y		19
#define RD_PAGES	3	/* pages of the TPA top it takes */

/* The DOS 1 kernel (kernel/dos1), a page start: its entries */
#define D1K_PART1	0x12D0	/* its first part, at most */
#define D1K_PART2	0x1300	/* where the second one is in the image */
#define D1K_ENTRY	6	/* the DOS entry, for (0006h) */
#define D1K_REMOVE	9	/* before BASIC: the Disk ROM takes over */
#define D1K_INSTALL	12
#define D1K_VECTORS	15	/* its error routines, at a new start */

/* the version of the file */
#define VERSION		3
#define RELEASE		0	/* high byte and low byte: the two digits */
#define CRYEAR		2026

/* the messages, by number (messages.c, in this order) */
#undef __ABORT
#define __ABORT	0
#define __RETRY	1
#define __IGNORE	2
#define __PRERR	3
#define __READING	4
#define __WRITING	5
#define __DRIVE	6
#define __ARIDRV	7
#define __AR	8
#define __ARI	9
#define __SPLATS	10
#define __EREND	11
#define __BADKRNL	12

#endif
