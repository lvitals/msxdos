/* A program for the test shell-reboot: it goes to BASIC by itself, which
 * runs CALL SYSTEM, so that COMMAND.COM starts again and the one that ran
 * the program never gets it back. */
int
main(char **argv, int argc)
{
	__asm
	ld	hl,CMDLINE
	ld	de,0x80
	ld	bc,CMDEND-CMDLINE
	ldir
	ld	sp,0xF51F
	call	0xF368
	jp	0x4022
CMDLINE:
	.db	7
	.ascii	"_SYSTEM"
	.db	0
CMDEND:
	__endasm;
	return 0;
}
