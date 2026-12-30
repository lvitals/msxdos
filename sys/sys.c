/* The system: the BIOS jump table, the BDOS entry and what IO.SYS
 * does itself (CP/M functions, disk error and abort handling, loading
 * COMMAND.COM). Built twice, as COPY = REF and COPY = REAL, so it exports
 * nothing but the label of the copy and uses no address of another
 * module; its size is a multiple of 256. */
#include "sys.h"

__asm
	.globl	COPY
	.text
COPY:
start:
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

/* NO_J_MSG constant must be defined externally */
/* when Japanese error messages aren't included in the build. */

FALSE = 0
TRUE = ~ FALSE

TEST = FALSE	/* TRUE for testing version. */

/* This file contains all the code of MSX-DOS2.SYS once in memory. It is */
/* re-located  to high memory on start up and is always put on a page boundary, */
/* so that the BIOS jump table can be on a page boundary. */

/* The re-location in memory is done by comparing linking the .REL  file */
/* twice  on page boundaries, and comparing the two images. Any differences are */
/* the high bytes of addresses that  need  re-locating  (the  low  bytes  being */
/* correct). */

/* For this reason, this file cannot be split  into  two  or  more  .REL */
/* files and it must contain no global symbol declarations and no references to */
/* external symbols that would need relocation. */

/* The start of the file, which is the thing which must  be  on  a  page */
/* boundary, is the BIOS jump table. The first entry is jumped to in  order  to */
/* start  MSX-DOS.SYS  up properly. Below this on the next page boundary is the */
/* destination of the BDOS jump at 5. This jump is not included in  MSX-DOS.SYS */
/* but  is  set  up during the initialization. The 250 bytes or so between this */
/* jump  and the BIOS jump table is used as the BDOS stack. The BIOS also needs */
/* to switch to a separate stack, although this one does  not  need  to  be  so */
/* large. */

START:

/* LF = 0xA: in the headers */
/* CR = 0xD: in the headers */
/* ESC = 0x1B: in the headers */

P3BDOS = 0xF37D	/* Disk BASIC BDOS entry point in page 3. */
IO_PROBE_KERNEL = 0x0200	/* First byte after reloc.c's 256-byte image. */
IO_PUBLISH_KERNEL = 0x0203	/* Second entry of the transient code. */
IO_DOS1_KERNEL = 0x0206	/* Third: the DOS 1 kernel in its place. */

/* MFLAGS = 0xF2EF: in the headers */

/* This is the dummy CP/M BIOS jump table. The first entry, as in  CP/M, */
/* is  the  cold  start  entry  point  and  is  jumped to by the loader code to */
/* actually start up MSX-DOS.SYS. It has to jump to the loaded code at  a  well */
/* known entry point because this code is not allowed to declare any externals. */

/* The  character entry points just end up calling the BIOS entry points */
/* in the disk ROM, which then do all the dirty stuff necessary to call the MSX */
/* BIOS ROM. */

BIOS_TAB:
	jp	STARTUP	/* Initial start-up entry point. */
JREBOOT:
	jp	REBOOT	/* Re-load COMMAND.COM. */
	jp	CONST	/* Console status. */
	jp	CONIN	/* Console input. */
	jp	CONOUT	/* Console output. */
	jp	LIST	/* Printer output. */
	jp	PUNCH	/* Auxiliary output. */
	jp	READER	/* Auxiliary input. */
	jp	DISK	/* Disk functions, return errors where possible. */
	jp	DISK
	jp	DISK
	jp	DISK
	jp	DISK
	jp	DISK
	jp	DISK
	jp	LISTST	/* Printer status. */
	jp	DISK

	.dw	VERMSG	/* Pointer to version message. */
VERNUM:
	.db	RELEASE+(RELEASE/256)*16
	.db	VERSION

VERMSG:
	.db	0

/* This is the initial start up entry point. As in CP/M, this is entered */
/* via  the  first  BIOS  jump and should not normally be re-entered. If it is, */
/* however, it will probably not do any real  harm  as  the  system  will  just */
/* re-start.   It  is  assumed,  however, that characters can be output without */
/* getting disk errors, which would otherwise cause the disk error  &  possibly */
/* the  abort  routine to be called, which are not yet defined. The sign-on and */
/* 'not enough memory' messages are printed by  calling  the  disk  BASIC  BDOS */
/* entry point at F37D, since when these messages need printing the normal BDOS */
/* entry point is not yet set up properly. */

/* The disk BASIC entry point at F37D is not supported in MSX-DOS 2, and */
/* so  once  MSX-DOS.SYS  has  started  up a jump is put at F37D to jump to the */
/* normal BDOS entry code. If anything is trying to call F37D, this stands more */
/* of a chance of working than anything else that could be done to F37D. */

STARTUP:
	ld	a,+(JBDOS)>>8	/* The BDOS jump goes in its usual page, */
	ld	(TPA_PAGE),a	/* unless the kernel is published below it. */
STARTUP_TPA:	/* (the loader enters here too: STARTUP+5) */
	.ds	(STARTUP_TPA-STARTUP)-5
	.ds	5-(STARTUP_TPA-STARTUP)
	ld	hl,P3BDOS	/* Character outputs initially go through page 3 */
	ld	(OVEC),hl	/* entry point. */

	ld	c,_DOSVER	/* Get the version number. */
	call	P3BDOS	/* In case it's an old system. */
	ld	a,b
	cp	2	/* If KBDOS is not 2.00 or later this can't be */
	jp	c,BAD_KERNEL	/* a msxdos kernel (and the internal KBDOS */
/* entry point used below can't be assumed */
/* to be set up). */

	ld	b,0x5A	/* msxdos version query: with these magic */
	ld	hl,0x1234	/* values _DOSVER returns IXh=1 (msxdos */
	ld	de,0xABCD	/* identifier) and IXl=msxdos major version. */
	ld	ix,0	/* IX is preserved (stays 0) if the kernel is */
	ld	c,_DOSVER	/* a plain MSX-DOS 2. */
	call	L_KBDOS	/* Internal KBDOS entry point: unlike the */
/* page 3 BDOS entry, it passes IX back. */
	push	ix
	pop	hl
	ld	a,h	/* Running on a msxdos kernel... */
	cp	1
	jp	nz,BAD_KERNEL
	ld	a,l	/* ...whose major version is 3 or higher? */
	cp	3
	jp	c,BAD_KERNEL

	ld	hl,SERIAL	/* Copy the serial number (will probably be */
	ld	de,SERNO	/* wrong if this is entered a second time */
	ld	bc,4	/* via the BIOS jump table, but that doesn't */
	ldir	/* particularly matter). */

RESTART:
	ld	hl,0	/* Zero main and secondary errors returned by */
	ld	(ERROR2),hl	/* process. */
	xor	a
	ld	(AUTOFLG),a	/* No AUTOEXEC.BTM check pending (see AUTOBTM). */

#ifdef ver880722
	ld	de,0x80	/* DE -> command line buffer. */
	ld	a,(de)	/* Command (from _SYSTEM command from BASIC)? */
	or	a
	jr	nz,BOOT	/* Leave it there if it is. */

#endif
	ld	a,(BOOT_DRV)	/* Else set up AUTOEXEC.BAT if the first boot or */
	add	a,65-1	/* REBOOT otherwise, with the boot drive as */
	ld	(AUTPAT),a	/* a parameter (so that the batch files can */
	ld	(REBPAT),a	/* access the boot drive as %1). */
	ld	(AUTOCMD+1),a	/* Load AUTOEXEC from the boot drive. */
	ld	(BTMCMD),a	/* Look for AUTOEXEC.BTM in the boot drive too. */
	ld	(REBCMD+1),a	/* Load REBOOT from the boot drive. */
	ld	(CMND),a	/* Load the command interpreter from the boot drive. */

#ifndef ver880722
	ld	de,0x80	/* DE -> command line buffer. */
	ld	a,(de)	/* Command (from _SYSTEM command from BASIC)? */
	or	a
	jr	nz,BOOT	/* Leave it there if it is. */

#endif
	ld	hl,NOTFIRST	/* NZ => not the first boot. */
	ld	a,(hl)
	ld	(hl),h	/* (set flag => not first time any more) */

	ld	hl,REBCMD
	or	a
	jr	nz,COPYCMD

	ld	hl,AUTOCMD	/* First boot: AUTOEXEC.BAT, unless AUTOEXEC.BTM */
	dec	a	/* turns out to exist. That is checked once the */
	ld	(AUTOFLG),a	/* BDOS is usable (AUTOBTM, from NPOPEN3). */
COPYCMD:
	ld	c,(hl)	/* Get length of command. */
	inc	c	/* Include length byte (B=0 from above). */
	inc	c	/* Include null on end. */
	ldir

	jr	BOOT	/* Jump to re-booting code to load COMMAND.COM. */

/* This  is  the  re-booting code for the BIOS jump table entry. It gets */
/* entered when a transient program that was previously loaded  terminates  (by */
/* RETurning  with the same stack, jumping to zero or one of the 101 other ways */
/* of terminating), and just loads COMMAND.COM at  100H  and  calls  it  (as  a */
/* transient  program). The standard MSX-DOS2 COMMAND.COM patches the BIOS jump */
/* table re-boot entry point to point to a bit of  code  in  high  memory  that */
/* checksums  the  area of memory that COMMAND.COM was saved in so that it only */
/* re-loads it off disk if it has to. */

/* COMMAND.COM is executed as a standard CP/M  transient  program.   The */
/* BIOS  jump  at 0 and the BDOS jump at 5 are set up appropriately and jump to */
/* addresses of the form xx03 and xx06 respectively as in CP/M. A command  line */
/* was  put there by whatever code loaded and executed MSX-DOS.SYS, and this is */
/* left intact for the command interpreter to look at. If no command was given, */
/* however,  then  MSX-DOS.SYS  provides  one.  This  is either AUTOEXEC.BAT or */
/* REBOOT.BAT, depending upon whether a variable is zero  (first  start-up)  or */
/* non-zero  (re-booting). Although a CP/M-compatible command line is provided, */
/* the default CP/M FCBs are not set up, as this is rather a lot of  bother  to */
/* do. The FCBs are instead just zeroed. */

/* In principle then it should be possible to rename any CP/M or MSX-DOS */
/* program as COMMAND.COM and MSX-DOS will boot  up  into  it.   The  preferred */
/* method  of  doing  this, however, is to load the program in the REBOOT batch */
/* file. */

/* The BOOT entry point below is used when booting COMMAND.COM  for  the */
/* first  time after MSX-DOS.SYS is loaded. The REBOOT entry point is used when */
/* COMMAND.COM terminates, and it clears the command  buffer  which  the  first */
/* time contained a command to execute or a AUTOEXEC.BAT or REBOOT.BAT command. */

/* The error returned from the last process (as returned from  the  JOIN */
/* function  call)  is  zeroed initially by STARTUP. After that, the error code */
/* will actually be the error code returned by the last invocation of  COMMAND. */
/* If  this  is not .BADCMD or .OKCMD (or if the first time round) then COMMAND */
/* will simply be loaded from disk at 100H and executed.  If however the  error */
/* code was .BADCMD or .OKCMD , then it is assumed that COMMAND is still intact */
/* in memory and it simply gets jumped to at 100H without re-loading. */

/* This is a fiddle for the initial boot. COMMAND is passed the name  of */
/* the  batch  file ('AUTOEXEC' or 'REBOOT') as a command to execute, and if it */
/* does not find the batch file then it returns .BADCMD. If the batch file  was */
/* executed  OK  then  it returns .OKCMD. The fiddle described above is done to */
/* prevent a re-load of COMMAND in this perfectly valid  and  not  particularly */
/* uncommon  case.   COMMAND co-operates in this scheme by guaranteeing that if */
/* it terminates with .BADCMD or .OKCMD then it is still in memory. */

REBOOT:
	xor	a	/* Zero command in command buffer so that when */
	ld	(0x80),a	/* it is re-loaded it does not get a command. */

BOOT:
	call	D_DOSOFF	/* Set up page 1. */

	ld	hl,DISK_ERROR	/* Set up disk error handler vector. */
	ld	(KDSK_VECT),hl
	ld	hl,ABORT	/* Set up abort routine vector. */
	ld	(KAB_VECT),hl

	ld	de,0	/* Undefine user's routines. */
	call	FN_DEFER
	call	FN_DEFAB

	ld	hl,REBOOT	/* Make sure re-boot BIOS jump is set up. */
	ld	(JREBOOT+1),hl
	ld	a,0xFF	/* Initialize BDOS re-entrancy count. */
	ld	(ENTERS),a

	ld	hl,0	/* Set up jump vectors at bottom of memory. */
	.db	0x3E	/* MVI A */
	.db	0xC3	/* JMP */
	ld	(hl),a
	inc	hl
	ld	(hl),+(BIOS_TAB+3)&0xFF
	inc	hl
	ld	(hl),+(BIOS_TAB)>>8
	inc	hl
	ld	(hl),0	/* I/O byte not implemented. */
	inc	hl
	inc	hl	/* Current drive set up later. */
	ld	(hl),a	/* 5 = BDOS jump, address set up later. */
	ld	hl,TPA_PAGE	/* Last byte of destination of JP at 5; */
	ld	h,(hl)	/* A is still JMP. */
	ld	l,8

	ld	(hl),+(L_BDOS)>>8	/* Set up jump address. */
	dec	hl
	ld	(hl),+(L_BDOS)&0xFF
	dec	hl
	ld	(hl),a	/* Set up actual JP opcode. */
	ld	(6),hl	/* Set up address in jump at 5. */
	dec	hl
	ex	de,hl	/* Copy serial number which was copied to SERNO */
	ld	hl,SERNO+3	/* from the start of the MSX-DOS.SYS file. */
	ld	bc,4
	lddr
	ex	de,hl
	ld	(hl),22	/* Put in CP/M version number. */
	dec	hl
	ld	(hl),0

	ld	a,h	/* If out of page 3, hand "Not enough memory" to */
	cp	0xC0	/* the kernel and drop to BASIC. */
	ld	a,E_NORAM
	jp	c,LDERR

MEMOK:
	ld	sp,BIOS_STACK	/* Use MSX-DOS.SYS's own stack in page 3. */
	ld	hl,L_BDOS	/* OK to use the normal BDOS entry point now. */
	ld	(OVEC),hl

	ld	c,_CURDRV	/* Get the current drive and put it at 4 for */
	call	L_BDOS	/* CP/M compatibility. */
	ld	(4),a

	ld	a,(ERROR)	/* Get error code from COMMAND without doing a */
	cp	E_BADCMD	/* JOIN, and don't reload if .BADCMD or .OKCMD */
	jr	z,LOADOK	/* =>COMMAND is still in memory. Go with NC. */

	cp	E_OKCMD	/* (ERROR will be 0 first time round) */
	jr	z,LOADOK	/* Go with NC. */

	cp	E_BATEND	/* Means AUTOEXEC/REBOOT were terminated by the */
	jr	z,LOADOK	/* user. Go with NC. */

REJOIN:
	ld	bc,0*256+_JOIN	/* Reset file handles etc. */
	call	L_BDOS
	jr	nz,REJOIN	/* May fail first time, but should then be OK. */

	or	b	/* Any error from previous process? */
	jr	z,NPERR	/* Go if not. */

	call	DERR	/* Else print error message. */
	call	CRLF
NPERR:
	ld	de,CMND	/* Attempt to open COMMAND.COM. */
	ld	c,_OPEN
	xor	a
	call	L_BDOS
	jp	nz,LDERR	/* Go if error. */

	push	bc	/* AUTOEXEC.BTM instead of .BAT if it */
	call	AUTOBTM	/* exists (B, the file handle, is kept: */
	pop	bc	/* AUTOBTM opens a file too). */
NPOPEN:

	ld	de,0x100	/* Else load program to here. */
	ld	a,(TPA_PAGE)	/* Maximum number of bytes loadable: up */
	dec	a	/* to the page below the BDOS jump. */
	ld	h,a
	ld	l,0
	push	hl
	push	bc	/* Save file handle. */
	call	RDCMD	/* Read COMMAND.COM to 100H. */
	pop	bc	/* Restore file handle. */
	pop	de	/* Restore maximum number of bytes usable. */
	jr	nz,LDERR	/* Go if error. */

	/* Filling memory is not an error: what the full interpreter
	 * needs is at the start of COMMAND.COM, and the DOS 1 part after
	 * it is read by START from the file when it is needed. */

	ld	c,_CLOSE	/* Close file handle. */
	call	L_BDOS
	jr	nz,LDERR

	scf	/* Cy => set LOAD_FLAG to FF. */
LOADOK:	/* COMMAND.COM is sitting at 100H. */
	push	af	/* Save LOAD_FLAG. */
	ld	hl,0x5C	/* Zero CP/M FCBs. */
	ld	b,h	/* B=0 for later. */
ZLOOP:
	ld	(hl),h
	inc	l
	jp	p,ZLOOP	/* Zero until 80H, which is the command line. */

	ex	de,hl	/* Set up default DMA address to 80H. */
	ld	c,_SETDTA
	call	L_BDOS

	pop	af	/* Set LOAD_FLAG to FF if a real load => loaded */
	sbc	a,a	/* by MSX-DOS.SYS. */
	ld	(LOAD_FLAG),a

	xor	a	/* Put address 0 on the stack so that when */
	ld	l,a	/* the COMMAND terminates MSX-DOS.SYS */
	ld	h,a	/* re-loads and executes it. */
	push	hl
	ld	de,BIOS_TAB-1	/* CP/M seems to execute transient programs */
	ld	c,0xFF	/* with the registers set up this way. */
	ld	b,a
	jp	0x100	/* Jump to the program. */

AUTOCMD:
	.db	18	/* A: patched to the boot drive. */
	.ascii	"A:\\AUTOEXEC.B"
AUTOEXT:
	.ascii	"AT "	/* 'AT' changed to 'TM' by AUTOBTM. */
AUTPAT:
	.ascii	"A:"	/* A: patched to the boot drive. */
	.db	0
REBCMD:
	.db	16	/* A: patched to the boot drive. */
	.ascii	"A:\\REBOOT.BAT "
REBPAT:
	.ascii	"A:"	/* A: patched to the boot drive. */
	.db	0

CMND:
	.ascii	"A:\\COMMAND.COM"	/* A: patched to the boot drive. */
	.db	0

/* _READ of COMMAND.COM, with the loading feedback of the first start, or
 * with A = 0 a turn of its spinner only (RAM_LOAD_BANK): the code is in
 * the messages (messages.c, RD_FEED), at the offset their first word gives;
 * HL is that address there, the room it reads is (7) - 1 pages. */
RDCMD:
	push	de
	ld	hl,(MESSAGES)
	ld	de,MESSAGES
	add	hl,de
	pop	de
	jp	(hl)

LDERR:	/* Error during re-loading - A=error code. */
/* Abort initialization and drop to Disk BASIC. */
/* The kernel reads the error code from ERR_TO_BASIC */
/* during BASIC entry and prints _EXPLAIN's text. */
/* .NOFIL ('File not found') is rewritten to .NOCMD */
/* so the user sees 'Command interpreter not found'. */
	cp	E_NOFIL
	jr	nz,LDERR_SAVE
	ld	a,E_NOCMD
LDERR_SAVE:
	ld	(ERR_TO_BASIC),a	/* Hand the error code to the kernel. */
	xor	a
	ld	(0x80),a	/* Clear CP/M-style command buffer at TPA+80h. */
	ld	hl,NOTFIRST	/* Flag a non-first start so BASIC re-entry is */
	ld	(hl),h	/* recognised as coming from DOS. */
	ld	sp,0xF51F	/* Safe SP in MSX-BIOS scratch area. */
	call	D_DOSON	/* Restore BASIC ROM pages */
/* (kernel also flushes ERR_TO_BASIC there). */
	jp	0x4022	/* Disk BASIC warm start (BASENT in MSXDOS cart). */

/* AUTOEXEC.BTM takes precedence over AUTOEXEC.BAT (new in 3.0). When the */
/* command  set up by RESTART is the AUTOEXEC one and a file called AUTOEXEC.BTM */
/* exists in the boot drive, the extension of the file name in the command line */
/* buffer  at  80H  is changed to BTM, so that the command interpreter runs that */
/* file instead. It is the interpreter that loads and executes  it. The file is */
/* only opened and then closed here, to find out whether it exists. */

/* This  is called once COMMAND.COM has been opened.  It does */
/* nothing unless AUTOFLG is set,  and clears the flag so that a later  re-boot */
/* (which gets no command at all) does not repeat the check. */

AUTOBTM:
	ld	hl,AUTOFLG
	ld	a,(hl)
	ld	(hl),0	/* Once only. */
	or	a
	ret	z	/* Not the AUTOEXEC command: nothing to do. */

	ld	de,BTMCMD	/* Open AUTOEXEC.BTM in the boot drive, read */
	ld	a,1	/* only. */
	ld	c,_OPEN
	call	L_BDOS
	ret	nz	/* Not there (or not readable): keep the .BAT. */

	ld	c,_CLOSE	/* Close it again (B = the file handle). */
	call	L_BDOS
	ld	hl,77*256+84	/* Make the command 'AUTOEXEC.BTM': the 'AT' */
	ld	(AUTOEXT_AT),hl	/* of 'BAT' becomes 'TM' (low byte first). */
	ret

AUTOEXT_AT = 0x80+AUTOEXT-AUTOCMD	/* the extension, in the command line */

BTMCMD:
	.ascii	"A:\\AUTOEXEC.BTM"	/* A: patched to the boot drive. */
	.db	0

BAD_KERNEL:	/* The disk ROM is MSX-DOS 1 or 2, not the */
/* kernel in a cartridge. The system file stays */
/* resident and loads COMMAND.COM with the FCB */
/* calls both disk ROMs have. */
	ld	hl,RAM_CHGBNK	/* Here the kernel running is not this */
				/* one, even if the install record says */
				/* published: a reset leaves it in RAM. */	/* Passed before transient code is discarded. */
	ld	de,KERNEL_INSTALL_STATE
	ld	bc,KERNEL_MAP_RECORDS
	ld	ix,KERNEL_P3_AREA
	call	IO_PROBE_KERNEL	/* Transient code, linked once before REF/REAL. */
	and	0x20	/* Ready to be published? */
	jr	z,BAD_FCB
	call	IO_PUBLISH_KERNEL	/* Transient too: page 3, hooks, gate. */
	jr	nz,BAD_FCB
	ld	a,+(KERNEL_P3_AREA)>>8	/* The TPA ends below the page-3 area */
	dec	a	/* of the kernel, and this system file */
	ld	(TPA_PAGE),a	/* starts again on it. */
	jp	STARTUP_TPA
BAD_FCB:
	/* temporary FCB shell starts.  Later cuts replace this probe with the */
	/* segment/overlay installer, without changing the on-disk contract. */
	ld	sp,BIOS_TAB
	ld	hl,CMDWARM
	ld	(1),hl
	ld	hl,JBDOS	/* The jumps at 0 and 5, and the top of the */
	call	IO_DOS1_KERNEL	/* TPA.  It comes back only if the kernel of */
	ld	(CMDTOP+1),hl	/* the Disk ROM stays: ours replaces this. */
	ld	a,0xFF	/* the first start: COMMAND.COM runs */
	jp	CMDFIRST	/* CONFIG.SYS and AUTOEXEC.BAT */

/* RAM-bank equivalent of the mapper-ROM CHGBNK at 7FD0h.  The loader patches
 * only its private RAM copies to JP here; the canonical image and ROM retain
 * their mapper-specific implementation.  CHGBNK's public contract permits
 * only AF to change.  A bank whose segment has bit 7 set is not resident: it
 * shares a window segment with the other such banks and is read into it from
 * the canonical image, through the retained disk driver, when selected. */
RAM_CHGBNK:
	cp	7
	ret	nc
	push	hl
	push	de
	push	bc
	ld	c,a
	ld	hl,KERNEL_SEGMENTS	/* (within one page, see below) */
	add	a,l
	ld	l,a
	ld	a,(hl)
	bit	7,a
	call	nz,RAM_LOAD_BANK
	ld	(KERNEL_BANK),a	/* What the kernel slot shows in page 1. */
	call	0xF21E	/* Mapper PUT_P1, fixed page-3 entry. */
	pop	bc
	pop	de
	pop	hl
	ret

/* Put bank C in the window, A = 80h + window segment; return A = window. */
RAM_LOAD_BANK:
	and	0x7F
	ld	b,a
	ld	hl,KERNEL_WINDOW_BANK
	ld	a,c
	cp	(hl)
	ld	a,b
	ret	z	/* Already there. */
	ld	(hl),c
	dec	hl	/* No current bank while the window is */
	ld	(hl),0	/* read: the hook gateways see it. */
	ld	hl,0	/* The window is read through page 2: a */
	add	hl,sp	/* caller with the stack below page 3 */
	ld	a,h	/* (BASIC, a program) gets the stack */
	cp	0xC0	/* of this file, idle when the stack */
	jr	nc,lb_stack	/* in use is not in page 3. */
	ld	sp,BIOS_STACK
lb_stack:
	push	hl
	exx	/* The driver may use any register. */
	ex	af,af
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	push	iy
	ex	af,af
	exx
	xor	a	/* The spinner of the first start, */
	call	RDCMD	/* while there is one (messages.c). */
	call	0xF227	/* Mapper GET_P2. */
	push	af
	ld	a,b
	call	0xF224	/* PUT_P2: the window, seen at 8000h. */
	push	bc
	ld	a,c
	rrca
	rrca
	rrca	/* 32 sectors per bank (a bank is 0-6) */
	ld	hl,(KERNEL_SOURCE_SECTOR)
	add	a,l
	ld	e,a
	adc	a,h
	sub	e
	ld	d,a
	ld	iy,(KERNEL_DRIVER_SLOT-1)	/* IYh: the slot */
	ld	a,(KERNEL_DRIVER_MEDIA)
	ld	c,a
	ld	b,32
	ld	a,(KERNEL_SOURCE_UNIT)
	ld	hl,0x8000
	ld	ix,0x4010	/* DSKIO of the retained Disk ROM, */
	or	a	/* carry clear: read. */
	call	0x1C	/* (the driver may enable interrupts) */
	xor	a	/* No "AB": a reset must not start */
	ld	(0x8000),a	/* this copy as a cartridge. */
	ld	hl,0xBFD0	/* Its CHGBNK, as in every RAM copy. */
	ld	(hl),0xC3
	inc	hl
	ld	(hl),+(RAM_CHGBNK)&0xFF
	inc	hl
	ld	(hl),+(RAM_CHGBNK)>>8
	pop	bc
	pop	af
	call	0xF224
	exx
	ex	af,af
	pop	iy
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	ex	af,af
	exx
	pop	hl	/* The caller's stack. */
	ld	sp,hl
	ld	a,b
	ret
CMDWARM:	/* the warm start (0000h): load COMMAND.COM again */
CMDLOAD:
	/* 0005h back to the kernel: the shell pointed it at an entry of its
	 * own high in the TPA (command/c/sh.c, mkentry), which the read below
	 * overwrites; under a DOS 2 disk ROM no reload code of the shell
	 * puts it back first, as it does under a DOS 1 one. */
CMDTOP:
	ld	hl,0	/* (the operand is set at the start) */
	ld	(6),hl
	xor	a
CMDFIRST:
	ld	sp,BIOS_TAB
	ld	(0x80),a
	ld	hl,CMDFCB
	call	CMDREAD
	jr	z,CMDNONE
	ld	a,(RAMAD1)	/* RAM in page 1: the disk ROM may be */
	ld	h,0x40	/* there, as it was when the system */
	call	0x24	/* file was started (ENASLT) */
	ei
	jp	0x100

/* Read the file whose drive and name are at HL to 0100h: Z when it cannot
 * be read.  The FCB is ERRBUF, which only the error messages of the DOS 2
 * path use; everything after the name starts at zero, so the file is read
 * from its start however many times it has been read. */
CMDREAD:
	ld	de,ERRBUF
	push	de
	ld	bc,12
	ldir
	ld	h,d
	ld	l,e
	ld	(hl),b
	inc	de
	ld	c,37-12-1	/* the rest of the 37 bytes */
	ldir
	pop	de
	push	de
	ld	c,_FOPEN
	call	P3BDOS
	pop	ix
	inc	a
	ret	z
	ld	(ix+14),1	/* One-byte records. */
	ld	(ix+15),0
	push	ix
	ld	de,0x100
	ld	c,_SETDTA
	call	P3BDOS
	pop	de
	ld	a,(7)	/* Up to the page of the BDOS jump, */
	dec	a	/* at most: the variables of this */
	ld	h,a	/* file are below it, and COMMAND.COM */
	ld	l,0	/* may be longer than the TPA. */
	ld	c,_RDBLK
	call	P3BDOS
	cp	2	/* 0 = read, 1 = end of file. */
	jr	nc,CMDBAD
	or	1	/* NZ */
	ret
CMDBAD:
	xor	a
	ret

CMDNONE:
	ld	de,CMDMSG
	ld	c,_STROUT
	call	P3BDOS
	ld	c,_DIRIN
	call	P3BDOS
	jr	CMDWARM	/* A key: another disk, maybe. */

CMDFCB:
	.db	0
	.ascii	"COMMAND COM"
CMDMSG:
	.ascii	"COMMAND.COM not found\r\n$"

#if 0
/* Superseded by the single transient copy in overlay.c. */
/* Open MSXDOS.SYS through the bootstrap KBDOS and validate the immutable
 * parts of its disk ABI: seven 16K banks, the ROM header in bank 0 and the
 * DOS3 signature at offset 7Bh.  No kernel service is redirected yet; the
 * flag merely records that the image from which the progressive installer
 * will take banks is usable. */
PROBE_KERNEL:
	xor	a
	ld	(KERNEL_OK),a
	ld	(KERNEL_RAW_OK),a
	ld	a,(0x2D)	/* Preserve the 64 KiB DOS 1 bootstrap unchanged for now. */
	or	a
	ret	z
	ld	de,KERNELFCB
	ld	c,_FOPEN
	call	P3BDOS
	inc	a
	ret	z
	ld	hl,KERNELFCB+16	/* File size must be 0001C000h. */
	ld	a,(hl)
	or	a
	jr	nz,PROBE_CLOSE
	inc	hl
	ld	a,(hl)
	cp	0xC0
	jr	nz,PROBE_CLOSE
	inc	hl
	ld	a,(hl)
	cp	1
	jr	nz,PROBE_CLOSE
	inc	hl
	ld	a,(hl)
	or	a
	jr	nz,PROBE_CLOSE
	ld	a,(KERNELFCB)	/* FCB drive: zero means the current drive. */
	dec	a
	jr	nc,PROBE_DRIVE
	ld	a,0xFF	/* RDABS uses FFh for the current drive. */
PROBE_DRIVE:
	ld	(KERNEL_DRIVE),a
	ld	hl,(KERNELFCB+26)	/* First physical cluster, filled by FOPEN. */
	ld	(KERNEL_CLUSTER),hl
	ld	de,BUFF1
	ld	c,_SETDTA
	call	P3BDOS
	xor	a
	ld	(KERNELFCB+12),a
	ld	(KERNELFCB+32),a
	ld	(KERNELFCB+33),a
	ld	(KERNELFCB+34),a
	ld	(KERNELFCB+35),a
	ld	hl,1
	ld	(KERNELFCB+14),hl	/* One-byte records. */
	ld	hl,0x80	/* Header, including the signature at 7Bh. */
	ld	de,KERNELFCB
	ld	c,_RDBLK
	call	P3BDOS
	cp	2
	jr	nc,PROBE_CLOSE
	ld	hl,BUFF1
	ld	a,(hl)
	cp	'A'
	jr	nz,PROBE_CLOSE
	inc	hl
	ld	a,(hl)
	cp	'B'
	jr	nz,PROBE_CLOSE
	ld	hl,BUFF1+0x7B
	ld	de,KERNEL_SIGNATURE
	ld	b,4
PROBE_SIGNATURE:
	ld	a,(de)
	cp	(hl)
	jr	nz,PROBE_CLOSE
	inc	de
	inc	hl
	djnz	PROBE_SIGNATURE
	ld	a,1
	ld	(KERNEL_OK),a
	call	PREPARE_RAW_KERNEL
PROBE_CLOSE:
	ld	de,KERNELFCB
	ld	c,_FCLOSE
	jp	P3BDOS

/* Establish the raw-disk address of MSXDOS.SYS from its first cluster and the
 * BPB.  FOPEN is used only to discover the file once; all subsequent overlay
 * reads go through RDABS.  This first implementation deliberately requires a
 * 512-byte FAT12 volume and a physically contiguous kernel file. */
PREPARE_RAW_KERNEL:
	ld	de,(D_SECBUF)
	ld	c,_SETDTA
	call	P3BDOS
	ld	a,(KERNEL_DRIVE)
	ld	l,a
	ld	h,1
	ld	de,0
	ld	c,_RDABS
	call	P3BDOS
	or	a
	ret	nz
	ld	ix,(D_SECBUF)
	ld	a,(ix+11)	/* Bytes per sector must be 0200h. */
	or	a
	ret	nz
	ld	a,(ix+12)
	cp	2
	ret	nz
	ld	a,(ix+13)	/* Sectors per cluster. */
	or	a
	ret	z
	ld	(KERNEL_SPC),a
	ld	e,(ix+14)	/* Reserved sectors. */
	ld	d,(ix+15)
	ld	c,(ix+22)	/* Add FAT copies * sectors per FAT. */
	ld	b,(ix+23)
	ld	a,(ix+16)
PREPARE_FATS:
	or	a
	jr	z,PREPARE_ROOT
	ex	de,hl
	add	hl,bc
	ex	de,hl
	dec	a
	jr	PREPARE_FATS
PREPARE_ROOT:
	/* DE now holds reserved + FAT sectors. Root entries / 16 gives its
	 * sector count for 512-byte sectors. */
	ld	l,(ix+17)
	ld	h,(ix+18)
	ld	b,4
PREPARE_ROOT_SHIFT:
	srl	h
	rr	l
	djnz	PREPARE_ROOT_SHIFT
	add	hl,de
	ex	de,hl	/* DE = first data sector. */
	ld	hl,(KERNEL_CLUSTER)
	ld	bc,-2
	add	hl,bc
	ret	nc	/* Invalid cluster 0 or 1. */
	ld	a,(KERNEL_SPC)
	ld	b,a
	ld	a,b	/* Cluster size must be a power of two. */
	dec	a
	and	b
	jr	nz,PREPARE_RAW_FAIL
PREPARE_CLUSTER:
	ld	a,b
	cp	1
	jr	z,PREPARE_BASE_READY
	add	hl,hl
	srl	b
	jr	PREPARE_CLUSTER
PREPARE_BASE_READY:
	/* The loop above shifted by log2(SPC). */
	add	hl,de
	ld	(KERNEL_SECTOR),hl
	ld	de,0
	call	RAW_KERNEL_SECTOR
	ret	nz
	ld	hl,(D_SECBUF)
	ld	a,(hl)
	cp	'A'
	ret	nz
	inc	hl
	ld	a,(hl)
	cp	'B'
	ret	nz
	ld	bc,0x7A	/* From offset 1 to signature offset 7Bh. */
	add	hl,bc
	ld	de,KERNEL_SIGNATURE
	ld	b,4
PREPARE_RAW_SIGNATURE:
	ld	a,(de)
	cp	(hl)
	ret	nz
	inc	de
	inc	hl
	djnz	PREPARE_RAW_SIGNATURE
	ld	a,1
	ld	(KERNEL_RAW_OK),a
	ret
PREPARE_RAW_FAIL:
	xor	a
	ret

/* Read one 512-byte sector from the contiguous kernel image.
 * Entry: DE = sector index within MSXDOS.SYS.  Destination: (D_SECBUF).
 * Return: A = RDABS status. */
RAW_KERNEL_SECTOR:
	ld	hl,(KERNEL_SECTOR)
	add	hl,de
	ex	de,hl
	ld	a,(KERNEL_DRIVE)
	ld	l,a
	ld	h,1
	ld	c,_RDABS
	jp	P3BDOS

KERNEL_SIGNATURE:
	.ascii	"DOS3"
KERNELFCB:
	.db	0
	.ascii	"MSXDOS  SYS"
	.ds	25
#endif

/* The BIOS character I/O  routines  follow.  These  are  fairly  simple */
/* because  all  they  really do is call the disk ROM, which has suitable entry */
/* points for the BIOS routines. */

CONST:
	ld	hl,KCONST
	jr	BIOS

CONIN:
	ld	hl,KCONIN
	jr	BIOS

CONOUT:
	ld	hl,KCONOUT
	jr	BIOS

LIST:
	ld	hl,KLIST
	jr	BIOS

PUNCH:
	ld	hl,KPUNCH
	jr	BIOS

READER:
	ld	hl,KREADER
	jr	BIOS

LISTST:
	ld	hl,KLISTST

BIOS:
	ld	(BIOS_SP),sp	/* Save user's stack and switch to */
	ld	sp,BIOS_STACK	/* stack in page 3. */

	call	GO_BIOS

	ld	sp,(BIOS_SP)	/* Restore user's stack. */
	ret

/* This is the routine entered for the disk BIOS  functions,  which  are */
/* not  supported. They return errors where possible but otherwise just return. */
/* No CP/M program calling one of these is going to work in  any  sensible  way */
/* anyway. */

DISK:
	xor	a
	ld	l,a	/* HL = 0 => error from SELDSK function. */
	ld	h,a
	dec	a	/* A = FF => error from read/write. */
	ret

/* When a program does a BDOS call, it calls location 5. This contains a */
/* jump to another jump at an address of the form xx06 (for CP/M compatibility) */
/* which then jumps to here. This code can then call the KBDOS. */

/* If  a  user's  disk error routine is defined and a disk error occurs, */
/* then it is likely to want to do character I/O calls. Thus  this  entry  code */
/* has  to be re-entrant for at least the direct console I/O function, although */
/* no steps are taken to prevent an attempted re-entry of other functions.  The */
/* reason  they  may  not  work  is  that another disk error could occur. It is */
/* inadvisable to call even the other character  functions  re-entrantly  since */
/* these can still result in a disk error through re-direction and so on. */

/* During a BDOS call, the ABORT routine may be jumped  to.   This  gets */
/* jumped  to  with  an  error  code  in A from somewhere within the mysterious */
/* depths of the KBDOS.  When  this  happens,  the  user's  abort  routine  (if */
/* defined) is called also with the error code in A. If that returns, then  the */
/* error  code  (which may have been modified) is stored in the ERROR variable. */
/* If it chooses not to return, then ERROR is zero because it is zeroed  before */
/* calling  a  transient program. ERROR2 is treated similarly, but contains the */
/* secondary error code. */

/* In order to ensure that the user's routine is called in a state where */
/* he  may  return  or  may  continue,  the  user's  error routine is called by */
/* patching the 'RET' at the end of the BDOS return code to a NOP, so execution */
/* falls  through to the code below which does the actual calling. This ensures */
/* that the stack etc. is OK. */

/* When the KBDOS performs a read or write, it uses the segments defined */
/* by  the  variables  P0_TPA..P3_TPA.  These  are set up when a stack switched */
/* occurs (ie. when the BDOS is called non-reentrantly) but not at other times. */
/* On  return,  the  paging  will always by set up to P0_TPA..P3_TPA. On return */
/* from a re-entrant call from a disk error routine therefore the  paging  will */
/* be set up to the paging state when the BDOS was first called. */

/* For all calls, all other parameters must either be in registers or in */
/* page 3 RAM. Since many BDOS calls pass pointers etc.,  the  items  that  are */
/* pointed to are copied to a page 3 buffer, and pointers to this buffer passed */
/* to  the  KBDOS.   The   things   which   are   copied   are   FCBs,   ASCIIZ */
/* drive/path/filename  strings,  File  Info  Blocks and strings to be printed. */
/* Since the latter is of arbitrary length, a little print  string  routine  is */
/* implemented here. */

/* All  other copied data structures are 64 bytes or less, although some */
/* functions require more than one thing to be copied. */

/* A few functions alter the values of IX and IY. These are pushed  onto */
/* the  stack  immediately  before the return address when calling the function */
/* routines, and so these functions can change them in a slightly naughty way. */

/* On every BDOS call, the fixed page 3 variable  LOAD_FLAG  is  set  to */
/* zero.  This  is  used by COMMAND.COM and specially-written programs to check */
/* whether it was loaded from COMMAND.COM or MSX-DOS.SYS. */

L_BDOS:
	ld	(L_A_SAVE),a	/* Save A parameter to function. */
	ld	a,(ENTERS)	/* Get re-entrancy count. */
	inc	a	/* First entry? */
	ld	(ENTERS),a
	jr	z,BDOS05
	ld	(BIOS_SP),sp
	ld	sp,BIOS_STACK-100
	push	hl
	push	bc
	ld	hl,(BDOS_STACK)
	ld	bc,(BIOS_SP)
	or	a
	sbc	hl,bc
	jr	c,BDOS02
	ld	bc,BDS_SZ
	sbc	hl,bc
	ccf
BDOS02:
	pop	bc
	pop	hl
	ld	sp,(BIOS_SP)
	jr	nc,BDOS10
	xor	a
	ld	(ENTERS),a
BDOS05:

	ld	(LOAD_FLAG),a	/* Gets set to 0 on every BDOS call. */
	ld	(BDOS_SP),sp
	ld	sp,(BDOS_STACK)

BDOS10:
	ex	af,af	/* Save alternate register set, as the KBDOS */
	push	af	/* doesn't. */
	exx	/* Save BDOS parameters in alternate registers. */
	push	hl
	push	de
	push	bc
	ld	hl,(SP_SAVE)	/* Save SP_SAVE for re-entrancy reasons. */
	push	hl
	push	ix	/* A couple of routines below change the values */
	push	iy	/* of these saved IX and IYs. */
	ld	(SP_SAVE),sp	/* Save SP for abort entry. */
	ld	hl,DISK_ERROR	/* Set up disk error handler vector. */
	ld	(KDSK_VECT),hl
	ld	hl,ABORT	/* Set up abort routine vector. */
	ld	(KAB_VECT),hl

	ld	hl,BDOS_DONE	/* Call KBDOS then return to BDOS_DONE. */
	push	hl

	exx	/* Get back BDOS call parameters. */
	push	hl
	push	bc
	push	de
	ld	b,c	/* B = function number to look up. */
	ld	hl,FNTAB	/* HL -> many-to-one dispatch table. */
FNLP:
	ld	e,(hl)	/* Handler address low byte. */
	inc	hl
	ld	d,(hl)	/* Handler address high byte. */
	inc	hl
	ld	a,d
	or	e	/* End of table (0000h)? */
	jr	z,FN_DEF	/* Not found -> default handler (KBDOS). */
FNLP2:
	ld	a,(hl)	/* Get function code (bit 7 = last in group). */
	inc	hl
	ld	c,a	/* Save raw byte (preserve sentinel bit). */
	and	0x7F
	cp	b	/* Matches target function? */
	jr	z,FN_FOUND
	bit	7,c	/* Was this the last code in the group? */
	jr	z,FNLP2	/* No: try the next code. */
	jr	FNLP	/* Yes: try the next group. */
FN_DEF:
	ld	de,L_KBDOS	/* Default: pass through to KBDOS. */
FN_FOUND:
	ld	c,b	/* Restore function number in C. */
	ex	de,hl	/* HL = handler address. */
	pop	de
	pop	bc
	ex	(sp),hl	/* Save routine address, get HL back. */
	.db	0x3E	/* Get A back again. */
L_A_SAVE:
	.db	0
	ret	/* Jump to routine for this function. */

BDOS_DONE:
	ex	af,af	/* Save returned A. */
	.db	0x3E	/* Ensure final 'RET' is set up. */
	.db	0xC9	/* RET */
	ld	(RETPAT),a
	ex	af,af
BDOS_RET:
	.db	0x31	/* LXI SP */
SP_SAVE:
	.dw	0	/* Restore stack pointer. */
	exx	/* Save returned registers. */
	ex	af,af
	pop	iy	/* Restore index registers. */
	pop	ix
	pop	hl
	ld	(SP_SAVE),hl	/* Restore saved value of SP_SAVE. */
	pop	bc	/* Restore saved alternate register set. */
	pop	de
	pop	hl
	exx
	pop	af
	ex	af,af
	push	af

	ld	a,(ENTERS)	/* Switch back to user's stack if */
	dec	a	/* returning from first call. */
	ld	(ENTERS),a
	jp	p,BDOS20

	pop	af	/* Pop AF again over stack switch. */
	ld	sp,(BDOS_SP)
	push	af
BDOS20:
	pop	af	/* Restore A returned from KBDOS. */
	or	a	/* Set flags. */
RETPAT:
	ret	/* Patched to a 'NOP' for abort. */

/* ; */

JP_ABORT:	/* Abort user's BDOS or BIOS call. */
	push	hl
	push	af	/* Save error code. */
	ld	hl,(ABORT_VECT)	/* Get user's abort routine address. */
	ld	a,h
	or	l
	pop	hl	/* H=error code. */
	ld	a,h	/* AF=error code. */
	pop	hl
	.db	0xC4	/* Call user's routine if defined. */
ABORT_VECT:
	.dw	0
	ld	(ERROR),a	/* Save error and re-boot if no user routine or */
	ld	a,b	/* if it returned the error. */
	ld	(ERROR2),a	/* Save secondary error code. */

/* Simulate DOS1 compatible Control-C handler. */

	ld	a,(ERROR)
	or	a
	jr	z,GO_REBOOT

OLD_BREAK:
	ld	hl,(BREAKVECT)
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	jp	(hl)

GO_REBOOT:
	jp	0

/* Macro to define a function group entry in the dispatch table. */
/* Emits: DEFW handler, DEFB fn1..fnN. The dispatcher uses bit 7 of each */
/* code byte as an "end of group" sentinel, so the macro ORs 80H into the */
/* last code. All defined function codes are below 80H, so bit 7 is free. */

FNTAB:	/* Many-to-one dispatch table. */
/* Unknown functions default to KBDOS passthrough. */

/* Codes 1Ch-20h are reserved CP/M-compatibility slots routed to the */
/* BADCPM passthrough; they have no SDK name, so they stay as hex. */
	.dw	FN_CONIN
	.db	_CONIN, _CONOUT, _AUXIN, _AUXOUT, _LSTOUT, _DIRIO, _DIRIN, _INNOE, _CONST, _CPMVER, _SNEXT, _LOGIN, _CURDRV, _SETDTA, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, _VERIFY | 0x80
	.dw	FN_STROUT
	.db	_STROUT | 0x80
	.dw	FN_BUFIN
	.db	_BUFIN | 0x80
	.dw	FN_DSKRST
	.db	_DSKRST | 0x80
	.dw	FN_SELDSK
	.db	_SELDSK | 0x80
	.dw	FN_FOPEN
	.db	_FOPEN, _FCLOSE, _SFIRST, _FDEL, _RDSEQ, _WRSEQ, _FMAKE, _FREN | 0x80
	.dw	FN_ALLOC
	.db	_ALLOC | 0x80
	.dw	FN_RDRND
	.db	_RDRND, _WRRND, _FSIZE, _SETRND, _WRZER | 0x80
	.dw	FN_WRBLK
	.db	_WRBLK, _RDBLK | 0x80
	.dw	FN_GDATE
	.db	_GDATE, _SDATE, _GTIME, _STIME | 0x80
	.dw	FN_DPARM
	.db	_DPARM | 0x80
	.dw	FN_FFIRST
	.db	_FFIRST, _FNEW | 0x80
	.dw	FN_FNEXT
	.db	_FNEXT | 0x80
	.dw	FN_DELETE
	.db	_OPEN, _CREATE, _HTEST, _DELETE, _ATTR, _FTIME | 0x80
	.dw	FN_RENAME
	.db	_RENAME, _MOVE | 0x80
	.dw	FN_HRENAME
	.db	_HRENAME, _HMOVE | 0x80
	.dw	FN_GETCD
	.db	_GETCD, _WPATH | 0x80
	.dw	FN_CHDIR
	.db	_CHDIR | 0x80
	.dw	FN_PARSE
	.db	_PARSE | 0x80
	.dw	FN_PFILE
	.db	_PFILE | 0x80
	.dw	FN_FORK
	.db	_FORK | 0x80
	.dw	FN_JOIN
	.db	_JOIN | 0x80
	.dw	FN_DEFAB
	.db	_DEFAB | 0x80
	.dw	FN_DEFER
	.db	_DEFER | 0x80
	.dw	FN_EXPLAIN
	.db	_EXPLAIN | 0x80
	.dw	FN_DOSVER
	.db	_DOSVER | 0x80
	.dw	FN_ZSTROUT
	.db	_ZSTROUT | 0x80
	.dw	FN_GDRVR
	.db	_GDRVR, _GDLI | 0x80
	.dw	FN_GPART
	.db	_GPART | 0x80
	.dw	FN_CDRVR
	.db	_CDRVR | 0x80
	.dw	FN_MAPDRV
	.db	_MAPDRV | 0x80
	.dw	FN_GETCLUS
	.db	_GETCLUS | 0x80

	.dw	0	/* End of table marker. */

FN_CONIN:
FN_CONOUT:
FN_AUXIN:
FN_AUXOUT:
FN_LSTOUT:
FN_DIRIO:
FN_DIRIN:
FN_INNOE:
FN_CONST:
FN_CPMVER:
FN_SNEXT:
FN_LOGIN:
FN_CURDRV:
FN_SETDTA:
FN_VERIFY:
FN_BADCPM:
	call	L_KBDOS
	ld	a,l	/* Get value to return in A, L. */
	ld	b,h	/* Get value to return in B, H. */
	ret

FN_DSKRST:
	ld	e,0
FN_SELDSK:
	push	de	/* Save drive over call. */
	call	L_KBDOS
	pop	de
	or	a
	ld	a,e
	jr	nz,BAD_DRIVE	/* If drive was good put it at 4 for */
	ld	(4),a	/* CP/M compatibility. */
BAD_DRIVE:
	ld	a,l
	ld	b,h
	ret

FN_STROUT:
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
	call	L_KBDOS
	jr	CPMRET

/* --- STROUT, slow version */

strout_slow:

stro_init__33:
	ld	a,(de)
	inc	de
	cp	ESC
	jr	nz,STROU2__33

	call	ST10__33
	ld	a,(de)
	inc	de
	cp	89
	jr	nz,STROU2__33

	call	ST10__33
	ld	a,(de)
	inc	de
	call	ST10__33
	ld	a,(de)
	inc	de
	call	ST10__33

	jr	stro_init__33

STROU2__33:
	cp	36
	jp	z,CPMRET
	call	ST10__33
	jr	stro_init__33

ST10__33:
	push	de

	ld	e,a
	ld	c,_CONOUT

	call	L_KBDOS
	pop	de

	ret

FN_BUFIN:
	push	de
	ld	a,(de)	/* Copy only the max. length byte at the start. */
	ld	de,BUFF1	/* Use this as the input buffer. */
	ld	(de),a
	call	L_KBDOS
	pop	de	/* Copy the characters back again. */
	ld	a,(de)	/* Copy back the number of characters specified */
	inc	de	/* by the max. length byte+1 for the actual */
	ld	hl,BUFF1+1	/* length byte. Cannot just copy the right */
	ld	c,a	/* number of characters because there is a */
	ld	b,0	/* CR character on the end which may or may */
	inc	bc	/* not be there. */
	ldir

CPMRET:
	xor	a
	ld	b,a
	ld	l,a
	ld	h,a
	ret

FN_ZSTROUT:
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
	call	L_KBDOS
	xor	a
	ret

/* --- ZSTROUT, slow version */

zstr_slow:
	ld	a,(de)	/* Cannot call the KBDOS routine because the */
	inc	de	/* string may be any length so cannot be */
	or	a
	ret	z
	push	de
	ld	e,a
	ld	c,_CONOUT
	call	L_KBDOS
	pop	de
	jr	zstr_slow

/* Most of the CP/M file functions involve copying  FCBs  backwards  and */
/* forwards.   For  the sequential operations, 33 bytes need to by copied.  For */
/* the random operations, 36 bytes need to be copied.  For the MSX-DOS 1  block */
/* operations, either 36 or 37 bytes need to be copied depending on whether the */
/* block size is greater than 63 bytes or not respectively. */

FN_ALLOC:
	call	FUNC_WITH_IXIY
	ld	a,c	/* Return sectors/cluster in A, not C. */
	ld	c,(ix+2)	/* Return sector size. */
	ld	b,(ix+3)
	ret

FN_DOSVER:
	call	FUNC_WITH_IXIY
	ld	de,(VERNUM)
	ret

FN_GPART:
/* Needs CALL (can't use JP) due to how FUNC_WITH_IXIY manages stack */
	call	FUNC_WITH_IXIY
	ret

FUNC_WITH_IXIY:
	exx
	pop	bc
	pop	hl	/* Get return address, and pop off the saved */
	pop	de	/* values of IX and IY. */
	pop	de
	push	hl
	push	bc
	exx
	call	L_KBDOS	/* Call KBDOS, which returns stuff in IY & IX. */
	exx	/* Save returned values. */
	pop	bc
	pop	hl	/* Get the return address again. */
	push	ix	/* Push new 'saved' IX and IY values. */
	push	iy
	push	hl
	push	bc
	exx
	ret

FN_FOPEN:
FN_FCLOSE:
FN_SFIRST:
FN_FDEL:
FN_RDSEQ:
FN_WRSEQ:
FN_FMAKE:
FN_FREN:
	ld	a,33	/* Ordinary FCBs are 33 bytes long. */
	.db	0x21	/* Skip 36 byte FCB entry point. */

/* ; */

FN_RDRND:
FN_WRRND:
FN_FSIZE:
FN_SETRND:
FN_WRZER:
	ld	a,36	/* Random FCBs are 36 bytes long. */

	push	de	/* Save pointer to user's FCB. */
	exx	/* Save parameters to BDOS call. */
	pop	hl	/* HL -> user's FCB. */
	ld	c,a
	ld	b,0	/* BC = number of bytes in FCB. */

RW:	/* HL->user's FCB, BC=length, '=other params. */
	push	hl	/* Save it again for after the KBDOS call. */
	push	bc	/* Save number of bytes in FCB. */
	ld	de,BUFF1	/* Copy to buffer. */
	push	de
	ldir
	exx	/* Get back other parameters. */
	pop	de	/* DE -> FCB in page 3. */
	push	de
	call	L_KBDOS
	exx	/* Save return parameters, */
	pop	hl	/* HL -> FCB in page 3. */
	pop	bc	/* Get number of bytes in FCB to copy. */
	pop	de	/* Get pointer to user's FCB. */
	ldir	/* Copy FCB back again. */
	exx	/* Get returned values. */
	ld	a,l
	ld	b,h
	ret

FN_WRBLK:
FN_RDBLK:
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

FN_GDATE:
FN_GTIME:
FN_SDATE:
FN_STIME:
	call	L_KBDOS
	ld	a,c	/* Return day in A. */
	ret

FN_DPARM:
	push	de	/* Save buffer pointer. */
	ld	de,BUFF1
	call	L_KBDOS	/* Get disk parameters into BUFF1. */
	ex	de,hl	/* HL -> disk parameters. */
	pop	de	/* DE -> user's buffer. */
	push	de	/* Return original DE un-corrupted. */
	ld	bc,32
	ldir	/* Copy disk parameters to user's buffer. */
	pop	de
	ret

FN_FFIRST:
FN_FNEW:
	call	Q_COPYDE	/* Copy string or FIB at DE. */
	call	c,COPYHL	/* Copy string at HL if DE -> FIB. */
	ret	nz	/* Return if error. */

FN_FNEXT:
	push	ix
	pop	hl	/* HL -> user's FIB. */
	push	hl
	ld	de,BUFF2	/* DE -> buffer for FIB. */
	push	bc
	ld	bc,64
	ldir	/* Copy user's FIB for FNEXT. */
	pop	bc

	call	_KBDOS
	pop	de	/* DE -> user's FIB space (IX will be returned */
	ld	hl,BUFF2	/* pointing here because the BDOS entry code */
	ld	bc,64	/* preserves IX). */
	ldir	/* Copy FIB to user's space. */
	ret	/* Error from function not corrupted. */

FN_RENAME:
FN_MOVE:
	call	COPYHL	/* Copy new filename into BUFF3. */
	ld	hl,BUFF3	/* Copy string at (DE), HL -> other string. */

FN_DELETE:
FN_ATTR:
FN_FTIME:
FN_OPEN:
FN_CREATE:
FN_HTEST:
	ex	af,af	/* Save parameter passed in A. */
	push	de	/* Save pointer to user's FIB. */
	call	Q_COPYDE	/* Copy FIB or string at DE. */
	push	af	/* Save FIB/string copied flag (Cy => FIB). */
	ex	af,af	/* Get back the user's A. */
	call	_KBSDE	/* Sets DE -> string, HL preserved. */
	ex	af,af	/* Save the error code. */
	exx	/* Save the returned registers. */
	pop	af	/* Cy set => FIB copied, must copy back. */
	pop	de	/* DE -> user's FIB. */
	jr	nc,XRET	/* Return with error code if not FIB function. */

	ld	hl,BUFF1	/* HL -> Updated FIB. */
	ld	bc,64
	ldir	/* Update user's FIB. */
XRET:
	ex	af,af	/* Get back error code. */
	exx	/* Get back the returned registers. */
	ret

FN_HRENAME:
FN_HMOVE:
	ex	af,af	/* Save parameter passed in A. */
	call	COPYHL	/* Copy new filename into BUFF3. */
	ex	af,af

/* The _KBDOS entry point points the registers at the buffers that  FIBs */
/* and strings have been copied too, and falls through to KBDOS. This then does */
/* the actual calling of the real KBDOS. */

_KBDOS:
	ld	ix,BUFF2	/* IX -> buffer possibly containing FIB. */
	ld	hl,BUFF3	/* HL -> buffer possibly containing string. */
_KBSDE:
	ld	de,BUFF1	/* DE -> buffer containing FIB or string. */

FN_TERM0:
FN_RDABS:
FN_WRABS:
FN_CLOSE:
FN_ENSURE:
FN_DUP:
FN_READ:
FN_WRITE:
FN_SEEK:
FN_IOCTL:
FN_HDELETE:
FN_HATTR:
FN_HFTIME:
FN_GETDTA:
FN_GETVFY:
FN_CHKCHR:
FN_FLUSH:
FN_TERM:
FN_FORMAT:
FN_RAMD:
FN_BUFFER:
FN_FILES:
FN_ASSIGN:
FN_ERROR:
FN_GENV:
FN_SENV:
FN_FENV:
FN_DSKCHK:
FN_REDIR:
FN_FOUT:
FN_RDDRV:
FN_WRDRV:
FN_RALLOC:
FN_DSPACE:
FN_LOCK:
FN_Z80MODE:

FN_BADFN:	/* Undefined functions go straight through. */
L_KBDOS:
KERNEL_BDOS_JUMP:
	jp	GO_BDOS	/* Call the KBDOS in kernel page-0 and */
/* return with the KBDOS results. */

FN_PARSE:
	push	de
	call	COPYDE	/* Copy path string. */
	pop	de
FN_GETCD:
FN_WPATH:
	ex	de,hl	/* HL -> user's buffer. */
	push	hl
	ld	de,BUFF1	/* KBDOS puts it's string here. */
	or	a
	sbc	hl,de	/* HL = offset from BUFF1 to user's buffer. */
	push	hl
	push	de	/* Save BUFF1 address. */
	call	L_KBDOS	/* Get the string to BUFF1. */
	exx	/* Save the returned registers. */
	pop	hl	/* BUFF1. */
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

FN_PFILE:
	push	hl	/* Save pointer to user's buffer twice. */
	push	hl
	ld	l,e	/* Save user's string pointer in HL. */
	ld	h,d
	call	COPYDE	/* Copy filename string to BUFF1. */
	ld	de,BUFF1	/* Calculate offset from BUFF1 to user's string. */
	or	a
	sbc	hl,de
	ex	(sp),hl	/* Save offset, get pointer to buffer. */
	push	hl	/* Save pointer again. */
	call	_KBDOS	/* Get the parsed filename to BUFF3. */
	exx	/* Save the returned registers. */
	pop	de	/* Get pointer to user's buffer. */
	ld	bc,11	/* 11 bytes in buffer. */
	ld	hl,BUFF3	/* Copy the updated filename buffer to the */
	ldir	/* user's buffer. */
	exx
	pop	hl	/* Get offset to user's string, & point pointer */
	add	hl,de	/* to terminating character there. */
	ex	de,hl
	pop	hl	/* Return the original pointer to user's buffer. */
	ret	/* Return with BC and error code intact. */

FN_FORK:
	ld	hl,0	/* Zero returned main and secondary error code. */
	ld	(ERROR2),hl
	jr	L_KBDOS	/* Do a KBDOS fork. */

FN_CHDIR:
	call	COPYDE	/* Copy string to BUFF1. */
	jr	_KBSDE

FN_JOIN:
	call	L_KBDOS	/* Do a KBDOS join. */
	ld	bc,(ERROR2)	/* B=error code, C=secondary error code. */
	ld	hl,0	/* Zero them just in case. */
	ld	(ERROR2),hl
	ret	/* With error code from KBDOS. */

FN_EXPLAIN:
	push	de	/* Save pointer to user's buffer. */
	ld	de,ERRBUF	/* Get message to here. */
	call	L_KBDOS
	ex	de,hl	/* HL -> message in ERRBUF. */
	pop	de	/* DE -> user's buffer. */
	push	de
	push	bc	/* Save returned B. */
	ld	bc,64	/* Copy all bytes of message buffer back. */
	ldir
	pop	bc	/* Return B as returned from the function. */
	pop	de	/* Return DE -> message in user's buffer. */
	ret	/* Error code un-corrupted. */

FN_DEFAB:
	ld	(ABORT_VECT),de	/* Save address of user's abort */
/* routine. */

	ld	a,(TPA_PAGE)	/* Cancel any setting of MSX-DOS 1.0 */
	ld	h,a	/* compatible control-C handler: its */
	ld	l,BRK_ERRV	/* vector is in the BDOS jump block. */
	ld	(BREAKVECT),hl
	ld	(hl),+(GO_REBOOT)&0xFF
	inc	hl
	ld	(hl),+(GO_REBOOT)>>8
	xor	a

	ret	/* Return with no error. */

FN_DEFER:
	ld	(DISK_VECT),de	/* Save address of user's disk error */
/* routine. */

	ld	a,(TPA_PAGE)	/* Cancel any setting MSX-DOS 1.0 */
	ld	h,a	/* compatible disk-error handler: */
	ld	l,DSK_ERRV	/* its vector is in the BDOS jump */
	ld	(DISKVECT),hl	/* block too. */
	ld	(hl),+(DSK_ERR)&0xFF
	inc	hl
	ld	(hl),+(DSK_ERR)>>8
	xor	a

	ret	/* Return with no error. */

/* @DOSVER:CALL	KBDOS		; Get KBDOS version number. */
/* LD	D,VERSION##	; Return MSX-DOS.SYS version too. */
/* LD	E,RELEASE##+(RELEASE##/256)*16 */
/* RET */

FN_GETCLUS:
	push	hl	/* The buffer has the high word of the */
	call	TO_BUFF3	/* cluster number, on FAT32. */
	pop	hl
	ld	b,16
	jr	_RUN_AND_COPY

FN_GDRVR:
FN_GDLI:
	ld	b,64

_RUN_AND_COPY:
	push	hl
	push	bc
	ld	hl,BUFF3
	call	GO_BDOS
	pop	bc
	pop	hl
	or	a
	ret	nz
	push	hl
	ex	de,hl
	ld	c,b
	ld	b,0
	ld	hl,BUFF3
	ldir
	pop	hl
	ret

/* Copy the 64 bytes at HL to BUFF3, and return HL = BUFF3.  Preserves the */
/* other registers but the flags. */

TO_BUFF3:
	push	de
	push	bc
	ld	de,BUFF3
	ld	bc,64
	ldir
	pop	bc
	pop	de
	ld	hl,BUFF3
	ret

FN_CDRVR:
	call	TO_BUFF3

	exx
	pop	hl	/* Get return address, and pop off the saved */
	pop	de	/* values of IX and IY. */
	pop	de
	push	hl
	exx
	push	iy
	call	L_KBDOS	/* Call KBDOS, which returns stuff in IY & IX. */
	pop	iy
	exx	/* Save returned values. */
	pop	hl	/* Get the return address again. */
	push	ix	/* Push new 'saved' IX and IY values. */
	push	iy
	push	hl
	exx
	ret

FN_MAPDRV:
	call	TO_BUFF3
	jp	L_KBDOS

/* These miscellaneous routines do various copying operations needed  by */
/* the MSX-DOS 2 functions. */

/* ?COPYDE copies either a FIB or a string at DE to BUFF1. If a string, then  a */
/* check  is  made that the string is not too long, and an error is returned if */
/* it is. If a FIB is copied, then an error code is not returned but the  carry */
/* is returned set. */

/* COPYDE  always copies a FIB to BUFF1 from DE, and returns with the carry set */
/* as described above. */

/* COPYHL always copies a string from HL to BUFF3 and returns an error code. */

Q_COPYDE:	/* Copies string or FIB at DE to BUFF1. */
	ld	a,(de)	/* FIB? */
	inc	a
	jr	nz,CDE10	/* Copy a string if not. */

COPYDE:
	push	hl
	push	bc
	ex	de,hl	/* HL -> FIB/string. */
	ld	de,BUFF1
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
	ld	de,BUFF1	/* Copy string to here. */
	ld	b,LEN1
	call	STRCPY
	pop	bc
	pop	hl
	ret

COPYHL:	/* Copies the string at HL to BUFF3. */
	push	de
	push	bc
	ld	de,BUFF3
	ld	b,LEN3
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
	ret	z	/* Return with no error & NC if end of string. */

	djnz	STRCPY	/* Else copy up to 64 bytes. */
	ld	a,E_PLONG	/* String too long if null not encountered. */
	ret	/* Still NC. */

/* This is MSX-DOS.SYS's abort routine, which  calls  the  user's  abort */
/* routine  and then aborts the program by jumping to 0 if it returns or is not */
/* defined. */

/* In order to call the  user's  routine,  the  original  BDOS  call  is */
/* returned from, but the 'RET' at the end is patched to a NOP so that it drops */
/* through into the code to call the user's routine.   This  ensures  that  the */
/* user's  routine is entered in a state where the user does not have to return */
/* (ie. on the user's stack and with the alternate register set preserved etc.) */

ABORT:
	push	af	/* Save error code. */
	ld	a,(ENTERS)	/* In a BDOS call? */
	inc	a
	jr	z,ABIOS	/* Go if not (BIOS call). */

	xor	a	/* Patch out the 'RET' instruction in the BDOS */
	ld	(RETPAT),a	/* return code to call user abort routine. */
	ld	(ENTERS),a	/* Switch back to user's stack on return. */
	pop	af	/* Get back error code. */
	jp	BDOS_RET

ABIOS:
	pop	af	/* Get back error code. */
	ld	sp,(BIOS_SP)	/* Jump to user's abort routine on his BIOS */
	jp	JP_ABORT	/* stack. */

/* This is the disk error handler routine, which is  always  defined  as */
/* long  as MSX-DOS.SYS is running. It is patched into the disk error vector at */
/* startup and is the routine that normally  prints  out  'Abort,  Retry'  type */
/* messages when a low-level disk error occurs. */

/* The  transient  program  can  define it's own disk error routine by a */
/* BDOS call that is handled by  MSX-DOS.SYS  (not  KBDOS).  Thus  it  is  this */
/* routines job also to call the user's routine. */

/* On entry from KBDOS, A=error code. */
/* B=logical drive number. */
/* C=flags: b0 => read/write error. */
/* b1 => ignore OK/ ignore dangerous. */
/* b2 => normal/auto-abort error (eg. .IFAT) */
/* b3 => sector number in DE is valid. */
/* DE=logical sector number or error (if bit 3,C=1). */

/* On return to KBDOS, A=1, 2 or 3 for Abort, Retry, Ignore (any other aborts). */
/* Any registers (including alternates) may be corrupted. */
/* On entry to the user's routine, The registers are set up as above. */
/* On  return  from  the user's routine, the registers are set up as above with */
/* the addition that A=0 => use the default error handling. */

DISK_ERROR:
	push	af	/* Save error on SP for user's */
	ex	af,af	/* routine. */
	push	af
	push	bc	/* Save drive in B, flags in C. */
	ld	hl,(DISK_VECT)	/* Get user's error routine address. */
	ld	a,h
	or	l	/* Defined? */
	call	nz,JP_USERS	/* Go if yes (restores error code first). */
	pop	bc	/* Restore saved drive and flags in BC. */
	ex	af,af
	pop	af	/* Restore saved old error code in A'. */
	ex	af,af
	pop	hl	/* Restore error code in H. */
	or	a	/* User's routine defined & returned a result? */
	ret	nz	/* Return it to KBDOS if yes. */

/* Pass control through old DISKVECT interface. */

/* Entry:    A' = Old error code (passed to DISKVECT in C) */
/* H  = New error code (passed to DISKVECT in A') */
/* B  = Drive number (decremented & passed to DISKVECT in A) */
/* C  = New Flags (passed to DISKVECT in B) */
/* DE  = Sector number (passed to DISKVECT in DE) */

	ld	a,h
	ex	af,af	/* A':= new error code */
	push	bc	/* Save drive number for routine */
	ld	b,c	/* B := flags */
	ld	c,a	/* C := MSX-DOS 1.0 error flag */

	ld	hl,(DISKVECT)
	ld	a,(hl)	/* Get the address of the user's */
	inc	hl	/* disk error handler routine. */
	ld	h,(hl)
	ld	l,a

	pop	af	/* Get drive number back */
	dec	a	/* A := drive number (0=>A: etc) */

	call	JPHL	/* Call the user's disk error handler. */

	ld	a,3	/* Translate the action code */
	sub	c	/* for the KBDOS values. */
	ret

/* Entry:    A  = Drive number (0=A:,1=B: etc) */
/* C  = Old error code */
/* A' = New error code */
/* B  = New Flags - b0 set => writing */
/* b1 set => ignore not recommended */
/* b2 set => auto-abort error */
/* b3 set => sector number is valid */
/* DE = Sector number */

/* Results:  C = 0 => Ignore */
/* 1 => Retry */
/* 2 => Abort */

DSK_ERR:
	ld	c,b	/* Set flags */
	inc	a
	ld	b,a	/* Set drive number */
	push	bc	/* Save drive and flags. */
	ex	af,af
	ld	b,a	/* B=error number. */
	ex	af,af
	ld	de,ERRBUF	/* Point to buffer for error message. */
	ld	c,_EXPLAIN	/* Function number. */
	call	L_BDOS	/* Get error message. */
	call	CRLF	/* Print new line and error message. */
	push	de
	ld	a,__PRERR	/* Print a message first (null in English). */
	call	DMSG
	pop	de
	call	DSTR	/* Print actual error message. */
	pop	bc	/* Get back flags. */
	push	bc	/* Save drive and flags again. */

	ld	a,__READING	/* In case reading. */
	rr	c	/* b0 (read/write) -> carry */
	adc	a,0	/* A = __READING + carry = __WRITING if writing */
RDERR:
	call	DMSG	/* Print 'reading' or 'writing' message. */
	ld	a,__DRIVE	/* Print 'drive'. */
	call	DMSG
	pop	bc	/* Get drive. */
	ld	a,b
	add	a,65-1	/* Convert to upper case letter and print it. */
	call	OUTCH
	ld	a,__ARIDRV	/* Print message after drive (':' in English). */
	call	DMSG

	call	CRLF
	bit	2,c	/* If an 'auto abort' error (eg. .IFAT) then */
	ld	l,1	/* return A=1 for Abort without giving an */
	jr	nz,DERRET	/* Abort, Retry prompt. */

ERRLOOP:
	ld	a,__AR	/* Assume 'Abort, Retry' message. */
	bit	1,c
	jr	nz,ABRET	/* Go if ignore not recommended. */

	ld	a,__ARI	/* Else include ignore option. */
ABRET:
	call	DMSG	/* Print message, flags in C preserved. */
	call	INCH	/* Get a keypress in H. */
	ld	l,0	/* L=0 initially => abort. */
	ld	a,__ABORT
	call	ARITEST	/* Test for abort character. */
	ld	a,__RETRY
	call	nc,ARITEST	/* Test for retry character. */
	ld	a,__IGNORE
	call	nc,ARITEST	/* Test for ignore character. */
	jr	nc,ERRLOOP	/* If invalid character, then re-print message. */

DERRET:
	ld	a,3
	sub	l
	ld	c,a	/* Return with the MSX-DOS1 response in C. */
	ret

JP_USERS:
	ex	af,af	/* Restore error code. */
JPHL:
	jp	(hl)	/* Jump to user's disk error routine. */

/* This  little  subroutine takes a message number in A and tests to see if the */
/* character in H is in the appropriate string.  This is used to test to see if */
/* the character in H is an appropriate one for Abort, retry or Ignore. */

/* B, DE and AF are corrupted, and the carry is set on return if the  character */
/* was in the string. Also L is returned incremented (this is the code returned */
/* to the KBDOS). */

ARITEST:
	inc	l	/* Return with L incremented. */
	call	MESSAGE	/* DE -> string containing valid characters. */
ARIT10:
	ld	a,(de)
	or	a
	ret	z	/* Return with C clear if end of string. */

	inc	de
	cp	h	/* Character in string. */
	jr	nz,ARIT10	/* Compare with next if not. */
	scf	/* Else return with carry set. */
	ret

/* DERR  below  takes  an  error  number in B and prints the appropriate */
/* error message, without a CR,LF on the end. DERRM is similar, but on entry DE */
/* already points to the message. */

/* DERRM  may  be  called  whilst  the  normal  BDOS  routine is not yes */
/* callable, and so it must only call OUTCH which in  this  case  goes  through */
/* F37D. DERR is OK since the BDOS is set up properly when it is called. */

DERR:
	ld	de,ERRBUF	/* Point DE to buffer for message. */
	ld	c,_EXPLAIN	/* C=function code to get error message. */
	call	L_BDOS	/* Attempt to get a message for the error. */

DERRM:
	push	de	/* Save message pointer. */
	call	CRLF
	ld	a,__SPLATS
	call	DMSG	/* Print '***' before message. */
	pop	de
	call	DSTR	/* Print actual message. */
	ld	a,__EREND	/* Print a string after message. */

/* DMSG below takes a message number in A  and  prints  the  appropriate */
/* message. DSTR prints the 0 terminated string at (DE). A 1 character in the */
/* string is a conditional line break: it is printed as a CRLF if the current */
/* screen width is 40 characters or less, or as a single space otherwise. */

DMSG:
	call	MESSAGE	/* Point DE at message whose code is in A. */

DSTR:
	ld	a,(de)	/* Get character from message. */
	inc	de
	or	a
	ret	z	/* Return if end of string. */

	cp	1	/* A 1 character is a conditional line break: */
	jr	nz,DSTR10	/* printed as a CRLF if the screen is 40 */
	ld	a,(LINLEN)	/* columns or less, as a single space */
	cp	40+1	/* otherwise. */
	ld	a,32
	jr	nc,DSTR10
	call	CRLF
	jr	DSTR

DSTR10:
	call	OUTCH	/* Print character. */
	jr	DSTR

/* This  routine  takes a message number in A and returns DE pointing to */
/* the message, which is terminated by a 0. B and A are corrupted. */

MESSAGE:
	ld	b,a	/* B=message number. */
#ifdef NO_J_MSG
	ld	de,MESSAGES+2	/* Point DE to messages table. */
#else
	xor	a
	ld	de,0x1100	/* See if Kanji driver is active. */
	call	0xFFCA	/* FCALL */
	ld	de,MESSAGES+2	/* Point DE to messages table. */
	or	a
	jr	z,ank_msg
	ld	a,(MFLAGS)
	and	8
	jr	nz,ank_msg
	push	hl
	ex	de,hl
	dec	hl
	ld	d,(hl)
	dec	hl
	ld	e,(hl)
	add	hl,de
	ex	de,hl
	pop	hl
ank_msg:
#endif
	inc	b	/* For first time round. */

GMSG10:
	dec	b	/* Message found? */
	ret	z	/* Return with DE pointing to message if yes. */

GMSG20:
	ld	a,(de)
	inc	de	/* Else find end of message. */
	or	a
	jr	z,GMSG10	/* Test again with DE -> next message. */

	jr	GMSG20

/* INCH waits for a key to be pressed, and returns it's ASCII  value  in */
/* A,  without  corrupting  BC.  It  first  gobbles  up any characters that are */
/* waiting to be read (ie.  flushes  the  keyboard  buffer)  before  reading  a */
/* keypress.   It is called when prompting for the insertion of the COMMAND.COM */
/* disk and for Abort, Retry disk error prompting. */

INCH:
	push	bc

IN10:
	ld	c,_CONST	/* See if a key has already been pressed. */
	call	L_BDOS
	push	af

	ld	c,_INNOE	/* Get a keypress anyway. */
	call	L_BDOS
	ld	h,a	/* Return it in H. */

	pop	af	/* If a character was ready then read another */
	jr	nz,IN10	/* (this flushes the keyboard buffer) */

	ld	a,h
	cp	32	/* Echo it if a printing character. */
	call	nc,OUTCH
	pop	bc	/* End with a CRLF. */

/* OUTCH  takes  a character in A and prints it, corrupting only A. CRLF */
/* prints a carriage return followed by a line feed. Guess what SPACE does. */

CRLF:
	ld	a,CR	/* Output a CR followed by an LF. */
	call	OUTCH
	ld	a,LF
	jr	OUTCH

SPACE:
	ld	a,32

OUTCH:
	push	hl
	push	de
	push	bc
	ld	e,a
	ld	c,_CONOUT
	.db	0xCD	/* This CALL either points to F37D (initially) */
OVEC:
	.dw	P3BDOS	/* or to the normal BDOS entry. */
	pop	bc
	pop	de
	pop	hl
	ret

/* The variable declarations for MSX-DOS.SYS  are  here.  They  are  not */
/* defined  using  DEFBs  etc. so that they do not form part of the MSX-DOS.SYS */
/* file, making it considerably smaller, especially considering the  fact  that */
/* two copies of this file are linked. */

/* The  variables  live  in the gap that exists between the BIOS jump table and */
/* the BDOS entry jump. The BIOS jump table is defined at  the  start  of  this */
/* module and the BDOS jump is created at initialization time. */

BIOS_STACK = BIOS_TAB+0
YYY = BIOS_TAB+-128

LEN1 = 100	/* Length of buffer 1 (must be >63). */
LEN3 = 100	/* Length of buffer 3 (must be >63). */
BUFF3 = BIOS_TAB+-228
BUFF2 = BIOS_TAB+-292
BUFF1 = BIOS_TAB+-392
ERRBUF = BIOS_TAB+-456

SERNO = BIOS_TAB+-460

ENTERS = BIOS_TAB+-461
BDOS_SP = BIOS_TAB+-463
BIOS_SP = BIOS_TAB+-465

DISK_VECT = BIOS_TAB+-467

ERROR = BIOS_TAB+-468
ERROR2 = BIOS_TAB+-469
AUTOFLG = BIOS_TAB+-470
TPA_PAGE = BIOS_TAB+IO_TPA_PAGE	/* Page of the BDOS jump block at 0005h. */
KERNEL_INSTALL_STATE = BIOS_TAB+IO_KIS	/* Media-neutral retained install record. */
KERNEL_SEGMENTS = KERNEL_INSTALL_STATE+KIS_SEGMENTS
	.ds	-((((-502+KIS_SEGMENTS)&0xFF)+6)>>8)	/* RAM_CHGBNK indexes it in L; */
					/* BIOS_TAB starts a page */
KERNEL_CODE_SEG = KERNEL_SEGMENTS+7
KERNEL_DATA_SEG = KERNEL_SEGMENTS+8
KERNEL_SEGMENT_SLOTS = KERNEL_INSTALL_STATE+KIS_SLOTS
KERNEL_SOURCE_UNIT = KERNEL_INSTALL_STATE+KIS_UNIT
KERNEL_SOURCE_SECTOR = KERNEL_INSTALL_STATE+KIS_SECTOR
KERNEL_MAP_JUMPS = KERNEL_INSTALL_STATE+KIS_MAP_JUMPS
KERNEL_MAP_VARS = KERNEL_INSTALL_STATE+KIS_MAP_VARS
KERNEL_INSTALL_STATUS = KERNEL_INSTALL_STATE+KIS_STATUS
KERNEL_DRIVER_KIND = KERNEL_INSTALL_STATE+KIS_DRIVER
KERNEL_DRIVER_SLOT = KERNEL_INSTALL_STATE+KIS_DRIVER_SLOT
KERNEL_DRIVER_MEDIA = KERNEL_INSTALL_STATE+KIS_MEDIA
KERNEL_DRIVER_STATUS = KERNEL_INSTALL_STATE+KIS_DRIVER_STATUS
KERNEL_SELFTEST = KERNEL_INSTALL_STATE+KIS_SELFTEST
KERNEL_BANK = KERNEL_INSTALL_STATE+KIS_BANK
KERNEL_WINDOW_BANK = KERNEL_INSTALL_STATE+KIS_WINDOW_BANK
BDOS_STUFF = BIOS_TAB+-512
/* Error vectors + BDOS entries */

VARP = (0--512+0xFF)/256	/* Number of 256 byte pages used by variables. */
	.ds	VARP-IO_VAR_PAGES	/* The loader counts them too. */
	.ds	IO_VAR_PAGES-VARP


#if TEST
JBDOS = 0xC100	/* BDOS entry jump goes here to avoid MZED. */
#else
JBDOS = BIOS_TAB-256*VARP	/* Destination address of BDOS JP at 5. */
#endif
/* The MSX-DOS 1.0 error vectors, after the BDOS jump in its block (offsets in
 * the page of TPA_PAGE): the block moves below the kernel's page-3 area when
 * the kernel is published, and its usual page holds the install record. */
DSK_ERRV = 9
BRK_ERRV = 11
/* The page-3 home of the kernel's stacks, RAM resident code and BDOS_GO
 * buffers, which the kernel stages in its data segment for this address before
 * it is published.  It is below the variable pages, so it costs no TPA to a
 * system that runs on the kernel of a cartridge; publishing the kernel lowers
 * the TPA below it. */
KERNEL_P3_AREA = JBDOS-IO_P3_AREA_SIZE
/* The mapper records the kernel keeps, at the top of that area, beyond what
 * the kernel may use of it (IO_P3_CAPACITY): they must live in page 3, like
 * the install record, because the public mapper interface answers with a
 * pointer to them whatever the caller has in page 2. */
KERNEL_MAP_RECORDS = JBDOS-IO_MAP_RECORDS_SIZE

SIZE = .-START
	.p2align	8	/* Pad out to page boundary. */


MESSAGES:	/* Start of messages when linked. */
__endasm;
