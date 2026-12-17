#include "kernel.h"

__asm
	.globl	Q_SCR_SZ, Q_KCONIN, Q_CHR_IN, Q_KCONST, Q_CHR_ST, Q_KCONOUT
	.globl	Q_CHR_OUT, Q_KLST, Q_LST_OUT, Q_KLSTST, Q_LST_ST, Q_KREADER
	.globl	Q_AUX_IN, Q_KPUNCH, Q_AUX_OUT, Q_STOP_TST
	.text
MSX_CHSNS = 0x9C
MSX_CHGET = 0x9F
MSX_CHPUT = 0xA2
MSX_LPTOUT = 0xA5
MSX_LPTSTT = 0xA8
MSX_KILBUF = 0x156

MSX_LINLEN = 0xF3B0
MSX_CRTCNT = 0xF3B1
MSX_CNSDFG = 0xF3DE

Q_SCR_SZ:

/* This routine just returns the number of rows and columns of the screen */
/* in register DE. */

/* assume MSX_LINLEN+1 = MSX_CRTCNT */
	ld	de,(MSX_LINLEN)	/* E := number of columns */
	ld	a,d
	ld	hl,MSX_CNSDFG
	add	a,(hl)
	ld	d,a	/* D := number of rows */
	ret

Q_KCONIN:
Q_CHR_IN:

/* This is the BIOS keyboard input routine.  It simply calls  the  MSX  BIOS */
/* ROM  to  get a character, but first calls the screen buffer flush hook (the */
/* screen buffer itself was never implemented, see CHR_OUT). */

	call	H_CHIN	/* Call a hook in page-3 */
	call	H_CHFL	/* Screen buffer flush hook */
	push	ix
	ld	ix,MSX_CHGET
	call	L_GO_BIOS
	call	Q_STOP_TST
	pop	ix
	ret

Q_KCONST:
Q_CHR_ST:

/* This is the BIOS console status routine.  It is complicated by  the  fact */
/* that  it contains timeout code to avoid doing too many calls to the MSX BIOS */
/* status routine.  If a console status call returns "no character ready"  then */
/* a  counter  is  started which is decremented on every subsequent status call */
/* and until it expires, "no character ready" will  be  returned  automatically */
/* without  calling  the  MSX  BIOS  ROM.   The  counter is reset to 1 on every */
/* interrupt (50Hz or 60Hz) to ensure that a real console status check is  done */
/* at least this often. */

	call	H_CHST	/* Call a hook in page-3 */

	ld	hl,ST_COUNT	/* Decrement timeout and if */
	dec	(hl)	/* not expired then jump to */
	jr	nz,no_char_ready	/* return char not ready. */
	inc	(hl)	/* Set timeout back to 1 in */
/* anticipation. */

	push	ix
	ld	ix,MSX_CHSNS	/* Actually do the console */
	call	L_GO_BIOS	/* status call and also test */
	call	Q_STOP_TST	/* for stop key.  If a */
	pop	ix	/* character is ready then */
	ld	a,0xFF	/* return A=FFh and NZ, with */
	ret	nz	/* ST_COUNT left as 1. */

	ld	a,CONSOLE_STATUS_CHECK_TIMEOUT	/* No character ready so start */
	ld	(ST_COUNT),a	/* timeout counter going again. */
no_char_ready:
	xor	a	/* No character ready so return */
	ret	/* A=0 and Z-flag set. */

Q_KCONOUT:
	ld	a,c
Q_CHR_OUT:

/* This is the BIOS screen output routine.  MSX-DOS 2 had code to buffer the */
/* screen output here, but the buffering was never enabled: the character goes */
/* straight to the BIOS.  The never used buffer flushing code (CH_FLUSH and */
/* FLUSH_BUF) has been removed; the H_CHFL hook is still called in the places */
/* where the buffer used to be flushed. */

	call	H_CHOUT	/* Call a hook in page-3 */
	push	ix
	ld	ix,MSX_CHPUT
	call	L_GO_BIOS
	pop	ix
	ret

Q_KLST:
Q_LST_OUT:

	call	H_LSTOUT	/* Call a hook in page-3 */
	call	H_CHFL	/* Screen buffer flush hook */
	push	ix
	ld	ix,MSX_LPTOUT
	call	L_GO_BIOS
	pop	ix
	ret

Q_KLSTST:
Q_LST_ST:

	call	H_LSTST	/* Call a hook in page-3 */
	push	ix
	ld	ix,MSX_LPTSTT
	call	L_GO_BIOS
	pop	ix
	ret

Q_KREADER:
Q_AUX_IN:

	call	H_CHFL	/* Screen buffer flush hook */
	ld	hl,D_AUXIN
	call	Q_GO_EXIT	/* Call page-3 routine */
	ret

Q_KPUNCH:
	ld	a,c
Q_AUX_OUT:

	call	H_CHFL	/* Screen buffer flush hook */
	ld	hl,D_AUXOUT
	call	Q_GO_EXIT	/* Call page-3 routine */
	ret

Q_STOP_TST:

/* This routine checks whether the Ctrl-STOP key has been pressed and if  so */
/* does  an  "ABORT" with a ".STOP" error.  It is called at various appropriate */
/* times during the operation of the system such as whenever a disk  driver  is */
/* called  or  a  console  status  check  is done.  The check is simply done by */
/* looking at the "INTFLG" variable which the interrupt routine will  have  set */
/* to 03h if ctrl-STOP was detected. */

	push	af
	ld	a,(INTFLG)
	sub	CTRL_C
	jr	z,got_ctrl_stop
	pop	af
	ret

got_ctrl_stop:
	ld	(INTFLG),a	/* Clear the ctrl-STOP flag */
	ld	ix,MSX_KILBUF	/* Make sure that the Ctrl-C */
	call	L_GO_BIOS	/* is eaten up. */
	ld	a,E_STOP	/* Abort the program with a */
	ld	b,0	/* ".STOP" error and zero */
	call	Q_GO_ABORT	/* secondary error. */
	jr	.

L_GO_BIOS:
	ex	af,af
	exx
	push	af
	push	bc
	push	de
	push	hl
	push	iy
	exx
	ex	af,af
	call	MM_BIOS_CALL
	ex	af,af
	exx
	pop	iy
	pop	hl
	pop	de
	pop	bc
	pop	af
	exx
	ex	af,af
	ret
__endasm;
