/* Constants of the kernel: control characters, bits of the flags and
 * offsets of the structures. Plain numbers, for C and for __asm. */
#ifndef KERNEL_CONST_H
#define KERNEL_CONST_H

#define MAX_UNITS	8	/* Maximum number of total drives */
#define CHGBNK		0x7FD0	/* Address of the bank change routine */


#define BELL		7
#define BS		8
#define TAB		9
#define LF		0x0A
#define HOME		0x0B
#define FF		0x0C
#define CR		0x0D
#define INS		0x12
#define CEOL		0x19
#define ESC		0x1B
#define RIGHT		0x1C
#define LEFT		0x1D
#define UP		0x1E
#define DOWN		0x1F
#define DEL		0x7F

#define CTRL_C		3
#define CTRL_N		0x0E
#define CTRL_P		0x10
#define CTRL_S		0x13
#define CTRL_U		0x15
#define CTRL_X		0x18
#define CTRL_Z		0x1A

#define PF_ANY		0	/* Set if any characters parsed after drive name */
#define PF_DIR		1	/* Set if any directory path specified */
#define PF_DRV		2	/* Set if drive was specified (unit number in TEMP_UNIT) */
#define PF_FILE		3	/* Set if filename specified (in FNAME_BUF) */
#define PF_EXT		4	/* Set if extension specified (in FNAME_BUF+8) */
#define PF_AMB		5	/* Set if filename or extension is ambiguous */
#define PF_DOT		6	/* Set if "." or ".." filename found */
#define PF_2DOT		7	/* Set if ".." filename found */

#define PFM_A		1
#define PFM_DI		2
#define PFM_DR		4
#define PFM_F		8
#define PFM_E		0x10
#define PFM_AM		0x20
#define PFM_D		0x40
#define PFM_2D		0x80

#define PC_LAST		0	/* Set if last item treated as directory */
#define PC_NULL		1	/* Set if null last item replaced with "*.*" */
#define PC_ERR		2	/* Set to suppress errors from "ADD_WPTH" */
#define PC_DISK		3	/* Set to allow accessing of disk */
#define PC_END		4	/* Set if this is the last item */
#define PC_ROOT		5	/* Set if root directory forced */
#define PC_VAL		6	/* Set if disk has been validated */
#define PC_NDRV		7	/* Set if no drive allowed (for MOVE) */

#define PCM_LA		1
#define PCM_NU		2
#define PCM_ER		4
#define PCM_DI		8
#define PCM_EN		0x10
#define PCM_RO		0x20
#define PCM_VA		0x40
#define PCM_ND		0x80

#define CF_UP		0	/* Set if characters should be upper-cased */
#define CF_16B		1	/* Set if 1st byte of 16-bit character */
#define CF_2ND		2	/* Set if 2nd byte of 16-bit character */
#define CF_VOL		3	/* Set if parsing volume name (must equal AT_VOL) */
#define CF_TE		4	/* Set if character is a terminator */

#define CFM_UP		1
#define CFM_16B		2
#define CFM_2ND		4
#define CFM_VOL		8
#define CFM_TE		0x10

#define FF_OVR		0	/* Set if FAT entry overflows sector */
#define FF_DBUF		1	/* Set if directory sector buffer needs checking */

#define SE_FREE		0	/* Set if free directory entry located */
#define SE_ERR		1	/* Set if CHK_CLU cluster found in PARSE_PATH */
#define SE_SRCH		2	/* Set if searching, clear if creating */
#define SE_NEW		3	/* Set if create must not overwrite existing files */

#define SEM_FR		1
#define SEM_ER		2
#define SEM_SR		4

#define RF_READ		0	/* Set=>read     Clear=>write */
#define RF_ZERO		1	/* Set => zero fill */
#define RF_PAGE		2	/* Set => current segments,    Clear => TPA segments */
#define RF_NEXT		3	/* Set => must step to next sector */
#define RF_SIZE		4	/* Set => writing zero bytes to change file size */
#define RF_DOS2		5	/* Set => running RDDRV or WRDRV */

#define RFM_RD		1
#define RFM_ZF		2
#define RFM_PG		4
#define RFM_NXT		8
#define RFM_SZ		0x10
#define RFM_D2		0x20

#define AT_RO		0	/* Set => Read only file */
#define AT_HID		1	/* Set => Hidden file */
#define AT_SYS		2	/* Set => System file */
#define AT_VOL		3	/* Set => Volume name entry */
#define AT_DIR		4	/* Set => Sub-directory entry */
#define AT_ARC		5	/* Set => File needs to be archived */
#define AT_RES		6	/* Reserved bit (for CP/M compatible FCB file access) */
#define AT_DEV		7	/* Set => Device file (all other bits clear) */

#define ATM_RO		1
#define ATM_HID		2
#define ATM_SYS		4
#define ATM_VOL		8
#define ATM_DIR		0x10
#define ATM_ARC		0x20
#define ATM_DEV		0x80

#define AC_WR		0	/* Set => Read only access */
#define AC_RD		1	/* Set => Write only access */
#define AC_INH		2	/* Set => Should be inherited by child process */
#define AC_DEAD		3	/* Set => File has been deleted */
#define AC_MOD		7	/* Set => File has been written to */

#define ACM_WR		1
#define ACM_RD		2
#define ACM_INH		4
#define ACM_DED		8
#define ACM_MOD		0x80

#define MD_CIN		0	/* Set => Console input device */
#define MD_COUT		1	/* Set => Console output device */
#define MD_CPM		2	/* Set => CP/M style input */
#define MD_ASC		5	/* Set => ASCII mode (otherwise binary) */
#define MD_EOF		6	/* Set => End of file on read */
#define MD_DEV		7	/* Set => Device file (otherwise disk file) */

#define MDM_CIN		1
#define MDM_COT		2
#define MDM_CPM		4
#define MDM_ASC		0x20
#define MDM_EOF		0x40
#define MDM_DEV		0x80

#define UF_F12		0	/* Set => disk is FAT12 */
#define UF_F16		1	/* Set => disk is FAT16 */
#define UF_UNDL		2	/* Set => disk supports undeleting */
#define UF_RALL		3	/* Set => reduced allocation information mode */
#define UF_LCK		4	/* Set => drive is locked */
#define UF_Z80		5	/* Set => drive needs Z80 mode */
#define UF_MNT		6	/* Set => a file is mounted in the drive */
#define UF_CHK		7	/* Set => UD_CHKSUM is valid (msxdos drivers only) */

#define UFM_F2		1
#define UFM_F6		2
#define UFM_UN		4
#define UFM_RA		8
#define UFM_LK		0x10
#define UFM_Z8		0x20
#define UFM_MT		0x40

#define UF_DBD		0	/* Set => drive assigned to a msxdos driver */
#define UF_FDD		1	/* Set => device is a floppy disk drive */
#define UF_RMV		2	/* Set => drive assigned to a removable device */
#define UF_PAP		3	/* Set => drive is pending partition assignment */
#define UF_FOK		4	/* Set => value at UD_FSEC is valid */
#define UF_GHO		5	/* Set => drive is a ghost drive */
#define UF_GLA		6	/* Set => drive was last accessed in ghost pair */
#define UF_RDD		7	/* Set => unit is the built-in kernel RAM disk */

#define UFM_DB		1
#define UFM_FD		2
#define UFM_RM		4
#define UFM_PP		8
#define UFM_FO		0x10
#define UFM_GH		0x20
#define UFM_GL		0x40
#define UFM_RD		0x80

#define EF_50HZ		1	/* Set => force 50Hz screen mode when entering emulation mode */
#define EF_60HZ		2	/* Set => force 60Hz screen mode when entering emulation mode */
#define EF_R800		5	/* Set => boot the emulation in R800 mode (turbo R only) */

#define EFM_HZ		6
#define EFM_KERNEL	0x26

#define NUMKEYS		0xFCBB

#define HLP_MAPDRV	0
#define HLP_USR		1
#define HLP_LOCKDRV	2
#define HLP_CHDRV	3
#define HLP_UDRIVER	4
#define HLP_IDRIVER	5
#define HLP_BOOTKEYS	6
#define HLP_SETSCREEN	7
#define HLP_MSXDOS	8

/* commands of the unit read and write routines */
#define RD_CMD		0
#define WR_CMD		1
#define MC_CMD		2
#define DP_CMD		3
#define CH_CMD		4
#define FMT_CMD		5

#define INITXT		0x006C	/* BIOS: screen 0 */
/* the code of bank 2 runs in RAM this far below where it lies in the
 * ROM (its bank, seen at 4000h) */
#define OFFSET		0x4100
/* the two jumps of the abort hooks, copied from the ROM to page 3 */
#define KABJ_HOOKS_SIZE	12

/* what this kernel is built as: every one on (-1, true) */
#define HYBRID		-1	/* MSX-DOS 1 and 2 in one ROM */
#define STURBO		-1	/* the turbo R: its fast modes */
#define BUILTIN		-1	/* a system built into the machine */

/* the numbers of the messages of the kernel (bank 1 has the texts) */
#define __TOOMD	1
#define __NOEMP	2
#define __BADDI	3
#define __INITE	4
#define __BHIM		5
#define __FMT1		6
#define __FMT2		7
#define __STRIKE	8
#define __ABORT	9
#define __FORMAT	10
#define __PRM1		11
#define __PRM2		12
#define __PRM3		13
#define __ASTS		14
#define __SYS_ER	15
#define __USR_ER	16

#define DEFAULT_MAX_DEVICE_NUMBER	4

#define R_SECLEN	512	/* sector size of the RAM disk, always */

#define BK_PTR		0xBFFE	/* list of the blocks allocated in the kernel segment */

#endif
