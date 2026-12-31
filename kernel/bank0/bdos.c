#include "kernel.h"

__asm
	.globl	DB_INIT, KABJ_HOOKS_TEMPLATE, KABJ_HOOKS_TEMPLATE_END, KABR, KDERR, TIME_IRQ
	.globl	BDOS_GO, DOS1_GO
	.text
/* do_strout - emit an inline STROUT implementation (ESC-Y bug corrected). */

/* The macro body is defined here, not in macros.inc, because it references */
/* _CONOUT and the caller must therefore have it defined (either via an */
/* `kernel/sdk.h' or via an `extrn _CONOUT' */
/* declaration). Files that just include macros.inc don't pull this in unless */
/* they actually need it. */

/* Arguments: */
/* OUTDIR  - routine used to print a character. */
/* RETDIR  - routine jumped to at end. If 0, a RET is generated instead. */
/* LOADCE  - if non-blank, E and C registers are loaded prior to calling */
/* OUTDIR (E = char, C = _CONOUT). */

DB_INIT:

/* This routine is called by the "INIT" module after calling  "DOSINIT"  and */
/* also  when  it  is about to re-enter the disk BASIC environment.  It must be */
/* entered with the RAM slot in page-2 and page-3, the BIOS ROM in  page-0  and */
/* this ROM in page-1.  The RAM paging can be in any state and will be set back */
/* to the basic 64k by this routine. */

/* The job of this routine is to set up the callability of the 0F37Dh "BDOS" */
/* entry point for the disk BASIC environment.  It allocates any buffers needed */
/* for this environment including  the  "$DIRBUF"  sector  buffer  and  buffers */
/* needed  by  the  BDOS  entry code.  Also it restores the jump instruction to */
/* 0F37Dh and sets up the KBDOS "disk error" and "abort" vectors. */

	ld	a,(P0_64K)	/* Restore the basic 64k RAM */
	call	PUT_P0	/* segments to pages 0, 1 */
	ld	a,(MASTER_SLOT)	/* and 2.  Page 3 must be */
	bit	6,a	/* correct already.  A kernel loaded */
	jr	nz,db_init_ram	/* into RAM keeps its bank in page 1: */
	ld	a,(P1_64K)	/* the inter-slot calls of BASIC to */
	call	PUT_P1	/* its slot find it there. */
db_init_p2:
	ld	a,(P2_64K)
	call	PUT_P2
	ret

/* BASIC finds the CALL statements and devices of a kernel in RAM in page 1
 * of its slot, as it would those of a cartridge from its header; the system
 * file clears that entry of SLTATR when it starts, and hid those of the
 * kernel that booted the machine and its disk ROMs when it published this
 * one. */
db_init_ram:
	ld	b,a
	and	3
	rlca	/* SLTATR+16*primary+4*secondary+page */
	rlca
	rlca
	rlca
	ld	c,a
	ld	a,b
	and	0x0C
	or	c
	inc	a
	ld	c,a
	ld	b,0
	ld	hl,SLTATR
	add	hl,bc
	ld	a,(hl)
	or	0x60	/* Statements and devices. */
	ld	(hl),a
	ld	ix,B1V_SETHOOKS	/* And the Disk BASIC hooks are this */
	ld	a,1	/* kernel's, which only the start from */
	call	CALBNK	/* ROM sets: the boot left those of its */
	jr	db_init_p2	/* own disk ROM there. */

/* Template for the KABJ/KDERJ hooks that get copied to page 3 RAM */
/* (KABJ_CODE and KDERJ_CODE) during initialization. These hooks switch */
/* to bank 0 via CHGBNK_KEEP_AF (in doshead, mirrored across all kernel */
/* banks) before jumping to KABR/KDERR, so they work regardless of which */
/* bank is currently paged in. */

/* A must be preserved across the bank switch: KABR's caller (the disk */
/* error abort path) passes the .ABORT marker in A, and DBABORT_ROUTINE */
/* needs to see it to distinguish a disk-error abort from a Ctrl-STOP. */
/* The original "xor a / call CHGBNK" sequence set A to 0, which made */
/* CPABORT_ROUTINE skip the "fetch original error from B" branch and the */
/* whole disk-error abort path silently fell through to READYR. */

KABJ_HOOKS_TEMPLATE:
	call	CHGBNK_KEEP_AF
	jp	KABR
	call	CHGBNK_KEEP_AF
	jp	KDERR
KABJ_HOOKS_TEMPLATE_END:
/* (the two lines refuse to assemble unless the template is
 * KABJ_HOOKS_SIZE bytes, the size another module copies) */
	.ds	KABJ_HOOKS_SIZE-(.-KABJ_HOOKS_TEMPLATE)
	.ds	(.-KABJ_HOOKS_TEMPLATE)-KABJ_HOOKS_SIZE

KAB_ROUTINE:
KABR:

/* This  is the KBDOS abort routine which is set up whenever the 0F37Dh BDOS */
/* entry is active.  It is set up by  the  "KB_INIT"  routine  above  and  will */
/* normally  remain  active  until  "MSXDOS2.SYS"  defines its own routine.  It */
/* restores the slot switching and RAM paging to the state which it was  in  on */
/* the  first  BDOS  call,  switches  back to the user's stack and jumps to the */
/* user's defined "BREAKVECT" routine. */

/* The hook at KAB_VECT is set to an intermediate hook in page 3 RAM (KABJ_CODE) */
/* that switches to bank 0 via CHGBNK before jumping here. */
/* See KABJ_HOOKS_TEMPLATE above. */

	exx	/* Save error code in B' */
	ld	b,a	/* just for fun to BUFOUT. */
	exx

	ld	sp,(SP_BDOS)	/* Switch back to user's stack */
	ld	hl,(BREAKVECT)	/* Get the user's break vector */
	jp	JUMP_VECT	/* Go to user's break routine */

KDSK_ROUTINE:
KDERR:

/* This is the KBDOS disk error routine which is set up whenever the  0F37Dh */
/* BDOS  entry is active.  It is set up by the "KB_INIT" routine above and will */
/* normally remain active until  "MSXDOS.SYS"  defines  its  own  routine.   It */
/* restores  the  slot  switching and RAM paging to the state which it was when */
/* "BDOS_GO" was called and then calls the user's "DISKVECT" routine.  If  this */
/* routine  returns then the KBDOS paging is re-enabled and control returned to */
/* the KBDOS. */

/* The hook at KDSK_VECT is set to an intermediate hook in page 3 RAM (KDERJ_CODE) */
/* that switches to bank 0 via CHGBNK before jumping here. */
/* See KABJ_HOOKS_TEMPLATE above. */

/* Entry:    A' = Old error code (passed to DISKVECT in C) */
/* A  = New error code (passed to DISKVECT in A') */
/* B  = Drive number (decremented & passed to DISKVECT in A) */
/* C  = New Flags (passed to DISKVECT in B) */
/* DE  = Sector number (passed to DISKVECT in DE) */
/* (ERR_EX_SECTOR) = Sector number bit16-22 (passed to DISKVECT in L) :FAT16 */

	ex	af,af
	ld	l,c
	ld	c,a	/* C := MSX-DOS 1.0 error code */
	ld	a,b
	dec	a	/* A := drive number (0=>A: etc) */
	ld	b,l	/* B := flags */
	ld	hl,(DISKVECT)
	call	CALL_VECT	/* Go call the user's routine */

	ld	a,3	/* Translate the action code */
	sub	c	/* for the KBDOS values. */
	ei
	ret

/* ---------------------------------------- */

CALL_VECT:
	push	hl
	ld	hl,D_DOSON	/* Insure $DOSON is called before */
	ex	(sp),hl	/* returning to us. */
JUMP_VECT:
	push	hl	/* Call JP_VECT after $DOSOFF. */
	ld	hl,JP_VECT
	ex	(sp),hl
	jp	D_DOSOFF

TIME_IRQ:

/* This routine is called by an inter-slot call  on  every  timer  interrupt */
/* (50Hz  or  60Hz).   It  counts interrupts using the variable "TIM_COUNT" and */
/* every "nth" interrupt (as controlled by "TIM_RATE")  it  calls  the  routine */
/* KTIMI  in  the kernel code segment (which is at a fixed address specified in */
/* module "DATA").  Calling this routine involves paging and slot switching to */
/* ensure  that the kernal code and data segments are both available, and also */
/* stack switching to make sure that the stack is in page-3.  The routine  can */
/* corrupt  all  registers because these have already been saved. This routine */
/* also cycles the 23-bit random number generator by one bit. */

	di	/* Just in case */

/* After H.TIMI the BIOS enables interrupts and then scans the keyboard.  An */
/* interrupt held back by a disk transfer may start so late that the next one */
/* cuts that scan; if it scans too, it changes the row selected in the PPI, */
/* the first one takes a pressed key as released, and the key is entered */
/* twice.  So an interrupt inside another (IRQ_STATE is 2 already) puts the */
/* scan of the BIOS off to the next one. */

	ld	hl,IRQ_STATE
	ld	a,(hl)
	or	a	/* Not through _IRQ: the BIOS was in */
	jr	z,not_nested	/* page 0, nothing is known. */
	ld	(hl),2
	dec	a
	jr	z,not_nested
	ld	a,2	/* The BIOS decrements it and scans at 0. */
	ld	(SCNCNT),a
not_nested:
	ld	a,1	/* Set BIOS console status */
	ld	(ST_COUNT),a	/* timeout counter to force */
/* a real status check. */

	ld	hl,TIM_COUNT
	inc	(hl)	/* Bump the interrupt counter */
	ld	a,(TIM_RATE)	/* If not reached limit then */
	cp	(hl)	/* don't call kernel routine. */
	jr	nz,skip_kirq	/* If reached limit then reset */
	ld	(hl),0	/* it to zero. */

	ld	a,(TIM_TICK)	/* If deferred UD timeout ticks */
	cp	UD_MEDIA_CHECK_TIMEOUT	/* is less than UD_MEDIA_CHECK_TIMEOUT */
	adc	a,0	/* then increment it, else */
	ld	(TIM_TICK),a	/* leave it unaltered. */

skip_kirq:
	ld	hl,(RANDOM)	/* Get current random number */
	ld	a,(RANDOM+2)	/* seed. */
	ld	c,a	/* Save MSB */
	rrca
	rrca
	rrca	/* Get bit-17 into bit-22 */
	xor	c	/* XOR bit-17 with bit-22 */
	rla
	rla	/* Get result into carry */
	adc	hl,hl	/* Shift result into bit-0 */
	ld	a,c
	adc	a,a	/* Shift top 7 bits */
	ld	(RANDOM+2),a
	ld	(RANDOM),hl	/* Store new 23-bit seed. */

	ret

BDOS_GO:

/* This is the BDOS entry routine which is called via an inter-slot call from */
/* address 0F37Dh.  Its job is to manage the stack switching and also to record */
/* the current slot and page selections.  If the stack is already in  the  BDOS */
/* stack  when it is called then no stack switch is done and it is assumed that */
/* the slot and page selection variables are already set up.  This ensures  the */
/* re-entrancy  required  for  disk  error  routines  to  be  able  to call the */
/* character I/O funtions. */

	ld	ix,(IX_BDOS)	/* Get parameter for IX back. */
DOS1_GO:
	ex	af,af	/* Save parameters to BDOS */
	exx	/* function. */

/* Insure error vectors are directed to us.  Just for bad mannered applications */
/* that call 0005h at one time and F37Dh at another time.  ...HF... */

	ld	hl,KABJ_CODE	/* ;Setup the disk vector and */
	ld	(KAB_VECT),hl	/* abort vector routines for */
	ld	hl,KDERJ_CODE	/* ; MSX-DOS 1.0 compatability. */
	ld	(KDSK_VECT),hl
	ld	hl,(BDOS_STACK)
	or	a	/* If the current stack pointer */
	sbc	hl,sp	/* value is in the "BDOS_STACK" */
	jr	c,NOT_REENT	/* area,  must be a re-entrant */
	ld	bc,BDS_SZ	/* call so skip to a separate */
	sbc	hl,bc	/* little calling routine. */
	jr	c,IS_REENT

NOT_REENT:
	ld	(SP_BDOS),sp	/* Save user's stack and switch */
	ld	sp,(BDOS_STACK)	/* to a seperate page-3 stack. */

	call	BDOS_GO_GO	/* Call the function dispatcher */
	ld	sp,(SP_BDOS)	/* Restore user's stack */
	or	a
	ret	/* Return to user. */

IS_REENT:
	call	BDOS_GO_GO	/* For a re-entrant call, call */
	or	a	/* the function dispatcher and */
	ret	/* return without stack switch. */

BDOS_GO_GO:

/* This is the BDOS function dispatcher. It looks up the function number  in */
/* a  function  table and jumps to the appropriate routine.  The called routine */
/* does any necessary copying of buffers etc and also the  paging  required  to */
/* call the KBDOS. */

	exx	/* Get BDOS parameters back. */
	push	hl
	ld	a,c	/* Get function number. */
	cp	MAXFN	/* If function number is too big */
	jr	c,FUNCTION_OK	/* then force it into a known */
	ld	a,BADNO	/* unimplemented function number */
FUNCTION_OK:
	ld	l,a	/* Index into the function table */
	ld	h,0	/* to get the address of the */
	add	hl,hl	/* routine for this function */
	push	de	/* (function numbers go beyond */
	ld	de,FUNTAB	/* 7Fh, so the index doesn't */
	add	hl,de	/* fit in 8 bits). */
	pop	de
	ld	a,(hl)	/* Get function routine address */
	inc	hl	/* from table. */
	ld	h,(hl)
	ld	l,a
	ex	(sp),hl	/* Save routine address, get HL */
	ex	af,af	/* Get paramater for A back. */
	ret	/* Jump to function routine. */

/* ---------------------------------------- */

/* Function dispatch table for BDOS_GO_GO. */

BADNO = 0x1C	/* Function no. used for unimplemented fns. */

FUNTAB:
	.dw	IY_TERM0	/* Terminate program with no error. */
	.dw	IY_CONIN	/* Console input. */
	.dw	IY_CONOUT	/* Console output. */
	.dw	IY_AUXIN	/* Auxilliary input. */
	.dw	IY_AUXOUT	/* Auxilliary output. */
	.dw	IY_LSTOUT	/* List output. */
	.dw	IY_DIRIO	/* Direct console I/O. */
	.dw	IY_DIRIN	/* Direct console input, no echo. */
	.dw	IY_INNOE	/* Console input, no echo. */
	.dw	IY_STROUT	/* String output. */
	.dw	IY_BUFIN	/* Buffered line input. */
	.dw	IY_CONST	/* Console status. */

	.dw	IY_CPMVER	/* Return CP/M version number. */
	.dw	IY_DSKRST	/* Disk reset. */
	.dw	IY_SELDSK	/* Select disk. */

	.dw	IY_FOPEN	/* Open file (FCB). */
	.dw	IY_FCLOSE	/* Close file (FCB). */
	.dw	IY_SFIRST	/* Search for first (FCB). */
	.dw	IY_SNEXT	/* Search fir next (FCB). */
	.dw	IY_FDEL	/* Delete file (FCB). */
	.dw	IY_RDSEQ	/* Read sequential (FCB). */
	.dw	IY_WRSEQ	/* Write sequential (FCB). */
	.dw	IY_FMAKE	/* Create file (FCB). */
	.dw	IY_FREN	/* Rename file (FCB). */

	.dw	IY_LOGIN	/* Get login vector. */
	.dw	IY_CURDRV	/* Get current drive. */
	.dw	IY_SETDTA	/* Set disk transfer address. */
	.dw	IY_ALLOC	/* Get allocation information. */

	.dw	IY_BADFN	/* Write protect disk in CP/M. */
	.dw	IY_BADFN	/* Get read only vector in CP/M. */
	.dw	IY_BADFN	/* Set file attributes in CP/M. */
	.dw	IY_BADFN	/* Get Disk Parameter Block in CP/M. */
	.dw	IY_BADFN	/* Get/set user code in CP/M. */

	.dw	IY_RDRND	/* Read random (FCB). */
	.dw	IY_WRRND	/* Write random (FCB). */
	.dw	IY_FSIZE	/* Get file size (FCB). */
	.dw	IY_SETRND	/* Set random record (FCB). */
	.dw	IY_BADFN	/* Undefined function in CP/M. */
	.dw	IY_WRBLK	/* Write random block (FCB). */
	.dw	IY_RDBLK	/* Read random block (FCB). */
	.dw	IY_WRZER	/* Write random with zero fill (FCB). */
	.dw	IY_BADFN	/* Unused. */

	.dw	IY_GDATE	/* Get date. */
	.dw	IY_SDATE	/* Set date. */
	.dw	IY_GTIME	/* Get time. */
	.dw	IY_STIME	/* Set time. */
	.dw	IY_VERIFY	/* Set/reset verify flag. */

	.dw	IY_RDABS	/* Absolute sector read. */
	.dw	IY_WRABS	/* Absolute sector write. */

	.dw	IY_DPARM	/* Get disk parameters. */

	.dw	IY_BADFN	/* Function 32h */
	.dw	IY_BADFN	/* Function 33h */
	.dw	IY_BADFN	/* Function 34h */
	.dw	IY_BADFN	/* Function 35h */
	.dw	IY_BADFN	/* Function 36h */
	.dw	IY_BADFN	/* Function 37h */
	.dw	IY_BADFN	/* Function 38h */
	.dw	IY_BADFN	/* Function 39h */
	.dw	IY_BADFN	/* Function 3Ah */
	.dw	IY_BADFN	/* Function 3Bh */
	.dw	IY_BADFN	/* Function 3Ch */
	.dw	IY_BADFN	/* Function 3Dh */
	.dw	IY_BADFN	/* Function 3Eh */
	.dw	IY_BADFN	/* Function 3Fh */

	.dw	IY_FFIRST	/* Find first entry. */
	.dw	IY_FNEXT	/* Find next entry. */
	.dw	IY_FNEW	/* Find new entry. */

	.dw	IY_OPEN	/* Open file handle. */
	.dw	IY_CREATE	/* Create file and open file handle. */
	.dw	IY_CLOSE	/* Close file handle. */
	.dw	IY_ENSURE	/* Ensure file handle. */
	.dw	IY_DUP	/* Duplicate file handle. */
	.dw	IY_READ	/* Read from file handle. */
	.dw	IY_WRITE	/* Write to file handle. */
	.dw	IY_SEEK	/* Seek (position file pointer). */
	.dw	IY_IOCTL	/* I/O control for devices. */
	.dw	IY_HTEST	/* Test file handle. */

	.dw	IY_DELETE	/* Delete file or subdirectory. */
	.dw	IY_RENAME	/* Rename file or subdirectory. */
	.dw	IY_MOVE	/* Move file or subdirectory. */
	.dw	IY_ATTR	/* Get/set file attributes. */
	.dw	IY_FTIME	/* Get/set file time. */

	.dw	IY_HDELETE	/* Delete file handle. */
	.dw	IY_HRENAME	/* Rename file handle. */
	.dw	IY_HMOVE	/* Move file handle. */
	.dw	IY_HATTR	/* Get/set file handle attributes. */
	.dw	IY_HFTIME	/* Get/set file handle time. */

	.dw	IY_GETDTA	/* Get disk transfer address. */
	.dw	IY_GETVFY	/* Get verify flag setting. */
	.dw	IY_GETCD	/* Get current directory. */
	.dw	IY_CHDIR	/* Set current directory. */
	.dw	IY_PARSE	/* Parse pathname string. */
	.dw	IY_PFILE	/* Parse filename. */
	.dw	IY_CHKCHR	/* Check character. */
	.dw	IY_WPATH	/* Get whole path string. */
	.dw	IY_FLUSH	/* Flush disk buffers. */

	.dw	IY_FORK	/* Fork to process. */
	.dw	IY_JOIN	/* Join to process. */
	.dw	IY_TERM	/* Terminate with error code. */
	.dw	IY_BADFN	/* Unused */
	.dw	IY_BADFN	/* Unused */
	.dw	IY_ERROR	/* Get previous error code. */
	.dw	IY_EXPLAIN	/* Explain error code. */

	.dw	IY_FORMAT	/* Format a disk */
	.dw	IY_RAMD	/* Create or destroy RAMdisk. */
	.dw	IY_BUFFER	/* Allocate sector buffers. */
	.dw	IY_ASSIGN	/* Logical drive assignment. */

	.dw	IY_GENV	/* Get environment string. */
	.dw	IY_SENV	/* Set environment string. */
	.dw	IY_FENV	/* Find environment name. */

	.dw	IY_DSKCHK	/* Get/set disk check status */
	.dw	IY_DOSVER	/* Get MSX-DOS version number */
	.dw	IY_REDIR	/* Get/set redirection state. */

	.dw	IY_FASTOUT	/* Get/set fast STROUT. */
	.dw	IY_ZSTROUT	/* Zero-terminated string output. */

	.dw	IY_RDDRV	/* Absolute drive sector read. */
	.dw	IY_WRDRV	/* Absolute drive sector write. */

	.dw	IY_RALLOC	/* Get/set reduced allocation information mode vector */
	.dw	IY_DSPACE	/* Get disk space information */

	.dw	IY_LOCK	/* Lock/unlock drive */

	.dw	IY_GDRVR	/* Get driver information */
	.dw	IY_GDLI	/* Get drive letter information */
	.dw	IY_GPART	/* Get information of disk partition */
	.dw	IY_CDRVR	/* Call a routine in a disk driver */
	.dw	IY_MAPDRV	/* Map a drive letter to a drive or device/partition */

	.dw	IY_Z80MODE	/* Enable or disable the Z80 access mode for a driver */
	.dw	IY_GETCLUS	/* Get information about a cluster in a FAT drive */

	.dw	IY_DRVRO	/* Operate on a RAM-loaded driver */
	.dw	IY_PSOPS	/* Persistent storage operations */

MAXFN = (.-FUNTAB)/2	/* Largest function number. */

IY_CONIN:
IY_CONOUT:
IY_AUXIN:
IY_AUXOUT:
IY_LSTOUT:
IY_DIRIO:
IY_DIRIN:
IY_INNOE:
IY_CONST:
IY_CPMVER:
IY_DSKRST:
IY_SELDSK:
IY_SNEXT:
IY_LOGIN:
IY_CURDRV:
IY_SETDTA:
IY_VERIFY:
	call	KBDOS_GO
	ld	a,l	/* Get value to return in A, L. */
	ld	b,h	/* Get value to return in B, H. */
	ret

IY_STROUT:
	ld	a,(MFLAGS)
	and	1
	jr	z,strout_slow	/* If fast STROUT not enabled, use the slow version. */

/* --- STROUT, fast version */

	ex	de,hl
	ld	de,(D_SECBUF)
	ld	bc,511
	ldir
	ld	a,36
	ld	(de),a
	ld	c,_STROUT
	call	KBDOS_GO
	jr	CPMRET

/* --- STROUT, slow version */

strout_slow:

stro_init__1:
	ld	a,(de)
	inc	de
	cp	ESC
	jr	nz,STROU2__1

	call	ST10__1
	ld	a,(de)
	inc	de
	cp	89
	jr	nz,STROU2__1

	call	ST10__1
	ld	a,(de)
	inc	de
	call	ST10__1
	ld	a,(de)
	inc	de
	call	ST10__1

	jr	stro_init__1

STROU2__1:
	cp	36
	jp	z,CPMRET
	call	ST10__1
	jr	stro_init__1

ST10__1:
	push	de

	ld	e,a
	ld	c,_CONOUT

	call	KBDOS_GO
	pop	de

	ret

IY_ZSTROUT:
	ld	a,(MFLAGS)
	and	1
	jr	z,zstr_slow	/* If fast STROUT not enabled, use the slow version. */

/* --- ZSTROUT, fast version */

	ex	de,hl
	ld	de,(D_SECBUF)
	ld	bc,511
	ldir
	xor	a
	ld	(de),a
	ld	c,_ZSTROUT
	call	KBDOS_GO
	xor	a
	ret

/* --- ZSTROUT, slow version */

zstr_slow:
	ld	a,(de)
	inc	de
	or	a
	ret	z
	push	de
	ld	e,a
	ld	c,_CONOUT
	call	KBDOS_GO
	pop	de
	jr	zstr_slow

IY_BUFIN:
	push	de
	ld	a,(de)	/* Copy only the max. length byte at the start. */
	ld	de,(BUF_1)	/* Use this as the input buffer. */
	ld	(de),a
	call	KBDOS_GO
	pop	de	/* Copy the characters back again. */
	ld	a,(de)	/* Copy back the number of characters specified */
	inc	de	/* by the max. length byte+1 for the actual */
	ld	hl,(BUF_1)	/* length byte. Cannot just copy the right */
	inc	hl	/* number of characters because there is a */
	ld	c,a	/* CR character on the end which may or may */
	ld	b,0	/* not be there. */
	inc	bc
	ldir

CPMRET:
	xor	a
	ld	b,a
	ld	l,a
	ld	h,a
	ret

IY_ALLOC:
	call	KBDOS_GO
	ld	a,c	/* Return sectors/cluster in A, not C. */
	ld	bc,512	/* Sector size always 512. */
	ret

/* Most of the CP/M file functions involve copying  FCBs  backwards  and */
/* fowards.  For the sequential operations, 33 bytes need to by copied. For the */
/* random operations, 36 bytes need to be  copied.  For  the  MSX-DOS  1  block */
/* operations, either 36 or 37 bytes need to be copied depending on whether the */
/* block size is greater than 63 bytes or not respectively. */

IY_FOPEN:
IY_FCLOSE:
IY_SFIRST:
IY_FDEL:
IY_RDSEQ:
IY_WRSEQ:
IY_FMAKE:
IY_FREN:
	ld	a,33	/* Ordinary FCBs are 33 bytes long. */
	.db	0x21	/* Skip 36 byte FCB entry point. */

IY_RDRND:
IY_WRRND:
IY_FSIZE:
IY_SETRND:
IY_WRZER:
	ld	a,36	/* Random FCBs are 36 bytes long. */

	push	de	/* Save pointer to user's FCB. */
	exx	/* Save parameters to BDOS call. */
	pop	hl	/* HL -> user's FCB. */
	ld	c,a
	ld	b,0	/* BC = number of bytes in FCB. */

RW:	/* HL->user's FCB, BC=length, '=other params. */
	push	hl	/* Save it again for after the KBDOS call. */
	push	bc	/* Save number of bytes in FCB. */
	ld	de,(BUF_1)	/* Copy to buffer. */
	push	de
	ldir
	exx	/* Get back other parameters. */
	pop	de	/* DE -> FCB in page 3. */
	push	de
	call	KBDOS_GO
	exx	/* Save return parameters, */
	pop	hl	/* HL -> FCB in page 3. */
	pop	bc	/* Get number of bytes in FCB to copy. */
	pop	de	/* Get pointer to user's FCB. */
	ldir	/* Copy FCB back again. */
	exx	/* Get returned values. */
	ld	a,l
	ld	b,h
	ret

IY_WRBLK:
IY_RDBLK:
	push	de	/* Save user's FCB pointer for after KBDOS call. */
	exx	/* Save function number and HL. */
	pop	hl	/* HL -> user's FCB. */
	push	hl
	ld	bc,14+1
	add	hl,bc	/* HL -> high byte of record size. */
	ld	c,36
	ld	a,(hl)
	or	a
	jr	nz,BLK10	/* Copy 36 bytes if record size >63, else 37. */

	dec	hl
	ld	a,(hl)
	cp	64
	jr	nc,BLK10

	inc	c
BLK10:
	pop	hl	/* HL -> user's FCB. */
	call	RW	/* Do read/write operation, copy FCB back. */
	ex	de,hl	/* Return KBDOS's DE in HL for block functions. */
	ret

IY_GDATE:
IY_GTIME:
IY_SDATE:
IY_STIME:
	call	KBDOS_GO
	ld	a,c	/* Return day in A. */
	ret

IY_DPARM:
	push	de	/* Save buffer pointer. */
	ld	de,(BUF_1)
	call	KBDOS_GO	/* Get disk parameters into BUF_1. */
	ex	de,hl	/* HL -> disk parameters. */
	pop	de	/* DE -> user's buffer. */
	push	de	/* Return original DE uncorrupted. */
	ld	bc,32
	ldir	/* Copy disk parameters to user's buffer. */
	pop	de
	ret

IY_FFIRST:
IY_FNEW:
	call	Q_COPYDE	/* Copy string or FIB at DE. */
	call	c,COPYHL	/* Copy string at HL if DE -> FIB. */
	ret	nz	/* Ret if error. */

IY_FNEXT:
	push	ix
	pop	hl	/* HL -> user's FIB. */
	push	hl
	ld	de,(BUF_2)	/* DE -> buffer for FIB. */
	push	bc
	ld	bc,64
	ldir	/* Copy user's FIB for FNEXT. */
	pop	bc

	call	_KBDOS_GO
	pop	de	/* DE -> user's FIB space (IX will be returned */
	ld	hl,(BUF_2)	/* pointing here because the BDOS entry code */
	ld	bc,64	/* preserves IX). */
	ldir	/* Copy FIB to user's space. */
	ret

IY_RENAME:
IY_MOVE:
	call	COPYHL	/* Copy new filename into BUF_3. */
	ld	hl,(BUF_3)	/* Copy string at (DE), HL -> other string. */

IY_DELETE:
IY_ATTR:
IY_FTIME:
IY_OPEN:
IY_CREATE:
IY_HTEST:
	ex	af,af	/* Save parameter passed in A. */
	push	de	/* Save pointer to user's FIB. */
	call	Q_COPYDE	/* Copy FIB or string at DE. */
	push	af	/* Save FIB/string copied flag (Cy => FIB). */
	ex	af,af	/* Get back the user's A. */
	call	_KBSDE_GO	/* Sets DE -> string, HL preserved. */
	ex	af,af	/* Save the error code. */
	exx	/* Save the returned registers. */
	pop	af	/* Cy set => FIB copied, must copy back. */
	pop	de	/* DE -> user's FIB. */
	jr	nc,XRET	/* Return with error code if not FIB function. */

	ld	hl,(BUF_1)	/* HL -> Updated FIB. */
	ld	bc,64
	ldir	/* Update user's FIB. */
XRET:
	ex	af,af	/* Get back error code. */
	exx	/* Get back the returned registers. */
	ret

IY_HRENAME:
IY_HMOVE:
	ex	af,af	/* Save parameter passed in A. */
	call	COPYHL	/* Copy new filename into BUF_3. */
	ex	af,af

/* The _KBDOS_GO entry point points the registers at  the  buffers  that */
/* FIBs  and  strings have been copied too, and falls through to KBDOS_GO. This */
/* then does the actual calling of the real KBDOS, including all the  necessary */
/* paging and slot switching. */

_KBDOS_GO:
	ld	ix,(BUF_2)	/* IX -> buffer possibly containing FIB. */
	ld	hl,(BUF_3)	/* HL -> buffer possibly containing string. */
_KBSDE_GO:
	ld	de,(BUF_1)	/* DE -> buffer containing FIB or string. */

IY_TERM0:
IY_RDABS:
IY_WRABS:
IY_CLOSE:
IY_ENSURE:
IY_DUP:
IY_READ:
IY_WRITE:
IY_SEEK:
IY_IOCTL:
IY_HDELETE:
IY_HATTR:
IY_HFTIME:
IY_GETDTA:
IY_GETVFY:
IY_CHKCHR:
IY_FLUSH:
IY_FORK:
IY_JOIN:
IY_TERM:
IY_FORMAT:
IY_RAMD:
IY_BUFFER:
IY_FILES:
IY_ASSIGN:
IY_ERROR:
IY_GENV:
IY_SENV:
IY_FENV:
IY_DSKCHK:
IY_DOSVER:
IY_REDIR:
IY_FASTOUT:
IY_RDDRV:
IY_WRDRV:
IY_RALLOC:
IY_DSPACE:
IY_LOCK:
IY_GPART:
IY_Z80MODE:
IY_DRVRO:
IY_PSOPS:

IY_BADFN:	/* Undefined functions go straight through. */

KBDOS_GO:
	jp	MM_KERNEL	/* Call the KBDOS in kernel page-0 and */
/* return with all results from KBDOS intact. */

IY_PARSE:
	push	de
	call	COPYDE	/* Copy path string. */
	pop	de
IY_GETCD:
IY_WPATH:
	ex	de,hl	/* HL -> user's buffer. */
	push	hl
	ld	de,(BUF_1)	/* KBDOS puts it's string here. */
	or	a
	sbc	hl,de	/* HL = offset from BUF_1 to user's buffer. */
	push	hl
	push	de	/* Save BUF_1 address. */
	call	KBDOS_GO	/* Get the string to BUF_1. */
	exx	/* Save the returned registers. */
	pop	hl	/* BUF_1. */
	pop	bc	/* Offset to user's buffer. */
	pop	de	/* User's buffer. */
	push	bc	/* Save offset to user's buffer. */
	ld	bc,64
	ldir	/* Copy the string to the user's buffer. */
	exx
	ex	(sp),hl	/* Save returned HL, get offset. */
	ex	de,hl	/* DE=offset to user's buffer. */
	add	hl,de	/* Adjust returned DE. */
	ex	(sp),hl	/* Save adjusted DE, get returned HL. */
	add	hl,de	/* Adjust returned HL. */
	pop	de	/* Get back adjusted DE. */
	ret	/* Return with BC and error code intact. */

IY_PFILE:
	push	hl	/* Save pointer to user's buffer twice. */
	push	hl
	ld	l,e	/* Save user's string pointer in HL. */
	ld	h,d
	call	COPYDE	/* Copy filename string to BUF_1. */
	ld	de,(BUF_1)	/* Calculate offset from BUF_1 to user's string. */
	or	a
	sbc	hl,de
	ex	(sp),hl	/* Save offset, get pointer to buffer. */
	push	hl	/* Save pointer again. */
	call	_KBDOS_GO	/* Get the parsed filename to BUF_3. */
	exx	/* Save the returned registers. */
	pop	de	/* Get pointer to user's buffer. */
	ld	bc,11	/* 11 bytes in buffer. */
	ld	hl,(BUF_3)	/* Copy the updated filename buffer to the */
	ldir	/* user's buffer. */
	exx
	pop	hl	/* Get offset to user's string, & point pointer */
	add	hl,de	/* to terminating character there. */
	ex	de,hl
	pop	hl	/* Return the original pointer to user's buffer. */
	ret	/* Return with BC and error code intact. */

IY_CHDIR:
	call	COPYDE	/* Copy string to BUF_1. */
	jp	_KBSDE_GO

IY_EXPLAIN:
	push	de	/* Save pointer to user's buffer. */
	ld	de,(ERR_BUF)	/* Get message to here. */
	call	KBDOS_GO
	ex	de,hl	/* HL -> message in ERR_BUF. */
	pop	de	/* DE -> user's buffer. */
	push	de
	push	bc	/* Save returned B. */
	ld	bc,64	/* Copy all bytes of message buffer back. */
	ldir
	pop	bc	/* Return B as returned from the function. */
	pop	de	/* Return DE -> message in user's buffer. */
	ret	/* Error code uncorrupted. */

/* These miscellaneous routines do various copying operations needed  by */
/* the MSX-DOS 2 functions. */

/* ?COPYDE copies either a FIB or a string at DE to BUF_1. If a string, then  a */
/* check  is  made that the string is not too long, and an error is returned if */
/* it is. If a FIB is copied, then an error code is not returned but the  carry */
/* is returned set. */

/* COPYDE  always copies a FIB to BUF_1 from DE, and returns with the carry set */
/* as described above. */

/* COPYHL always copies a string from HL to BUF_3 and returns an error code. */

Q_COPYDE:	/* Copies string or FIB at DE to BUF_1. */
	ld	a,(de)	/* FIB ? */
	inc	a
	jr	nz,CDE10	/* Copy a string if not. */

COPYDE:
	push	hl
	push	bc
	ex	de,hl	/* HL -> FIB/string. */
	ld	de,(BUF_1)
	ld	bc,64
	ldir
	pop	bc	/* Restore BC and HL. */
	pop	hl
	scf	/* Cy set => FIB copied (not string). */
	ret

CDE10:
	push	hl	/* Save HL. */
	push	bc
	ex	de,hl	/* HL -> string. */
	ld	de,(BUF_1)	/* Copy string to here. */
	ld	b,LEN_1
	call	STRCPY
	pop	bc
	pop	hl
	ret

COPYHL:
	push	de	/* Copies the string at HL to BUF_3. */
	push	bc
	ld	de,(BUF_3)
	ld	b,LEN_3
	call	STRCPY
	pop	bc
	pop	de
	ret

STRCPY:
	ld	a,(hl)	/* Get character from string. */
	inc	hl
	ld	(de),a	/* Copy into buffer. */
	inc	de
	or	a
	ret	z	/* Ret with no error & NC if end of string. */

	djnz	STRCPY	/* Else copy up to 64 bytes. */
	ld	a,E_PLONG	/* String too long if null not encountered. */
	ret	/* Still NC. */

IY_GETCLUS:
	push	hl	/* The buffer has the high word of the */
	push	de	/* cluster number, on FAT32. */
	push	bc
	ld	de,(BUF_3)
	ld	bc,16
	ldir
	pop	bc
	pop	de
	pop	hl

IY_GDRVR:
IY_GDLI:
	push	hl
	ld	hl,(BUF_3)
	call	MM_KERNEL
	pop	hl
	or	a
	ret	nz
	push	hl
	ex	de,hl
	ld	hl,(BUF_3)
	ld	bc,64
	ldir
	pop	hl
	ret

IY_CDRVR:
IY_MAPDRV:
	push	de
	push	bc
	ld	de,(BUF_3)
	ld	bc,64
	ldir
	pop	bc
	pop	de
	ld	hl,(BUF_3)
	jp	KBDOS_GO
__endasm;
