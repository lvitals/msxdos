/* The constants of the system the kernel is built on and offers: MSX
 * BIOS, BASIC and system variables, function calls, error codes,
 * partitions, persistent storage and the driver interface. Plain
 * numbers, for C and for __asm. */
#ifndef KERNEL_SDK_H
#define KERNEL_SDK_H

/* MSX BIOS entries */

#define RDSLT		0x0C

#define DCOMPR		0x20

#define WRSLT		0x14

#define CALSLT		0x1C

#define ENASLT		0x24

#define CHGET		0x9F

#define CHPUT		0xA2

#define CKCNTC		0xBD

#define CALBAS		0x0159

#define EXTBIO		0xFFCA

/* MSX BASIC interpreter */

#define NEWSTT		0x4601

#define CHRGTR		0x4666

#define FRMEVL		0x4C64

#define GETBYT		0x521C

#define FRMQNT		0x542F

#define PTRGET		0x5EA4

#define FRESTR		0x67D0

/* MSX system variables */

#define LINL40		0xF3AE

#define LINL32		0xF3AF

#define LINLEN		0xF3B0

#define CRTCNT		0xF3B1

#define CSRY		0xF3DC

#define CSRX		0xF3DD

#define CNSDFG		0xF3DE


#define BUF		0xF55E

#define VALTYP		0xF663

#define DAC		0xF7F6

#define NLONLY		0xF87C

#define FLBMEM		0xFCAE

#define SCRMOD		0xFCAF

#define EXPTBL		0xFCC1

#define SLTATR		0xFCC9

#define SLTWRK		0xFD09

#define PROCNM		0xFD89

#define H_CHPH		0xFDA4

#define HOKVLD		0xFB20

/* function calls */

#define _TERM0		0	/* Terminate program */
#define _CONIN		1	/* Console input */
#define _CONOUT		2	/* Console output */
#define _AUXIN		3	/* Auxilliary input */
#define _AUXOUT		4	/* Auxilliary output */
#define _LSTOUT		5	/* List output */
#define _DIRIO		6	/* Direct console I/O */
#define _DIRIN		7	/* Direct console input, no echo */
#define _INNOE		8	/* Console input, no echo */
#define _STROUT		9	/* String output */
#define _BUFIN		0x0A	/* Buffered line input */
#define _CONST		0x0B	/* Console status */

#define _CPMVER		0x0C	/* Return CP/M version number */
#define _DSKRST		0x0D	/* Disk reset */
#define _SELDSK		0x0E	/* Select disk */

#define _FOPEN		0x0F	/* Open file (FCB) */
#define _FCLOSE		0x10	/* Close file (FCB) */
#define _SFIRST		0x11	/* Search for first (FCB) */
#define _SNEXT		0x12	/* Search for next (FCB) */
#define _FDEL		0x13	/* Delete file (FCB) */
#define _RDSEQ		0x14	/* Read sequential (FCB) */
#define _WRSEQ		0x15	/* Write sequential (FCB) */
#define _FMAKE		0x16	/* Create file (FCB) */
#define _FREN		0x17	/* Rename file (FCB) */

#define _LOGIN		0x18	/* Get login vector */
#define _CURDRV		0x19	/* Get current drive */
#define _SETDTA		0x1A	/* Set disk transfer address */
#define _ALLOC		0x1B	/* Get allocation information */

#define _RDRND		0x21	/* Read random (FCB) */
#define _WRRND		0x22	/* Write random (FCB) */
#define _FSIZE		0x23	/* Get file size (FCB) */
#define _SETRND		0x24	/* Set random record (FCB) */
#define _WRBLK		0x26	/* Write random block (FCB) */
#define _RDBLK		0x27	/* Read random block (FCB) */
#define _WRZER		0x28	/* Write random with zero fill (FCB) */

#define _GDATE		0x2A	/* Get date */
#define _SDATE		0x2B	/* Set date */
#define _GTIME		0x2C	/* Get time */
#define _STIME		0x2D	/* Set time */
#define _VERIFY		0x2E	/* Set/reset verify flag */

#define _RDABS		0x2F	/* Absolute sector read */
#define _WRABS		0x30	/* Absolute sector write */

#define _DPARM		0x31	/* Get disk parameters */

#define _FFIRST		0x40	/* Find first entry */
#define _FNEXT		0x41	/* Find next entry */
#define _FNEW		0x42	/* Find new entry */

#define _OPEN		0x43	/* Open file handle */
#define _CREATE		0x44	/* Create file and open handle */
#define _CLOSE		0x45	/* Close file handle */
#define _ENSURE		0x46	/* Ensure file handle */
#define _DUP		0x47	/* Duplicate file handle */
#define _READ		0x48	/* Read from file handle */
#define _WRITE		0x49	/* Write to file handle */
#define _SEEK		0x4A	/* Seek (position file pointer) */
#define _IOCTL		0x4B	/* I/O control for devices */
#define _HTEST		0x4C	/* Test file handle */

#define _DELETE		0x4D	/* Delete file or subdirectory */
#define _RENAME		0x4E	/* Rename file or subdirectory */
#define _MOVE		0x4F	/* Move file or subdirectory */
#define _ATTR		0x50	/* Change file or subdirectory attributes */
#define _FTIME		0x51	/* Get/set file date and time */

#define _HDELETE	0x52	/* Delete file handle */
#define _HRENAME	0x53	/* Rename file handle */
#define _HMOVE		0x54	/* Move file handle */
#define _HATTR		0x55	/* Change file handle attributes */
#define _HFTIME		0x56	/* Get/set file handle date and time */

#define _GETDTA		0x57	/* Get disk transfer address */
#define _GETVFY		0x58	/* Get verify flag setting */
#define _GETCD		0x59	/* Get current directory */
#define _CHDIR		0x5A	/* Change directory */
#define _PARSE		0x5B	/* Parse pathname */
#define _PFILE		0x5C	/* Parse filename */
#define _CHKCHR		0x5D	/* Check character */
#define _WPATH		0x5E	/* Get whole path string */
#define _FLUSH		0x5F	/* Flush disk buffers */

#define _FORK		0x60	/* Fork a child process */
#define _JOIN		0x61	/* Return to parent process */
#define _TERM		0x62	/* Terminate with error code */
#define _DEFAB		0x63	/* Define abort exit routine */
#define _DEFER		0x64	/* Define critical error handle routine */
#define _ERROR		0x65	/* Get previous error code */
#define _EXPLAIN	0x66	/* Explain error code */

#define _FORMAT		0x67	/* Format disk */
#define _RAMD		0x68	/* Create or destroy RAMdisk */
#define _BUFFER		0x69	/* Allocate sector buffers */
#define _ASSIGN		0x6A	/* Logical drive assignment */

#define _GENV		0x6B	/* Get environment item */
#define _SENV		0x6C	/* Set environment item */
#define _FENV		0x6D	/* Find environment item */

#define _DSKCHK		0x6E	/* Get/set disk check status */
#define _DOSVER		0x6F	/* Get MSX-DOS version number */
#define _REDIR		0x70	/* Get/set redirection flags */

#define _FOUT		0x71	/* Get/set fast STROUT mode */
#define _ZSTROUT	0x72	/* Zero-terminated string output */

#define _RDDRV		0x73	/* Absolute drive sector read */
#define _WRDRV		0x74	/* Absolute drive sector write */

#define _RALLOC		0x75	/* Reduced allocation information mode vector */
#define _DSPACE		0x76	/* Get disk space information */

#define _LOCK		0x77	/* Lock/unlock drive */

#define _GDRVR		0x78	/* Get information about disk driver */
#define _GDLI		0x79	/* Get information about drive letter */
#define _GPART		0x7A	/* Get information about disk partition */
#define _CDRVR		0x7B	/* Call a routine in a disk driver */
#define _MAPDRV		0x7C	/* Map a drive letter to a drive or device/partition */

#define _Z80MODE	0x7D	/* Enable or disable the Z80 access mode for a driver */
#define _GETCLUS	0x7E	/* Get information about a cluster on a FAT drive */

#define _DRVRO		0x7F	/* Operate on a RAM-loaded driver */

#define _PSOPS		0x80	/* Persistent storage operations */

/* error codes */

#define E_NCOMP		0xFF	/* Incompatible disk */
#define E_WRERR		0xFE	/* Write error */
#define E_DISK		0xFD	/* Disk error */
#define E_NRDY		0xFC	/* Not ready */
#define E_VERFY		0xFB	/* Verify error */
#define E_DATA		0xFA	/* Data error */
#define E_RNF		0xF9	/* Sector not found */
#define E_WPROT		0xF8	/* Write protected disk */
#define E_UFORM		0xF7	/* Unformatted disk */
#define E_NDOS		0xF6	/* Not a DOS disk */
#define E_WDISK		0xF5	/* Wrong disk */
#define E_WFILE		0xF4	/* Wrong disk for file */
#define E_SEEK		0xF3	/* Seek error */
#define E_IFAT		0xF2	/* Bad file allocation table */
#define E_NOUPB		0xF1	/* (forces re-validation of disk) */
#define E_IFORM		0xF0	/* Cannot format this drive */

#define E_INTER		0xDF	/* Internal error */

#define E_NORAM		0xDE	/* Not enough memory */
#define E_IBDOS		0xDC	/* Invalid DOS call */

#define E_IDRV		0xDB	/* Invalid drive */
#define E_IFNM		0xDA	/* Invalid filename */
#define E_IPATH		0xD9	/* Invalid pathname */
#define E_PLONG		0xD8	/* Pathname too long */

#define E_NOFIL		0xD7	/* File not found */
#define E_NODIR		0xD6	/* Directory not found */
#define E_DRFUL		0xD5	/* Root directory full */
#define E_DKFUL		0xD4	/* Disk full */
#define E_DUPF		0xD3	/* Duplicate filename */
#define E_DIRE		0xD2	/* Invalid directory move */
#define E_FILRO		0xD1	/* Read only file */
#define E_DIRNE		0xD0	/* Directory not empty */
#define E_IATTR		0xCF	/* Invalid attributes */
#define E_DOT		0xCE	/* Invalid . or .. operation */
#define E_SYSX		0xCD	/* System file exists */
#define E_DIRX		0xCC	/* Directory exists */
#define E_FILEX		0xCB	/* File exists */
#define E_FOPEN		0xCA	/* File is already in use */

#define E_OV64K		0xC9	/* Cannot transfer above 64k */
#define E_FILE		0xC8	/* File allocation error */
#define E_EOF		0xC7	/* End of file */
#define E_ACCV		0xC6	/* File access violation */

#define E_IPROC		0xC5	/* Invalid process id */
#define E_NHAND		0xC4	/* No spare file handles */
#define E_IHAND		0xC3	/* Invalid file handle */
#define E_NOPEN		0xC2	/* File handle not open */
#define E_IDEV		0xC1	/* Invalid device operation */

#define E_IENV		0xC0	/* Invalid environment string */
#define E_ELONG		0xBF	/* Environment string too long */

#define E_IDATE		0xBE	/* Invalid date */
#define E_ITIME		0xBD	/* Invalid time */

#define E_RAMDX		0xBC	/* RAM disk already exists */
#define E_NRAMD		0xBB	/* RAM disk does not exist */

#define E_HDEAD		0xBA	/* File handle has been deleted */
#define E_EOL		0xB9	/* End of line (internal error) */
#define E_ISBFN		0xB8	/* Invalid sub-function number */
#define E_IFCB		0xB7	/* Invalid FCB */

#define E_IDRVR		0xB6	/* Invalid device driver */
#define E_IDEVN		0xB5	/* Invalid device number */
#define E_IPART		0xB4	/* Invalid partition number */
#define E_PUSED		0xB3	/* Partition is already in use */
#define E_FMNT		0xB2	/* File is mounted */
#define E_BFSZ		0xB1	/* Bad file size */
#define E_ICLUS		0xB0	/* Invalid cluster number */
#define E_INITE		0xAF	/* Initialization error */
#define E_NOCMD		0xAE	/* Command interpreter not found */
#define E_IDOSV		0xAD	/* Incompatible DOS version */

#define E_STOP		0x9F	/* Ctrl-STOP pressed */
#define E_CTRLC		0x9E	/* Ctrl-C pressed */
#define E_ABORT		0x9D	/* Disk operation aborted */
#define E_OUTERR	0x9C	/* Error on standard output */
#define E_INERR		0x9B	/* Error on standard input */

#define E_BADCOM	0x8F	/* Wrong version of COMMAND2.COM */
#define E_BADCMD	0x8E	/* Unrecognized command */
#define E_BUFUL		0x8D	/* Command too long */
#define E_OKCMD		0x8C	/* (Command executed correctly) */

#define E_IPARM		0x8B	/* Invalid parameter */
#define E_INP		0x8A	/* Too many parameters */
#define E_NOPAR		0x89	/* Missing parameter */
#define E_IOPT		0x88	/* Invalid option */
#define E_BADNO		0x87	/* Invalid number */

#define E_NOHELP	0x86	/* File for HELP not found */
#define E_BADVER	0x85	/* Wrong version of system */

#define E_NOCAT		0x84	/* Cannot concatenate destination file */
#define E_BADEST	0x83	/* Cannot create destination file */
#define E_COPY		0x82	/* File cannot be copied onto itself */
#define E_OVDEST	0x81	/* Cannot overwrite previous destination file */
#define E_BATEND	0x80	/* (Batch file has ended) */

#define E_INSDSK	0x7F	/* Insert MSX-DOS 2 disk in drive x: */
#define E_PRAK		0x7E	/* Press any key to continue... */

/* standard file handles */

#define STDIN		0	/* Standard input channel */
#define STDOUT		1	/* Standard output channel */
#define STDERR		2	/* Standard error channel */
#define STDAUX		3	/* Auxilliary I/O channel */
#define STDLST		4	/* Standard list channel */

/* partition table */

#define MBR_PSTART	0x01BE

#define MBR_PSIZE	0x10

#define POFF_STATUS	0
#define POFF_CHS_START	1
#define POFF_TYPE	4
#define POFF_CHS_END	5
#define POFF_PSTART	8
#define POFF_PSIZE	0x0C

#define PT_UNUSED	0
#define PT_FAT12	1
#define PT_FAT16_S	4	/* FAT16 (small, < 32 MB) */
#define PT_EXT		5	/* Extended partition (CHS) */
#define PT_FAT16	6
#define PT_FAT16_L	0x0E	/* FAT16 (LBA) */
#define PT_EXT_LBA	0x0F	/* Extended partition (LBA) */

#define PSTATE_EXISTS	0
#define PSTATE_ADDED	1
#define PSTATE_DELETED	2

#define MAX_PARTITIONS_TO_HANDLE	0x0100
#define MIN_DEVICE_SIZE_IN_K	0x0A
#define MIN_DEVICE_SIZE_FOR_PARTITIONS_IN_K	0x0400
#define MIN_REMAINING_SIZE_FOR_NEW_PARTITIONS_IN_K	0x64
#define MIN_PARTITION_SIZE_IN_K	0x64
#define MAX_DEVICE_SIZE_FOR_DIRECT_FORMAT_IN_K	0x8000
#define MAX_FAT16_PARTITION_SIZE_IN_M	0x1000
#define MAX_FAT12_PARTITION_SIZE_IN_K	0x8000
#define MAX_SECTORS_PER_TRACK	0x3F

#define EXTRA_PARTITION_SECTORS	1

#define MAX_FAT12_CLUSTER_COUNT	0x0FF4
#define MAX_FAT16_CLUSTER_COUNT	0xFFF4

#define FAT12_ROOT_DIR_ENTRIES	0x70
#define FAT16_ROOT_DIR_ENTRIES	0x0200
#define DIR_ENTRIES_PER_SECTOR	0x10

#define MAX_FAT12_SECTORS_PER_FAT	0x0C
#define MAX_FAT16_SECTORS_PER_FAT	0x0100
#define FAT_COPIES	2

/* persistent storage */

#define PSOPS_GET_INFO	0	/* Get information about the storage */
#define PSOPS_READ	1	/* Read sectors from the storage */
#define PSOPS_WRITE	2	/* Write sectors to the storage */

#define PSI_SLOT	0	/* Slot of the driver that provides it */
#define PSI_FLAGS	1	/* Flags, currently always zero */
#define PSI_DEVICE	2	/* Device holding the file, never zero */
#define PSI_SECTOR_SIZE	3	/* Sector size in bytes, 1 to 512 (2 bytes) */
#define PSI_SECTOR_COUNT	5	/* Number of sectors, at least 1 (2 bytes) */
#define PSI_LENGTH	7	/* Size of the information block */

#define PSD_SIGNATURE	0	/* "MSXDOS", zero terminated (7 bytes) */
#define PSD_SIZE	7	/* Size of the data, this field and the */
#define PSD_VERSION	9	/* Version of the data format */
#define PSD_KEYS	0x0A	/* Boot key inverters, FFFFh if not set */
#define PSD_EMU_DEVICE	0x0C	/* Persistent disk emulation: device */
#define PSD_EMU_SECTOR	0x0D	/* Persistent disk emulation: absolute */
#define PSD_EMU_FLAGS	0x11	/* Persistent disk emulation: flags */
#define PSD_ITEMS	0x12	/* Items stored, see PSD_ITEM_* below */
#define PSD_SCREEN	0x13	/* Screen parameters (5 bytes): registers */
#define PSD_MIN_SIZE	0x19	/* Size of the data in format version 1 */
#define PSD_MAX_SIZE	0x0200	/* The data must always fit in one sector */

#define PSD_FORMAT_VERSION	1	/* Current value of the PSD_VERSION field */

#define PSD_KEYSM_LOW	0xFE
#define PSD_KEYSM_HIGH	0x30

#define PSD_ITEM_SCREEN	0	/* Screen parameters, at PSD_SCREEN */

/* driver entries */

#define DRIVER_SIGNATURE		0x4100
#define DRIVER_TIMI_ENTRY		0x4110
#define DRIVER_BASSTAT_ENTRY		0x4113
#define DRIVER_BASDEV_ENTRY		0x4116
#define DRIVER_EXTBIO_ENTRY		0x4119
#define DRIVER_DRIVER_QUERY_ENTRY	0x411C
#define DRIVER_DEVICE_QUERY_ENTRY	0x411F
#define DRIVER_CUSTOM_DRIVER_QUERY_ENTRY	0x4122
#define DRIVER_CUSTOM_DEVICE_QUERY_ENTRY	0x4125
#define DRIVER_READ_WRITE_ENTRY		0x4128
#define DRIVER_RESERVED0_ENTRY		0x412B
#define DRIVER_RESERVED1_ENTRY		0x412E
#define DRIVER_RESERVED2_ENTRY		0x4131
#define DRIVER_DIRECT0_ENTRY		0x4134
#define DRIVER_DIRECT1_ENTRY		0x4137
#define DRIVER_DIRECT2_ENTRY		0x413A
#define DRIVER_DIRECT3_ENTRY		0x413D
#define DRIVER_DIRECT4_ENTRY		0x4140

#define DRIVER_HEADER_END		0x4143	/* First address after the header */

/* driver result codes */

#define DRIVER_RESULT_OK		0	/* Subfunction completed successfully */
#define DRIVER_RESULT_TRUNCATED_STRING	1	/* Returned string was truncated */
#define DRIVER_RESULT_INVALID_DEVICE	2	/* Specified device is invalid */
#define DRIVER_RESULT_INIT_ERROR	3	/* Driver initialization failed */
#define DRIVER_RESULT_NOT_IMPLEMENTED	0xFF	/* Subfunction not implemented */

/* driver queries */

#define DRIVER_QUERY_GET_VERSION	1	/* Get driver version */
#define DRIVER_QUERY_GET_STRING		2	/* Get driver string */
#define DRIVER_QUERY_GET_INIT_PARAMS_ROM	3	/* Get ROM driver initialization parameters */
#define DRIVER_QUERY_INIT_ROM		4	/* Initialize a ROM-loaded driver */
#define DRIVER_QUERY_GET_MAX_DEVICE	5	/* Get maximum device number */
#define DRIVER_QUERY_INIT_RAM		6	/* Initialize a RAM-loaded driver */
#define DRIVER_QUERY_SHUTDOWN_RAM	7	/* Shut down a RAM-loaded driver */

#define DRIVER_QUERY_STR_DRIVER_NAME	1	/* Driver name string */
#define DRIVER_QUERY_STR_DRIVER_AUTHOR	2	/* Driver author name */
#define DRIVER_QUERY_STR_HARDWARE_NAME	3	/* Hardware name */
#define DRIVER_QUERY_STR_HARDWARE_AUTHOR	4	/* Hardware author name */
#define DRIVER_QUERY_STR_SERIAL_NUMBER	5	/* Serial number */

#define DRIVER_QUERY_INFLAG_REDUCED_DRIVES	5
#define DRIVER_QUERY_INFLAGM_REDUCED_DRIVES	0x20

#define DRIVER_QUERY_OUTFLAG_HOOK_TIMER	0
#define DRIVER_QUERY_OUTFLAGM_HOOK_TIMER	1

#define DRIVER_QUERY_OUTFLAG_HOOK_EXTBIO	1
#define DRIVER_QUERY_OUTFLAGM_HOOK_EXTBIO	2

/* device queries */

#define DEVICE_QUERY_GET_STRING		1	/* Get device information string */
#define DEVICE_QUERY_GET_PARAMS		2	/* Get device parameters */
#define DEVICE_QUERY_GET_STATUS		3	/* Get device status */
#define DEVICE_QUERY_GET_AVAILABILITY	4	/* Get device availability */
#define DEVICE_QUERY_GET_FORMAT_CHOICES	5	/* Get format choices */
#define DEVICE_QUERY_DO_FORMAT		6	/* Format the device */
#define DEVICE_QUERY_STOP_MOTOR		7	/* Stop the device motor */
#define DEVICE_QUERY_READ_BEFORE_INIT	8	/* Read device sectors before the driver is initialized */

#define DEVICE_QUERY_PARAMF_REMOVABLE	0	/* The device is removable */
#define DEVICE_QUERY_PARAMF_READ_ONLY	1	/* The device is read only */
#define DEVICE_QUERY_PARAMF_FLOPPY	2	/* The device is a floppy disk drive */
#define DEVICE_QUERY_PARAMF_NO_AUTOMAP	3	/* Don't use the device for partition automapping */
#define DEVICE_QUERY_PARAMF_NO_PSTOR	4	/* Don't use the device for persistent storage */

#define DEVICE_QUERY_STR_MANUFACTURER	1	/* Manufacturer name */
#define DEVICE_QUERY_STR_MEDIUM_NAME	2	/* Medium name (obtained from the medium itself) */
#define DEVICE_QUERY_STR_SERIAL_NUMBER	3	/* Serial number */
#define DEVICE_QUERY_STR_DEVICE_NAME	4	/* Device name (provided by the driver) */

#endif
