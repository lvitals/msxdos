/* The first bytes of DISKCOPY.COM: the jump to the start-up and the help
 * text, which TYPE shows (it ends at the 1Ah). Linked first. */
__asm
	.text
	jp	__start
	.db	13
	.ascii	"DISKCOPY v1.2 - Copy full disks sector by sector"
	.db	13,10,13,10
	.ascii	"Copies all the sectors of a disk to another disk of the same type,"
	.db	13,10
	.ascii	"overwriting the previous contents of the target disk."
	.db	13,10,13,10
	.ascii	"Usage: DISKCOPY src: [tgt:] [/X] [/S]"
	.db	13,10,13,10
	.ascii	"  When the target drive is omitted, the current drive is used."
	.db	13,10
	.ascii	"  Source and target may be the same drive: the copy is then done in"
	.db	13,10
	.ascii	"  passes, prompting to swap the disks."
	.db	13,10,13,10
	.ascii	"  /X: no key waits and no \"copy more disks\" loop (the disk swap"
	.db	13,10
	.ascii	"      prompts of a same-drive copy are always given)"
	.db	13,10
	.ascii	"  /S: copy the boot sector from the source disk too (by default the"
	.db	13,10
	.ascii	"      target disk keeps its own boot sector)"
	.db	13,10,13,10
	.ascii	"Works on drives handled by MSX-DOS drivers and, under MSXDOS 3 or"
	.db	13,10
	.ascii	"later, on floppy disk drives and on drives with a mounted disk image"
	.db	13,10
	.ascii	"file (e.g. to write an image to a floppy disk, or the other way round)."
	.db	13,10
	.db	0x1A
__endasm;
