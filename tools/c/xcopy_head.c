/* The first bytes of XCOPY.COM: the jump to the start-up and the help
 * text, which TYPE shows (it ends at the 1Ah). Linked first. */
__asm
	.text
	jp	__start
	.db	13
	.ascii	"XCOPY v1.1 - Copy files and directory trees"
	.db	13,10,13,10
	.ascii	"Copies the files matching src (a file, a directory or a pattern)"
	.db	13,10
	.ascii	"to tgt (by default the current directory)."
	.db	13,10,13,10
	.ascii	"Usage: XCOPY src [tgt] [/S][/E][/P][/W][/V][/H][/T][/A][/M][/Dx]"
	.db	13,10,13,10
	.ascii	"  /S: copy subdirectories too   /E: keep created empty subdirectories"
	.db	13,10
	.ascii	"  /P: confirm each file         /W: wait for a key before starting"
	.db	13,10
	.ascii	"  /V: verify the writes         /H: copy hidden files too"
	.db	13,10
	.ascii	"  /T: give the copies the current date and time"
	.db	13,10
	.ascii	"  /A: only copy files with the archive attribute set"
	.db	13,10
	.ascii	"  /M: as /A, clearing the attribute on the copied source files"
	.db	13,10
	.ascii	"  /Dx: what to do with files already existing in the destination:"
	.db	13,10
	.ascii	"       /DW overwrite (default)  /DK skip         /DN keep the newer"
	.db	13,10
	.ascii	"       /DO keep the older       /DS keep smaller /DB keep bigger"
	.db	13,10
	.ascii	"       /DD overwrite if the sizes differ         /DP ask per file"
	.db	13,10
	.ascii	"  System files are never copied."
	.db	13,10,13,10
	.ascii	"Works on MSX-DOS 2 and MSXDOS."
	.db	13,10
	.db	0x1A
__endasm;
