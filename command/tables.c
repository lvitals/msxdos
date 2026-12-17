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

/* The dispatch tables: TABORDER values, the internal command table, */
/* the internal variable (%_VAR%) table and the variable function */
/* (%@FUN[...]%) table. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

/* All four tables share one format and lookup scheme: each entry */
/* starts with a length byte followed by the name text, and the entries are */
/* stored in ascending order of name length. The searchers all use COMPARE */
/* (cli.mac), which matches case-insensitively and stops the scan at the */
/* first entry whose length byte is bigger than that of the name looked up. */

/* The TABORDER value table, tried against the value of the TABORDER */
/* environment item by the TAB filename completion (TAB30 in editor.mac). */
/* Each entry is a length byte, the item text and one flag byte, the */
/* FDFLAGS value to use: b0 => complete files, b1 => complete directories, */
/* b2 => switch to the other kind when the first one has no more matches. */
/* The table ends with an explicit zero length byte, which the */
/* scan takes as 'no match' (without it, an unmatched TABORDER value long */
/* enough would run the scan into CMDTAB). When no entry matches (or */
/* TABORDER is not set) the default is %00000011. */
ORDTAB:
	.db	3
	.ascii	"DIR"
	.db	2	/* Directories only. */

	.db	4
	.ascii	"BOTH"
	.db	3	/* Files and directories mixed. */

	.db	4
	.ascii	"FILE"
	.db	1	/* Files only. */

	.db	8
	.ascii	"DIR,FILE"
	.db	6	/* Directories first, then files. */

	.db	8
	.ascii	"FILE,DIR"
	.db	5	/* Files first, then directories. */

	.db	0	/* End of the table. */

/* The CALL statements of the kernel that are commands of the shell too, */
/* as <name> [<arguments>] (cli.c, KCALLQ; cmd.c, KCALL), in the format */
/* of CMDTAB (the address unused). The others are commands of the shell */
/* already (FORMAT, MAPDRV, DRIVERS, DRVINFO, RAMDISK, CHDIR, MKDIR, */
/* RMDIR), or only work in BASIC (SYSTEM, which would only start the */
/* shell again, CHDRV, whose drive DOS does not keep, and USR, for the */
/* code of BASIC programs). */
KCALLTAB:
	.db	5
	.ascii	"FDISK"
	.dw	0
	.db	6
	.ascii	"CURDRV"
	.dw	0
	.db	6
	.ascii	"MSXDOS"
	.dw	0
	.db	7
	.ascii	"EMUKILL"
	.dw	0
	.db	7
	.ascii	"IDRIVER"
	.dw	0
	.db	7
	.ascii	"LOCKDRV"
	.dw	0
	.db	7
	.ascii	"MAPDRVL"
	.dw	0
	.db	7
	.ascii	"UDRIVER"
	.dw	0
	.db	8
	.ascii	"BOOTKEYS"
	.dw	0
	.db	9
	.ascii	"SETSCREEN"
	.dw	0
	.db	0

/* The internal command table, scanned by the command dispatcher */
/* (DC10 in cli.mac) against the first word of the command line. */
/* Each entry is a length byte, the command name and a DEFW with the */
/* handler address. The zero length byte at CMDTEND terminates the table. */
CMDTAB:
	.db	2
	.ascii	"IF"
	.dw	IY_IF

	.db	2
	.ascii	"CD"
	.dw	IY_CHDIR

	.db	2
	.ascii	"RD"
	.dw	IY_RMDIR

	.db	2
	.ascii	"MD"
	.dw	IY_MKDIR

	.db	3
	.ascii	"CDD"
	.dw	IY_CDD

	.db	3
	.ascii	"CLS"
	.dw	IY_CLS

	.db	3
	.ascii	"CPU"
	.dw	IY_CPU

	.db	3
	.ascii	"DEL"
	.dw	IY_ERASE

	.db	3
	.ascii	"DIR"
	.dw	IY_DIR

	.db	3
	.ascii	"END"
	.dw	IY_END

	.db	3
	.ascii	"ERA"
	.dw	IY_ERASE

	.db	3
	.ascii	"IFF"
	.dw	IY_IFF

	.db	3
	.ascii	"MEM"
	.dw	IY_MEM

	.db	3
	.ascii	"REM"
	.dw	IY_REM

	.db	3
	.ascii	"REN"
	.dw	IY_RENAME

	.db	3
	.ascii	"SET"
	.dw	IY_SET

	.db	3
	.ascii	"VER"
	.dw	IY_VER

	.db	3
	.ascii	"VOL"
	.dw	IY_VOL

	.db	4
	.ascii	"BEEP"
	.dw	IY_BEEP

	.db	4
	.ascii	"BOOT"
	.dw	IY_BOOT

	.db	4
	.ascii	"COPY"
	.dw	IY_COPY

	.db	4
	.ascii	"DATE"
	.dw	IY_DATE

	.db	4
	.ascii	"DIRB"
	.dw	IY_DIRB

	.db	4
	.ascii	"ECHO"
	.dw	IY_ECHO

	.db	4
	.ascii	"ELSE"
	.dw	IY_ELSE

	.db	4
	.ascii	"EXIT"
	.dw	IY_EXIT

	.db	4
	.ascii	"FREE"
	.dw	IY_FREE

	.db	4
	.ascii	"GOTO"
	.dw	IY_GOTO

	.db	4
	.ascii	"HELP"
	.dw	IY_HELP

	.db	4
	.ascii	"LOCK"
	.dw	IY_LOCK

	.db	4
	.ascii	"MODE"
	.dw	IY_MODE

	.db	4
	.ascii	"MOVE"
	.dw	IY_MOVE

	.db	4
	.ascii	"PATH"
	.dw	IY_PATH

	.db	4
	.ascii	"POPD"
	.dw	IY_POPD

	.db	4
	.ascii	"THEN"
	.dw	IY_THEN

	.db	4
	.ascii	"TIME"
	.dw	IY_TIME

	.db	4
	.ascii	"TYPE"
	.dw	IY_TYPE

	.db	5
	.ascii	"ALIAS"
	.dw	IY_ALIAS

	.db	5
	.ascii	"ATDIR"
	.dw	IY_ATDIR

	.db	5
	.ascii	"BASIC"
	.dw	IY_BASIC

	.db	5
	.ascii	"CHDIR"
	.dw	IY_CHDIR

	.db	5
	.ascii	"COLOR"
	.dw	IY_COLOR

	.db	5
	.ascii	"ECHOS"
	.dw	IY_ECHOS

	.db	5
	.ascii	"ERASE"
	.dw	IY_ERASE

	.db	5
	.ascii	"GOSUB"
	.dw	IY_GOSUB

	.db	5
	.ascii	"HERTZ"
	.dw	IY_HERTZ

	.db	5
	.ascii	"INKEY"
	.dw	IY_INKEY

	.db	5
	.ascii	"INPUT"
	.dw	IY_INPUT

	.db	5
	.ascii	"MKDIR"
	.dw	IY_MKDIR

	.db	5
	.ascii	"MVDIR"
	.dw	IY_MVDIR

	.db	5
	.ascii	"PAUSE"
	.dw	IY_PAUSE

	.db	5
	.ascii	"PUSHD"
	.dw	IY_PUSHD

	.db	5
	.ascii	"RESET"
	.dw	IY_RESET

	.db	5
	.ascii	"RMDIR"
	.dw	IY_RMDIR

	.db	5
	.ascii	"RNDIR"
	.dw	IY_RNDIR

	.db	5
	.ascii	"SHIFT"
	.dw	IY_SHIFT

	.db	6
	.ascii	"ASSIGN"
	.dw	IY_ASSIGN

	.db	6
	.ascii	"ATTRIB"
	.dw	IY_ATTRIB

	.db	6
	.ascii	"CDPATH"
	.dw	IY_CDPATH

	.db	6
	.ascii	"CONCAT"
	.dw	IY_CONCAT

	.db	6
	.ascii	"DSKCHK"
	.dw	IY_DSKCHK

	.db	6
	.ascii	"ENDIFF"
	.dw	IY_ENDIFF

	.db	6
	.ascii	"FORMAT"
	.dw	IY_FORMAT

	.db	6
	.ascii	"MAPDRV"
	.dw	IY_MAPDRV

	.db	6
	.ascii	"MEMORY"
	.dw	IY_MEMORY

	.db	6
	.ascii	"RALLOC"
	.dw	IY_RALLOC

	.db	6
	.ascii	"RENAME"
	.dw	IY_RENAME

	.db	6
	.ascii	"RETURN"
	.dw	IY_RETURN

	.db	6
	.ascii	"VERIFY"
	.dw	IY_VERIFY

	.db	7
	.ascii	"BUFFERS"
	.dw	IY_BUFFERS

	.db	7
	.ascii	"DEVINFO"
	.dw	IY_DEVINFO

	.db	7
	.ascii	"DRIVERS"
	.dw	IY_DRIVERS

	.db	7
	.ascii	"DRVINFO"
	.dw	IY_DRVINFO

	.db	7
	.ascii	"HISTORY"
	.dw	IY_HISTORY

	.db	7
	.ascii	"RAMDISK"
	.dw	IY_RAMDISK

	.db	7
	.ascii	"Z80MODE"
	.dw	IY_Z80MODE

	.db	8
	.ascii	"SHELLRAM"
	.dw	IY_SHELLRAM

	.db	8
	.ascii	"YENSLASH"
	.dw	IY_YENSLASH

/* The terminating zero also doubles as the shared empty string: the */
/* %var% expander and the variable functions return DE -> CMDTEND for a null */
/* value (RPC90 in cli.mac, FND90 in intvar.mac). */
CMDTEND:
	.db	0	/* End of table. */

/* The internal variable table, scanned by the %var% expander (RPC80 */
/* in cli.mac) when a variable name starts with "_"; the names are stored */
/* without the underscore, which the expander skips before searching. */
/* Each entry is a length byte, the name and a DEFW with the handler */
/* address (see intvar.mac; the handler is called with no arguments and */
/* returns DE -> ASCIIZ value). Terminated by a zero length byte. */
IVTAB:
	.db	2
	.ascii	"BG"
	.dw	IV_BG

	.db	2
	.ascii	"FG"
	.dw	IV_FG

	.db	3
	.ascii	"CPU"
	.dw	IV_CPU

	.db	3
	.ascii	"CWD"
	.dw	IV_CWD

	.db	3
	.ascii	"CWP"
	.dw	IV_CWP

	.db	3
	.ascii	"DOW"
	.dw	IV_DOW

	.db	3
	.ascii	"ROW"
	.dw	IV_ROW

	.db	4
	.ascii	"BOOT"
	.dw	IV_BOOT

	.db	4
	.ascii	"CWDS"
	.dw	IV_CWDS

	.db	4
	.ascii	"CWPS"
	.dw	IV_CWPS

	.db	4
	.ascii	"DATE"
	.dw	IV_DATE

	.db	4
	.ascii	"DISK"
	.dw	IV_DISK

	.db	4
	.ascii	"ROWS"
	.dw	IV_ROWS

	.db	4
	.ascii	"TIME"
	.dw	IV_TIME

	.db	5
	.ascii	"DATEF"
	.dw	IV_DATEF

	.db	5
	.ascii	"ERROR"
	.dw	IV_ERROR

	.db	5
	.ascii	"FNEXT"
	.dw	IV_FNEXT

	.db	5
	.ascii	"SHELL"
	.dw	IV_SHELL

	.db	6
	.ascii	"COLUMN"
	.dw	IV_COLUMN

	.db	6
	.ascii	"DOSVER"
	.dw	IV_DOSVER

	.db	6
	.ascii	"MSXVER"
	.dw	IV_MSXVER

	.db	7
	.ascii	"COLUMNS"
	.dw	IV_COLUMNS

	.db	8
	.ascii	"DRIVEMAP"
	.dw	IV_DRIVEMAP

	.db	9
	.ascii	"DIRBUFFER"
	.dw	IV_DIRBUFFER

	.db	9
	.ascii	"FILECOUNT"
	.dw	IV_FILECOUNT

	.db	0	/* End of table. */

/* The variable function table, scanned by the %var% expander (RPC170 */
/* in cli.mac) when a variable name starts with "@"; the name is matched up */
/* to the opening "[". */
/* Each entry is a length byte, the name and a DEFW with the handler */
/* address (see intvar.mac; the handler is called with HL -> the ASCIIZ */
/* argument text from between the brackets, with nested constructs already */
/* expanded, and returns DE -> ASCIIZ result). Terminated by a zero length */
/* byte. */
FNTAB:
	.db	3
	.ascii	"EXT"
	.dw	FN_EXT

	.db	3
	.ascii	"HEX"
	.dw	FN_HEX

	.db	3
	.ascii	"LEN"
	.dw	FN_LEN

	.db	3
	.ascii	"MID"
	.dw	FN_MID

	.db	4
	.ascii	"CHAR"
	.dw	FN_CHAR

	.db	4
	.ascii	"FILE"
	.dw	FN_FILE

	.db	4
	.ascii	"FULL"
	.dw	FN_FULL

	.db	4
	.ascii	"LEFT"
	.dw	FN_LEFT

	.db	4
	.ascii	"NAME"
	.dw	FN_NAME

	.db	4
	.ascii	"PATH"
	.dw	FN_PATH

	.db	5
	.ascii	"ALIAS"
	.dw	FN_ALIAS

	.db	5
	.ascii	"ASCII"
	.dw	FN_ASCII

	.db	5
	.ascii	"DRIVE"
	.dw	FN_DRIVE

	.db	5
	.ascii	"INSTR"
	.dw	FN_INSTR

	.db	5
	.ascii	"LABEL"
	.dw	FN_LABEL

	.db	5
	.ascii	"LOWER"
	.dw	FN_LOWER

	.db	5
	.ascii	"PARSE"
	.dw	FN_PARSE

	.db	5
	.ascii	"READY"
	.dw	FN_READY

	.db	5
	.ascii	"RIGHT"
	.dw	FN_RIGHT

	.db	5
	.ascii	"UPPER"
	.dw	FN_UPPER

	.db	6
	.ascii	"ATTRIB"
	.dw	FN_ATTRIB

	.db	6
	.ascii	"FFIRST"
	.dw	FN_FFIRST

	.db	6
	.ascii	"STRING"
	.dw	FN_STRING

	.db	7
	.ascii	"NEWFILE"
	.dw	FN_NEWFILE

	.db	8
	.ascii	"DISKFREE"
	.dw	FN_DISKFREE

	.db	8
	.ascii	"DISKUSED"
	.dw	FN_DISKUSED

	.db	8
	.ascii	"FILEATTR"
	.dw	FN_FILEATTR

	.db	8
	.ascii	"FILEDATE"
	.dw	FN_FILEDATE

	.db	8
	.ascii	"FILESIZE"
	.dw	FN_FILESIZE

	.db	8
	.ascii	"FILETIME"
	.dw	FN_FILETIME

	.db	9
	.ascii	"DISKTOTAL"
	.dw	FN_DISKTOTAL

	.db	9
	.ascii	"FILETOTAL"
	.dw	FN_FILETOTAL

	.db	0	/* End of table. */
__endasm;
