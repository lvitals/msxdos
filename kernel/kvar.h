/* The variables of the kernel, in its own RAM segment seen in page 2
 * (they grow down from C000h), and the fields of its structures. The
 * most used variables are also reached through IY, which holds
 * RAM_BASE: IY_NAME is the offset of NAME from it. Plain numbers, for C
 * and for __asm. */
#ifndef KERNEL_KVAR_H
#define KERNEL_KVAR_H

#define MAIN_DOS_VERSION	2	/* Major version number */
#define SEC_DOS_VERSION_HIGH	3	/* Minor version number, high nybble */
#define SEC_DOS_VERSION_LOW	1	/* Minor version number, low nybble */

#define MIN_SECTOR_BUFFERS	2	/* Minimum number of sector buffers */
#define DEFAULT_SECTOR_BUFFERS	5	/* Default number of sector buffers */
#define MAX_FILE_HANDLES	63	/* Number of file handles per process */

#define UD_MEDIA_CHECK_TIMEOUT	7	/* Timeout for media check calls (100ms units) */
#define SCREEN_BUFFER_TIMEOUT	2	/* Timeout for screen buffer (100ms units) */
#define CONSOLE_STATUS_CHECK_TIMEOUT	101	/* Timeout counter for console status checks */

#define UD_SLOT			0	/* Slot address of appropriate disk driver */
#define UD_DEVICE_NUMBER	1	/* Device number (for msxdos drivers) */
#define UD_DPB_ADDRESS		2	/* Address of MSX DPB in system RAM */
#define UD_FLAGS		4	/* Various flags for the unit: */
#define UD_DFLAGS		5	/* More flags for the unit: */

#define UD_RAM_SEGMENT		6	/* Segment number for RAM based drivers, FFh for ROM based drivers */

#define UD_PHYSICAL_UNIT	7	/* Physical unit number. */
#define UD_TIME			8	/* Down counter decremented every interrupt */
#define UD_CLUSTER_MASK		9	/* Cluster mask */
#define UD_CLUSTER_SHIFT	10	/* Cluster shift */
#define UD_RESERVED_SECTORS	11	/* Reserved sectors */
#define UD_NUMBER_OF_FATS	13	/* Number of FAT's */
#define UD_ODD_DIR_ENTRIES	14	/* Odd directory entries (0...0Fh) */
#define UD_WHOLE_DIR_SECTORS	15	/* Whole directory sectors */
#define UD_SECTORS_PER_FAT	16	/* Sectors per FAT */
#define UD_FIRST_ROOT_DIR_SECTOR	17	/* First root directory sector */
#define UD_FIRST_DATA_SECTOR	19	/* First data sector */
#define UD_CLUSTER_COUNT	21	/* Total number of clusters */

#define UD_DIRTY_DISK_FLAG	23	/* Dirty disk flag */
#define UD_VOLUME_ID		24	/* Current volume ID */
#define UD_MEDIA_DESC_BYTE	28	/* Media descriptor byte */

#define UD_CURRENT_DIR_FIRST_CLUSTER	29	/* First cluster of current directory */
#define UD_CURRENT_DIR_PATH	31	/* Current directory path */
#define UD_REDUCED_CLUSTER_COUNT	95	/* Reduced total number of clusters */

#define UD_FIRST_DEVICE_SECTOR	97	/* First device sector (only for block devices on msxdos drivers) */

#define UD_CHKSUM		101

#define UD_RELATIVE_UNIT_NUMBER	103	/* Relative unit number for unit handler */
#define UD_ALLOCATION_CLUSTER	104	/* Next cluster to check for allocation -1 */

#define UD_MOUNT_FLAGS		106	/* Flags. Bit 0: read-only mount */
#define UD_MOUNT_DRIVE		107	/* Drive where the mounted file is */
#define UD_MOUNT_MAX_SECTOR	108	/* Maximum sector number */
#define UD_MOUNT_START_CLUSTER	110	/* Start cluster (used to check if file is already mounted) */
#define UD_MOUNT_FIRST_DRIVE_SECTOR	112	/* Start sector relative to the drive where the mounted file is */
#define UD_MOUNT_FILENAME	115	/* File name */

#define UD_SIZE_WITH_MOUNT	128	/* Total size of unit descriptor including extra fields */

#define UD_SIZE			106	/* Total size of unit descriptor without extra fields */

#define UD1_SLOT		0	/* Slot address of appropriate disk driver */
#define UD1_RELATIVE_DRIVE	1	/* Relative unit number (bits 0-4) */
#define UD1_DEVICE_NUMBER	2	/* Device number */
#define UD1_FIRST_ABSOLUTE_SECTOR	3	/* First absolute sector number */

#define UD1_SIZE		7	/* Total size of unit descriptor */

#define DSK_CURRENT_FILE_INDEX	0	/* Index of current disk image file */
#define EMU_FILE_DEVICE_NUMBER	1	/* Device of emulation data mode */
#define DSK_CURRENT_FILE_DEVICE_NUMBER	2	/* Device number of current disk image file */
#define DSK_CURRENT_FILE_FIRST_SECTOR	3	/* First sector of current disk image file */
#define DSK_CURRENT_FILE_SECTORS_COUNT	7	/* Size of current disk image file in sectors */
#define DSK_EMULATED_FILES_COUNT	9	/* Number of emulated disk images */
#define EMU_FILE_FIRST_SECTOR	10	/* Sector number of the emulation data file */

#define EMU_DESC_SIZE		14	/* Total size of descriptor */

#define BOOT_TMP		0xF980

#define EMU_TMP			63872	/* Temporary location of work area used when setting up disk emulation mode */
#define IN_EMU_MODE		63886	/* Set to 1 when disk emulation mode has been entered */
#define EMU_WORK_AREA_ADDRESS	63887	/* Address of work area as read from the emulation data file */
#define EMU_FLAGS		63889	/* Disk emulation flags (EF_* in const.inc). The routines that */

#define BOOTKEYS		63929	/* To store the state of boot keys */
#define I_AM_RUSSIAN		63934
#define ALL_KERNELS_DISABLED	63935
#define KABJ_CODE		63936	/* RAM hook: call CHGBNK_KEEP_AF + jp KABR */
#define KDERJ_CODE		63942	/* RAM hook: call CHGBNK_KEEP_AF + jp KDERR */

#define EXB_RAM_SAVE		63948

#define MAP_REC			63948
#define MAP_REC_END_PTR		63981

#define PS_EMU_PRESENT		63983

#define DD_NEXT_DESC_ADDRESS	(-2)	/* Pointer to next device descriptor */
#define DD_DEVICE_HANDLER_ADDRESS	0	/* Pointer to device handler */

#define DD_MODE			8	/* Device flags. copied to FAB_MODE when a */
#define DD_DEVICE_NAME		9	/* Device name as a directory entry */

#define DD_DESC_SIZE		43	/* Total size of device descriptor */

#define BD_NEXT_DESC_ADDRESS	0	/* 16 bit pointer to next buffer descriptor */
#define BD_PHYSICAL_UNIT_NUMBER	2	/* Physical unit number of contents */

#define BD_FLAGS		3	/* Flags, only valid if BD_PHYSICAL_UNIT_NUMBER<>0. */

#define BD_SECTOR_NUMBER	4	/* Absolute sector number of contents (bit0-15) */
#define BD_NUMBER_OF_COPIES	6	/* Number of disk copies */
#define BD_SECTORS_BETWEEN_COPIES	7	/* Number of sectors between copies */
#define BD_EX_SECTOR_NUMBER	8	/* Absolute sector number of contents (bit16-22) : compatible "DSKEX" in FAT16PATCH */
#define BD_UNIT_DESCRIPTOR_ADDRESS	9	/* Address of owning unit descriptor */

#define BD_DATA			11	/* Space for one sectors worth of data */

#define BD_DESC_SIZE		523	/* Size of buffer descriptor */

#define FIB_ID_BYTE		0	/* Always 0FFh - differentiates ASCIIZ string */
#define FIB_FILENAME		1	/* ASCIIZ filename string */
#define FIB_ATTRIBUTES		14	/* Attributes byte */
#define FIB_MODIFIED_TIME	15	/* Last modified time */
#define FIB_MODIFIED_DATE	17	/* Last modified date */
#define FIB_START_CLUSTER	19	/* Start cluster number */
#define FIB_FILE_SIZE		21	/* File size */
#define FIB_DRIVE_NUMBER	25	/* Logical drive number (never zero) */

#define FIB_VOLUME_ID		26	/* Volume id. (or device descriptor & jump */
#define FIB_MODE		30	/* Device flag (bit-7) */
#define FIB_SEARCH_ATTRIBUTES	31	/* Search attributes */
#define FIB_EXPANDED_SEARCH_PATTERN	32	/* Expanded pattern matching filename */
#define FIB_DIRECTORY_VARIABLES	43	/* Storage for directory variables (size = DE_FSTV-DE_LSTV = 13) : compatible "SDIR_1", "SDIR_2", "SDIR_3" in FAT16PATCH */

#define FIB_DESC_SIZE		64	/* Size of fileinfo block (should be 64 bytes) */

#define FAB_NEXT_ADDRESS	0-3	/* Link into chain.  Not (-3): "ld bc,(-3)" */
				/* would load from FFFDh, not the constant. */
				/* In an expression: (FAB_NEXT_ADDRESS). */
#define FAB_REFERENCE_COUNT	(-1)	/* Reference count */

#define FAB_ID_BYTE		0	/* Always 0FFh - differentiates ASCIIZ string */
#define FAB_FILENAME		1	/* ASCIIZ filename string */
#define FAB_ATTRIBUTES		14	/* Attributes byte */
#define FAB_MODIFIED_TIME	15	/* Last modified time */
#define FAB_MODIFIED_DATE	17	/* Last modified date */
#define FAB_START_CLUSTER	19	/* Start cluster number */
#define FAB_FILE_SIZE		21	/* File size */
#define FAB_DRIVE_NUMBER	25	/* Logical drive number (never zero) */

#define FAB_VOLUME_ID		26	/* Volume id. (or device descriptor address) */
#define FAB_MODE		30	/* File handle mode flags: */
#define FAB_SEARCH_ATTRIBUTES	31	/* Search attributes */

#define FAB_END_OF_FIB		32	/* End of FIB compatability */

#define FAB_UNIT_DESCRIPTOR_ADDRESS	32	/* Unit descriptor address  \  Only used for */
#define FAB_DIRECTORY_SECTOR	34	/* Directory sector          > comparing in */
#define FAB_EX_DIRECTORY_SECTOR	36	/* Directory sector (bit16-22) */
#define FAB_ENTRIES_PER_SECTOR	37	/* Entries number in sector / "FAB_SCAN". */

#define FAB_FIRST_DIR_CLUSTER	38	/* First directory cluster (-ve => root) */
#define FAB_FIRST_PHYSICAL_CLUSTER	40	/* First physical cluster */
#define FAB_LAST_ACCESSED_PHYSICAL_CLUSTER	42	/* Last accessed physical cluster */
#define FAB_LAST_ACCESSED_LOGICAL_CLUSTER	44	/* Last accessed logical cluster */
#define FAB_FILE_POINTER	46	/* File pointer */
#define FAB_ACCESS_MODE		50	/* Access mode flags: */
#define FAB_TEMP_PAGING_MODE	51	/* Temporary paging mode */

#define FAB_DESC_SIZE		55	/* Size of file access block */

#define FCB_DRIVE_NUMBER	0	/* Drive number 0=>default */
#define FCB_FILENAME		1	/* Filename */
#define FCB_FILENAME_EXTENSION	9	/* Filename extension */

#define FCB_EXTENT_LOW		12	/* Low byte of extent in sequential fns. */
#define FCB_S1			13	/* Byte S1 in CP/M */
#define FCB_EXTENT_HIGH		14	/* High byte of extent in sequential fns. */
#define FCB_RECORD_SIZE		14	/* Record size (2 bytes) in MSX-DOS block fns. */
#define FCB_RECORD_COUNT	15	/* Record count in CP/M compatible fns. */

#define FCB_FILE_SIZE		16	/* File size (low byte first) */
#define FCB_VOLUME_ID		20	/* Volume id */
#define FCB_FIRST_DIR_CLUSTER	24	/* First directory cluster */
#define FCB_FIRST_PHYSICAL_CLUSTER	26	/* First physical cluster */
#define FCB_LAST_ACCESSED_PHYSICAL_CLUSTER	28	/* Last accessed physical cluster */
#define FCB_LAST_ACCESSED_LOGICAL_CLUSTER	30	/* Last accessed logical cluster */

#define FCB_CURRENT_RECORD	32	/* Current record (sequential fns.) */
#define FCB_RANDOM_RECORD	33	/* Random record (random and block fns.) */

#define FCB_DESC_SIZE		37

#define UPB_JP			0	/* 8086 compatible "JUMP" instruction */
#define UPB_MANUFACTURER	3	/* Manufacturer's name & version number */

#define UPB_SECTOR_SIZE		11	/* Sector size (must be 512 currently) */
#define UPB_SECTORS_PER_CLUSTER	13	/* Sectors per cluster (must be power of 2) */
#define UPB_RESERVED_SECTORS	14	/* Reserved sectors including boot sector */
#define UPB_NUM_FATS		16	/* Number of FATs */
#define UPB_NUM_ROOT_DIR_ENTRIES	17	/* Number of root directory entries */
#define UPB_TOTAL_SECTORS	19	/* Total number of sectors on disk if <=65535 */
#define UPB_MEDIA_DESC_BYTE	21	/* Media descriptor byte */
#define UPB_SECTORS_PER_FAT	22	/* Sectors per FAT */

#define UPB_SECTORS_PER_TRACK	24	/* Sectors per track \  These are not used by */
#define UPB_NUM_HEADS		26	/* Number of heads    > MSX-DOS but may be used */
#define UPB_HIDDEN_SECTORS	28	/* Hidden sectors    /  by the unit handler. */

#define UPB_BOOT_CODE		30	/* Start of MSX-DOS boot code */
#define UPB_VOLUME_ID		32	/* "VOL_ID" string */
#define UPB_DIRTY_FLAG		38	/* Dirty disk flag */
#define UPB_RANDOM_ID		39	/* Random volume-id (each byte 0....7F) */
#define UPB_SPARE		48	/* Space for more MSX-DOS boot code */

#define UPB_BIG_TOTAL_SECTORS	32	/* Total number of sectors on disk if >65535 */
#define UPB_PHYSICAL_DRIVE	36	/* Physical drive number */
#define UPB_RESERVED		37	/* Reserved */
#define UPB_EXTENDED_SIGNATURE	38	/* Extended signature block (28h or 29h) */
#define UPB_VOLUME_NAME		43	/* Volume name */
#define UPB_FILESYSTEM		54	/* FAT Filesystem string :"FAT12" or "FAT16" */

#define DR_FILENAME		0	/* ASCII filename */
#define DR_EXTENSION		8	/* ASCII filename extension */
#define DR_ATTRIBUTES		11	/* File attributes */
#define DR_DELETED_FIRST_CHAR	12	/* First character of deleted entry. */
#define DR_UPDATED_TIME		22	/* Time of last update */
#define DR_UPDATED_DATE		24	/* Date of last update */
#define DR_FIRST_CLUSTER	26	/* First directory cluster */
#define DR_FILE_SIZE		28	/* File size in bytes (low word first) */

#define RD_END			0xC000

#define RD_LIST			0xBE00	/* RAM disk segment/slot list */
#define RD_COUNT		0xBDFF	/* RAM disk segment count */
#define RD_BOOT			0xBDCF	/* RAM disk boot sector start */
#define IY_SAVE			0xBDCD
#define A_SAVE			0xBDCC

#define RAM_BASE		0xBD4C	/* Base address for IY addressability */

#define VAR_TOP			0xBDCC	/* Segment gets zeroed up to here */

#define LAZY			0xBDCB	/* Skip various validation checks */
#define IY_LAZY			127

#define PROC_ID			0xBDCA	/* Current process id. */
#define IY_PROC_ID		126

#define LAST_ERR		0xBDC9	/* Error code from last function */
#define IY_LAST_ERR		125

#define RM_UD			0xBDC7	/* Address of unit descriptor for RAM disk */
#define IY_RM_UD		123

#define B_COUNT			0xBDC6	/* Current number of sector buffers */
#define IY_B_COUNT		122
#define B_CHAIN			0xBDC4	/* Buffer descriptor chain */
#define IY_B_CHAIN		120
#define B_CACHE			0xBDC2	/* Address of last used sector buffer */
#define IY_B_CACHE		118

#define DEV_CHAIN		0xBDC0	/* Chain of device descriptors */
#define IY_DEV_CHAIN		116
#define FAB_CHAIN		0xBDBE	/* Chain of file access blocks */
#define IY_FAB_CHAIN		114
#define HANDLES			0xBDBC	/* Address of file handle vector */
#define IY_HANDLES		112

#define ENV_PTR			0xBDBA	/* Chain of environment items */
#define IY_ENV_PTR		110
#define EV_PG			0xBDB9	/* Environment routine paging mode */
#define IY_EV_PG		109

#define IGNORE_FLAG		0xBDB8	/* Indicates if IGNORE response to a */
#define IY_IGNORE_FLAG		108
#define PHYS_UNIT		0xBDB7	/* Physical unit used in VALIDATE */
#define IY_PHYS_UNIT		107
#define DSK_RW			0xBDB6	/* Read/write flag for disk errors */
#define IY_DSK_RW		106

#define DE_LSTV			0xBDB6
#define IY_DE_LSTV		106
#define DE_START		0xBDB4	/* First cluster of directory. -ve => root dir */
#define IY_DE_START		104
#define DE_CLUSTER		0xBDB2	/* Current directory cluster. -ve => root dir */
#define IY_DE_CLUSTER		102
#define DE_NEXT_CLU		0xBDB0	/* Next directory cluster. -ve => end of dir */
#define IY_DE_NEXT_CLU		100
#define DE_SECTOR		0xBDAE	/* Current directory sector */
#define IY_DE_SECTOR		98
#define DE_EX_SECTOR		0xBDAD	/* Extended Current directory sector (bit16-22) : compatible "SDIR_1", "SDIR_2", "SDIR_3" in FAT16PATCH */
#define IY_DE_EX_SECTOR		97
#define DE_S_LEFT		0xBDAC	/* Number of sectors left in current cluster */
#define IY_DE_S_LEFT		96
#define DE_E_LEFT		0xBDAB	/* Number of entries left in current sector */
#define IY_DE_E_LEFT		95
#define DE_ENT			0xBDAA	/* Total number of entries in current sector */
#define IY_DE_ENT		94
#define DE_ODD			0xBDA9	/* Number of entries in partial sector (0...0Fh) */
#define IY_DE_ODD		93
#define DE_FSTV			0xBDA9
#define IY_DE_FSTV		93
#define DE_SV			0xBD9C	/* Save area for directory variables */
#define IY_DE_SV		80
#define DE_2SV			0xBD8F	/* Second save area (used by MOVE) */
#define IY_DE_2SV		67

#define CH1_BUF			0xBD8E	/* Buffer for single character file handle */
#define IY_CH1_BUF		66
#define RW_FLAGS		0xBD8D	/* Disk read/write control flags */
#define IY_RW_FLAGS		65
#define RW_DTA			0xBD8B	/* Current disk transfer address */
#define IY_RW_DTA		63
#define RW_SIZE			0xBD89	/* Size of transfer left to do */
#define IY_RW_SIZE		61
#define RW_SZ_DONE		0xBD87	/* Size of transfer done */
#define IY_RW_SZ_DONE		59
#define RW_LCLU			0xBD85	/* Logical cluster number */
#define IY_RW_LCLU		57
#define RW_LSEC			0xBD84	/* Logical sector within cluster */
#define IY_RW_LSEC		56
#define RW_SOFF			0xBD82	/* Start offset within sector */
#define IY_RW_SOFF		54
#define RW_MSEC			0xBD81	/* Sectors per cluster */
#define IY_RW_MSEC		53
#define RW_PCLU			0xBD7F	/* Current physical cluster number */
#define IY_RW_PCLU		51
#define RW_PSEC			0xBD7D	/* Physical sector number */
#define IY_RW_PSEC		49
#define RW_EX_PSEC		0xBD7C	/* Extended Physical sector number (bit16-22) : compatible "BIT16" in FAT16PATCH */
#define IY_RW_EX_PSEC		48
#define RW_OVER			0xBD7A	/* Overflow past EOF to suppres pre-reads. */
#define IY_RW_OVER		46

#define STR_2			0xBD78	/* String termination address used by PARSE_PATH */
#define IY_STR_2		44
#define SE_FLAGS		0xBD77	/* Flags for controlling searches etc */
#define IY_SE_FLAGS		43
#define FNM_PTR			0xBD75	/* Filename pointer used in NAME_SEARCH */
#define IY_FNM_PTR		41
#define CHK_CLU			0xBD73	/* Directoy cluster number to trap in PARSE_PATH */
#define IY_CHK_CLU		39
#define AL_FLAGS		0xBD72	/* Non-zero => zero cluster in AL_CLUSTERS */
#define IY_AL_FLAGS		38

#define FAT_FLAGS		0xBD71	/* Various flags.  Bits defined in "CONST.INC" */
#define IY_FAT_FLAGS		37
#define FAT_OSECT		0xBD6F	/* First sector number for overflowed FAT entry */
#define IY_FAT_OSECT		35
#define FAT_HACK		0xBD6D	/* FAT entry if FF_OVR flag is set */
#define IY_FAT_HACK		33
#define FAT_CHAIN		0xBD6B	/* Head of cluster chain used in AL_CLUSTERS */
#define IY_FAT_CHAIN		31

#define READ_COPIES		0xBD6A	/* Temporary variable used in BF_SECTOR */
#define IY_READ_COPIES		30

#define DIO_EX_SECTOR		0xBD69	/* Extended Physical sector number (bit16-22) : compatible "RW_16" in FAT16PATCH */
#define IY_DIO_EX_SECTOR	29
#define ERR_EX_SECTOR		0xBD68	/* Extended Physical sector number (bit16-22) for DISK_ERR rutine */
#define IY_ERR_EX_SECTOR	28

#define CH_FLAGS		0xBD67	/* Character flags (see CONST.INC for bits) */
#define IY_CH_FLAGS		27
#define PC_FLAGS		0xBD66	/* Parse control flags (see CONST.INC for bits) */
#define IY_PC_FLAGS		26
#define STR_PTR			0xBD64	/* String pointer for Parsing */
#define IY_STR_PTR		24
#define STR2_PTR		0xBD62	/* Last item pointer for PARSE_PATH */
#define IY_STR2_PTR		22
#define WPTH_PTR		0xBD60	/* Whole path string pointer */
#define IY_WPTH_PTR		20
#define WP_ERR			0xBD5F	/* Non-zero => WPTH_BUF is invalid */
#define IY_WP_ERR		19

#define RALL_VECT		0xBD5E
#define IY_RALL_VECT		18
#define TURBO_VECT		0xBD5A	/* R800 mode support vector */
#define IY_TURBO_VECT		14
#define MB_DEF			0xBD52	/* Default values for media byte of all drives */
#define IY_MB_DEF		6

#define APPEND_FLAG		0xBD51	/* Flag for APPEND in CP/M open function */
#define IY_APPEND_FLAG		5
#define FCB_ADR			0xBD4F	/* Address of CP/M FCB */
#define IY_FCB_ADR		3
#define SFN_EX			0xBD4E	/* Extent number for CP/M search functions */
#define IY_SFN_EX		2
#define BUF_REC			0xBD4B	/* Record number for CP/M seq. read buffer */
#define IY_BUF_REC		(-1)
#define BUF_COUNT		0xBD4A	/* Number of records in CP/M seq. read buffer */
#define IY_BUF_COUNT		(-2)
#define BUF_UNIT		0xBD49	/* Logical unit number of buffer */
#define IY_BUF_UNIT		(-3)
#define BUF_FPC			0xBD47	/* Start cluster of buffered file */
#define IY_BUF_FPC		(-5)

#define CHAR_BUF		0xBD46	/* Single character input buffer */
#define IY_CHAR_BUF		(-6)
#define CUR_COL			0xBD44	/* Cursor column for output */
#define IY_CUR_COL		(-8)
#define PR_ECHO			0xBD43	/* b0 set => printer echo enabled */
#define IY_PR_ECHO		(-9)
#define IO_RDR			0xBD42	/* b0 set => standard input is redirected */
#define IY_IO_RDR		(-10)

#define PROM_COL		0xBD40	/* Prompt column for buffered input */
#define IY_PROM_COL		(-12)
#define IN_COUNT		0xBD3F	/* Buffer count for buffered input */
#define IY_IN_COUNT		(-13)
#define IN_START		0xBD3D	/* Pointer to start of input buffer */
#define IY_IN_START		(-15)

#define CUR_LINE		0xBD3B	/* Current line for buffered input. */
#define IY_CUR_LINE		(-17)
#define END_LINE		0xBD39
#define IY_END_LINE		(-19)
#define BUF_EM_FLAG		0xBD38	/* Buffered input buffer empty flag. */
#define IY_BUF_EM_FLAG		(-20)
#define MAX_CUR_POS		0xBD36	/* Furthest cursor has been on line. */
#define IY_MAX_CUR_POS		(-22)
#define FLAG_FIRST		0xBD35
#define IY_FLAG_FIRST		(-23)
#define INS_FLAG		0xBD34	/* Insert/overwrite mode flag. */
#define IY_INS_FLAG		(-24)
#define CNL_ECHO		0xBD33	/* Flag for redirection of output in line input */
#define IY_CNL_ECHO		(-25)

#define LN_PTR			0xBD31	/* Pointer into LN_BUF for ASCII mode input */
#define IY_LN_PTR		(-27)

#define CH_PTR			0xBD30	/* Index into BIOS screen buffer */
#define IY_CH_PTR		(-28)
#define CH_16FLG		0xBD2F	/* b0 set => last character in buffer is first */
#define IY_CH_16FLG		(-29)
#define CBF_CTL			0xBD2E	/* non-zero => output buffering enabled [HF] */
#define IY_CBF_CTL		(-30)

#define UC_TAB			0xBC2E	/* Character upper casing table */

#define MAP_TBL			0xBBEE	/* Mapper slot table. */

#define UNIT_TAB		0xBBDC	/* Addresses of unit descriptor for */
#define ASG_TAB			0xBBD3	/* Logical to physical unit translation */

#define FIB_1			0xBB93	/* Internal fileinfo block */
#define SRCH_FIB		0xBB53	/* FIB for CP/M search functions */
#define TEMP_FCB		0xBB2E	/* Temporary CP/M FCB for search fns. */

#define WPTH_BUF		0xBAEA	/* Whole path buffer.  63 characters */

#define FNAME_BUF		0xBADF	/* Filename buffer for PARSE_ITEM */
#define FNM2_BUF		0xBAD4	/* Second filename buffer */
#define CDIR_BUF		0xBAC9	/* Filename buffer for current directory */
#define SQN_BUF			0xBABA	/* Buffer for squashed ASCIIZ filenames */
#define SQN2_BUF		0xBAAD	/* Buffer for squashed ASCIIZ filenames */
#define DEV_ENTRY		0xBA8D	/* Buffer for pretend directory */

#define UPB_BUF			0xB88D	/* Scratch sector buffer for "VAL" */

#define SECT_BUFF		8	/* CP/M sequential read buffer */
#define CPM_BUFF		0xB48D	/* currently 1k (8 sectors). */

#define LNB_SZ			255	/* Buffer for ASCII mode input from CON */
#define LN_BUF			0xB389	/* device.  2 bytes at start for length */

#define BUFF_END		0xB389
#define CIRC_BUFF		0xB289	/* Circular buffer for buffered input. */

#define CHB_SZ			100	/* BIOS screen output buffer. */
#define CH_BUF			0xB225	/* 6 bytes for cursor on and off */
#define ESEQ_BUF		0xB21F	/* > sequences must be immediately */

#define TMP_FAT			0xB219

#define GHO_PAIR		0xB218	/* Ghost pair info: */

#define RDRV_PTR		0xB216	/* Pointer to first cluster of RAM driver */

#define RAM_PTR			0xB214	/* Pointer to start of RAM chain */
#define VAR_BOT			0xB212	/* End of RAM chain marker */

#endif
