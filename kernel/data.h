/* The fixed data of page 3 (F1C9h to F37Fh), the MSX system variables
 * the kernel uses, the jump tables of banks 4 and 6 and the entries of
 * the driver. Addresses that other software depends on never move.
 * Plain numbers, for C and for __asm. */
#ifndef KERNEL_DATA_H
#define KERNEL_DATA_H

#define DATABASE	0xF1C9

#define PRTBUF		0xF1C9	/* MSX-DOS1 compatible string output routine */

#define BK4_ADD		0xF1D0	/* Address of routine to be called via C4PBK */
#define TMP_SEC		0xF1D2	/* Used for temporary storage of a 32 bit sector number */
#define TMP_IX		0xF1D2	/* Used for CALLB0_IX_IY */
#define TMP_IY		0xF1D4	/* Used for CALLB0_IX_IY */

#define JUMPBASE	0xF1D6	/* Start of jump table. */

#define RD_LDIR		0xF1D6	/* inter-slot LDIR routine for RAMdisk */
#define P0_LDIR		0xF1D9	/* Data transfer routine used by read/write code */
#define P0_CALL		0xF1DC	/* Call an MSX BIOS subroutine from kernel RAM */
#define D_FLUSH		0xF1DF	/* Screen buffer flushing routine */
#define GO_DRV		0xF1E2	/* Call driver routine */
#define JP_VECT		0xF1E5	/* DOS1 compatible error jump */

#define D_RDSLT		0xF1E8	/* Inter-slot read */
#define D_WRSLT		0xF1EB	/* Inter-slot write */
#define D_CALSLT	0xF1EE	/* Inter-slot call (address IYh:IX) */
#define D_ENASLT	0xF1F1	/* Enable slot permanently */
#define D_CALLF		0xF1F4	/* Inter-slot call (address after call) */

#define PUT_BDOS	0xF1F7	/* Switch kernel RAM into page-0 & page-2 */
#define PUT_USER	0xF1FA	/* Restore caller's pages. */
#define P0_RAM		0xF1FD	/* Switch from BIOS ROM to kernel RAM in page-0 */

#define MAP_VECT	0xF200

#define ALL_SEG		0xF200	/* Allocate a RAM segment */
#define FRE_SEG		0xF203	/* Free a RAM segment */
#define RD_SEG		0xF206	/* Read from a RAM segment */
#define WR_SEG		0xF209	/* Write to a RAM segment */
#define CAL_SEG		0xF20C	/* Inter-segment call (address in IYh:IX) */
#define CALLS		0xF20F	/* Inter-segment call (address in code) */

#define PUT_PH		0xF212	/* Put segment into page at (HL) */
#define GET_PH		0xF215	/* Get segment in page at (HL) */
#define PUT_P0		0xF218
#define GET_P0		0xF21B
#define PUT_P1		0xF21E	/* Routines to read and write */
#define GET_P1		0xF221	/* specific page registers. */
#define PUT_P2		0xF224
#define GET_P2		0xF227
#define PUT_P3		0xF22A
#define GET_P3		0xF22D

#define CALL_MAP	0xF230	/* UNAPI RAM helper compliant routines */
#define RD_MAP		0xF233
#define CLL_MAPI	0xF236
#define WR_MAP		0xF239

#define CUR_DRV		0xF23C	/* Current logical drive (1=A:) */
#define DTA_ADDR	0xF23D	/* DMAADD used by MSXDOS1.SYS - can not move. */

#define D_IRQ		0xF23F	/* Interrupt entry point */
#define RAM_ABORT	0xF242	/* Stores a RET and a pointer to it */
#define ERR_TO_BASIC	0xF245	/* Error code to print at next BASIC entry (0 = none). */

#define DIRBFD		0xF246	/* ** May be corrupted sometimes. */

#define KNJWRK		0xF247	/* Work area for parasite Kanji driver */

#define HOOKBEG		0xF24F

#define H_PROMPT	0xF24F	/* Disk change prompt hook */

#define H_BDOS		0xF252	/* KBDOS function routine hook        F252 H.UNPA */
#define H_UP		0xF255	/* Upper case routine hook            F255 H.DEVN */
#define H_16CH		0xF258	/* 16-bit character routine hook      F258 H.CONT */
#define H_CHIN		0xF25B	/* Console input hook                 F25B H.GETE */
#define H_CHOUT		0xF25E	/* Console output hook                F25E H.NEXT */
#define H_CHST		0xF261	/* Console status hook                F261 H.MOVN */
#define H_CHFL		0xF264	/* Console output buffer flush hook   F264 H.DOOP */
#define H_LSTOUT	0xF267	/* List output hook                   F267 H.FATR */
#define H_LSTST		0xF26A	/* List status hook                   F26A H.GETI */

#define H_DIV32		0xF27F	/* Hook for divide, used by old slave code. */

#define HOOKLEN		0x69

#define TIM_RATE	0xF2B8	/* Frequency of calling kernel IRQ. */
#define TIM_COUNT	0xF2B9	/* Number of interrupts since last deci-sec */
#define RANDOM		0xF2BA	/* 23 bit random number value. */
#define ST_COUNT	0xF2BD	/* Timeout counter for BIOS console status */
#define CH_COUNT	0xF2BE	/* Flags of a CALL of the shell from BASIC (see kernel/bank0/dskbasic.c) */
#define TIM_TICK	0xF2BF	/* Deferred timeout counter for unit descriptor */

#define TIMI_SAVE	0xF2C0	/* Save address for old interrupt hook */

#define MAP_TAB		0xF2C5	/* Pointer to mapper records. */

#define P0_SEG		0xF2C7	/* Current segments.  These are just images */
#define P1_SEG		0xF2C8	/* of the paging variables and should never */
#define P2_SEG		0xF2C9	/* be accessed directly by the user. */
#define P3_SEG		0xF2CA

#define P0_TPA		0xF2CB
#define P1_TPA		0xF2CC	/* These are the four "TPA" segments which */
#define P2_TPA		0xF2CD	/* KBDOS uses for data transfers. */
#define P3_TPA		0xF2CE

#define DATA_SEG	0xF2CF	/* Segment number of kernel data */
#define CODE_SEG	0xF2D0	/* Segment number of kernel code */

#define SP_IRQ		0xF2D1	/* Saved stack pointer for interrupts */
#define IRQS_SZ		0xC8	/* Size of the interrupt stack */
#define IRQ_STACK	0xF2D3	/* Pointer to interrupt stack which must be */

#define FCALSAV		0xF2D5	/* Hook chain for extended BIOS */

#define D_ERR_MSG	0xF2DA	/* Address of page-1 error message routine */
#define D_PROMPT	0xF2DC	/* Address of page-1 disk change prompt routine */
#define D_BDOS		0xF2DE	/* Address of page-1 BDOS entry */

#define SS_TEMP		0xF2E0	/* Temporary storage for slot handling */

#define RD_ADDR		0xF2E1	/* Transfer address */
#define RD_SNUM		0xF2E3	/* Current sector number   > For RAMdisk */
#define RD_SCNT		0xF2E5	/* Number of sectors left */

#define IX_BDOS		0xF2E6	/* IX saved past inter-slot call to BDOS_GO */
#define SP_BDOS		0xF2E8	/* User's saved SP in BDOS_GO */

#define PS_BDOS		0xF2EA	/* Primary slot register for GO_BDOS */
#define SS_BDOS		0xF2EB	/* RAM secondary slot register for GO_BDOS */

#define DSK_CHK		0xF2EC	/* Disk check control flag */

#define RAM_DATE	0xF2ED	/* Date with no clock chip, in FAT format (set by CLK_INIT) */

#define MFLAGS		0xF2EF	/* Miscellaneous flags */
#define FASTOUT		0	/* bit 0: set for fast STROUT */
#define FIRSTLD		1	/* bit 1: set while booting MSXDOS.SYS for the first time */
#define ZALLOC		2	/* bit 2: reduced alloc info mode becomes zero info mode (SET ZALLOC ON) */
#define ERRL		3	/* bit 3: always show error messages in English (SET ERRLANG ON) */
#define KILLD		4	/* bit 4: kill DSKI and DSKO BASIC commands (SET KILLDSKIO ON) */
#define RDRV		5	/* bit 5: at least one RAM driver is installed */
#define RDRVM		0x20	/* mask for RDRV (1 SHL RDRV) */
#define NODRV		6	/* bit 6: the kernel has no driver bank (it was loaded into RAM) */
#define RDRVTM		0x80	/* mask for bit 7: one of the RAM drivers may want the timer interrupt */
#define MFLAGS2		0xF2F0	/* Miscellaneous flags, second byte (DOS 2 only, zeroed at boot by INIT) */
#define BUFINS		0	/* bit 0: line editor of _BUFIN starts in insert mode (SET BUFINSERT ON) */
#define BUFINSM		1	/* mask for BUFINS (1 SHL BUFINS) */

#define BLDCHK		0xF2F1
#define BSVCHK		0xF2F3

#define LEN_1		0x64
#define BUF_1		0xF2F5
#define LEN_2		0x40	/* Addresses and sizes of buffers */
#define BUF_2		0xF2F7	/* >  for BDOS_GO to copy FCB's and */
#define LEN_3		0x64	/* so on into. */
#define BUF_3		0xF2F9
#define ERR_BUF		0xF2FB

#define BOOT_DRV	0xF2FD	/* Drive to re-boot from */

#define BDS_SZ		0x012C	/* Size of "BDOS_STACK" area. */
#define BDOS_STACK	0xF2FE	/* Pointer to page-3 stack for calling KBDOS */

#define KDSK_VECT	0xF300	/* Kernel disk error vector */
#define KAB_VECT	0xF302	/* Kernel abort vector */

#define SPSAVE		0xF304
#define CPMCALL		0xF306	/* > Accessed by MSXDOS1.SYS - cannot move. */
#define SRCHFCB		0xF307

#define RAWFLG		0xF30D	/* Read-after write flag - must not move */
#define COUNTRY		0xF30E	/* Accessed by COMMAND.COM - can't move */
#define KANJTABLE	0xF30F

#define DOS_VER		0xF313	/* DOS version number 2.x */

#define P0_64K		0xF314	/* These are the basic 64k RAM segment */
#define P1_64K		0xF315	/* numbers which should never be changed */
#define P2_64K		0xF316	/* by anyone (including the system). */
#define P3_64K		0xF317

#define KERNEX_DOS1	0xF314	/* Pointer to table of msxdos drives for DOS1 */
#define KSLOT		0xF316	/* Slot of disk controller being called (used in DOS 1 mode) */

#define MSXDOS_VER		0xF318	/* msxdos version number */
#define MAIN_BANK	0xF319	/* Will be 0 in normal mode or 3 in DOS 1 mode */
#define KERNEX		0xF31A	/* msxdos kernel slots, */
#define TM1_SAVE	0xF31E	/* Save address for old interrupt hook (used in DOS 1 mode) */
#define IRQ_STATE	0xF31E	/* The same byte in normal mode: 0 = no interrupt through _IRQ, */
				/* 1 = entered, 2 = its H.TIMI was called (see TIME_IRQ) */

#define DISKVECT	0xF323	/* BDOS_GO disk error vector */
#define BREAKVECT	0xF325	/* BDOS_GO ctrl-stop vector */

#define AUXBODY		0xF327

#define D_DOS1		0xF333	/* MSX-DOS1 compatible page-1 BDOS entry */

#define KEYVLD		0xF336
#define KEYCHR		0xF337	/* > */
#define TIMFLG		0xF338

#define EXTBIO_SAVE	0xF339

#define PATHNAM		0xF33B	/* was   CURDATE,    F33B */
#define RECSIZE		0xF33D	/* used by Disk BASIC */

#define TARGET		0xF33F
#define NOTFIRST	0xF340
#define RAMAD0		0xF341
#define RAMAD1		0xF342
#define RAMAD2		0xF343	/* These should all be kept */
#define RAMAD3		0xF344	/* > at the same address for */

#define FILMAX		0xF345	/* various reasons of compatibility. */
#define DOSFLG		0xF346
#define D_NUMDRV	0xF347

#define MASTER_SLOT	0xF348
#define HIMSAV		0xF349
#define DOSHIM		0xF34B
#define D_SECBUF	0xF34D

#define D_MAXSEC	0xF34F	/* was $BUFFER, F34F */

#define D_DIRBUF	0xF351

#define RM_DPB		0xF353	/* RAMdisk DPB  (was FCBBASE,F353) */

#define D_DPBLIST	0xF355

#define RSLREG		0xF365	/* Read slot register */
#define D_DOSON		0xF368	/* Enable master slot  \ used by old slave */
#define D_DOSOFF	0xF36B	/* Enable RAM slot     / must not move. */
#define XFER		0xF36E	/* RAM LDIR */
#define D_AUXIN		0xF371	/* Auxiliary device hooks */
#define D_AUXOUT	0xF374

#define GO_BIOS		0xF377	/* Internal KBIOS entry point */
#define GO_BDOS		0xF37A	/* Internal KBDOS entry point */

#define BDOS		0xF37D	/* Main BDOS entry point */

#define DATASIZE	0x01B7

#define ID_BYTE		0x2B	/* Only in MSX BIOS ROM */
#define CALLF		0x30	/* Inter-slot call */
#define LOAD_FLAG	0x37	/* Only in TAP segment */
#define INTRPT		0x38	/* Main interrupt entry */

#define SSLOT		0x3B	/* Select slot  (FFFFh)&H+D */
#define SSLOTL		0x46	/* Select slot  L */
#define SSLOTE		0x4B	/* Select slot  E */
#define SSLSZ		0x1A	/* Size of secondary slot switching code */

#define KBDOS		5	/* Kernel BDOS function dispatcher */

#define D_ALL_SEG	0x5C	/* Mapper support allocate segment */
#define D_FRE_SEG	0x5F	/* Mapper support free segment */

#define KCONIN		0x80	/* BIOS console input routine */
#define KCONOUT		0x83	/* BIOS console output routine */
#define KCONST		0x86	/* BIOS console status routine */
#define KLIST		0x89	/* BIOS list output routine */
#define KLISTST		0x8C	/* BIOS list status routine */
#define KPUNCH		0x8F	/* BIOS punch output routine */
#define KREADER		0x92	/* BIOS reader input routine */

#define GSLOT1		0x402D
#define GETSLOT		GSLOT1
#define RDBANK		0x403C
#define CALLB0		0x403F
#define CALBNK		0x4042
#define GWORK		0x4045
#define CALDRV		0x4048
#define CALLB0_IX_IY	0x404B
#define DOS3_SIGNATURE	0x407B

#define DRVTBL		0xFB21	/* Table of disk driver slots */

#define BOTTOM		0xFC48	/* Bottom of available RAM */
#define HIMEM		0xFC4A	/* Top of available RAM */

#define INTFLG		0xFC9B	/* ctrl-STOP flag */
#define ESCCNT		0xFCA7	/* Escape sequence counter */

#define SLTTBL		0xFCC5	/* Secondary slot register images */
#define KBUF		0xF41F	/* Buffer space in main MSX work area */

#define CH_TYPE		0xF41F	/* Type of character generator 0...3 */

#define H_KEYI		0xFD9A	/* Interrupt hook address */
#define SCNCNT		0xF3F6	/* Timer interrupts left until the BIOS scans the keyboard */
#define H_TIMI		0xFD9F	/* Timer interrupt hook address */


/* The jump tables of banks 4 and 6: at KJUMP (kernel.h) in each, after
 * the routines of the compiler that every bank carries at 4100h. */
#define F_GENV		0x4140
#define F_SENV		0x4143
#define F_FENV		0x4146

#define F_FOPEN		0x4149
#define F_FCLOSE	0x414C
#define F_SFIRST	0x414F
#define F_SNEXT		0x4152
#define F_RDSEQ		0x4155
#define F_WRSEQ		0x4158
#define F_FMAKE		0x415B
#define F_FDEL		0x415E
#define F_FREN		0x4161
#define F_RDRND		0x4164
#define F_WRRND		0x4167
#define F_WRZER		0x416A
#define F_FSIZE		0x416D
#define F_SETRND	0x4170
#define F_RDBLK		0x4173
#define F_WRBLK		0x4176

#define F_GPART		0x4179
#define AUTODRV		0x417C
#define MKDPB		0x417F

#define F_GDRVR		0x4182
#define F_GDLI		0x4185
#define F_CDRVR		0x4188
#define F_MAPDRV	0x418B
#define F_Z80MODE	0x418E

#define REMAPALL	0x4191

#define DOSV1		0x4194

#define CMAPDRV		0x4197
#define CLOCKDRV	0x419A
#define CUSR		0x419D
#define CCURDRV		0x41A0
#define CMSXDOS		0x41A3
#define CCHDRV		0x41A6
#define CDRVINFO	0x41A9
#define CDRIVERS	0x41AC

#define F_GDATE		0x41AF
#define F_SDATE		0x41B2
#define F_GTIME		0x41B5
#define F_STIME		0x41B8

#define CLK_INIT	0x41BB
#define GT_DATE_TIME	0x41BE

#define ALLSEG		0x41C1
#define FRESEG		0x41C4
#define FREUSEG		0x41C7

#define F_LOCK		0x41CA
#define F_FOUT		0x41CD
#define F_RALLOC	0x41D0
#define F_DSPACE	0x41D3

#define GET_BOOT_DRIVES_COUNT	0x41D6
#define AUTO_ASPART	0x41D9
#define F_GETCLUS	0x41DC

#define F_RAMD		0x41DF
#define ZAP_RAMD	0x41E2

#define F_DRVRO		0x41E5
#define COEM_RAM	0x41E8
#define CBAS_DRV	0x41EB
#define CBAS_ALL	0x41EE
#define CTIMI_RAM	0x41F1

#define FREE32		0x41F4

#define SETUP_GHOST_DOS2	0x4140
#define SETUP_GHOST_DOS1	0x4143
#define GHOST_PROMPT_DOS2	0x4146
#define PRINT_KERNEL_MSG	0x4149
#define F_FORMAT	0x414C
#define UNDO_GHOST_DRVTBL	0x414F
#define FMT_PRINT_AND_CHOOSE	0x4152
#define DSK_CHOICE_BUF	0x4155
#define CIDRIVER	0x4158
#define CUDRIVER	0x415B
#define F_PSOPS		0x415E
#define CALL_EXTRA	0x4161
#define CSETSCREEN	0x4164
#define PS_SCREEN	0x4167
#define F_FMT		0x416A
#define NEW_UPB6	0x416D
#define F_BFIN		0x4170
#define CN_LINE6	0x4173
#define P3_BUILD	0x4176
#define P3_SIZE		0x4179
#define P3_ROM_SIZE	0x417C

#define DV_BANK		7	/* Bank number of disk driver */

#define DH_RDBANK	0x403C
#define DH_CALBAS	0x403F
#define DH_CABNK	0x4042
#define DH_GWORK	0x4045

#define DV_SIGN		0x4100
#define DV_TYPE		0x410E
#define DV_NAME		0x4110
#define DV_TIMI		0x4130
#define DV_VERSION	0x4133
#define DV_INIT		0x4136
#define DV_OEMST	0x4139
#define DV_BASDEV	0x413C
#define DV_EXTBIO	0x413F
#define DV_D0		0x4142
#define DV_D1		0x4145
#define DV_D2		0x4148
#define DV_D3		0x414B
#define DV_D4		0x414E
#define DV_CONFIG	0x4151

#endif
