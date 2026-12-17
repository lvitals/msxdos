#ifndef KERNEL_INSTALL_H
#define KERNEL_INSTALL_H

/* COMMON_INIT descriptor shared by every bootstrap. */
#define KID_MAGIC	0
#define KID_VERSION	4
#define KID_BANKS	5
#define KID_FLAGS	6
#define KID_OPS		7
#define KID_SEGMENTS	8
#define KID_SLOTS	10
#define KID_MAP_JUMPS	12
#define KID_MAP_VARS	14
#define KID_SOURCE	16
#define KID_MAP_RECORDS	18	/* Page-3 home of the kernel's mapper records. */
#define KID_MAP_CAPACITY 20	/* Bytes reserved there, null record included. */
#define KID_P3_AREA	21	/* Page-3 home of the kernel's stacks and code. */
#define KID_P3_CAPACITY	23	/* Bytes reserved there. */
#define KID_STAGE	25	/* Out: image of the kernel's page-3 part. */
#define KID_MASTER_SLOT	27	/* Slot whose page 1 reaches the kernel banks. */
#define KID_HOOKS	28	/* Out: hook record (KHR_*), in the stage. */
#define KID_FLAGS2	30	/* Out: bit 0, KINIT completed on the stage; */
				/* bit 1, publication record ready. */
#define KID_PUBLISH	31	/* Out: publication record (KPR_*). */
#define KID_SYS_SEGS	33	/* Segments of pages 0-3 at boot: the basic 64k. */
#define KID_RUN_SEGS	37	/* Banks 0-6 once published (bit 7: in the */
				/* window), when not all fit now. */
#define KID_TEMP_SEG	39	/* A segment the installer lends for its own */
				/* use, or 0 to take one from the mapper. */
#define KID_SIZE	40
#define KID_ABI_VERSION	11

/* Hook record: what publishing the kernel changes outside the fixed data
 * area.  Each hook as it was when staged, to be found unchanged, and as the
 * kernel sets it; then the code at KABJ_CODE. */
#define KHR_TIMI_OLD	0
#define KHR_TIMI	5
#define KHR_BEXT_OLD	10
#define KHR_BEXT	15
#define KHR_KABJ	20
#define KHR_SIZE	32	/* KHR_KABJ+12, without parentheses: as an operand of */
				/* LD, a parenthesis would make it an address. */

/* Publication record, in the kernel data segment: everything publishing the
 * kernel needs, and nothing more.  The fixed data area (DATABASE, DATASIZE
 * bytes) gets from its image only the ranges the kernel owns; every other
 * byte keeps what page 3 has when the kernel is published.  The page-3 area
 * is copied whole, and the hooks as KHR_* says. */
#define KPR_MAGIC	0	/* "KPUB" */
#define KPR_VERSION	4
#define KPR_IMAGE	5	/* Image of the fixed data area. */
#define KPR_AREA_IMAGE	7	/* Image of the page-3 area, */
#define KPR_AREA	9	/* where it goes */
#define KPR_AREA_LEN	11	/* and how long it is. */
#define KPR_HOOKS	13	/* Hook record. */
#define KPR_RANGES	15	/* Owned ranges: offset from DATABASE (word), */
				/* length (byte); a zero length ends them. */
#define KPR_P0_IMAGE	17	/* Image of 0000h-0057h of the TPA */
#define KPR_P0_RANGES	19	/* and the ranges of it the kernel owns: */
				/* the slot jumps, the interrupt entry and */
				/* the secondary slot routines. */
#define KPR_SIZE	21
#define KPR_VERSION_1	2
#define KPR_P0_SIZE	0x58	/* Up to the end of the secondary slot routines */

/* Resident block-source record. */
#define KIS_SEGMENTS	0
#define KIS_SLOTS	9
#define KIS_UNIT	18
#define KIS_SECTOR	19
#define KIS_PUBLISH	21	/* The publication record, once ready. */
#define KIS_BANK	23	/* Segment of the bank the kernel has selected. */
#define KIS_WINDOW_BANK	24	/* Bank in the window segment, FFh: none. */
#define KIS_STATUS	25
#define KIS_DRIVER	26
#define KIS_DRIVER_SLOT	27
#define KIS_MEDIA	28
#define KIS_DRIVER_STATUS 29
#define KIS_SELFTEST	30
#define KIS_SIZE	31

#define KIS_DRIVER_DISK_ROM 1

/* The slot of a kernel loaded into RAM: the page-1 RAM slot with this bit,
 * which slot numbers ignore, so that the kernel's own slot routines can tell
 * the kernel from the TPA in the same slot. */
#define KERNEL_SLOT_TAG	0x40

#define KIS_STATUS_RETAINED 1	/* Segments retained, kernel not ready. */
#define KIS_STATUS_READY 2	/* Ready to publish; the gate is unchanged. */
#define KIS_STATUS_PUBLISHED 3	/* Page 3, hooks and gate are the kernel's. */

/* Internal tests the installer must pass before the transaction is retained. */
#define KST_READ	1
#define KST_ERROR	2
#define KST_VERSION	4
#define KST_MEMORY	8
#define KST_ALL		15

#endif
