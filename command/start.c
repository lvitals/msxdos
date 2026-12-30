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

/* Program entry point and banner, the code that keeps a copy of the */
/* CLI at the top of the TPA and re-loads COMMAND.COM from disk after a */
/* transient program has overwritten it, and the once-only initialisation. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

	jp	START

BANNER:
	.db	13
	.ascii	"COMMAND - MSXDOS command interpreter"
	.db	13, 10
	.ascii	"Version "
	.ascii	COMMAND_VERSION
	.db	13, 10
	.ascii	"(c) 2026 by Zetaman"
	.db	26

COPYBACK:
	ld	sp,0xF51F
SAVETPA:
	ld	hl,0x0
	dec	hl
	dec	hl
	ld	sp,hl
	ld	hl,(0x1)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	push	de
	ex	de,hl
	ld	de,COPYBACK
	ld	bc,RELOAD-COPYBACK
	ldir
	push	de
	ld	bc,START-RELOAD
	ldir
	ret

RELOAD:
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	(RGETADR+1),hl
	pop	hl
	dec	hl
	ld	a,(SHRAMF)	/* With SHELLRAM OFF the whole variable */
	or	a	/* region BOOTSTRAP..BUFFER1-1 was */
	ld	de,EXITADDR-1	/* saved below the resident code; */
	ld	bc,EXITADDR-BOOTSTRAP	/* with SHELLRAM ON only the 9 bytes */
	jr	z,RLD10	/* below EXITADDR are (the rest is */
	ld	de,BUFFER1-1	/* popped from the mapper segment */
	ld	bc,BUFFER1-BOOTSTRAP	/* at MAPCALL1 further down). */
RLD10:
	lddr
	ld	hl,BOOTSTRAP
	ld	de,0x0
	ld	bc,0x8
	ldir
	ld	de,0x0
	ld	c,_DEFER
	call	BDOS
	ld	de,ABEXIT4
	ld	c,_DEFAB
	call	BDOS
	ld	hl,0x100
	ld	(hl),0xC3
	inc	hl
	ld	(hl),+(START)&0xFF
	inc	hl
	ld	(hl),+(START)>>8
	ld	a,(EXECID)
	ld	b,a
	ld	c,_JOIN
	call	BDOS
	jr	nz,REL10
	ld	a,b
REL10:
	ld	(ERR1+1),a
	ld	a,c
	ld	(ERR2+1),a
	ld	a,(SHRAMF)	/* With SHELLRAM OFF there is no mapper */
	or	a	/* segment to pop variables from */
	jr	nz,RLD20	/* (all restored above already). */
MAPCALL1:
	ld	a,0x0
MAPADDR1:
	call	0x0
	ld	hl,(VAREND+0x8000)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	ld	(VAREND+0x8000),hl
	ld	de,BUFFER1-1
	ld	bc,BUFFER1-EXITADDR
	lddr
MAPCALL2:
	ld	a,0x0
MAPADDR2:
	call	0x0
RLD20:
	ld	a,0x1
	ld	bc,_REDIR
	call	BDOS
	ld	a,b
	ld	(SETREDIR+1),a
	ld	de,ABEXIT5
	ld	c,_DEFAB
	call	BDOS
	call	CHKSUM
	pop	hl
	call	nz,CPYCHK
	jr	z,SETREDIR
	ld	hl,SHELL_S
	ld	de,ENVDATA
	ld	b,0xFF
	ld	c,_GENV
	call	BDOS
	jr	nz,MAP10
	ld	a,(de)
	or	a
	jr	z,MAP10
	push	de
	ld	bc,_PARSE
	call	BDOS
	pop	hl
	jr	nz,MAP10
	ld	(de),a
	ld	a,0x1
	ex	de,hl
	ld	c,_OPEN
	call	BDOS
	jr	z,MAP20
MAP10:
	ld	de,DSHELL_S
	ld	a,0x1
	ld	c,_OPEN
	call	BDOS
	jr	nz,ABE10
MAP20:
	ld	hl,START-0x100
	xor	a
	ld	e,a
	ld	d,a
	ld	c,_SEEK
	push	bc
	call	BDOS
	pop	bc
	jr	nz,ABE10
	ld	de,START
	ld	hl,STACK-START
	ld	c,_READ
	push	bc
	call	BDOS
	ex	af,af
	pop	bc
	ld	c,_CLOSE
	call	BDOS
	jr	nz,ABE10
	ex	af,af
	jr	nz,ABE10
	ld	a,E_BADCOM
ABEXIT5:
	ld	sp,(ENDTPA)
	push	af
	call	CHKSUM
	pop	bc
	ld	a,b
	jr	nz,ABE10
SETREDIR:
	ld	b,0x0
	ld	c,_REDIR
	ld	a,0x1
	call	BDOS
	ld	de,CLI_ABORT
	ld	c,_DEFAB
	call	BDOS
	ld	de,ENVDATA
	xor	a
	ld	(de),a
	ld	hl,PARAM_S
	ld	c,_SENV
	push	de
	call	BDOS
	pop	de
	ld	hl,PROG_S
	ld	c,_SENV
	call	BDOS
	ld	a,0xFF
	ld	(XTRACRLF),a
ERR1:
	ld	a,0x0
ERR2:
	ld	b,0x0
	jp	CLI_ABORT

ABEXIT4:
	or	a
	ld	c,b
	pop	hl
	ret

ABE10:
	push	af
	ld	a,0x1
	ld	bc,_REDIR
	call	BDOS
	pop	af
	cp	E_NOFIL
	jr	z,ABE30
	ld	de,ENVDATA
	ld	b,a
	push	af
	ld	c,_EXPLAIN
	call	BDOS
	pop	af
	push	de
	cp	E_STOP
	jr	z,ABE20
	cp	E_CTRLC
ABE20:
	call	z,RPRCRLF
	call	RPRCRLF
	ld	a,0x0
	call	RPRCODE
	pop	de
	call	RPRSTR
	ld	a,0x1
	call	RPRCODE
ABE30:
	call	RPRCRLF
	ld	a,0x2
	call	RPRCODE
	ld	a,(DSHELL_S)
	call	RPRCHR
	ld	a,0x3
	call	RPRCODE
	call	RPRCRLF
	ld	a,0x4
	call	RPRCODE
ABE40:
	ld	c,_CONST
	call	BDOS
	push	af
	ld	c,_INNOE
	call	BDOS
	pop	af
	jr	nz,ABE40
	call	RPRCRLF
	ld	a,l
	and	223
	cp	65
	jp	c,MAP10
	cp	73
	jp	nc,MAP10
	ld	(DSHELL_S),a
	jp	MAP10

CPYCHK:
	ld	de,START
	ld	bc,STACK-START
	ldir
CHKSUM:
	call	MKSUM
	ld	bc,CSUM1
	push	ix
	ex	(sp),hl
	call	CMPSUM
	pop	hl
	ret	nz
CMPSUM:
	ld	a,(bc)
	inc	bc
	ld	e,a
	ld	a,(bc)
	inc	bc
	ld	d,a
	or	a
	sbc	hl,de
	ret

MKSUM:
	ld	bc,0+(STACK-START)/4	/* The 0+ forces an immediate: */
/* an operand starting with "(" is */
/* a memory reference, so 2.4x's */
/* LD BC,(STACK-START)/4 actually */
/* loaded the count from a code */
/* address (a latent bug that made */
/* the re-load checksum meaningless */
/* or, with unlucky layouts like */
/* ours, permanently mismatched). */
	exx
	ld	bc,START
	ld	hl,0x0
	push	hl
	pop	ix
MKS10:
	ld	a,(bc)
	inc	bc
	ld	e,a
	ld	a,(bc)
	inc	bc
	ld	d,a
	add	ix,de
	ld	a,(bc)
	inc	bc
	ld	e,a
	ld	a,(bc)
	inc	bc
	ld	d,a
	adc	hl,de
	exx
	dec	bc
	ld	a,b
	or	c
	exx
	jr	nz,MKS10
	ret

CSUM1:
	.dw	0x0
CSUM2:
	.dw	0x0
SHRAMF:
	.db	0x0	/* NZ => SHELLRAM OFF. The stub reads it */
/* before any variable has been */
/* restored, so it lives here in the */
/* stub itself, not in the variable */
/* area; SETSHR keeps the relocated */
/* copy at the top of the TPA in */
/* sync with SHRAMFL. */

RPRCODE:
	call	RGETADR
RPR10:
	ld	a,(de)
	or	a
	ret	z
	dec	de
	call	RPRCHR
	jr	RPR10

RGETADR:
	ld	de,0x0
	ld	b,a
	inc	b
RGE10:
	dec	b
	ret	z
RGE20:
	ld	a,(de)
	dec	de
	or	a
	jr	nz,RGE20
	jr	RGE10

RPRSTR:
	ld	a,(de)
	or	a
	ret	z
	call	RPRCHR
	inc	de
	jr	RPRSTR

RPRCRLF:
	ld	a,0xD
	call	RPRCHR
	ld	a,0xA
RPRCHR:
	push	hl
	push	de
	push	bc
	ld	e,a
	ld	c,_CONOUT
	call	BDOS
	pop	bc
	pop	de
	pop	hl
	ret

SHELL_S:
	.ascii	"SHELL"
	.db	0
DSHELL_S:
	.ascii	"A:\\COMMAND.COM"
	.db	0
DHELP_S:
	.ascii	"A:\\HELP"
	.db	0
DROOT_S:
	.ascii	"A:\\"
	.db	0

MAXBUFLEN:
	.dw	4096

	.globl	main
main:			/* the support routines of the compiler name it */
START:
	call	BOOTLINE
	ld	a,(DOS_VER)	/* A DOS 1 kernel (an MSX with no memory */
	or	a	/* mapper), or a DOS 2 one that is not the */
	jp	z,D1_MOVE	/* kernel of this system: the commands that */
	ld	b,0x5A	/* need only the FCB functions. Only this */
	ld	hl,0x1234	/* kernel answers _DOSVER with IXh = 1. */
	ld	de,0xABCD
	ld	ix,0
	ld	c,_DOSVER
	call	BDOS
	push	ix
	pop	bc
	dec	b
	jp	nz,D1_MOVE
	ld	a,(0x80)	/* CONFIG.SYS, at the first start only: */
	cp	8	/* 0080h has "A:\AUTOEXEC.BAT A:". */
	jr	c,STA_NOCFG	/* The test is here because config2 is */
	ld	a,(0x84)	/* past VARIABLES, where a reload of */
	cp	'A'	/* this file has put the variables */
	jr	nz,STA_NOCFG	/* back over it. */
	ld	hl,(6)	/* On the stack at the top of the TPA: */
	ld	sp,hl	/* the one the loader leaves is the */
	call	config2	/* small one of IO.SYS. */
STA_NOCFG:
	ld	sp,BOOTSTRAP
	ld	a,(0x37)
	ex	af,af
	xor	a	/* English messages until the command loop */
	ld	(LANG),a	/* runs SETLANG; this also keeps the */
/* re-load message copies made below */
/* (STRCODES) English. */
	ld	(BATPAGE),a	/* No .BTM segment allocated (the end of */
/* a batch file releases it if not 0). */
	ld	b,0x5A	/* _DOSVER with the magic numbers: */
	ld	hl,0x1234	/* only msxdos returns the extended */
	ld	de,0xABCD	/* version information in IX/IY. */
	ld	ix,0x0
	ld	c,_DOSVER
	call	BDOS
	ld	a,0x1	/* The kernel must be DOS 2 */
	cp	b	/* compatible. (A DOS 1 kernel that */
	jr	nc,STA10	/* ignores _DOSVER leaves B=5Ah: */
	push	ix	/* that is caught by IXh below.) */
	pop	bc	/* B = IXh, C = IXl. */
	ld	a,b
	cp	0x1	/* IXh = 1 => the kernel is msxdos */
	jr	nz,STA10	/* (0 => plain MSX-DOS 2). */
	ld	a,c	/* IXl = msxdos kernel major version */
	cp	0x3	/* (from ROM, cannot be spoofed): */
	jr	c,STA10	/* must be at least 3. */
	ld	a,d	/* MSXDOS.SYS major version (BCD): */
	cp	0x3	/* must be at least 3 as well. */
	jr	nc,STA20
	ld	a,0x50	/* 'Wrong version of MSXDOS.SYS'. */
	jr	STA15
STA10:
	ld	a,0x35	/* 'Wrong version of msxdos'. */
STA15:
	push	af
	call	RPRCRLF
	ld	a,0xD
	call	DMESS
	pop	af
	call	DMESS
	ld	a,0xE
	call	DMESS
	call	RPRCRLF
	call	RPRCRLF
	ld	a,0x52	/* 'Press any key... ', wait for */
	call	DMESS	/* the key and drop to disk */
	ld	c,_INNOE	/* BASIC (the same strategy */
	call	BDOS	/* MSXDOS.SYS follows). */
	xor	a	/* Clear the FCBs and the command */
	ld	(0x80),a	/* tail, as LDCOME does: disk */
	ld	hl,0x80	/* BASIC auto-runs any file name */
	ld	b,0x24	/* it finds in the FCB at 5Ch, */
STA17:
	dec	hl	/* and at this point that area */
	ld	(hl),a	/* holds leftovers from the */
	djnz	STA17	/* program loader. */
	ld	sp,0xF51F
	call	0xF368
	jp	0x4022

STA20:
	ld	de,0x0
	push	de
	ld	c,_DEFAB
	call	BDOS
	pop	de
	ld	c,_DEFER
	call	BDOS
	ld	a,(BOOTDRV)
	add	a,64
	ld	(DHELP_S),a
	ld	(DSHELL_S),a
	ld	(DROOT_S),a
	ld	bc,0x4
	ld	de,DIRBUF
	ld	hl,DROOT_S
	ldir
	ld	a,(0xFBED)
	bit	1,a
	jr	nz,STA30
	ld	hl,0x0
	ld	(0x80),hl
STA30:
	call	SETMAPPER
	call	GETYEN	/* YENSLASH state from its environment */
/* item (see SETYEN in io.mac). */
	call	GETBUFI	/* BUFINSERT state from its environment */
/* item likewise (see GETBUFI in io.mac). */
	ld	hl,SHRAM_S	/* 'SHELLRAM' environment item OFF: */
	call	OFF_Q	/* honour it, without touching */
	jr	nc,STA45	/* RTYCNT (a marked segment stays */
	call	FINDSEG	/* adoptable). The item survives */
	jr	nc,STA55	/* BASIC round trips, unlike */
	xor	a	/* anything in the TPA. */
	ld	(RTYCNT),a	/* No free segment: the remembered */
/* mark, if any, was no good. */
STA45:
	ld	a,0x1	/* Run with SHELLRAM OFF, silently */
	ld	(SHRAMFL),a	/* (the SHELLRAM command shows */
	ld	(SHRAMF),a	/* the state; 2.4x froze the */
	jr	STA60	/* machine when no segment was */
/* free). */

STA55:
	xor	a	/* SHELLRAM ON, the normal state. */
	ld	(SHRAMFL),a
	ld	(SHRAMF),a
STA60:
	ld	hl,0x0
	ld	de,BOOTSTRAP
	ld	bc,0x8
	ldir
	ld	a,(MAPPAGE)
	ld	(MAPCALL1+1),a
	call	GET_P2
	ld	(MAPCALL2+1),a
	ld	hl,(MAPADDR)
	ld	de,0x24
	add	hl,de
	ld	(MAPADDR1+1),hl
	ld	(MAPADDR2+1),hl
	call	MKSUM
	ld	(CSUM1),ix
	ld	(CSUM2),hl

/* PROGRAM and PARAMETERS describe the transient program that some shell is */
/* running. At process id 1 no shell runs one, so they are stale: a program */
/* that started the DOS again by CALL SYSTEM never came back for its shell */
/* to delete them. Delete them before the environment is copied below the */
/* top of the TPA, or this shell would be bigger than the one of a boot, and */
/* the SHELL set-up below would take that program for the shell. */

	call	TOPLVL
	call	z,CLRPROG
	ld	de,(0x6)
	ld	bc,0x701
STA70:
	dec	de
	djnz	STA70
STA80:
	push	bc
	exx
	pop	de
	call	FENV
	jr	nz,STA110
	or	(hl)
	jr	z,STA120
	call	GENV
	exx
	call	CHKMEM
	ld	hl,ENVNAME
STA90:
	ld	a,(hl)
	inc	hl
	ld	(de),a
	dec	de
	or	a
	jr	nz,STA90
	ld	hl,ENVDATA
STA100:
	ld	a,(hl)
	inc	hl
	ld	(de),a
	dec	de
	or	a
	jr	nz,STA100
	exx
STA110:
	exx
	inc	bc
	jr	STA80

STA120:
	exx
	ld	(de),a
	dec	de
	ld	hl,STRCODES
	ld	c,0x5
	push	de
	push	de
STA130:
	ld	a,(hl)
	inc	hl
	call	GETMSG
	ex	(sp),hl
	ex	de,hl
	call	CHKMEM
	ex	de,hl
STA140:
	ld	a,(de)
	inc	de
	ld	(hl),a
	dec	hl
	or	a
	jr	nz,STA140
	ex	(sp),hl
	dec	c
	jr	nz,STA130
	pop	hl
	pop	de
	ld	(hl),d
	dec	hl
	ld	(hl),e
	dec	hl
	ex	de,hl
	ld	l,e
	ld	h,d
	ld	bc,START-COPYBACK+EXITADDR-BOOTSTRAP
	or	a
	sbc	hl,bc
	ld	a,(SHRAMFL)	/* With SHELLRAM OFF the whole variable */
	or	a	/* region is saved below the */
	jr	z,STA125	/* resident code, not just 9 bytes */
	ld	bc,BUFFER1-EXITADDR	/* of it: keep the save slot out */
	sbc	hl,bc	/* of the TPA. */
STA125:
	ld	(SAVETPA+1),hl
	ld	(ENDTPA),hl
	call	CHKMEM
	ld	hl,START-1
	ld	bc,START-COPYBACK
	lddr
	call	CHKMEM
	ld	(EXITADDR),de
	ld	c,e
	ld	b,d
	inc	bc
	ld	hl,(0x1)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ld	(WARMBOOT),de
	exx
	ld	de,EXIT
	ld	c,_DEFAB
	call	BDOS
	exx
	ld	(hl),b
	dec	hl
	ld	(hl),c
	ex	af,af
	or	a
	jr	z,STA170
	ld	hl,PROG_S
	call	GENV2
	ld	hl,SHELL_S
	jr	nz,STA150
	ld	a,(de)
	or	a
	jr	nz,STA160
STA150:
	ld	de,DSHELL_S
	ld	c,_SENV
	call	BDOS
	xor	a
STA160:
	call	nz,SENV2
STA170:
	ld	hl,HELP_S
	ld	de,DHELP_S
	call	PUTENV
	ld	hl,TEMP_S
	ld	de,DROOT_S
	call	PUTENV
	ld	hl,DATE_S
	ld	de,DDATE1_S
	ld	a,(DATEFMT)
	and	0x7
	cp	0x1
	jr	c,STA180
	ld	de,DDATE2_S
	jr	z,STA180
	ld	de,DDATE3_S
STA180:
	call	PUTENV
	ld	hl,TIME_S
	ld	de,DTIME_S
	call	PUTENV
	ld	hl,PATH_S
	ld	de,DEMPTY_S
	call	PUTENV
	ld	hl,CDPATH_S
	ld	de,DEMPTY_S
	call	PUTENV
	ld	hl,PROMPT_S
	ld	de,DPROMPT_S
	call	PUTENV
	ld	hl,EXPERT_S
	ld	de,ON_S
	call	PUTENV
	ld	hl,ECHO_S
	ld	de,OFF_S
	call	PUTENV
	ld	hl,UPPER_S
	ld	de,OFF_S
	call	PUTENV
	ld	hl,LOWER_S
	ld	de,OFF_S
	call	PUTENV
	ld	hl,REDIR_S
	ld	de,ON_S
	call	PUTENV
	ld	hl,ALIAS_S
	ld	de,ON_S
	call	PUTENV
	ld	hl,SEPAR_S
	ld	de,ON_S
	call	PUTENV
	ld	hl,EXPAND_S
	ld	de,ON_S
	call	PUTENV
	ld	hl,SHRAM_S	/* (Only materialises the default: */
	ld	de,ON_S	/* a surviving OFF is preserved, */
	call	PUTENV	/* PUTENV never overwrites.) */
	ld	hl,TABORD_S
	ld	de,DTABORD_S
	call	PUTENV
	call	CLRPROG
	jp	CLI

/* Delete the PARAMETERS and PROGRAM environment items. */

CLRPROG:
	ld	de,ENVDATA
	xor	a
	ld	(de),a
	ld	hl,PARAM_S
	ld	c,_SENV
	push	de
	call	BDOS
	pop	de
	ld	hl,PROG_S
	ld	c,_SENV
	jp	BDOS

/* Find out whether no shell is running a transient program: the current */
/* process id is then 1 (_FORK returns it in B, and _JOIN B undoes the */
/* fork), as the system does _JOIN 0 at every start. A shell that runs one */
/* has forked first, which makes the id 2 or more. */
/* On exit, Z => process id is 1 (NZ also if _FORK fails). Corrupts AF, BC, */
/* DE and HL. */

TOPLVL:
	ld	c,_FORK
	call	BDOS
	ret	nz
	push	bc
	ld	c,_JOIN
	call	BDOS
	pop	bc
	dec	b
	ret

/* Adopt the mapper segment remembered in RTYCNT (when it carries */
/* the "C2" magic mark), or allocate a fresh one and initialise its */
/* header: empty history buffer (1K), empty alias list (10K) and empty */
/* variable swap stack (top at BFFFh). Called at boot and by SHELLRAM ON. */
/* On exit, NC => MAPPAGE and RTYCNT set up; Cy => no free segment. */

FINDSEG:
	ld	a,(RTYCNT)
	or	a
	jr	z,FSG10
	ld	hl,MAGICW	/* Trust the remembered segment */
	call	RD_SEG	/* number only if the segment */
	cp	67	/* carries the magic mark (RTYCNT */
	jr	nz,FSG10	/* is a repurposed BIOS byte: */
	ld	a,(RTYCNT)	/* anything else writing it would */
	ld	hl,MAGICW+1	/* leave a corrupt pointer). */
	call	RD_SEG
	cp	50
	jr	nz,FSG10
	ld	a,(RTYCNT)
	ld	(MAPPAGE),a

/* The variable images still on the swap stack are stale if no shell is */
/* running a transient program (see TOPLVL): one that started the DOS again */
/* never came back for its shell to pop its image. Nested shells keep the */
/* images of the outer ones. */

	call	TOPLVL
	call	z,RSTVAR
	or	a	/* NC: adopted. */
	ret

FSG10:
	ld	b,0x0	/* Allocate a system segment from */
	ld	a,0x1	/* any mapper slot. (2.4x passed */
	call	ALL_SEG	/* whatever A and B held here, */
	ret	c	/* which happened to work.) */
	ld	(MAPPAGE),a
	ld	(RTYCNT),a
	ld	hl,MAGICW	/* Mark the segment as initialised */
	ld	a,67	/* (see the RTYCNT check above). */
	call	WRCHR
	inc	hl
	ld	a,50
	call	WRCHR
	ld	hl,BUFADDR
	call	SETPUTADDR
	call	SETRDADDR
	dec	hl
	call	SETENDADDR
	ld	hl,0x400
	call	SETBUFLEN
	ld	hl,BUFADDR+0x400
	push	hl
	call	SETALIADDR
	ld	hl,BUFADDR+0x400+0x2800
	call	SETALIEND
	pop	hl
	xor	a
	call	WRCHR
	inc	hl
	call	WRCHR
	call	RSTVAR
	or	a	/* NC: freshly initialised. */
	ret

/* Empty the variable swap stack of the mapper segment (VAREND = BFFFh, the */
/* segment top: nothing swapped). Corrupts AF and HL. */

RSTVAR:
	ld	hl,VAREND
	ld	a,0xFF
	call	WRCHR
	inc	hl
	ld	a,0xBF
	jp	WRCHR

/* Bring everything that depends on the SHELLRAM state in sync with a */
/* freshly changed SHRAMFL (called by the SHELLRAM command): the stub's own */
/* flag byte, both in the low image and in the relocated copy at the top */
/* of the TPA (the address of that copy is (EXITADDR)+1), the TPA */
/* ceiling in ENDTPA, and the stack address the stub loads at child exit */
/* time (SAVETPA+1), again in both copies. With SHELLRAM OFF the ceiling */
/* drops by the size of the variable region, so that transient programs */
/* cannot overwrite the save slot below the resident code. */

SETSHR:
	ld	a,(SHRAMFL)
	ld	(SHRAMF),a	/* The low image copy of the flag... */
	push	af
	ld	hl,(EXITADDR)
	ld	bc,SHRAMF-COPYBACK+1	/* ...and the relocated one. */
	add	hl,bc
	ld	(hl),a
	ld	hl,(EXITADDR)	/* The SHELLRAM ON ceiling: just below */
	ld	bc,EXITADDR-BOOTSTRAP	/* the 9 variable bytes saved */
	or	a	/* under the resident code. */
	sbc	hl,bc
	pop	af
	or	a
	jr	z,SXF10
	ld	bc,BUFFER1-EXITADDR	/* SHELLRAM OFF: the save slot for the */
	sbc	hl,bc	/* rest of the variable region */
SXF10:
	ld	(ENDTPA),hl	/* lies below those bytes. */
	ld	(SAVETPA+1),hl	/* Low image copy... */
	ex	de,hl
	ld	hl,(EXITADDR)	/* ...and relocated copy of the */
	ld	bc,SAVETPA+1-COPYBACK+1	/* stub's stack address. */
	add	hl,bc
	ld	(hl),e
	inc	hl
	ld	(hl),d
	ret

CHKMEM:
	push	hl
	push	de
	ld	hl,ENVDATA
	or	a
	sbc	hl,de
	ld	de,0xF5FF
	sbc	hl,de
	pop	de
	pop	hl
	ret	c
	ld	b,E_NORAM
	ld	c,_TERM
	jp	BDOS

PUTENV:
	push	de
	push	hl
	call	GENV2
	ld	a,(de)
	pop	hl
	pop	de
	ret	nz
	or	a
	ret	nz
	ld	c,_SENV
	jp	BDOS

DDATE1_S:
	.ascii	"yy-mm-dd"
	.db	0
DDATE2_S:
	.ascii	"mm-dd-yy"
	.db	0
DDATE3_S:
	.ascii	"dd-mm-yy"
	.db	0
DEMPTY_S:
	.db	59, 0
DTIME_S:
	.ascii	"24"
	.db	0

STRCODES:
	.db	0xD, 0xE, 0x32, 0x33, 0xF

/* IO.SYS shows "Starting MSX-DOS", and its loading feedback ends the line
 * itself, after the dots, when COMMAND.COM is read; when there was none, the
 * line ends here, at any start - from ROM or disk, the first one or after
 * CALL SYSTEM - whose cursor is still on it: the row of the cursor is read
 * from the VRAM of the text screen, where the BIOS puts it (SCREEN 0: rows
 * of 40, or 80 when wider than 40, the text centred by (41 - LINLEN) / 2;
 * SCREEN 1: rows of 32, centred by (33 - LINLEN) / 2), and the line ends
 * when it starts with that text. */
BL_TXTNAM = 0xF3B3	/* Name table of SCREEN 0. */
BL_T32NAM = 0xF3BD	/* Name table of SCREEN 1. */

BOOTLINE:
	ld	a,(SCRMOD)
	cp	2
	ret	nc
	ld	c,a
	ld	a,(CSRX)
	cp	2
	ret	c	/* A new line: nothing to end. */
	dec	c	/* NZ: SCREEN 0 */
	ld	a,(LINLEN)
	ld	de,32
	ld	b,33
	ld	hl,(BL_T32NAM)
	jr	z,BL_WIDTH
	ld	hl,(BL_TXTNAM)
	ld	e,40
	ld	b,41
	cp	41
	jr	c,BL_WIDTH
	ld	e,80
	ld	b,81
BL_WIDTH:
	neg
	add	a,b
	srl	a	/* A := the left margin */
	add	a,l
	ld	l,a
	jr	nc,BL_ROW
	inc	h
BL_ROW:
	ld	a,(CSRY)
	ld	b,a
	jr	BL_DOWN_END
BL_DOWN:
	add	hl,de
BL_DOWN_END:
	djnz	BL_DOWN
	ld	a,i	/* P/V := interrupts enabled */
	push	af
	di	/* (the VDP address must not be split) */
	ld	a,l
	out	(0x99),a
	ld	a,h
	and	0x3F	/* Read. */
	out	(0x99),a
	ld	hl,BL_TEXT
	ld	bc,16*256	/* B := length, C := differences */
BL_CMP:
	in	a,(0x98)
	cp	(hl)
	jr	z,BL_SAME
	inc	c
BL_SAME:
	inc	hl
	djnz	BL_CMP
	pop	af
	jp	po,BL_DI
	ei
BL_DI:
	ld	a,c
	or	a
	ret	nz
	ld	de,BL_LINE
	ld	c,_STROUT
	jp	BDOS

BL_TEXT:
	.ascii	"Starting MSX-DOS"
BL_LINE:
	.db	13, 10, 13, 10, 36

/* (After START, out of COPYBACK..START: what the full interpreter copies
 * high as its resident part, which costs TPA.)
 * The DOS 1 part follows this file's image (__end), linked at 0100h; it
 * starts with jp D1_main, the end of its image and, set here, where it is
 * in the file.  It goes down to 0100h, over this code.  When it was read
 * whole, with an LDIR run from 005Ch, which nothing needs here; else
 * (COMMAND.COM is longer than the TPA) it is read from the file, by a
 * loader put with its FCB in the page below the BDOS jump. */
D1L_CODE = 40	/* The loader after the FCB. */

D1_MOVE:
	ld	hl,__end-0x100
	ld	(__end+5),hl	/* Its offset in the file. */
	ld	hl,(__end+3)
	ld	de,0x100
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l	/* BC := its length */
	ld	hl,__end
	add	hl,bc	/* Where the copy read ends: past */
	ld	a,(7)	/* FFFFh, it was not read whole. */
	jr	c,D1_PAST
	dec	a	/* The page below the BDOS jump. */
	cp	h
	jr	c,D1_FILE
	jr	z,D1_FILE
	ld	hl,0xB0ED	/* LDIR */
	ld	(0x5C),hl
	ld	a,0xC3	/* JP 0100h */
	ld	(0x5E),a
	ld	(0x5F),de
	ld	hl,__end
	jp	0x5C

D1_PAST:
	dec	a
D1_FILE:
	push	bc
	ld	h,a
	ld	l,0
	push	hl
	pop	ix	/* IX := the FCB */
	ld	b,D1L_CODE
D1_CLR:
	ld	(hl),0	/* Drive 0: the default one. */
	inc	hl
	djnz	D1_CLR
	push	ix
	pop	de
	inc	de
	ld	hl,D1_NAME
	ld	bc,11
	ldir
	push	ix
	pop	de
	push	ix	/* (the DOS 1 kernel does not keep IX) */
	ld	c,_FOPEN
	call	BDOS
	pop	ix
	inc	a
	jp	z,0	/* Not there: the warm start asks. */
	ld	(ix+14),1	/* One-byte records, */
	ld	(ix+15),0
	ld	hl,(__end+5)	/* from the offset of the part. */
	ld	(ix+33),l
	ld	(ix+34),h
	push	ix
	pop	hl
	ld	de,D1L_CODE
	add	hl,de
	ex	de,hl
	push	de
	ld	hl,D1_LOADER
	ld	bc,D1_LOADER_END-D1_LOADER
	ldir
	pop	hl
	pop	bc	/* BC := the length */
	jp	(hl)

/* Run at IX+D1L_CODE, IX = the FCB, BC = the length to read: over this
 * file's code, so nothing of it is used once it reads. */
D1_LOADER:
	ld	l,(ix+33)
	ld	h,(ix+34)
	push	hl
	push	bc
	push	ix
	ld	de,0x100
	ld	c,_SETDTA
	call	5
	pop	de
	pop	hl
	ld	c,_RDBLK
	call	5
	or	a
	jp	nz,0
	pop	hl	/* Its offset in the file, for the warm */
	ld	(0x105),hl	/* start of the shell. */
	jp	0x100
D1_LOADER_END:

D1_NAME:
	.ascii	"COMMAND COM"
__endasm;
