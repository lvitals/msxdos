/* The first bytes of XDIR.COM: the jump to the start-up and the help
 * text, which TYPE shows (it ends at the 1Ah). Linked first. */
__asm
	.text
	jp	__start
	.db	13
	.ascii	"XDIR v1.2 - List a directory and all its subdirectories"
	.db	13,10,13,10
	.ascii	"Lists the files matching the filespec (all of them by default) in the"
	.db	13,10
	.ascii	"given directory and, recursively, in all its subdirectories, with"
	.db	13,10
	.ascii	"their attributes and sizes, followed by the totals and the free space"
	.db	13,10
	.ascii	"on the drive. Sizes of 10K and over are shown in K (the DIRK"
	.db	13,10
	.ascii	"environment item changes that, as for the DIR command; see HELP DIR)."
	.db	13,10,13,10
	.ascii	"Usage: XDIR [filespec] [/H] [/B]"
	.db	13,10,13,10
	.ascii	"  filespec: a drive, a directory, a file name or a pattern; by default"
	.db	13,10
	.ascii	"            the whole current directory is listed."
	.db	13,10
	.ascii	"  /H: also list hidden files and directories"
	.db	13,10
	.ascii	"  /B: always show the sizes in bytes"
	.db	13,10,13,10
	.ascii	"Works on MSX-DOS 2 and MSXDOS."
	.db	13,10
	.db	0x1A
__endasm;
