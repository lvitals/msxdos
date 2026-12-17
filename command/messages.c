__asm
	.text
/* This file is included by all the major COMMAND.COM source files. */
/* It defines the MSX-DOS and BIOS entry points and workarea addresses used */
/* by the program, and the offsets of the control words kept in the mapper */
/* segment that holds the command history and the alias space. */

/* The DOS function and error codes are not defined here: they are */
/* defined in kernel/sdk.h. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* ------- MSX-DOS and BIOS entry points */

/* RDSLT = 0xC: in the headers */
/* CALSLT = 0x1C: in the headers */

/* ------- MSX-DOS kernel variables */

/* reports at the next entry to BASIC. */

/* ------- BIOS workarea variables */

/* LINL40 = 0xF3AE: in the headers */
/* LINLEN = 0xF3B0: in the headers */
/* CRTCNT = 0xF3B1: in the headers */
/* CSRY = 0xF3DC: in the headers */
/* CSRX = 0xF3DD: in the headers */
/* character set that INITXT/INIT32 copy to VRAM. */
/* text mode (SCREEN 0 or 1). */
/* history/alias mapper segment across re-loads. */
/* EXPTBL = 0xFCC1: in the headers */
/* EXTBIO = 0xFFCA: in the headers */

/* ------- Mapper segment control words */

/* COMMAND.COM keeps the command history, the alias list and the */
/* variable swap area in a RAM mapper segment, switched into page 2 while */
/* it is accessed. These are the offsets of the 16-bit control words kept */
/* at the bottom of that segment, so each one lives at offset+#8000 (see */
/* the accessor routines in editor.mac and the alias routines in io.mac). */

/* initialised: RTYCNT remembers the */
/* segment number across re-loads and */
/* is a repurposed BIOS byte, so its */
/* value is only trusted when the */
/* segment carries this mark. */

/* The string constants used all over the program, accessed through */
/* a table of addresses. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

MESSAGES:
	.ascii	"Yy"
	.db	0
	.ascii	"Nn"
	.db	0
	.ascii	" Directory of "
	.db	0
	.ascii	" <dir> "
	.db	0
	.db	32, 0
	.ascii	" in "
	.db	0
	.ascii	" free"
	.db	0
	.db	75, 0
	.db	75, 0
	.ascii	" file   "
	.db	0
	.ascii	" files"
	.db	9, 0
	.ascii	" byte"
	.db	0
	.ascii	" bytes"
	.db	0
	.ascii	"*** "
	.db	0
	.db	0
	.ascii	"Press any key to continue "
	.db	0
	.ascii	" Volume in drive "
	.db	0
	.ascii	": "
	.db	0
	.ascii	"has no name"
	.db	0
	.ascii	"is "
	.db	0
	.ascii	"Delete all files (Y/N)? "
	.db	0
	.ascii	" -- "
	.db	0
	.ascii	"Current date is "
	.db	0
	.ascii	"Sun"
	.db	0
	.ascii	"Mon"
	.db	0
	.ascii	"Tues"
	.db	0
	.ascii	"Wednes"
	.db	0
	.ascii	"Thurs"
	.db	0
	.ascii	"Fri"
	.db	0
	.ascii	"Satur"
	.db	0
	.ascii	"day"
	.db	0
	.ascii	"                "
	.db	0
	.ascii	"Enter new date"
	.db	0
	.ascii	": "
	.db	0
	.ascii	" ("
	.db	0
	.db	41, 0
	.ascii	"Current time is"
	.db	0
	.ascii	"       "
	.db	0
	.ascii	"Enter new time: "
	.db	0
	.ascii	"Buffers is "
	.db	0
	.ascii	"Verify is "
	.db	0
	.ascii	"RAM disk is "
	.db	0
	.ascii	"Drive name? ("
	.db	0
	.ascii	") "
	.db	0
	.ascii	"All data on drive "
	.db	0
	.ascii	": will be destroyed"
	.db	0
	.ascii	"      "
	.db	0
	.ascii	" file copied"
	.db	0
	.ascii	" files copied"
	.db	0

/* The HELP index text lived here (~4K) until it was moved to the */
/* INDEX.HLP file, loaded on demand by the HELP command; the slot is */
/* kept empty because the messages are looked up by index. */
	.db	0

	.ascii	"Insert COMMAND.COM disk in drive "
	.db	0, 58, 0
	.ascii	"Destroy all data on RAM disk (Y/N)? "
	.db	0
	.ascii	"COMMAND.COM: Wrong version of MSXDOS"
	.db	0
	.ascii	"Terminate batch file (Y/N)? "
	.db	0
	.ascii	"Insert batch file disk in drive "
	.db	0, 58, 0
	.ascii	"Redirection error: "
	.db	0
	.ascii	"Piping error: "
	.db	0
	.ascii	"Batch file error: "
	.db	0
	.ascii	"Standard input error: "
	.db	0
	.ascii	"Standard output error: "
	.db	0
	.ascii	" total disk space"
	.db	0
	.ascii	" used by files and directories"
	.db	0
	.ascii	" available disk space"
	.db	0
	.ascii	" = "
	.db	0
	.ascii	"Not enough memory, system halted"
	.db	0
	.ascii	"CPU mode is "
	.db	0
	.ascii	"Z80"
	.db	0
	.ascii	"R800-ROM"
	.db	0
	.ascii	"R800-RAM"
	.db	0
	.ascii	"DiskCheck is "
	.db	0
	.ascii	" bytes"
	.db	0
	.ascii	" total RAM in Slot "
	.db	0
	.ascii	" used by system"
	.db	0
	.ascii	" used by user"
	.db	0
	.ascii	" total TPA memory"
	.db	0
	.ascii	" total history buffer"
	.db	0
	.ascii	" total alias memory"
	.db	0
	.ascii	" total variable swap memory"
	.db	0
	.ascii	"COMMAND.COM: Wrong version of MSXDOS.SYS"
	.db	0
	.ascii	"Zero allocation information mode is active, no space information to report"
	.db	0
	.ascii	"Press any key... "
	.db	0
	.ascii	"Shell RAM is "
	.db	0
	.ascii	"Shell RAM state can not be changed from a nested shell"
	.db	0

/* Message #55: hint printed after 'File for HELP not found' when HELP */
/* was invoked with no subject and the index file is missing (copy.mac). */
	.ascii	"The help index is in the INDEX.HLP file,"
	.db	13, 10
	.ascii	"in the directory given by the HELP environment item"
	.db	0

/* Messages #56-#84: the strings of the msxdos 3 additions (VER, FORMAT, */
/* MEM, LOCK, DRIVERS, DRVINFO, DEVINFO, RALLOC and the drive mapping */
/* notes of DIR/VOL/FREE), moved here from cmd.mac and files.mac so that */
/* they exist in both languages. */
	.ascii	"COMMAND.COM version "	/* #56 (VER) */
	.db	0
	.ascii	"TYPE COMMAND.COM for more details"	/* #57 (VER) */
	.db	0
	.ascii	"Drive "	/* #58 (FORMAT refusals, DRVINFO) */
	.db	0
	.ascii	"is not mapped"	/* #59 (FORMAT refusals) */
	.db	0
	.ascii	"is the RAM disk"	/* #5A (FORMAT refusals) */
	.db	0
	.ascii	"is mapped to a disk image file"	/* #5B (FORMAT refusals) */
	.db	0
	.ascii	"WARNING: Drive "	/* #5C (FORMAT confirmation) */
	.db	0
	.ascii	" is NOT a floppy disk."	/* #5D */
	.db	13, 10
	.ascii	"Are you sure? (y/n) "
	.db	0

/* The MEM messages (#5E-#62). The 32 character wide layout: the slot in */
/* columns 1-4, the first number column ending at column 14 (nine */
/* characters wide after a slot, eight after the six character 'Total:' */
/* label) and two more nine character columns ending at columns 23 and */
/* 32. The Japanese header keeps the same column edges (kanji characters */
/* are two columns wide), and the Japanese totals label is six columns */
/* wide too. */
	.ascii	"Slot     Total Reserved     Free"	/* #5E (MEM) */
	.db	13, 10
	.ascii	"----     ----- --------     ----"
	.db	13, 10, 0
	.db	13, 10	/* #5F (MEM) */
	.ascii	"Total:"
	.db	0
	.ascii	"RAM disk size: "	/* #60 (MEM) */
	.db	0
	.ascii	"TPA end address: "	/* #61 (MEM) */
	.db	0
	.db	104, 13, 10	/* #62 (MEM) */
	.ascii	"TPA size: "
	.db	0

	.ascii	"No drives are locked"	/* #63 (LOCK) */
	.db	0
	.ascii	"is locked"	/* #64 (LOCK) */
	.db	0
	.ascii	"is not locked"	/* #65 (LOCK) */
	.db	0

	.ascii	"Legacy MSX-DOS driver"	/* #66 (DRIVERS, DRVINFO) */
	.db	0
	.ascii	" on slot "	/* #67 (DRIVERS, DRVINFO) */
	.db	0
	.ascii	"No drives assigned at boot time"	/* #68 (DRIVERS) */
	.db	0
	.ascii	"Drives assigned at boot time: "	/* #69 (DRIVERS) */
	.db	0
	.ascii	"from "	/* #6A (DRIVERS) */
	.db	0
	.ascii	" to "	/* #6B (DRIVERS) */
	.db	0
	.ascii	": is assigned to:"	/* #6C (DRVINFO) */
	.db	0
	.ascii	"RAM disk"	/* #6D (DRVINFO) */
	.db	0
	.ascii	"Ghost drive of "	/* #6E (DRVINFO, DIR/VOL/FREE) */
	.db	0
	.ascii	"File "	/* #6F (DRVINFO) */
	.db	0
	.ascii	" on drive "	/* #70 (DRVINFO) */
	.db	0
	.ascii	" (read only)"	/* #71 (DRVINFO, DIR/VOL/FREE) */
	.db	0
	.ascii	"Device "	/* #72 (DRVINFO) */
	.db	0
	.ascii	"Relative unit "	/* #73 (DRVINFO) */
	.db	0

	.ascii	"Device number "	/* #74 (DEVINFO) */
	.db	0
	.ascii	"  Device manufacturer: "	/* #75 (DEVINFO) */
	.db	0
	.ascii	"  Device name: "	/* #76 (DEVINFO) */
	.db	0
	.ascii	"  Medium name: "	/* #77 (DEVINFO) */
	.db	0
	.ascii	"  Device serial number: "	/* #78 (DEVINFO) */
	.db	0
	.ascii	"  Block device"	/* #79 (DEVINFO) */
	.db	0
	.ascii	"  CD-ROM"	/* #7A (DEVINFO) */
	.db	0
	.ascii	"  Unknown type"	/* #7B (DEVINFO) */
	.db	0
	.ascii	", offline"	/* #7C (DEVINFO) */
	.db	0
	.ascii	", removable"	/* #7D (DEVINFO) */
	.db	0
	.ascii	", fixed"	/* #7E (DEVINFO) */
	.db	0
	.ascii	", read-only"	/* #7F (DEVINFO) */
	.db	0
	.ascii	", floppy disk"	/* #80 (DEVINFO) */
	.db	0

	.ascii	" Drive mapped to the RAM disk"	/* #81 (DIR/VOL/FREE) */
	.db	0
	.ascii	" Drive mapped to file "	/* #82 (DIR/VOL/FREE) */
	.db	0
	.ascii	" on "	/* #83 (DIR/VOL/FREE) */
	.db	0

	.ascii	"No drives are in reduced allocation information mode"	/* #84 (RALLOC) */
	.db	0

	.db	0	/* #85 (DIR: after the K suffix of the totals; 'bytes' in Japanese) */

	.ascii	"Backslash instead of yen sign is "	/* #86 (YENSLASH) */
	.db	0

	.ascii	"Not in a batch file"	/* #87 (FDISK, MAPDRVL...) */
	.db	0
__endasm;
