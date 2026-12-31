/* A program for the test dos1-undelfcb: deletes every file of B: with an FCB,
 * as the programs of MSX-DOS 1 do.  UNDEL must find them. */
static unsigned char fcb[37];
static unsigned char r;

__asm
	.text
	.globl	del
del:
	push	ix
	push	iy
	ld	de,fcb
	ld	c,0x13
	call	5
	ld	(r),a
	pop	iy
	pop	ix
	ret
__endasm;
void del(void);

int
main(void)
{
	unsigned char k;

	fcb[0] = 2;
	for(k = 1; k < 12; k++)
		fcb[k] = '?';
	del();
	return r;
}
