/* The memory model of the kernel (docs/en/internals/kernel.md): how the kernel reaches
 * memory that is not its own - its code and data, the TPA of the caller,
 * the BIOS, the RAM of page 1 and other slots.  The rest of the kernel uses
 * only these names; the model in use implements them.
 *
 * The model of today needs a memory mapper: the core (bank 2) runs from
 * CODE_SEG in page 0 and the data are in DATA_SEG in page 2, both paged in
 * for every call (MM_ENTER), and the TPA is reached by paging its segment
 * into page 0 (MM_TPA_ADDR, MM_TPA_COPY).  The routines are those of the
 * page-3 jump table (data.h, built by bank 6) and of the core. */
#ifndef MEMMODEL_H
#define MEMMODEL_H

#define MM_ENTER	PUT_BDOS	/* kernel code and data in, the caller's pages kept */
#define MM_LEAVE	PUT_USER	/* the caller's pages back */
#define MM_KERNEL	GO_BDOS		/* MM_ENTER, the BDOS of the core, MM_LEAVE */
#define MM_KERNEL_HL	GO_BIOS		/* the same around the core routine at HL */
#define MM_BIOS_CALL	P0_CALL		/* the BIOS routine at IX, with its ROM in page 0 */
#define MM_TPA_ADDR	Q_GET_SEGMENT	/* a TPA address (DE) as segment (A) and page-0 address (DE) */
#define MM_TPA_COPY	P0_LDIR		/* an LDIR with segment A in page 0 */
#define MM_P1_COPY	XFER		/* an LDIR with the RAM of page 1 (MSX-DOS 1 drivers) */
#define MM_SLOT_COPY	RD_LDIR		/* an LDIR with another slot in page 1 (RAM disk) */

#endif
