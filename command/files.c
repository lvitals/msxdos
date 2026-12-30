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

/* The CDD, CHDIR, PUSHD, POPD, FREE, DIR, MKDIR and VOL commands. */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

IY_CDD:
	scf
IY_CHDIR:
	ex	af,af
	call	PRS
	call	z,GCHKEOL
	ret	nz
	ld	(hl),a
	push	de
	push	bc
	ld	b,c
	ld	c,_GETCD
	ld	de,ENVDATA
	call	BDOS
	pop	bc
	pop	de
	ret	nz
	ex	de,hl
	ld	a,(hl)
	cp	45
	jr	nz,CHD10
	inc	hl
	call	GETCH
	ld	a,E_IPARM
	ret	nz
	set	0,b
	ld	hl,DIRBUF
CHD10:
	ld	a,c
	bit	0,b
	ld	de,ENVDATA
	jr	z,CD
	push	hl
	ld	a,(LOGDRV)
	ld	b,a
	ld	de,ENVDATA
	ld	c,_GETCD
	call	BDOS
	pop	hl
	ld	de,XBUF1
	call	NCOPY
	ld	de,XBUF1
	push	de
	ld	bc,_PARSE
	call	BDOS
	ld	a,c
	ld	(LOGDRV),a
	pop	de
	ld	c,_CHDIR
	call	BDOS
	jr	z,CHD30
	cp	E_NODIR
	ld	hl,CDPATH_S
	ld	de,XBUF2
	call	z,GENV3
	ret	nz
	ex	de,hl
CHD20:
	call	GETCH
	ld	a,E_NODIR
	ret	z
	ld	bc,ENVNAME
	call	CPYSTR
	ret	c
	push	hl
	call	FNDDIR
	pop	hl
	jr	nz,CHD20
	ex	af,af
	scf
	ex	af,af
CHD30:
	ld	bc,0x40
	ld	de,DIRBUF+3
	ld	hl,ENVDATA
	ldir
	ld	c,_CURDRV
	call	BDOS
	add	a,65
	ld	(DIRBUF),a
	ex	af,af
	ld	a,0
	jr	nc,CHD50
	ld	a,(LOGDRV)
	dec	a
	ld	e,a
CHD40:
	ld	c,_SELDSK
	call	BDOS
	ld	c,_ERROR
	call	BDOS
	ld	a,b
CHD50:
	or	a
	ret

CD:
	add	a,64
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	ld	a,92
	call	PRCHAR
	jp	DMSCR

FNDDIR:
	ld	de,ENVNAME
	ld	bc,_PARSE
	call	BDOS
	scf
	ret	nz
	ld	a,c
	ld	(LOGDRV),a
	ld	hl,XBUF1
	ld	a,b
	and	0x18
	jr	z,FND100_files
	ld	a,92
	ld	(de),a
	inc	de
FND100_files:
	call	NCOPY
	ld	de,ENVNAME
	ld	c,_CHDIR
	jp	BDOS

PRS:
	ld	b,0x0
_PRS:
	ld	c,_PARSE
	ex	de,hl
	push	de
	call	BDOS
	ex	de,hl
	pop	de
	ret	nz
	ld	a,(hl)
	call	SEP_Q
	ld	a,E_IPATH
	ret	nz
	ld	a,b
	and	0x18
	jr	nz,PRS90
	set	5,b
PRS90:
	xor	a
	ret

IY_PUSHD:
	and	(hl)
	jr	z,PUS20
	call	IY_CDD
	ret	nz
	ld	hl,DIRBUF
PUS10:
	ld	de,ENVNAME
	call	NCOPY
	dec	de
	ld	a,59
	ld	(de),a
	inc	de
	push	de
	ld	hl,PUSHD_S
	call	GENV2
	ex	de,hl
	pop	de
	call	NCOPY
	ld	hl,PUSHD_S
	ld	de,ENVNAME
	ld	c,_SENV
	jp	BDOS

PUS20:
	ld	de,XBUF1+3
	ld	a,(LOGDRV)
	ld	b,a
	ld	c,_GETCD
	call	BDOS
	ret	nz
	ld	a,(LOGDRV)
	add	a,64
	ld	hl,XBUF1+2
	ld	(hl),92
	dec	hl
	ld	(hl),58
	dec	hl
	ld	(hl),a
	jr	PUS10

IY_POPD:
	and	(hl)
	jr	z,POP10
	ld	a,(hl)
	cp	47
	ld	a,E_IPARM
	ret	nz
	inc	hl
	ld	a,(hl)
	call	UC
	cp	78
	ld	a,E_IOPT
	ret	nz
	inc	hl
	ld	a,(hl)
	call	SEP_Q
	ld	a,E_IOPT
	ret	nz
	call	GETCH
	ld	a,E_INP
	ret	nz
	call	GETPOPD
	xor	a
	ret

POP10:
	call	GETPOPD
	ret	z
	push	bc
	ld	c,_CHDIR
	call	BDOS
	pop	de
	ret	nz
	jp	CHD40

GETPOPD:
	ld	hl,PUSHD_S
	call	GENV2
	ld	a,(de)
	or	a
	ret	z
	ex	de,hl
	ld	de,ENVNAME
GET20:
	ld	a,(hl)
	or	a
	jr	z,GET40
	cp	59
	jr	z,GET30
	ldi
	jr	GET20

GET30:
	inc	hl
GET40:
	xor	a
	ld	(de),a
	ex	de,hl
	ld	hl,PUSHD_S
	ld	c,_SENV
	call	BDOS
	ret	nz
	ld	de,ENVNAME+1
	ld	a,(de)
	dec	de
	cp	58
	jr	nz,GET50_files
	ld	a,(de)
	call	UC
	sub	65
	ld	c,a
	inc	a
	ret

GET50_files:
	ld	a,(LOGDRV)
	dec	a
	ld	c,a
	inc	a
	ret

IY_FREE:
	and	(hl)
	jr	nz,FRE10
	ld	a,(LOGDRV)
	jr	FRE20
FRE10:
	call	PARSDR
	call	z,GCHKEOL
	ret	nz
	ld	a,d
FRE20:
	add	a,64
	ld	hl,ENVNAME
	ld	e,l
	ld	d,h
	ld	(hl),a
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),0
	call	VOL
	ret	nz
	ld	a,(ENVNAME)
	sub	64	/* Drive number, 1 = A: (the */
	ld	e,a	/* _DSPACE convention). */
	call	ZSUPP_Q	/* Zero alloc mode active for it ? */
	jr	nc,FRE30
	ld	a,0x51	/* Then there is nothing to report. */
	jp	DMESSCR
FRE30:
	push	de	/* Save the drive number. */
	ld	a,0x1
	call	GETDSP	/* HL:DE = total bytes. */
	pop	bc	/* C = drive number. */
	ret	nz
	sbc	a,a	/* FF: everything in K, since it does */
	ld	(DIRKTMP),a	/* not fit in bytes (volumes of 4 GB). */
	push	bc
	push	hl
	push	de	/* Stack: drive, total. */
	call	COMPUTE
	ld	a,0x3E
	call	DMESSCR
	pop	de
	pop	hl	/* HL:DE = total again. */
	pop	bc	/* C = drive number. */
	push	hl
	push	de	/* Stack: total. */
	ld	e,c
	xor	a
	ld	hl,DIRKTMP
	bit	0,(hl)
	jr	nz,FRE40
	call	GETDSP	/* HL:DE = free bytes. */
	jr	FRE50
FRE40:
	call	GETKB	/* HL:DE = free K. */
FRE50:
	pop	bc	/* BC = total low word. */
	ld	a,c	/* Used = total - free: first the */
	sub	e	/* low word into BC, keeping the */
	ld	c,a	/* borrow... */
	ld	a,b
	sbc	a,d
	ld	b,a
	ex	de,hl	/* DE = free high, HL = free low. */
	ex	(sp),hl	/* HL = total high; stack: free low. */
	sbc	hl,de	/* ...then the high word. */
	push	de	/* Stack: free low, free high. */
	ld	d,b
	ld	e,c	/* HL:DE = used bytes. */
	call	COMPUTE
	ld	a,0x3F
	call	DMESSCR
	pop	hl
	pop	de	/* HL:DE = free bytes. */
	call	COMPUTE
	ld	a,0x40
	jp	DMESSCR

COMPUTE:
	ld	(VALUEL),de	/* VALUE = the 32-bit byte count in */
	ld	(VALUEH),hl	/* HL:DE, or the K count. */
	ld	hl,DIRKTMP
	bit	0,(hl)
	ld	a,32
	jp	nz,PRKB
	jp	PRLEN2

/* Get the free (A = 0) or total (A = 1) space on drive E (1 = A:) */
/* with _DSPACE, which reports a 32-bit kilobyte count in HL:DE plus up to */
/* 512 extra bytes in BC when the allocation unit is not a whole number of */
/* kilobytes. */
/* On exit,  Z  => NC: HL:DE = the space as a 32-bit byte count. */
/* Cy: it does not fit (4 GB or more), HL:DE = the K count. */
/* NZ => A = error code from _DSPACE. */
/* GETKB always gives the K count. */
GETKB:
	ld	c,_DSPACE
	call	BDOS
	or	a
	ret

GETDSP:
	call	GETKB
	ret	nz
	ld	a,l	/* 400000h K are 4 GB. */
	and	0xC0
	or	h
	jr	z,GDS05
	xor	a
	scf
	ret
GDS05:
	ld	a,0xA	/* HL:DE = KB * 1024 + the extra */
GDS10:
	sla	e	/* bytes in BC = the byte count. */
	rl	d
	adc	hl,hl
	dec	a
	jr	nz,GDS10
	ex	de,hl
	add	hl,bc
	ex	de,hl
	jr	nc,GDS20
	inc	hl
GDS20:
	xor	a
	ret

/* Test whether the zero allocation information mode suppresses the */
/* free space figure for drive E (1 = A:): the ZALLOC environment item must */
/* be "ON" (case-insensitive) and the drive's bit must be set in the */
/* reduced allocation information mode vector (_RALLOC). The FAT scan is */
/* skipped by the kernel in that case, so the "free space" it reports is a */
/* meaningless 0. */
/* On exit,  Cy set => suppressed. DE is preserved. */
ZSUPP_Q:
	push	de
	ld	hl,ZALLOC_S
	call	ON_Q	/* NC => ZALLOC is "ON". */
	jr	c,ZSUP10
	xor	a	/* Get the reduced allocation */
	ld	c,_RALLOC	/* information mode vector: */
	call	BDOS	/* L = drives A: to H: bitmask. */
	pop	de
	push	de
	ld	a,l
	ld	b,e	/* Rotate the drive's bit (number */
ZSUP05:
	rra	/* E-1) into the carry. */
	djnz	ZSUP05
	pop	de
	ret

ZSUP10:
	or	a	/* Not suppressed => NC. */
	pop	de
	ret

ZALLOC_S:
	.ascii	"ZALLOC"
	.db	0

/* DIR lists the sizes in K from a threshold given by the DIRK */
/* environment item (see SETKMOD); DIRB is the same command with every */
/* figure in bytes. Both share everything past the mode setup. */
IY_DIRB:
	ld	a,0xFF	/* Bytes forced. */
	jr	DIR00
IY_DIR:
	xor	a	/* As the DIRK item says. */
DIR00:
	push	hl
	call	SETKMOD
	call	TFORM
	call	DFORM
	pop	hl
	ld	de,ENVDATA
	push	de
	call	NCOPY
	pop	hl
	ld	de,DIRROPTS
	call	PARSE
	call	z,CHKEOL
	ret	nz
	ld	a,(LOGDRV2)
	add	a,64
	ld	hl,ENVNAME
	ld	e,l
	ld	d,h
	ld	(hl),a
	inc	hl
	ld	(hl),58
	inc	hl
	ld	(hl),0x0
	call	VOL
	ret	nz
	ld	hl,OPTFLAG2	/* The directories too. */
	set	4,(hl)
	ld	a,(OPTFLAG1)
	ld	hl,DIRONE	/* /S: each directory of the tree */
	and	0x40	/* (see ATTREE), those with no */
	jp	nz,ATTREE	/* files left out. */
DIR10:
	set	1,(iy+0x8)
	call	FIRST
	jr	z,DIR25
	cp	E_NOFIL
	ret	nz
	ld	hl,OPTFLAG1
	bit	6,(hl)
	ret	nz
	xor	a
	scf
DIR25:
	ex	af,af
	ld	c,_WPATH	/* Get and print whole path string. */
	ld	de,ENVNAME+1
	call	BDOS
	ret	nz
	ld	(hl),a	/* Take off last item. */
	dec	hl
	ld	(hl),a	/* Fiddle for root directory. */
	push	de
	ld	a,0x2	/* Print 'Directory of'. */
	call	DMESS
	pop	de	/* DE -> whole path string. */
	ld	a,(LOGDRV2)	/* Get drive of first filename parsed. */
	call	CD	/* Call the CHDIR command to print drive */
	call	LPRINT	/* \ whole path string. */
	ld	hl,0x0	/* Zero accumulated file size. */
	ld	(VALUEL),hl	/* Low word. */
	ld	(VALUEH),hl	/* High word. */
	ld	(CNTFILE),hl	/* Zero number of files found count. */
	ld	bc,0x14B	/* Get the output width. */
	ld	a,0x4
	call	BDOS
	jr	nz,WIDE	/* Error => wide (shouldn't occur). */
	or	e	/* 0 => very wide, so use 80 columns. */
	jr	nz,SETCOL
WIDE:
	ld	a,0x50
SETCOL:
	ld	(COLMAX2),a	/* Save number of output columns. */
	cp	0x13
	jr	nc,DIR30
	ld	a,0x13
DIR30:
	add	a,0x3	/* Allow for trailing separators not */
	rrca	/* being printed after last filename. */
	rrca	/* Divide by 16 for number of filenames */
	rrca	/* per line in /W format. */
	rrca
	and	0xF
	ld	b,a	/* B'=max. number of filenames per line. */
	ld	c,0x0	/* C'=number on current line. */
	exx
	ex	af,af
DIR_LOOP:
	jp	c,DIR_DONE
	ld	hl,(CNTFILE)
	inc	hl
	ld	(CNTFILE),hl
	call	DFILNAM
	ld	hl,FIB1+0x15
	ld	de,VALUEL
	call	ADD32
	bit	0,(iy+0x5)
	jp	nz,DIRW
	ld	a,0xF
	call	MKMAXLEN
	ld	a,(COLMAX2)
	cp	d
	jp	c,DIR40
	ld	c,(ix+0xE)
	ld	a,115
	bit	2,c
	call	SPACE_Q
	ld	a,104
	bit	1,c
	call	SPACE_Q
	ld	a,114
	bit	0,c
	call	SPACE_Q
	ld	a,0x17
	call	MKMAXLEN
	ld	a,(COLMAX2)
	cp	d
	jr	c,DIR40
	bit	4,c
	jr	nz,DIR20
	call	PRSIZE	/* Print the size field. */
	xor	a
DIR20:
	ld	a,0x3
	call	nz,DMESS
	ld	a,0x20
	call	MKMAXLEN
	ld	a,(COLMAX2)
	cp	d
	jr	c,DIR40
	ld	hl,FIB1+0x12
	ld	a,(hl)
	dec	hl
	or	(hl)
	ld	a,0x1F
	call	z,DMESS
	jr	z,DIR40
	ld	c,0x0
	ld	ix,XBUF1+2
	push	ix
	call	DDATE
	pop	de
	call	PRTSTR
	ld	a,0x27
	call	MKMAXLEN
	ld	a,(COLMAX2)
	cp	d
	jr	c,DIR40
	ld	hl,FIB1+0xF
	ld	a,(hl)
	inc	hl
	or	(hl)
	ld	a,0x25
	call	z,DMESS
	jr	z,DIR40
	ld	ix,XBUF1+2
	push	ix
	call	DTIME
	pop	de
	push	af
	call	PRTSTR
	pop	af
	call	PRCHAR
DIR40:
	bit	3,(iy+0x5)
	jr	z,DIR50
	exx
	ld	a,c
	or	a
	jr	z,DIR60
	ld	c,0x0
	exx
DIR50:
	call	LPRINT
	jr	DIR_NEXT

DIR60:
	ld	c,0x28
	exx
	ld	a,32
	call	PRCHAR
	ld	a,32
	call	PRCHAR
	jr	DIR_NEXT

DIRW:
	exx	/* E=no. filenames on line, D=max. no. */
	inc	c	/* Another filename printed. */
	ld	a,c
	cp	b	/* Last one on line just printed ? */
	jr	c,WSPC	/* Print separating spaces if not. */
	call	LPRINT	/* Else print new line. */
	xor	a	/* Set current count back to 0, set NC. */
	ld	c,a
WSPC:
	exx
	ld	b,0x4	/* Print 4 spaces. */
	call	c,SPACES
DIR_NEXT:
	call	NEXT
	jp	DIR_LOOP

DIR_DONE:
	ret	nz
	exx
	or	c
	call	nz,LPRINT
	ld	a,0x4
	call	DMESS
	call	PRLENK	/* Print the total, in bytes or Ks. */
	ld	a,0x5
	call	DMESS
	ld	hl,(CNTFILE)
	push	hl
	ld	ix,XBUF1
	push	ix
	call	D16
	pop	de
	call	PRTSTR
	pop	hl
	dec	hl
	ld	a,h
	or	l
	ld	a,0x9
	jr	z,FILE
	ld	a,0xA
FILE:
	call	DMESS
	ld	a,(LOGDRV2)	/* Get drive of first filename parsed. */
	ld	e,a
	call	ZSUPP_Q	/* Zero alloc mode active => display */
	jp	c,LPRINT	/* nothing about the free space. */
	xor	a
	call	GETDSP	/* HL:DE = free bytes. */
	jp	nz,LPRINT
	ld	(VALUEL),de	/* Save in 32 bit number buffer. */
	ld	(VALUEH),hl
	jr	c,FILE10
	call	PRLENK	/* Print no. bytes or Ks. */
	jr	FILE20
FILE10:
	ld	de,VALUEL	/* It is in K already. */
	ld	a,0x85
	call	PLK10
FILE20:
	ld	a,0x6	/* Print 'free'. */
	call	DMESS
	jp	LPRINT

/* Set up the size display mode for the listing (DIRKMODE, used by */
/* PRSIZE and PRLENK through KMODE?). A = FF: every figure in bytes (DIRB). */
/* A = 0: from the DIRK environment item. "0" or "OFF" (any case) selects */
/* the file sizes in bytes, with the totals in K from 1K up (mode 0); a */
/* number from 1 to 65535 is the size in K from which every figure is */
/* shown in K (mode 1). The number, 0 included, may be followed by one or */
/* two letters that replace the "K" suffix of the figures shown in K (case */
/* preserved). Any other value (the item not existing included) selects */
/* the default: threshold 10K, suffix "K". */
SETKMOD:
	ld	(DIRKMODE),a
	or	a
	ret	nz	/* Bytes forced. */
	call	DEFSFX	/* Suffix "K" unless DIRK says otherwise. */
	ld	hl,DIRK_S
	call	OFF_Q	/* Reads the item into XBUF2. NC => it */
	jr	c,SKM10	/* starts with "OFF", which is only */
	ld	a,(XBUF2+3)	/* the real thing when nothing */
	or	a	/* follows. */
	jr	z,SKM25	/* DIRK=OFF => mode 0. */
SKM10:
	ld	hl,XBUF2
	call	GET16	/* DE = the number (else default). */
	jr	nz,SKM20
	push	de
	ld	de,DIRKSFX	/* Then up to two letters, which */
	ld	b,0x2	/* must end the value. */
SKM12:
	ld	a,(hl)
	or	a
	jr	z,SKM16
	cp	65
	jr	c,SKM14
	cp	90+1
	jr	c,SKM13
	cp	97
	jr	c,SKM14
	cp	122+1
	jr	nc,SKM14
SKM13:
	ld	(de),a
	inc	de
	inc	hl
	djnz	SKM12
	ld	a,(hl)	/* Three letters or more => default. */
	or	a
	jr	nz,SKM14
SKM16:
	ld	a,b	/* Any letter => it is the suffix */
	cp	0x2	/* (else the default "K" stays). */
	jr	z,SKM18
	xor	a
	ld	(de),a
SKM18:
	pop	de
	ld	a,d	/* DIRK=0 => mode 0. */
	or	e
	jr	nz,SKM22
SKM25:
	ld	de,0x1	/* Mode 0: totals in K from 1K up. */
	jr	SKM30
SKM14:
	pop	de	/* Invalid value: the default, with */
	call	DEFSFX	/* the "K" suffix restored. */
SKM20:
	ld	de,0xA	/* Default threshold: 10K. */
SKM22:
	ld	a,0x1	/* Mode 1: every figure in K from the */
	ld	(DIRKMODE),a	/* threshold up. */
SKM30:
	xor	a	/* A:DE = DE * 4, so the bytes 0, E, */
	sla	e	/* D, A are DE * 1024 = the */
	rl	d	/* threshold in bytes. */
	rla
	sla	e
	rl	d
	rla
	ld	hl,DIRKTHR
	ld	(hl),0x0
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(hl),a
	ret

DEFSFX:
	ld	hl,DIRKSFX	/* The default suffix: "K". */
	ld	(hl),75
	inc	hl
	ld	(hl),0x0
	ret

DIRK_S:
	.ascii	"DIRK"
	.db	0

/* Decide how the 32-bit byte count at (DE) is displayed. On exit, */
/* Cy set => in K: DE -> DIRKTMP, holding the count divided by 1024 and */
/* rounded to the nearest (halves up); NC => in bytes, DE unchanged. That */
/* is, bytes are not forced (DIRKMODE <> FF) and the count reaches the */
/* threshold (DIRKTHR). BC and HL are preserved. */
KMODE_Q:
	ld	a,(DIRKMODE)
	xor	0xFF	/* Bytes forced => NC. */
	ret	z
	push	hl
	push	bc
	push	de
	ld	hl,DIRKTHR	/* Count - threshold, for the borrow: */
	ld	b,0x4	/* Cy => below the threshold. */
KM10:
	ld	a,(de)
	sbc	a,(hl)
	inc	de
	inc	hl
	djnz	KM10
	pop	de
	jr	c,KM40
	inc	de	/* DIRKTMP = count / 256 (the three */
	ld	hl,DIRKTMP	/* high bytes, then a 0)... */
	ld	b,0x3
KM20:
	ld	a,(de)
	ld	(hl),a
	inc	de
	inc	hl
	djnz	KM20
	ld	(hl),0x0
	dec	hl	/* ...then / 4 more: HL -> its third */
	ld	b,0x2	/* byte (the top one stays 0). */
KM30:
	srl	(hl)
	dec	hl
	rr	(hl)
	dec	hl
	rr	(hl)	/* Cy = the bit shifted out. */
	inc	hl
	inc	hl
	djnz	KM30
	ld	de,DIRKTMP
	jr	nc,KM35	/* Bit 9 of the count set => half a K */
	ld	hl,DIRKTMP	/* or more left over: round up. */
	ld	b,0x4
KM32:
	inc	(hl)
	jr	nz,KM35
	inc	hl
	djnz	KM32
KM35:
	scf	/* In K. */
	jr	KM45
KM40:
	or	a	/* In bytes (the borrow set Cy). */
KM45:
	pop	bc
	pop	hl
	ret

/* Print the size of the file in FIB1 as a right-aligned 7-column */
/* field: the rounded K count followed by the suffix (DIRKSFX) when KMODE? */
/* says so in mode 1, the bytes otherwise. Figures too big for the field */
/* (10,000,000 bytes, or 1,000,000K with a one-letter suffix, and over) */
/* widen it. BC' (the /W and /2 layout state) is kept. */
PRSIZE:
	ld	de,FIB1+0x15
	ld	a,(DIRKMODE)
	xor	0x1	/* Only mode 1 shows file sizes in K */
	jr	nz,PRS02	/* (NC here: bytes). */
	call	KMODE_Q	/* Cy => in K, DE -> the K count. */
PRS02:
	push	af
	ld	a,32	/* 8-column space-padded number, the */
	ld	ix,XBUF1	/* suffix appended when needed. */
	call	D32
	pop	af
	ld	de,XBUF1
	ld	b,0x1	/* Leading spaces to drop: 1 for the */
	jr	nc,PRS10_files	/* bytes, 1 more per suffix letter */
	ld	hl,DIRKSFX	/* for the K figure. */
PRS05:
	ld	a,(hl)
	ld	(ix),a
	inc	ix
	inc	hl
	or	a
	jr	z,PRS10_files
	inc	b
	jr	PRS05
PRS10_files:
	ld	a,(de)
	cp	32
	jr	nz,PRS20_files
	inc	de
	djnz	PRS10_files
PRS20_files:
	jp	PRTSTR

/* Print the 32-bit number at VALUEL/VALUEH as 'n byte(s)', or as */
/* 'nK' (rounded, with the suffix from DIRK in place of the K) when KMODE? */
/* says so: the DIR totals rules, unlike PRLEN's truncating rule that the */
/* FREE command keeps. */
PRLENK:
	ld	de,VALUEL
	call	KMODE_Q	/* Cy => in K, DE -> the K count. */
	ld	a,0x85	/* The suffix (DIRKSFX), then #85: */
	jr	c,PLK10	/* nothing, or 'bytes' in Japanese. */
	ld	hl,(VALUEL)	/* ' bytes', or ' byte' for exactly */
	dec	hl	/* 1. */
	ld	a,h
	or	l
	ld	hl,(VALUEH)
	or	h
	or	l
	ld	a,0xC
	jr	nz,PLK10
	ld	a,0xB
PLK10:
	push	af
	xor	a	/* No padding. */
	ld	ix,XBUF1
	push	ix
	call	D32
	pop	de
	call	PRTSTR
	pop	af
	cp	0x85
	jr	nz,PLK20
	push	af
	ld	de,DIRKSFX
	call	PRTSTR
	pop	af
PLK20:
	jp	DMESS

DFILNAM:
	ld	hl,FIB1+1	/* Point to filename to print. */
	ld	b,0x8	/* Print 8 characters of filename. */
	ld	a,(hl)	/* '.' or '..' ? */
	cp	46
	jr	nz,NODOTS	/* Print filename if not. */
	inc	hl
	cp	(hl)	/* '..' ? */
	jr	nz,DDOT	/* Print one dot & 7 spaces if not. */
	dec	b	/* Else print two dots & 6 spaces, */
	call	PRCHAR	/* First dot. */
	ld	a,(hl)	/* Second dot. */
	inc	hl
DDOT:
	call	PRCHAR
	call	SPACES
	jr	DEXT

NODOTS:
	call	DEX10
	ld	a,46
	ld	c,32
	bit	0,(iy+0x5)
	jr	z,DEDOT
	cp	(hl)
	jr	nz,NODOT
	ld	c,a
DEDOT:
	cp	(hl)	/* Skip '.' if there. */
	jr	nz,NODOT
	inc	hl
NODOT:
	ld	a,c
	call	PRCHAR	/* Output character. */
DEXT:
	ld	b,0x3
DEX10:
	ld	a,(hl)
	or	a
	jr	z,SPACES
	inc	hl
	push	af
	bit	0,(iy+0x5)
	jr	z,DEX20
	ld	a,(FIB1+14)
	bit	4,a
	jr	z,DEX20
	pop	af
	call	MKLOWER
	push	af
DEX20:
	pop	af
	cp	46
	jr	nz,SPA10
	dec	hl
SPACES:
	call	SPACE
	djnz	SPACES
	ret

SPA10:
	call	PRCHAR
	djnz	DEX10
	ret

MKMAXLEN:
	exx
	bit	3,(iy+0x5)
	jr	z,MKM10
	add	a,c
MKM10:
	exx
	ld	d,a
	ret

/* DIR /S for ATTREE: the listing of one directory, its errors left */
/* out. */
DIRONE:
	call	DIR10
	xor	a
	ret

/* The / options: /S is the subdirectories (as in MS-DOS 5) where the */
/* command goes through them, and /H the hidden and the system files */
/* (MSX disks cannot boot with IO.SYS or MSXDOS.SYS made system files). */
DIRROPTS:
	.db	83	/* /S: the subdirectories too. */
	.db	0x40
DIROPTS:
	.db	87
	.db	0x1
	.db	50
	.db	0x8
SPHOPTS:
	.db	80
	.db	0x0
	.db	72	/* /H: hidden and system files. */
	.db	0x6
	.db	0

/* This is the MD/MKDIR command routine, which simply parses a directory */
/* path from the command line and creates it. */
IY_MKDIR:
	and	(hl)
	ld	a,E_NOPAR	/* 'Missing parameter' if no parameters */
	ret	z	/* given. */
	call	PRS	/* Parse directory path. */
	call	z,GCHKEOL	/* Check for garbage. */
	ret	nz	/* Ret if error. */
	ld	(hl),a	/* Make sure string is null terminated. */
	ld	a,b	/* Give error if last item is null or */
	and	0x18	/* ambiguous (this test saves setting */
	ld	a,E_IPATH	/* up a template filname in a FIB). */
	ret	z
	bit	5,b
	ret	nz
	ld	bc,0x1042	/* Find new sub-directory. */
	ld	ix,FIB1
	jp	BDOS

/* Displays or sets the volume  name.   A  volume  name  is  changed  by */
/* creating a new one which automatically deletes any existing one. */
/* The entry point DVOL is used by the DIR command to display the volume */
/* name on the disk. */
IY_VOL:
	ld	b,0x8	/* Parse a volume name. */
	call	_PRS
	call	z,GCHKEOL	/* Check for garbage at end of line. */
	ret	nz
	ld	(hl),a	/* Ensure string is null terminated. */
	ld	ix,FIB1
	ld	c,_FNEW
	bit	0,b
	ld	b,0x8
	jp	nz,BDOS	/* Create new volume name if yes. */
VOL:
	ld	ix,FIB1
	ld	bc,0x840
	call	BDOS	/* Look for volume name. */
	jr	z,DVOL	/* OK if no error or file not found. */
	cp	E_NOFIL
	ret	nz
DVOL:
	push	af	/* Save volume name found flag. */
	ld	a,0x10	/* Print 'Volume in drive '. */
	call	DMESS
	ld	a,(FIB1+0x19)	/* Get actual drive letter. */
	add	a,64
	call	PRCHAR	/* Print it in ASCII. */
	ld	a,0x11
	call	DMESS	/* Print stuff after drive (': '). */
	pop	af	/* Get volume name flag. */
	or	a
	ld	a,0x12	/* Print 'has no name' if no volume */
	jr	z,DVO10	/* name found, else 'is' and the */
	call	DMESSCR	/* volume name from the FIB. */
	jr	DRVINF
DVO10:
	ld	a,0x13
	call	DMESS
	ld	de,FIB1+1
	call	DMSCR

/* Print the mapping particulars of the drive just reported on, */
/* when it is not an ordinary driver-mapped drive: a mounted disk image */
/* file, the RAM disk or a ghost drive (_GDLI tells which apply). */
/* Ordinary drives print nothing. (A "partition mapping pending" state */
/* cannot be seen here: the drive access that produced the volume line */
/* either resolved the mapping or failed the whole command.) */
DRVINF:
	ld	a,(FIB1+0x19)	/* The drive, counted from 0 for */
	dec	a	/* _GDLI. */
	ld	hl,XBUF1	/* 64 byte drive info buffer. */
	ld	c,_GDLI
	call	BDOS
	or	a
	jr	nz,DRI08
	ld	a,(XBUF1)	/* The drive status decides: */
	cp	0x3	/* 3 = a mounted image file; */
	jr	z,DRI30
	cp	0x4	/* 4 = the RAM disk; */
	jr	z,DRI20
	cp	0x5	/* 5 = a ghost drive. */
	jr	z,DRI10
DRI08:
	xor	a	/* Nothing special to report. */
	ret

DRI10:
	call	SPACE	/* ' Ghost drive of X:'. */
	ld	a,0x6E
	call	DMESS
	ld	a,(XBUF1+1)	/* The main drive, counted from 0. */
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	jp	LPRINT

DRI20:
	ld	a,0x81	/* ' Drive mapped to the RAM disk'. */
	jp	DMESSCR

DRI30:
	ld	a,0x82	/* ' Drive mapped to file X on Y:', */
	call	DMESS	/* plus ' (read only)' when the */
	ld	de,XBUF1+4	/* mount is read-only. */
	call	PRTSTR
	ld	a,0x83
	call	DMESS
	ld	a,(XBUF1+1)	/* The host drive, counted from 0. */
	add	a,65
	call	PRCHAR
	ld	a,58
	call	PRCHAR
	ld	a,(XBUF1+2)	/* Bit 0 = read-only mount. */
	rra
	jp	nc,LPRINT
	ld	a,0x71
	jp	DMESSCR
__endasm;
