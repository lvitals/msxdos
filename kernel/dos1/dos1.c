/* The DOS 1 kernel: MSX-DOS 1 for a machine with 64 KiB and no mapper, where
 * the full kernel does not fit.  IO.SYS puts it in RAM, in its own place,
 * and leaves to the Disk ROM only the hardware: DSKIO, DSKCHG and GETDPB.
 *
 * Written from the public documentation of the functions and from what
 * tests/dos1fn.c shows of them; it has no code of any other kernel.
 *
 * It is linked twice, at two pages, and IO.SYS moves it to its place
 * by the bytes that differ (the Makefile, dostool relocs).  The code is in
 * pages 2 and 3: page 1 is of the Disk ROM during a disk call, and page 0 of
 * the BIOS during a BIOS call.  The stack, at its end, must be in page 3
 * (see BDOS); IO.SYS leaves the kernel of the Disk ROM if it would not be.
 * Nothing of IO.SYS stays in memory with it: it loads COMMAND.COM too (WARM).
 *
 * IY is the FCB and IX the DPB everywhere in the disk part.  Only FAT12, and
 * only the root directory, as in every DOS 1 kernel: COMMAND.COM does the
 * subdirectories (command/c/fs.c). */

__asm
	.text
	.globl	D1_START

; the work area of the Disk ROM: the documented part of it
RAMAD1	= 0xF342	; slot of the RAM in page 1
DATBUF	= 0xF34F	; -> a sector buffer: here, of the data of files
DIRBUF	= 0xF351	; -> another: here, of the directory
SECBUF	= 0xF34D	; -> another, of the drivers: here, the line editor
DPBLST	= 0xF355	; -> the DPB of each drive
DMA	= 0xF23D	; the transfer address
CURDRV	= 0xF247	; the current drive, 0 = A:
VERFLG	= 0xF30D	; VERIFY: the drivers read it
DISKVE	= 0xF323	; -> the address of the disk error routine
BREAKV	= 0xF325	; -> the address of the CTRL+C routine
AUXIN	= 0xF327	; the routines of AUX
AUXOUT	= 0xF32C
CLKFLG	= 0xF338	; not 0: there is a clock chip
P3BDOS	= 0xF37D	; the DOS entry of BASIC
DRVTBL	= 0xFB21	; drives and slot of each interface, four pairs
INTFLG	= 0xFC9B	; 3: CTRL+STOP
GETPNT	= 0xF3FA	; the next key in the buffer
EXPTBL	= 0xFCC1	; the slot of the BIOS
CALSLT	= 0x001C

; the routines of a disk interface
DSKIO	= 0x4010
DSKCHG	= 0x4013
GETDPB	= 0x4016
; and of the BIOS
CHSNS	= 0x009C
CHGET	= 0x009F
CHPUT	= 0x00A2
LPTOUT	= 0x00A5

; a DPB
D_DRV	= 0
D_MEDIA	= 1
D_CMASK	= 6		; sectors per cluster - 1
D_CSHFT	= 7		; the power of 2 of them + 1
D_FAT	= 8		; first sector of the FAT
D_NFAT	= 10
D_MAXE	= 11		; entries of the directory
D_REC	= 12		; first sector of data
D_MAXC	= 14		; the last cluster
D_SPF	= 16
D_DIR	= 17		; first sector of the directory
D_FBUF	= 19		; -> the FAT in memory; the byte before it: 0, 1 =
			; to be written, FFh = not read
; an FCB
F_NAME	= 1
F_EX	= 12
F_RS	= 14		; record size
F_SIZE	= 16
F_DATE	= 20
F_TIME	= 22
F_DEV	= 24		; a device (bit 7), or the drive; bit 6: not changed
F_LOC	= 25		; the entry in the directory
F_TOP	= 26		; first cluster
F_CLU	= 28		; the last one used
F_REL	= 30		; and which one of the file it is
F_CR	= 32
F_RR	= 33		; random record

D1_START:
	.ascii	"MSXD1K"	; COMMAND.COM and IO.SYS know it by this
	jp	BDOS		; +6: the DOS entry, (0006h)
	jp	REMOVE		; +9: BASIC is about to start
	jp	INSTALL		; +12
	jp	VECTORS		; +15: COMMAND.COM starts

; ---- the DOS call

; The stack of the caller, if it is in page 3.  Pages 0 and 1 are of the BIOS
; and of the Disk ROM during their calls, and the drivers put themselves in
; page 2 to read or write below 8000h.
BDOS:
	ld	(SAVHL),hl
	ld	hl,0
	add	hl,sp
	ld	a,h
	cp	0xC0
	jr	nc,BD_GO
	ld	(USERSP),hl
	ld	sp,KSTACK
	ld	hl,BD_BACK
	push	hl
BD_GO:
	ld	a,c
	cp	0x31
	jr	nc,BD_NONE
	ld	hl,FUNCS
	push	bc
	ld	b,0
	add	hl,bc
	add	hl,bc
	pop	bc
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	push	hl
	ld	hl,(SAVHL)
	ret			; to the function
BD_NONE:
	xor	a
	ld	b,a			; (the version, for those who ask 6Fh)
; A in L too, as CP/M does
RETA:
	ld	l,a
	ld	h,0
	ret
BD_BACK:
	ld	sp,(USERSP)
	ret

FUNCS:
	.dw	F_TERM, F_CONIN, F_CONOUT, F_AUXIN, F_AUXOUT, F_LST, F_DIRIO, F_DIRIN
	.dw	F_INNOE, F_STROUT, F_BUFIN, F_CONST, F_VER, F_RESET, F_SELDSK, F_OPEN
	.dw	F_CLOSE, F_SFIRST, F_SNEXT, F_DEL, F_RDSEQ, F_WRSEQ, F_CREATE, F_RENAME
	.dw	F_LOGIN, F_CURDRV, F_SETDTA, F_ALLOC, BD_NONE, BD_NONE, BD_NONE, BD_NONE
	.dw	BD_NONE, F_RDRND, F_WRRND, F_FSIZE, F_SETRND, BD_NONE, F_WRBLK, F_RDBLK
	.dw	F_WRZER, BD_NONE, F_GDATE, F_SDATE, F_GTIME, F_STIME, F_VERIFY, F_RDABS
	.dw	F_WRABS

F_TERM:
	jp	0

F_VER:
	ld	a,0x22
	jr	RETA

; ---- the console

; a routine of the BIOS, IX: A in and out, the other registers are kept
BIOS:
	push	iy
	push	hl
	push	de
	push	bc
	ld	iy,(EXPTBL-1)
	call	CALSLT
	ei
	pop	bc
	pop	de
	pop	hl
	pop	iy
	ret
PUTRAW:
	push	ix
	ld	ix,CHPUT
	call	BIOS
	pop	ix
	ret
PUTPRN:
	push	ix
	ld	ix,LPTOUT
	call	BIOS
	pop	ix
	ret
GETKEY:
	push	ix
	ld	ix,CHGET
	call	BIOS
	pop	ix
	ret
; NZ: a key is waiting
ANYKEY:
	push	ix
	ld	ix,CHSNS
	call	BIOS
	pop	ix
	ret

; a character to the console, and to the printer after CTRL+P
PUTC:
	push	af
	call	PUTRAW
	ld	a,(PRTFLG)
	or	a
	jr	z,PC_END
	pop	af
	jr	PUTPRN
PC_END:
	pop	af
	ret

; the control keys, while a program writes: CTRL+S stops until another key
; comes, CTRL+P and CTRL+N are the printer, CTRL+C and CTRL+STOP
; end the program.  NZ: another key is waiting.
STATUS:
	ld	a,(INTFLG)
	cp	3
	jr	z,BREAK
	call	ANYKEY
	ret	z
	push	hl
	ld	hl,(GETPNT)
	ld	a,(hl)
	pop	hl
	cp	19
	jr	z,ST_WAIT
	call	ISCTRL
	ret	nz
	call	GETKEY
	call	CTRLKEY
	jr	STATUS
ST_WAIT:
	call	GETKEY
	call	GETKEY
	cp	3
	jr	z,BREAK
	jr	STATUS

; Z: the key A is one of those that never reach a program
ISCTRL:
	cp	3
	ret	z
	cp	16
	ret	z
	cp	14
	ret
CTRLKEY:
	cp	3
	jr	z,BREAK
	cp	16			; CTRL+P: not 0; CTRL+N: 0
	ld	a,0
	jr	nz,CK_SET
	inc	a
CK_SET:
	ld	(PRTFLG),a
	ret

BREAK:
	xor	a
	ld	(INTFLG),a
	ld	hl,MSG_BREAK
	call	PRINT
	ld	hl,(BREAKV)
GOVEC:				; (A, BC and DE are for the routine)
	push	de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	ex	de,hl
	pop	de
	jp	(hl)

; a key, with the control ones done
KEYC:
	call	GETKEY
	call	ISCTRL
	ret	nz
	call	CTRLKEY
	jr	KEYC

F_CONIN:
	call	KEYC
	call	ECHO
	jr	RETA1
F_INNOE:
	call	KEYC
	jr	RETA1
F_DIRIN:
	call	GETKEY
RETA1:
	jp	RETA

F_CONOUT:
	call	STATUS
	ld	a,e
	jp	PUTC

F_DIRIO:
	ld	a,e
	inc	a
	jr	nz,DI_OUT
	call	ANYKEY
	ld	a,0
	jr	z,RETA1
	call	GETKEY
	jr	RETA1
DI_OUT:
	dec	a
	jp	PUTRAW

F_AUXIN:
	call	AUXIN
	jr	RETA1
F_AUXOUT:
	ld	a,e
	jp	AUXOUT
F_LST:
	ld	a,e
	jp	PUTPRN

F_STROUT:
	ld	a,(de)
	cp	36
	ret	z
	inc	de
	push	de
	ld	e,a
	call	F_CONOUT
	pop	de
	jr	F_STROUT

F_CONST:
	call	STATUS
	ld	a,0
	jr	z,RETA1
	dec	a
	jr	RETA1

; the text at HL, ended by 0
PRINT:
	ld	a,(hl)
	or	a
	ret	z
	inc	hl
	call	PUTC
	jr	PRINT

; a character as it is typed: ^X for a control one
ECHO:
	cp	13
	jr	z,EC_PUT
	cp	9
	jr	z,EC_PUT
	cp	10
	jr	z,EC_PUT
	cp	32
	jr	nc,EC_PUT
	push	af
	ld	a,94
	call	PUTC
	pop	af
	push	af
	add	a,64
	call	PUTC
	pop	af
	ret
EC_PUT:
	jp	PUTC

; ---- a line, edited over the one the buffer had (its template)

; The template is at (SECBUF), the new line 256 bytes after it.
; C: length of the line; B: place in the template; E: length of the template
F_BUFIN:
	ld	(LNBUF),de
	ld	a,(de)
	or	a
	ret	z
	ld	(LNMAX),a
	ld	hl,(SECBUF)
	inc	de
	ld	a,(de)			; there is a template if its CR is
	ld	c,a			; where it should be
	inc	de
	push	hl
	ld	b,0
	ex	de,hl
	push	bc
	ld	a,(LNMAX)
	ld	b,a
	ld	a,c
	cp	b
	pop	bc
	ld	a,c
	jr	nc,BI_NOTPL
	push	hl
	add	hl,bc
	ld	a,(hl)
	pop	hl
	cp	13
	ld	a,c
	jr	z,BI_TPL
BI_NOTPL:
	xor	a
BI_TPL:
	ld	c,a
	push	af
	or	a
	jr	z,BI_COPIED
	ldir
BI_COPIED:
	pop	af
	pop	hl
	ld	e,a
	xor	a
	ld	(INSFLG),a
	ld	a,(0xF3DD)		; CSRX
	ld	(LNCOL),a
BI_NEW:
	ld	bc,0
BI_KEY:
	call	KEYC
	ld	hl,BI_KEYS
BI_LOOK:
	ld	d,(hl)
	inc	hl
	cp	d
	jr	z,BI_FOUND
	inc	hl
	inc	hl
	inc	d			; FFh: the end of the table
	jr	nz,BI_LOOK
	call	BI_PUT			; any other one is written
	jr	c,BI_KEY		; (no room)
	ld	a,(INSFLG)		; over a character of the template
	or	a
	jr	nz,BI_KEY
BI_SKIP1:
	ld	a,b
	cp	e
	jr	nc,BI_KEY
	inc	b
	jr	BI_KEY
BI_FOUND:
	push	hl
	ld	hl,BI_KEY
	ex	(sp),hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	jp	(hl)

BI_KEYS:
	.db	13
	.dw	BI_END
	.db	10
	.dw	BI_LF
	.db	8
	.dw	BI_BS
	.db	29
	.dw	BI_BS
	.db	127
	.dw	BI_DEL
	.db	28
	.dw	BI_COPY1
	.db	31
	.dw	BI_COPY
	.db	24
	.dw	BI_UPTO
	.db	12
	.dw	BI_SKIP
	.db	30
	.dw	BI_VOID
	.db	21
	.dw	BI_VOID
	.db	27
	.dw	BI_VOID
	.db	18
	.dw	BI_INS
	.db	11
	.dw	BI_TOTPL
	.db	1
	.dw	BI_NOP
	.db	255
	.dw	BI_NOP

; the character A at the end of the line; carry: there is no room
BI_PUT:
	ld	d,a
	ld	a,(LNMAX)
	cp	c
	jr	z,BP_FULL
	call	LNADR
	ld	(hl),d
	inc	c
	ld	a,d
	call	ECHO
	or	a
	ret
BP_FULL:
	ld	a,7
	call	PUTRAW
	scf
	ret

; HL := the place C of the line; TPADR: the place B of the template
LNADR:
	ld	hl,(SECBUF)
	inc	h
	push	bc
	ld	b,0
	add	hl,bc
	pop	bc
	ret
TPADR:
	push	bc
	ld	c,b
	ld	b,0
	ld	hl,(SECBUF)
	add	hl,bc
	pop	bc
	ret

BI_LF:
	ld	a,13
	call	PUTC
	ld	a,10
	jp	PUTC

BI_INS:
	ld	a,(INSFLG)
	cpl
	ld	(INSFLG),a
BI_NOP:
	ret

; back a character, in the template too
BI_BS:
	ld	a,c
	or	a
	ret	z
	call	RUBOUT
	ld	a,(INSFLG)
	or	a
	ret	nz
	ld	a,b
	or	a
	ret	z
	dec	b
	ret

; the last character of the line, off the line and the screen
RUBOUT:
	push	de
	push	bc
	dec	c
	ld	b,c			; the column where it is
	ld	hl,(SECBUF)
	inc	h
	ld	a,(LNCOL)
	dec	a
	ld	d,a
	inc	b
RB_COL:
	ld	a,(hl)
	inc	hl
	ld	e,1			; E := its width
	cp	9
	jr	nz,RB_NOTAB
	ld	a,d
	and	7
	ld	e,a
	ld	a,8
	sub	e
	ld	e,a
	jr	RB_ADD
RB_NOTAB:
	cp	32
	jr	nc,RB_ADD
	inc	e
RB_ADD:
	ld	a,d
	add	a,e
	ld	d,a
	djnz	RB_COL
	ld	b,e
RB_ERASE:
	push	bc
	ld	hl,MSG_RUB
	call	PRINT
	pop	bc
	djnz	RB_ERASE
	pop	bc
	pop	de
	dec	c
	ret

BI_VOID:
	ld	a,c
	or	a
	jr	z,BV_END
	call	RUBOUT
	jr	BI_VOID
BV_END:
	ld	b,a
	ret

; the line is now the template
BI_TOTPL:
	ld	a,64
	call	PUTC
	call	BI_LF
	ld	e,c
	ld	a,c
	ld	bc,0
	or	a
	ret	z
	push	de
	ld	c,a
	ld	de,(SECBUF)
	ld	h,d
	ld	l,e
	inc	h
	ldir
	pop	de
	ld	a,(0xF3DD)
	ld	(LNCOL),a
	ret

BI_DEL:
	ld	a,b
	cp	e
	ret	nc
	inc	b
	ret

; from the template: one character, all, or up to the one typed next
BI_COPY1:
	ld	a,b
	cp	e
	ccf
	ret	c
	call	TPADR
	ld	a,(hl)
	inc	b
	jp	BI_PUT
BI_COPY:
	call	BI_COPY1
	jr	nc,BI_COPY
	ret
BI_UPTO:
	call	BI_SCAN
	ret	nz
BU_LOOP:
	ld	a,b
	cp	d
	ret	z
	push	de
	call	BI_COPY1
	pop	de
	jr	nc,BU_LOOP
	ret
BI_SKIP:
	call	BI_SCAN
	ret	nz
	ld	b,d
	ret

; Z: a key is typed, and D is where it is next in the template
BI_SCAN:
	call	KEYC
	ld	d,b
BS_LOOP:
	push	af
	ld	a,d
	cp	e
	jr	nc,BS_NONE
	inc	d
	ld	a,d
	cp	e
	jr	nc,BS_NONE
	push	bc
	ld	b,d
	call	TPADR
	pop	bc
	pop	af
	cp	(hl)
	jr	nz,BS_LOOP
	ret
BS_NONE:
	pop	af
	or	1
	ret

BI_END:
	pop	hl			; (BI_KEY)
	ld	a,13
	call	PUTC
	ld	de,(LNBUF)
	ld	a,(de)
	inc	de
	ex	de,hl
	ld	(hl),c
	inc	hl
	ex	de,hl
	sub	c			; the CR, if there is room
	push	af
	ld	hl,(SECBUF)
	inc	h
	ld	b,0
	ld	a,c
	or	a
	jr	z,BE_NONE
	ldir
BE_NONE:
	pop	af
	ret	z
	ld	a,13
	ld	(de),a
	ret

; ---- drives

; IX := the DPB of drive A (0 = A:), carry: there is none
SETDPB:
	push	hl
	push	de
	ld	hl,NDRIVES
	cp	(hl)
	ccf
	jr	c,SD_END
	ld	(DRIVE),a
	add	a,a
	ld	e,a
	ld	d,0
	ld	hl,DPBLST
	add	hl,de
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	push	de
	pop	ix
SD_END:
	pop	de
	pop	hl
	ret

; IX := the DPB of the drive A of an FCB (0 = the current one)
FCBDRV:
	or	a
	jr	nz,FD_NUM
	ld	a,(CURDRV)
	inc	a
FD_NUM:
	dec	a
	jr	SETDPB

; IYh := the slot of the drive of IX, A := its number in the interface
UNIT:
	push	hl
	ld	a,(DRIVE)
	ld	hl,DRVTBL
UN_NEXT:
	cp	(hl)
	jr	c,UN_HERE
	sub	(hl)
	inc	hl
	inc	hl
	jr	UN_NEXT
UN_HERE:
	inc	hl
	push	af
	ld	a,(hl)
	ld	(CALLIY+1),a
	pop	af
	pop	hl
	ld	iy,(CALLIY)
	ret

; a routine of the interface, (DRVRTN), of the drive of IX: A, IX and IY are
; ours, the other registers its own
DRIVER:
	push	iy
	push	ix
	push	af
	call	UNIT
	ld	(CALLIY),a		; (its low byte is free)
	pop	af			; the carry
	ld	a,(CALLIY)
	ld	ix,(DRVRTN)
	call	CALSLT
	ei
	pop	ix
	pop	iy
	ret

; B sectors from DE to HL: carry clear reads, set writes.  Carry: the error A
SECTORS:
	push	hl
	ld	hl,DSKIO
	ld	(DRVRTN),hl
	pop	hl
	push	bc
	push	de
	push	hl
	ld	c,(ix+D_MEDIA)
	call	DRIVER
	pop	hl
	pop	de
	pop	bc
	ret

; the same, with the disk error routine; it comes back only without error,
; or if the error is ignored
RDSECS:
	or	a
	jr	IO_GO
WRSECS:
	scf
IO_GO:
	push	af
	call	SECTORS
	jr	nc,IO_OK
	ld	c,a
	pop	af
	push	af
	ld	a,c
	res	0,a
	jr	nc,IO_ERR		; bit 0: it was writing
	set	0,a
IO_ERR:
	push	hl
	push	de
	push	bc
	push	ix
	push	iy
	ld	c,a			; C = error, A = drive, DE = sector
	ld	a,(DRIVE)
	ld	hl,(DISKVE)
	call	GOVEC
	ld	a,c
	pop	iy
	pop	ix
	pop	bc
	pop	de
	pop	hl
	or	a
	jr	z,IO_OK			; 0 ignore, 1 retry, 2 abort
	dec	a
	jr	nz,ABORT
	pop	af
	jr	IO_GO
IO_OK:
	pop	af
	or	a
	ret

; nothing of what is in memory goes to that disk
ABORT:
	xor	a
	ld	(DIRDTY),a
	ld	(DATDTY),a
	call	DROPALL
	ld	hl,(BREAKV)
	jp	GOVEC

; the disk error routine, when the program has none
DISKERR:
	push	af
	ld	a,c
	push	af
	call	ERRMSG
	call	PRINT
	pop	af
	rrca
	ld	hl,MSG_READ
	jr	nc,DE_RW
	ld	hl,MSG_WRITE
DE_RW:
	call	PRINT
	pop	af
	add	a,65
	call	PUTC
DE_ASK:
	ld	hl,MSG_ARI
	call	PRINT
	call	GETKEY
	push	af
	call	ECHO
	pop	af
	and	0xDF
	ld	c,2
	cp	65
	jr	z,DE_END
	dec	c
	cp	82
	jr	z,DE_END
	dec	c
	cp	73
	jr	nz,DE_ASK
DE_END:
	ld	hl,MSG_CRLF
	jp	PRINT

; HL := the text of the error A
ERRMSG:
	and	0x0E
	ld	hl,MSG_ERRS
	ld	b,a
	srl	b
	ret	z
EM_NEXT:
	ld	a,(hl)
	inc	hl
	or	a
	jr	nz,EM_NEXT
	ld	a,(hl)			; the last text is for the rest
	or	a
	jr	z,EM_LAST
	djnz	EM_NEXT
	ret
EM_LAST:
	ld	hl,MSG_DISK
	ret

; The disk in the drive of IX, before using it: if it is another one, or
; it may be (and nothing waits to be written to it), its FAT is read again.
; SAMEDISK is for a file that is open: "it may be" is not enough.
; Carry: the FAT could not be read.
CHKDISK:
	xor	a
	jr	CD_GO
SAMEDISK:
	ld	a,1
CD_GO:
	ld	(CDOPEN),a
	call	OWNFAT
	call	ISNEW
	jr	c,CD_NEW
	call	FATFLG
	ld	a,(hl)
	inc	a
	jr	z,CD_NEW		; not read yet
	ld	a,b
	or	a
	jr	z,CD_MAYBE
	inc	a
	jr	z,CD_NEW
CD_SAME:
	ld	a,(hl)
	cp	2			; the buffer was of another drive
	jr	z,CD_READ
	or	a
	ret
CD_MAYBE:
	ld	a,(CDOPEN)
	or	a
	jr	nz,CD_SAME
	ld	a,(DIRDTY)		; the disk has something to be written:
	ld	b,a			; it is the same
	ld	a,(DATDTY)
	or	b
	jr	nz,CD_SAME
	ld	a,(hl)
	dec	a
	jr	z,CD_SAME
CD_NEW:
	call	DROP
	call	FATFLG
	inc	hl
	ld	b,1			; what it is: the first byte of its FAT,
	ld	de,1			; which is always in sector 1
	call	RDSECS
	ld	a,(hl)
	cp	(ix+D_MEDIA)
	jr	z,CD_READ
	cp	0xF0
	jr	c,CD_READ
	ld	b,a
	ld	c,(ix+D_MEDIA)
	ld	hl,GETDPB
	ld	(DRVRTN),hl
	push	ix
	pop	hl
	or	a
	call	DRIVER
CD_READ:
	call	FATFLG
	push	hl
	inc	hl
	call	FATPOS
	call	RDSECS
	pop	hl
	ld	(hl),0
	call	FATKNOW
	ld	(hl),2
	or	a
	ret

; The drives share one buffer for the FAT, if IO.SYS could tell the ones of
; the Disk ROM (SHARED): the rest of them is TPA.  FATOWN is the drive whose
; FAT is there, and FATKNOWS has for each drive what its state byte will be
; when it gets the buffer back: FFh, or 2 = to be read, the disk is the same.
; Z: the FAT of the drive of IX is in its buffer, or it has its own one
ISOWN:
	ld	a,(SHARED)
	or	a
	ret	z
	ld	a,(DRIVE)
	ld	hl,FATOWN
	cp	(hl)
	ret
; the buffer for the drive of IX; the FAT there is written if it must be
OWNFAT:
	call	ISOWN
	ret	z
	push	af
	ld	a,(hl)
	inc	a
	jr	z,OF_MINE		; the first time
	dec	a
	call	SETDPB
	call	FLFAT
OF_MINE:
	pop	af
	call	SETDPB			; (it changes A)
	ld	a,(DRIVE)
	ld	(FATOWN),a
	call	FATKNOW
	ld	a,(hl)
	call	FATFLG
	ld	(hl),a
	ret
; DSKCHG of the drive of IX: B = 1 the same disk, FFh another, 0 unknown;
; carry: error
ISNEW:
	ld	hl,DSKCHG
	ld	(DRVRTN),hl
	ld	b,0
	ld	c,(ix+D_MEDIA)
	push	ix
	pop	hl
	or	a
	jp	DRIVER
; HL := the one of the drive in FATKNOWS
FATKNOW:
	push	de
	ld	de,(DRIVE)
	ld	d,0
	ld	hl,FATKNOWS
	add	hl,de
	pop	de
	ret

; HL := the byte that tells the state of the FAT of IX
FATFLG:
	ld	l,(ix+D_FBUF)
	ld	h,(ix+D_FBUF+1)
	dec	hl
	ret
; DE and B: the first sector of the FAT and how many
FATPOS:
	ld	e,(ix+D_FAT)
	ld	d,(ix+D_FAT+1)
	ld	b,(ix+D_SPF)
	ret

; what is in memory of the drive of IX is not valid any more
DROP:
	push	hl
	call	FATKNOW
	ld	(hl),0xFF
	call	ISOWN
	jr	nz,DP_DIR
	call	FATFLG
	ld	(hl),0xFF
DP_DIR:
	ld	a,(DRIVE)
	ld	hl,DIRDRV
	cp	(hl)
	jr	nz,DP_DAT
	ld	(hl),0xFF
	xor	a
	ld	(DIRDTY),a
	ld	a,(DRIVE)
DP_DAT:
	ld	hl,DATDRV
	cp	(hl)
	jr	nz,DP_END
	ld	(hl),0xFF
	xor	a
	ld	(DATDTY),a
DP_END:
	pop	hl
	ret
DROPALL:
	ld	a,(NDRIVES)
DA_NEXT:
	dec	a
	ret	m
	push	af
	call	SETDPB
	call	DROP
	pop	af
	jr	DA_NEXT

; to the disk: all that waits, of the drive of IX (the buffers of sectors
; may be of another one, which SAVEBUF sets and puts back)
FLUSH:
	call	SAVEDAT
	call	ISOWN
	call	z,FLFAT
SAVEDIR:
	ld	hl,DIRDTY
	jr	SAVEBUF
SAVEDAT:
	ld	hl,DATDTY
	jr	SAVEBUF
; the FAT of the drive of IX, which is in its buffer
FLFAT:
	call	FATFLG
	ld	a,(hl)
	dec	a
	ret	nz			; only 1 is to be written
	ld	(hl),a
	inc	hl
	call	FATPOS
	call	NCOPIES
FL_FAT:
	call	WRSECS
	push	hl
	ld	l,(ix+D_SPF)
	ld	h,0
	add	hl,de
	ex	de,hl
	pop	hl
	dec	c
	jr	nz,FL_FAT
	ret
; a buffer: the flag, the drive, the sector, the address of its address
SAVEBUF:
	ld	a,(hl)
	or	a
	ret	z
	ld	(hl),0
	push	de
	push	bc
	push	ix
	ld	a,(DRIVE)
	push	af
	inc	hl
	ld	a,(hl)
	call	SETDPB
	call	BUFPOS
	call	WRSECS
	pop	af
	call	SETDPB
	pop	ix
	pop	bc
	pop	de
	ret
; from HL, at the drive of a buffer: its sector DE, address HL and B = 1
BUFPOS:
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	b,1
	ret

; the sector DE of the drive of IX in a buffer (HL: its flag); HL := the
; buffer.  Carry on entry: do not read it, it will be written whole
GETBUF:
	push	bc
	push	af
	push	hl
	inc	hl
	ld	a,(DRIVE)
	cp	(hl)
	jr	nz,GB_READ
	inc	hl
	ld	a,(hl)
	cp	e
	jr	nz,GB_READ
	inc	hl
	ld	a,(hl)
	cp	d
	jr	nz,GB_READ
	pop	hl
	inc	hl
	call	BUFPOS
	pop	af
	pop	bc
	ret
GB_READ:
	pop	hl
	push	hl
	call	SAVEBUF
	pop	hl
	inc	hl
	pop	af
	push	hl
	push	af
	ld	(hl),0xFF		; (if the read ends the program)
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	dec	hl
	dec	hl
	call	BUFPOS
	pop	af
	call	nc,RDSECS
	pop	de
	ld	a,(DRIVE)
	ld	(de),a
	pop	bc
	ret

F_RESET:
	ld	hl,0x80
	ld	(DMA),hl
	xor	a
	ld	(CURDRV),a
FLUSHALL:
	ld	a,(NDRIVES)
FA_NEXT:
	dec	a
	jp	m,DROPALL
	push	af
	call	SETDPB
	call	FLUSH
	pop	af
	jr	FA_NEXT

F_SELDSK:
	ld	a,(NDRIVES)
	ld	b,a
	dec	a
	cp	e
	jr	c,SS_END
	ld	a,e
	ld	(CURDRV),a
SS_END:
	ld	a,b
RETA2:
	jp	RETA
F_CURDRV:
	ld	a,(CURDRV)
	jr	RETA2
F_LOGIN:
	ld	a,(NDRIVES)
	ld	b,a
	xor	a
LG_NEXT:
	scf
	rla
	djnz	LG_NEXT
	jr	RETA2
F_SETDTA:
	ld	(DMA),de
	ret
F_VERIFY:
	ld	a,e
	ld	(VERFLG),a
	ret

; sectors, with no error routine: carry and A tell the error
F_RDABS:
	or	a
	jr	AB_GO
F_WRABS:
	scf
AB_GO:
	push	af
	ld	b,h
	ld	a,l
	call	SETDPB
	jr	c,AB_NODRV
	push	bc
	push	de
	call	ISNEW			; a new disk, with another number of
					; sides or sectors: what it is
	pop	de
	pop	bc
	pop	af
	push	af
	jr	nc,AB_READ		; before writing: what waits goes first,
	push	bc			; and nothing stays in memory
	push	de
	call	FLUSH
	call	DROP
	pop	de
	pop	bc
AB_READ:
	pop	af
	ld	hl,(DMA)
	jp	SECTORS
AB_NODRV:
	pop	af
	ld	a,12
	scf
	ret

; ---- the FAT

; HL := the entry of the cluster HL.  DE, BC are kept
FATGET:
	push	de
	call	FATENT
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	jr	nc,FG_EVEN
	ld	b,4
FG_SHIFT:
	srl	h
	rr	l
	djnz	FG_SHIFT
FG_EVEN:
	ld	a,h
	and	15
	ld	h,a
	pop	bc
	pop	de
	ret
; HL := its address, carry: it is an odd one; BC is left in the stack
FATENT:
	pop	de
	push	bc
	push	de
	ld	b,h
	ld	c,l
	srl	b
	rr	c
	push	af
	add	hl,bc
	ld	e,(ix+D_FBUF)
	ld	d,(ix+D_FBUF+1)
	add	hl,de
	pop	af
	ret

; the entry of the cluster HL := DE.  HL, DE, BC are kept
FATPUT:
	push	hl
	push	de
	call	FATENT
	pop	bc
	pop	de
	push	de
	push	bc
	jr	c,FP_ODD
	ld	(hl),e
	inc	hl
	ld	a,(hl)
	and	0xF0
	or	d
	ld	(hl),a
	jr	FP_END
FP_ODD:
	push	de
	ex	de,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ex	de,hl
	ld	a,(hl)
	and	15
	or	e
	ld	(hl),a
	inc	hl
	ld	(hl),d
	pop	de
FP_END:
	call	FATFLG
	ld	(hl),1
	pop	bc
	pop	de
	pop	hl
	ret

; carry: HL is a cluster of the disk, and not the end of a chain
ISEND:
	ld	a,h
	or	a
	jr	nz,IE_HIGH
	ld	a,l			; 0 and 1: a chain that is not right
	cp	2
	ccf
	ret	nc
IE_HIGH:
	ld	a,(ix+D_MAXC)
	sub	l
	ld	a,(ix+D_MAXC+1)
	sbc	a,h
	ccf
	ret

; the clusters from HL on are free
FREECHN:
	call	ISEND
	ret	nc
	push	hl
	call	FATGET
	ex	(sp),hl
	ld	de,0
	call	FATPUT
	pop	hl
	jr	FREECHN

; DE := a free cluster, after HL if there is one, and it ends a chain;
; carry: the disk is full.  HL is kept
NEWCLU:
	push	hl
	push	bc
	ld	c,(ix+D_MAXC)
	ld	b,(ix+D_MAXC+1)
	dec	bc			; how many there are
NC_NEXT:
	inc	hl
	call	IE_HIGH
	jr	nc,NC_WRAP
	ld	a,h
	or	a
	jr	nz,NC_TRY
	ld	a,l
	cp	2
	jr	nc,NC_TRY
NC_WRAP:
	ld	hl,2
NC_TRY:
	push	hl
	call	FATGET
	ld	a,h
	or	l
	pop	hl
	jr	z,NC_GOT
	dec	bc
	ld	a,b
	or	c
	jr	nz,NC_NEXT
	scf
	jr	NC_END
NC_GOT:
	ld	de,0xFFF
	call	FATPUT
	ex	de,hl
	or	a
NC_END:
	pop	bc
	pop	hl
	ret

F_ALLOC:
	ld	a,e
	call	FCBDRV
	ld	a,0xFF
	jp	c,RETA
	call	CHKDISK
	ld	e,(ix+D_MAXC)
	ld	d,(ix+D_MAXC+1)
	push	de
	dec	de			; DE := those to look at
	ld	bc,0			; BC := the free ones
	ld	hl,2
AL_NEXT:
	push	hl
	call	FATGET
	ld	a,h
	or	l
	pop	hl
	jr	nz,AL_USED
	inc	bc
AL_USED:
	inc	hl
	dec	de
	ld	a,d
	or	e
	jr	nz,AL_NEXT
	pop	de
	dec	de
	ld	l,(ix+D_FBUF)
	ld	h,(ix+D_FBUF+1)
	push	hl
	pop	iy
	ld	h,b
	ld	l,c
	ld	bc,512
	ld	a,(ix+D_CMASK)
	inc	a
	ret

; ---- names and the directory

; NAME := the 11 characters at HL, in capital letters
GETNAME:
	ld	de,NAME
GETNM:
	ld	b,11
GN_NEXT:
	ld	a,(hl)
	inc	hl
	cp	97
	jr	c,GN_PUT
	cp	123
	jr	nc,GN_PUT
	sub	32
GN_PUT:
	ld	(de),a
	inc	de
	djnz	GN_NEXT
	ret

; the drive and the name of the FCB DE: IY, IX, NAME.  Carry: no such drive,
; or no name.
; Then the disk is looked at, unless the name is of a device: Z, and A is it
FCB:
	push	de
	pop	iy
	ld	h,d
	ld	l,e
	inc	hl
	call	GETNAME
	ld	a,(NAME)
	cp	32
	scf
	ret	z
	ld	a,(iy+0)
	call	FCBDRV
	ret	c
	ld	hl,DEVS
	ld	c,0xFF
FC_DEV:
	ld	de,NAME
	ld	b,8
	push	hl
FC_CHR:
	ld	a,b			; three letters and five blanks
	cp	6
	ld	a,32
	jr	c,FC_CMP
	ld	a,(hl)
	inc	hl
FC_CMP:
	ex	de,hl
	cp	(hl)
	ex	de,hl
	inc	de
	jr	nz,FC_NEXT
	djnz	FC_CHR
	pop	hl
	xor	a
	ld	a,c
	ret
FC_NEXT:
	pop	hl
	inc	hl
	inc	hl
	inc	hl
	dec	c
	ld	a,(hl)
	or	a
	jr	nz,FC_DEV
	call	CHKDISK
	or	1
	ret

; HL := the entry A of the directory, in its buffer
ENTRY:
	push	de
	push	af
	rrca
	rrca
	rrca
	rrca
	and	15
	ld	l,(ix+D_DIR)
	ld	h,(ix+D_DIR+1)
	ld	e,a
	ld	d,0
	add	hl,de
	ex	de,hl
	ld	hl,DIRDTY
	or	a
	call	GETBUF
	pop	af
	and	15
	ld	e,a
	ld	d,0
	ex	de,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,de
	pop	de
	ret

; NAME in the directory, from the entry A on: HL and A are where it is.
; Carry: it is not there.  FREEENT is the first free entry (FFh: none).
; Volume names and subdirectories are not seen; hidden files are, as in
; every DOS 1 kernel
FIND:
	ld	de,NAME
FINDDE:
	ld	c,0x18
FIND2:				; C: the attributes that hide a file
	ld	b,a
	ld	a,c
	ld	(FN_MASK),a
	ld	c,b
	ld	a,0xFF
	ld	(FREEENT),a
FN_NEXT:
	ld	a,c
	cp	(ix+D_MAXE)
	jr	nc,FN_NONE
	push	bc
	call	ENTRY
	pop	bc
	ld	a,(hl)
	or	a
	jr	z,FN_FREE
	cp	0xE5
	jr	z,FN_FREE
	push	hl
	push	de
	ld	b,11
FN_CHR:
	ld	a,(de)
	cp	63
	jr	z,FN_SAME
	cp	(hl)
	jr	nz,FN_DIFF
FN_SAME:
	inc	hl
	inc	de
	djnz	FN_CHR
	ld	a,(FN_MASK)
	and	(hl)
FN_DIFF:
	pop	de
	pop	hl
	jr	nz,FN_SKIP
	ld	a,c
	or	a
	ret
FN_FREE:
	ld	a,(FREEENT)
	inc	a
	jr	nz,FN_KNOWN
	ld	a,c
	ld	(FREEENT),a
FN_KNOWN:
	ld	a,(hl)			; 0: no entry was ever used after it
	or	a
	jr	z,FN_NONE
FN_SKIP:
	inc	c
	jr	FN_NEXT
FN_NONE:
	scf
	ret

RETFF:
	ld	a,0xFF
RETA3:
	jp	RETA

F_SFIRST:
	call	FCB
	jp	c,RETFF
	jr	z,SF_DEV
	ld	hl,NAME
	ld	de,SRNAME
	ld	bc,11
	ldir
	ld	a,(DRIVE)
	ld	(SRDRV),a
	xor	a
	jr	SF_FIND
SF_DEV:
	ld	a,0xFF			; there is no other one
	ld	(SRNEXT),a
	call	SF_HEAD
	call	NEWENT
	jp	RETA3
; an entry at DE: NAME and zeros; A := 0
NEWENT:
	ld	hl,NAME
	ld	bc,11
	ldir
	ld	b,21
	xor	a
NE_ZERO:
	ld	(de),a
	inc	de
	djnz	NE_ZERO
	ret
F_SNEXT:
	ld	a,(SRDRV)
	call	SETDPB
	ld	a,(SRNEXT)
SF_FIND:
	cp	0xFF
	jp	z,RETFF
	ld	de,SRNAME
	call	FINDDE
	jr	nc,SF_FOUND
	ld	a,0xFF
	ld	(SRNEXT),a
	jp	RETA3
SF_FOUND:
	inc	a
	ld	(SRNEXT),a
	call	SF_HEAD
	ld	bc,11
	ldir
	xor	a			; (the attributes are never told)
	ld	(de),a
	inc	hl
	inc	de
	ld	bc,20
	ldir
	jp	RETA3
; the drive, before the entry
SF_HEAD:
	ld	de,(DMA)
	ld	a,(DRIVE)
	inc	a
	ld	(de),a
	inc	de
	ret

; ---- files: open, close, create, delete, rename

F_OPEN:
	call	FCB
	jp	c,RETFF
	jr	z,OP_DEV
	xor	a
	call	FIND
	jp	c,RETFF
	push	af
	push	hl
	ld	de,28			; the size
	add	hl,de
	call	RECS			; EX must be in the file
	jr	c,OP_NOEX
	ld	b,a
	pop	hl
	pop	af
	call	OPENFCB
	ld	(iy+F_RS+1),b
	xor	a
	jp	RETA3
OP_NOEX:
	pop	hl
	pop	af
	jp	RETFF
OP_DEV:
	ld	(iy+F_DEV),a
OP_OK:
	xor	a
	jp	RETA3

; A := the records of the extent of the FCB in a file whose size is at HL;
; carry: the file ends before it
RECS:
	call	SIZEREC			; DE := the records of the file
	ld	h,(iy+F_EX)
	ld	l,0
	srl	h
	rr	l			; 128 for each extent
	ex	de,hl
	ld	a,h
	or	l
	or	c
	jr	nz,RC_SOME
	ld	a,d			; an empty file: only extent 0
	or	e
	ret	z
	scf
	ret
RC_SOME:
	or	a
	sbc	hl,de
	ld	a,c
	sbc	a,0
	ret	c
	or	h
	jr	nz,RC_ALL
	or	l
	scf
	ret	z
	cp	128
	ccf
	ret	nc
RC_ALL:
	ld	a,128
	or	a
	ret

; C, DE := the records of 128 bytes of the size at HL
SIZEREC:
	ld	a,(hl)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	add	a,127
	jr	nc,SR_DIV
	inc	e
	jr	nz,SR_DIV
	inc	d
	jr	nz,SR_DIV
	inc	c
SR_DIV:
	add	a,a
	rl	e
	rl	d
	rl	c
	ret

; the FCB, from the entry A at HL
OPENFCB:
	ld	(iy+F_LOC),a
	push	bc
	ld	a,(DRIVE)
	or	0x40
	ld	(iy+F_DEV),a
	push	iy
	pop	de
	ex	de,hl
	ld	bc,F_EX+1
	add	hl,bc
	ex	de,hl
	xor	a
	ld	(de),a			; 13, 14, 15
	inc	de
	ld	(de),a
	inc	de
	ld	(de),a
	inc	de
	ld	bc,28
	add	hl,bc
	ld	bc,4
	ldir				; size
	ld	bc,-8
	add	hl,bc
	ld	bc,2
	ldir				; date
	ld	bc,-4
	add	hl,bc
	ld	bc,2
	ldir				; time
	inc	hl
	inc	hl
	inc	de
	inc	de
	ld	a,(hl)			; clusters: the first, the last used
	ld	(de),a
	inc	de
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	a,h
	ld	(de),a
	inc	de
	ld	a,l
	ld	(de),a
	inc	de
	ld	a,h
	ld	(de),a
	inc	de
	xor	a
	ld	(de),a
	inc	de
	ld	(de),a
	pop	bc
	ret

F_CLOSE:
	push	de
	pop	iy
	ld	a,(iy+F_DEV)
	and	0xC0			; a device, or nothing was written
	jp	nz,OP_OK2
	call	FCB
	jp	c,CL_ERR
	xor	a
	call	FIND
	jp	c,CL_ERR
	push	hl
	call	NOW			; HL := the time, DE := the date
	ex	(sp),hl
	ld	bc,22
	add	hl,bc
	pop	bc
	ld	(hl),c
	inc	hl
	ld	(hl),b
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(iy+F_TIME),c
	ld	(iy+F_TIME+1),b
	ld	(iy+F_DATE),e
	ld	(iy+F_DATE+1),d
	ld	a,(iy+F_TOP)
	ld	(hl),a
	inc	hl
	ld	a,(iy+F_TOP+1)
	ld	(hl),a
	inc	hl
	ex	de,hl
	push	iy
	pop	hl
	ld	bc,F_SIZE
	add	hl,bc
	ld	bc,4
	ldir
	set	6,(iy+F_DEV)
SAVEALL:
	ld	a,1
	ld	(DIRDTY),a
	call	FLUSH
OP_OK2:
	xor	a
RETA4:
	jp	RETA
CL_ERR:
	jp	RETFF

F_CREATE:
	call	FCB
	jp	c,CL_ERR
	jr	z,CR_DEV
	ld	hl,NAME			; one name, not a pattern
	ld	bc,11
	ld	a,63
	cpir
	jp	z,CL_ERR
	call	EXISTS
	jr	c,CR_NEW
	ld	c,a
	push	hl
	ld	de,11
	add	hl,de
	ld	a,(hl)
	and	0x11			; read only, or a directory
	pop	hl
	jp	nz,CL_ERR
	ld	a,c
	push	af			; over the old one
	push	hl
	ld	de,26
	add	hl,de
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	call	FREECHN
	pop	hl
	pop	af
	jr	CR_FILL
CR_NEW:
	ld	a,(FREEENT)
	cp	0xFF
	jp	z,CL_ERR		; the directory is full
	call	ENTRY
	ld	a,(FREEENT)
CR_FILL:
	push	af
	push	hl
	ex	de,hl
	call	NEWENT
	ld	(iy+F_EX),a
	call	NOW
	ld	b,h
	ld	c,l
	pop	hl
	push	hl
	push	de
	ld	de,22
	add	hl,de
	pop	de
	ld	(hl),c
	inc	hl
	ld	(hl),b
	inc	hl
	ld	(hl),e
	inc	hl
	ld	(hl),d
	pop	hl
	pop	af
	call	OPENFCB
	jp	SAVEALL
CR_DEV:
	ld	(iy+F_DEV),a
	jp	OP_OK2

; NAME, or what is at DE, whatever it is but a volume name or a long name:
; as FIND from entry 0
EXISTS:
	ld	de,NAME
EXISTDE:
	xor	a
	ld	c,8
	jp	FIND2

F_DEL:
	call	DELBEG			; FCB, and what UNDEL needs
	jp	c,CL_ERR
	jp	z,CL_ERR
	xor	a
	ld	(DONEANY),a
DL_NEXT:
	call	FIND
	jr	c,DL_END
	push	af
	push	hl
	ld	a,(hl)
	ld	de,11
	add	hl,de
	bit	0,(hl)			; read only: it stays
	jr	nz,DL_KEEP
	inc	hl
	ld	(hl),a			; the first letter, for UNDEL
	ld	de,26-12
	add	hl,de
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	call	FREECHN
	pop	hl
	ld	(hl),0xE5
	push	hl
	ld	a,1
	ld	(DIRDTY),a
	ld	(DONEANY),a
DL_KEEP:
	pop	hl
	pop	af
	inc	a
	jr	DL_NEXT
DL_END:
	ld	a,(DONEANY)
	or	a
	jp	z,RETFF
	jp	DELEND

F_RENAME:
	call	FCB
	jp	c,RETFF
	jp	z,RETFF
	push	iy
	pop	hl
	ld	de,17
	add	hl,de
	ld	de,NEWNAME
	call	GETNM
	xor	a
	ld	(DONEANY),a
RN_NEXT:
	call	FIND
	jr	c,DL_END
	push	af
	ld	de,NEWNAME		; a ? is the character of the old name
	ld	ix,TMPNAME
	ld	b,11
RN_CHR:
	ld	a,(de)
	cp	63
	jr	nz,RN_PUT
	ld	a,(hl)
RN_PUT:
	ld	(ix+0),a
	inc	hl
	inc	de
	inc	ix
	djnz	RN_CHR
	ld	a,(DRIVE)
	call	SETDPB
	ld	de,TMPNAME
	call	EXISTDE
	jr	nc,RN_ERR		; there is one
	pop	af
	push	af
	call	ENTRY
	ex	de,hl
	ld	hl,TMPNAME
	ld	bc,11
	ldir
	ld	a,1
	ld	(DIRDTY),a
	ld	(DONEANY),a
	pop	af
	inc	a
	jr	RN_NEXT
RN_ERR:
	pop	af
	call	FLUSH
	jp	RETFF

F_FSIZE:
	call	FCB
	jp	c,RETFF
	jp	z,RETFF
	xor	a
	call	FIND
	jp	c,RETFF
	ld	de,28
	add	hl,de
	call	SIZEREC
	ld	(iy+F_RR),e
	ld	(iy+F_RR+1),d
	ld	(iy+F_RR+2),c
	xor	a
	jp	RETA

; ---- files: read and write

F_SETRND:
	push	de
	pop	iy
	call	SEQREC
	ld	(iy+F_RR),l
	ld	(iy+F_RR+1),h
	ld	(iy+F_RR+2),0
	ret

; HL := the record of the extent and of CR
SEQREC:
	ld	h,(iy+F_EX)
	ld	l,0
	srl	h
	rr	l
	ld	a,(iy+F_CR)
	add	a,l
	ld	l,a
	ret	nc
	inc	h
	ret

; one record of 128 bytes: DOPOS := HL and what follows it
ONEREC:
	ld	(RECNO),hl
	ld	a,e
	ld	(RECNO+2),a
	xor	a
	ld	(RECNO+3),a
	ld	hl,128
	ld	(RECSZ),hl
	ld	hl,1
	jp	SETPOS

SEQ:
	push	de
	pop	iy
	call	SEQREC
	ld	e,0
	jr	ONEREC
; EX and CR := the random record
RND:
	push	de
	pop	iy
	ld	l,(iy+F_RR)
	ld	h,(iy+F_RR+1)
	ld	e,(iy+F_RR+2)
	ld	a,l
	and	127
	ld	(iy+F_CR),a
	ld	a,l
	add	a,a
	ld	a,h
	rla
	ld	(iy+F_EX),a
	jr	ONEREC

F_RDSEQ:
	call	SEQ
	call	READ
	jr	SQ_NEXT
F_WRSEQ:
	call	SEQ
	call	WRITE
SQ_NEXT:
	jr	nc,SQ_REC
	ld	hl,(DONE)		; the last record, a part of it: right
	ld	a,h
	or	l
	jr	z,ONE_ERR
SQ_REC:
	inc	(iy+F_CR)
	jp	p,ONE_OK
	ld	(iy+F_CR),0
	inc	(iy+F_EX)
	jr	ONE_OK
F_RDRND:
	call	RND
	call	READ
	jr	ONE_END
F_WRZER:
	call	RND
	call	ZEROS
	jr	c,ONE_ERR
	call	SETCNT
	jr	WZ_REC
F_WRRND:
	call	RND
WZ_REC:
	call	WRITE
ONE_END:
	jr	c,ONE_ERR
ONE_OK:
	xor	a
	jp	RETA
; nothing was read or written, or not all: a part of a record is right
ONE_ERR:
	ld	hl,(DONE)
	ld	a,h
	or	l
	jr	nz,ONE_OK
	inc	a
	jp	RETA

F_RDBLK:
	call	BLOCK
	call	READ
	jr	BL_END
F_WRBLK:
	call	BLOCK
	ld	a,h
	or	l
	jr	nz,WB_DATA
	call	NEWSIZE			; no records: the size of the file
	jr	WB_SIZED
WB_DATA:
	call	WRITE
WB_SIZED:
; HL := the records done, the random record goes on by them; A = 1: not all
BL_END:
	push	af
	ld	hl,(DONE)
	ld	de,(RECSZ)
	call	DIVUP
	push	hl
	ld	de,(RECNO)
	add	hl,de
	ld	(iy+F_RR),l
	ld	(iy+F_RR+1),h
	ld	hl,(RECNO+2)
	jr	nc,BL_NOC
	inc	hl
BL_NOC:
	ld	(iy+F_RR+2),l
	ld	a,(RECSZ)		; four bytes, with records of less
	and	0xC0			; than 64
	ld	b,a
	ld	a,(RECSZ+1)
	or	b
	jr	nz,BL_THREE
	ld	(iy+F_RR+3),h
BL_THREE:
	pop	hl
	pop	af
	ld	a,0
	adc	a,a
	ret

; HL := HL / DE, a part of a record counts
DIVUP:
	ld	a,h
	or	l
	ret	z
	dec	hl
	call	DIV
	inc	hl
	ret
DIV:
	ld	a,h
	ld	c,l
	ld	hl,0
	ld	b,16
DV_NEXT:
	sla	c
	rla
	adc	hl,hl
	jr	c,DV_SUB
	sbc	hl,de
	jr	nc,DV_ONE
	add	hl,de
	jr	DV_LOOP
DV_SUB:
	or	a
	sbc	hl,de
DV_ONE:
	inc	c
DV_LOOP:
	djnz	DV_NEXT
	ld	h,a
	ld	l,c
	ret

; HL records of the FCB DE, from its random record
BLOCK:
	push	de
	pop	iy
	ex	de,hl
	ld	l,(iy+F_RS)
	ld	h,(iy+F_RS+1)
	ld	a,h
	or	l
	jr	nz,BK_SIZE
	ld	l,128
BK_SIZE:
	ld	(RECSZ),hl
	ld	bc,64
	sbc	hl,bc			; (carry is clear)
	ld	a,0
	jr	nc,BK_THREE
	ld	a,(iy+F_RR+3)
BK_THREE:
	ld	(RECNO+3),a
	ld	a,(iy+F_RR+2)
	ld	(RECNO+2),a
	ld	l,(iy+F_RR)
	ld	h,(iy+F_RR+1)
	ld	(RECNO),hl
	ex	de,hl

; COUNT := HL records in bytes, at most 64 KB; POS := RECNO in bytes; the
; address and the file.  HL is kept
SETPOS:
	push	hl
	ld	(NRECS),hl
	ld	hl,0
	ld	(DONE),hl
	ld	hl,(DMA)
	ld	(ADDR),hl
	ld	hl,(RECNO)		; POS := RECNO * RECSZ
	ld	bc,(RECSZ)
	call	MUL
	ld	(POS),hl
	ld	(POS+2),de
	ld	hl,(RECNO+2)
	call	MUL
	ld	de,(POS+2)
	add	hl,de
	ld	(POS+2),hl
	call	SETCNT
	ld	a,(iy+F_DEV)
	rla
	jr	c,SP_END		; a device
	rra
	and	0x3F
	call	SETDPB
	call	SAMEDISK
SP_END:
	pop	hl
	ret
SETCNT:
	ld	hl,(NRECS)
	ld	bc,(RECSZ)
	call	MUL
	ld	a,d
	or	e
	jr	z,SC_FITS
	ld	hl,0xFFFF		; as many whole records as there can be
	ld	de,(RECSZ)
	call	DIV
	call	MUL
SC_FITS:
	ld	(COUNT),hl
	ret

; DE:HL := HL * BC
MUL:
	ld	d,h
	ld	e,l
	ld	hl,0
	ld	a,16
ML_NEXT:
	add	hl,hl
	rl	e
	rl	d
	jr	nc,ML_ZERO
	add	hl,bc
	jr	nc,ML_ZERO
	inc	de
ML_ZERO:
	dec	a
	jr	nz,ML_NEXT
	ret

; COUNT bytes from POS to ADDR.  DONE := how many the file had, the rest of
; the last record is zeros; carry: not all of them
READ:
	bit	7,(iy+F_DEV)
	jp	nz,RDDEV
	xor	a
	ld	(WRFLAG),a
	ld	de,(POS)		; what is left of the file
	ld	l,(iy+F_SIZE)
	ld	h,(iy+F_SIZE+1)
	or	a
	sbc	hl,de
	ex	de,hl
	ld	bc,(POS+2)
	ld	l,(iy+F_SIZE+2)
	ld	h,(iy+F_SIZE+3)
	sbc	hl,bc
	jr	c,RD_NONE
	ld	a,h
	or	l
	jr	nz,RD_ALL
	ld	a,d
	or	e
	jr	z,RD_NONE
	ld	hl,(COUNT)
	ex	de,hl
	or	a
	sbc	hl,de			; left - wanted
	jr	nc,RD_ALL
	add	hl,de
	ld	(LEFT),hl
	ld	(DONE),hl
	call	TRANSFR
	ld	hl,(DONE)		; zeros to the end of the record
	ld	de,(RECSZ)
	call	DIVUP
	ld	b,h
	ld	c,l
	ld	hl,(RECSZ)
	call	MUL
	ld	de,(DONE)
	or	a
	sbc	hl,de
	jr	z,RD_PART
	ld	b,h
	ld	c,l
	ld	hl,(ADDR)
RD_ZERO:
	ld	(hl),0
	inc	hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,RD_ZERO
RD_PART:
	scf
	ret
RD_NONE:
	ld	hl,(COUNT)
	ld	a,h
	or	l
	ret	z
	scf
	ret
RD_ALL:
	ld	hl,(COUNT)
	ld	(LEFT),hl
	ld	(DONE),hl

; LEFT bytes between POS of the file, whose clusters are all there, and
; ADDR.  WRFLAG: 0 to memory, 1 to the disk
TRANSFR:
	ld	hl,(LEFT)
	ld	a,h
	or	l
	ret	z			; (carry clear)
	call	LOCATE			; DE := the sector, B := how many
	ld	a,(POS)			; more of the cluster are there
	ld	c,a
	ld	a,(POS+1)
	and	1
	or	c
	jr	nz,TR_PART
	ld	a,(LEFT+1)
	srl	a
	jr	z,TR_PART
	cp	b			; whole sectors, straight
	jr	nc,TR_CLUS
	ld	b,a
TR_CLUS:
	push	bc
	call	SAVEDAT
	pop	bc
	call	TR_RUN
	ld	hl,(ADDR)
	ld	a,(WRFLAG)
	or	a
	jr	nz,TR_WR
	call	RDSECS
	jr	TR_NEXT
TR_WR:
	ld	a,0xFF
	ld	(DATDRV),a
	call	WRSECS
TR_NEXT:
	ld	c,0			; BC := the bytes
	sla	b
	jr	TR_ADD
TR_PART:
	ld	hl,(POS)		; HL := the place in the sector,
	ld	a,h			; BC := what is left of it, or of
	and	1			; the transfer
	ld	h,a
	push	hl
	ex	de,hl
	push	hl
	ld	hl,512
	or	a
	sbc	hl,de
	ld	b,h
	ld	c,l
	ld	hl,(LEFT)
	sbc	hl,bc
	jr	nc,TR_ROOM
	add	hl,bc
	ld	b,h
	ld	c,l
TR_ROOM:
	pop	de
	push	bc
	ld	hl,DATDTY
	call	TR_FRESH
	call	GETBUF
	pop	bc
	pop	de
	add	hl,de
	ld	de,(ADDR)
	push	bc
	ld	a,(WRFLAG)
	or	a
	jr	z,TR_COPY
	ld	(DATDTY),a
	ex	de,hl
TR_COPY:
	ldir
	pop	bc
TR_ADD:
	ld	hl,(ADDR)
	add	hl,bc
	ld	(ADDR),hl
	ld	hl,(POS)
	add	hl,bc
	ld	(POS),hl
	jr	nc,TR_NOC
	ld	hl,(POS+2)
	inc	hl
	ld	(POS+2),hl
TR_NOC:
	ld	hl,(LEFT)
	or	a
	sbc	hl,bc
	ld	(LEFT),hl
	jp	TRANSFR

; carry: the sector of POS has nothing of the file yet, and POS is its first
; byte: there is no need to read it.  HL, DE and BC are kept
TR_FRESH:
	ld	a,(WRFLAG)
	or	a
	ret	z
	ld	a,(POS)
	or	a
	ret	nz
	ld	a,(POS+1)
	and	1
	ret	nz
	push	hl
	push	de
	scf
	call	SIZEPOS
	pop	de
	pop	hl
	ret

; B sectors of the cluster F_CLU: with the clusters that follow it on the
; disk, as many as LEFT has
TR_RUN:
	ld	a,(LEFT+1)
	srl	a
	ld	c,a			; all the whole ones
TU_NEXT:
	ld	a,b
	cp	c
	ret	nc
	ld	l,(iy+F_CLU)
	ld	h,(iy+F_CLU+1)
	push	hl
	call	FATGET
	ex	(sp),hl
	inc	hl
	ex	(sp),hl
	push	de
	ex	de,hl
	pop	hl
	ex	(sp),hl
	or	a
	sbc	hl,de			; the next one on the disk?
	pop	hl
	ex	de,hl
	ret	nz
	ld	(iy+F_CLU),l
	ld	(iy+F_CLU+1),h
	inc	(iy+F_REL)
	jr	nz,TU_REL
	inc	(iy+F_REL+1)
TU_REL:
	ld	a,(ix+D_CMASK)
	inc	a
	add	a,b
	ld	b,a
	cp	c
	jr	c,TU_NEXT
	ld	b,c
	ret

; DE := the sector of POS, B := the sectors from it to the end of its
; cluster; F_CLU and F_REL := the cluster
LOCATE:
	call	POSCLU
	call	GOCLU
	ex	de,hl			; DE := the cluster
	dec	de
	dec	de
	ld	b,(ix+D_CSHFT)
	jr	LC_SHIFT
LC_MUL:
	sla	e
	rl	d
LC_SHIFT:
	djnz	LC_MUL
	ld	l,(ix+D_REC)
	ld	h,(ix+D_REC+1)
	add	hl,de
	ld	a,(POS+1)
	rrca
	and	127
	and	(ix+D_CMASK)
	ld	e,a
	ld	d,0
	add	hl,de
	ex	de,hl
	ld	a,(ix+D_CMASK)
	inc	a
	sub	l
	ld	b,a
	ret

; HL := which cluster of the file POS is in
POSCLU:
	ld	hl,(POS+1)
	ld	a,(POS+3)
	ld	b,(ix+D_CSHFT)
PU_NEXT:
	srl	a
	rr	h
	rr	l
	djnz	PU_NEXT
	ret

; the cluster HL of the file: F_CLU and F_REL, and HL := it.  Carry: the
; chain ends before it, and they are the last one
GOCLU:
	ex	de,hl
	ld	l,(iy+F_REL)
	ld	h,(iy+F_REL+1)
	or	a
	sbc	hl,de
	jr	z,GC_NOW
	jr	c,GC_WALK
	ld	(iy+F_REL),0		; before the last one used: from the
	ld	(iy+F_REL+1),0		; first
	ld	a,(iy+F_TOP)
	ld	(iy+F_CLU),a
	ld	a,(iy+F_TOP+1)
	ld	(iy+F_CLU+1),a
GC_WALK:
	ld	l,(iy+F_REL)
	ld	h,(iy+F_REL+1)
	or	a
	sbc	hl,de
	jr	z,GC_NOW
	ld	l,(iy+F_CLU)
	ld	h,(iy+F_CLU+1)
	call	FATGET
	call	ISEND
	ccf
	ret	c
	ld	(iy+F_CLU),l
	ld	(iy+F_CLU+1),h
	inc	(iy+F_REL)
	jr	nz,GC_WALK
	inc	(iy+F_REL+1)
	jr	GC_WALK
GC_NOW:
	ld	l,(iy+F_CLU)
	ld	h,(iy+F_CLU+1)
	or	a
	ret

; COUNT bytes from ADDR to POS; carry: there is no room, and nothing is
; written
WRITE:
	bit	7,(iy+F_DEV)
	jp	nz,WRDEV
	ld	hl,(COUNT)
	ld	a,h
	or	l
	ret	z
	call	GROW
	ret	c
	ld	hl,(COUNT)
	ld	(LEFT),hl
	ld	(DONE),hl
	ld	a,1
	ld	(WRFLAG),a
	call	TRANSFR
; POS is now the end of what was written: the file ends there or after it
	or	a
	call	SIZEPOS
	call	c,SETSIZE
	res	6,(iy+F_DEV)
	or	a
	ret
; carry: the size of the file - carry is before POS
SIZEPOS:
	ld	de,(POS)
	ld	l,(iy+F_SIZE)
	ld	h,(iy+F_SIZE+1)
	sbc	hl,de
	ld	de,(POS+2)
	ld	l,(iy+F_SIZE+2)
	ld	h,(iy+F_SIZE+3)
	sbc	hl,de
	ret
SETSIZE:
	ld	hl,(POS)
	ld	(iy+F_SIZE),l
	ld	(iy+F_SIZE+1),h
	ld	hl,(POS+2)
	ld	(iy+F_SIZE+2),l
	ld	(iy+F_SIZE+3),h
	ret

; clusters for the file up to POS + COUNT; carry: there are not that many
; free, and the file is as it was
GROW:
	ld	hl,(POS)
	push	hl
	ld	hl,(POS+2)
	push	hl
	ld	hl,(COUNT)		; the last byte
	dec	hl
	ld	de,(POS)
	add	hl,de
	ld	(POS),hl
	jr	nc,GR_NOC
	ld	hl,(POS+2)
	inc	hl
	ld	(POS+2),hl
GR_NOC:
	call	POSCLU
	pop	de
	ld	(POS+2),de
	pop	de
	ld	(POS),de
; clusters up to number HL of the file
GROWTO:
	ld	(WANT),hl
	ld	l,(iy+F_TOP)
	ld	h,(iy+F_TOP+1)
	ld	a,h
	or	l
	ld	(HADTOP),a
	jr	nz,GR_HAS
	call	NEWCLU			; the first one (HL = 0)
	ret	c
	ld	(iy+F_TOP),e
	ld	(iy+F_TOP+1),d
	ld	(iy+F_CLU),e
	ld	(iy+F_CLU+1),d
	xor	a
	ld	(iy+F_REL),a
	ld	(iy+F_REL+1),a
GR_HAS:
	ld	hl,(WANT)
	call	GOCLU
	ret	nc			; the file has them
	ld	l,(iy+F_CLU)		; the last one it has
	ld	h,(iy+F_CLU+1)
	ld	(OLDEND),hl
	ld	e,(iy+F_REL)
	ld	d,(iy+F_REL+1)
	push	hl
	ld	hl,(WANT)
	or	a
	sbc	hl,de
	ld	b,h			; how many more
	ld	c,l
	pop	hl
GR_NEXT:
	call	NEWCLU
	jr	c,GR_FULL
	call	FATPUT
	ex	de,hl
	dec	bc
	ld	a,b
	or	c
	jr	nz,GR_NEXT
	ret
GR_FULL:
	ld	a,(HADTOP)		; give back what was taken
	or	a
	jr	nz,GR_BACK
	ld	l,(iy+F_TOP)
	ld	h,(iy+F_TOP+1)
	call	FREECHN
	xor	a
	ld	(iy+F_TOP),a
	ld	(iy+F_TOP+1),a
	ld	(iy+F_CLU),a
	ld	(iy+F_CLU+1),a
	scf
	ret
GR_BACK:
	ld	hl,(OLDEND)
	call	FATGET
	call	FREECHN
	ld	hl,(OLDEND)
	ld	de,0xFFF
	call	FATPUT
	scf
	ret

; the file ends at POS: longer or shorter.  Carry: there is no room
NEWSIZE:
	bit	7,(iy+F_DEV)
	ret	nz
	ld	hl,(POS)
	ld	de,(POS+2)
	ld	a,h
	or	l
	or	d
	or	e
	jr	z,NS_EMPTY
	ld	hl,(POS)		; up to the byte before it
	push	hl
	ld	a,h
	or	l
	dec	hl
	ld	(POS),hl
	ld	hl,(POS+2)
	push	hl
	jr	nz,NS_NOC
	dec	hl
	ld	(POS+2),hl
NS_NOC:
	call	POSCLU
	pop	de
	ld	(POS+2),de
	pop	de
	ld	(POS),de
	push	hl
	call	GROWTO
	pop	hl
	ret	c
	call	GOCLU			; the rest of the chain goes
	push	hl
	call	FATGET
	call	ISEND
	call	c,FREECHN
	pop	hl
	ld	de,0xFFF
	call	FATPUT
	jr	NS_SET
NS_EMPTY:
	ld	l,(iy+F_TOP)
	ld	h,(iy+F_TOP+1)
	call	FREECHN
	xor	a
	ld	b,6			; no first cluster, no last one
	push	iy
	pop	hl
	ld	de,F_TOP
	add	hl,de
NS_ZERO:
	ld	(hl),a
	inc	hl
	djnz	NS_ZERO
NS_SET:
	call	SETSIZE
	res	6,(iy+F_DEV)
	or	a
	ret

; zeros from the end of the file to POS, a record at a time (28h)
ZEROS:
	bit	7,(iy+F_DEV)
	ret	nz
	ld	hl,(POS)
	ld	(WZPOS),hl
	ld	hl,(POS+2)
	ld	(WZPOS+2),hl
	call	GROW			; all the room first
	ret	c
	ld	l,(iy+F_SIZE)
	ld	h,(iy+F_SIZE+1)
	ld	(POS),hl
	ld	l,(iy+F_SIZE+2)
	ld	h,(iy+F_SIZE+3)
	ld	(POS+2),hl
	ld	hl,CONLINE		; 128 bytes of zeros
	ld	b,128
	xor	a
	ld	(CONPOS),a
ZR_CLR:
	ld	(hl),0
	inc	hl
	djnz	ZR_CLR
ZR_NEXT:
	ld	de,(POS)
	ld	hl,(WZPOS)
	or	a
	sbc	hl,de
	ex	de,hl			; DE := what there is to POS
	ld	bc,(POS+2)
	ld	hl,(WZPOS+2)
	sbc	hl,bc
	jr	c,ZR_END		; the record is inside the file
	ld	a,h
	or	l
	or	d
	jr	nz,ZR_FULL
	or	e
	jr	z,ZR_END
	jp	p,ZR_LAST
ZR_FULL:
	ld	de,128
ZR_LAST:
	ld	(COUNT),de
	ld	hl,CONLINE
	ld	(ADDR),hl
	call	WRITE
	jr	ZR_NEXT
ZR_END:
	ld	hl,(WZPOS)
	ld	(POS),hl
	ld	hl,(WZPOS+2)
	ld	(POS+2),hl
	ld	hl,(DMA)
	ld	(ADDR),hl
	ld	hl,0
	ld	(DONE),hl
	or	a
	ret

; ---- the devices as files: FFh CON, FEh AUX, FDh NUL, FCh LST, FBh PRN

RDDEV:
	ld	hl,(COUNT)
	ld	a,h
	or	l
	ret	z
	ld	a,(iy+F_DEV)
	inc	a
	jr	z,RV_CON
	inc	a
	jr	z,RV_AUX
	scf				; the end of the file, at once
	ret
RV_AUX:
	push	iy
	call	AUXIN
	pop	iy
	call	RV_PUT
	ret	z
	cp	26
	jr	nz,RV_AUX
	scf
	ret
; lines: each one is typed when the one before is over
RV_CON:
	ld	hl,CONLINE
	ld	a,(CONPOS)
	ld	c,a
	ld	b,0
	add	hl,bc
	or	a
	jr	nz,RV_TAKE
	push	iy
	ld	de,CONBUF
	ld	a,127
	ld	(de),a
	call	F_BUFIN
	pop	iy
	ld	a,10
	call	PUTC
	ld	hl,CONBUF+1
	ld	c,(hl)
	ld	b,0
	inc	hl
	push	hl
	add	hl,bc
	ld	(hl),13
	inc	hl
	ld	(hl),10
	pop	hl
RV_TAKE:
	ld	a,(CONPOS)
	inc	a
	ld	(CONPOS),a
	ld	a,(hl)
	cp	10
	jr	z,RV_LAST
	cp	26
	jr	nz,RV_CHR
RV_LAST:
	push	af
	xor	a
	ld	(CONPOS),a
	pop	af
RV_CHR:
	call	RV_PUT
	ret	z
	cp	26
	jr	nz,RV_CON
	scf
	ret
; A to the transfer: Z, that was the last one
RV_PUT:
	ld	hl,(ADDR)
	ld	(hl),a
	inc	hl
	ld	(ADDR),hl
	ld	hl,(DONE)
	inc	hl
	ld	(DONE),hl
	ld	de,(COUNT)
	push	af
	or	a
	sbc	hl,de
	pop	hl
	ld	a,h
	ret

WRDEV:
	ld	bc,(COUNT)
	ld	(DONE),bc
	ld	hl,(ADDR)
WV_NEXT:
	ld	a,b
	or	c
	ret	z
	ld	e,(hl)
	inc	hl
	dec	bc
	push	hl
	push	bc
	push	iy
	ld	a,e
	cp	26
	jr	z,WV_EOF		; ^Z is not written
	ld	hl,WV_DONE
	push	hl
	ld	a,(iy+F_DEV)
	inc	a
	jp	z,F_CONOUT
	inc	a
	jp	z,F_AUXOUT
	inc	a
	ret	z
	jp	F_LST
WV_DONE:
	pop	iy
	pop	bc
	pop	hl
	jr	WV_NEXT
WV_EOF:
	pop	iy
	pop	bc
	pop	hl
	or	a
	ret

; ---- the date and the time

; the clock chip, a digit in each register: B digits from the register C on
; to HL, or from it
CLKIN:
	ld	a,13
	out	(0xB4),a
	ld	a,8			; the clock runs, block 0
	out	(0xB5),a
CI_NEXT:
	ld	a,c
	out	(0xB4),a
	in	a,(0xB5)
	and	15
	ld	(hl),a
	inc	hl
	inc	c
	djnz	CI_NEXT
	ret

; D := the number of two digits at HL, which goes back over them
TWODIG:
	ld	a,(hl)
	dec	hl
	ld	d,a
	add	a,a
	add	a,a
	add	a,d
	add	a,a
	add	a,(hl)
	dec	hl
	ld	d,a
	ret

; YEAR (from 1980), MONTH, DAY, and HOUR, MINUTE, SECOND := now
GETCLK:
	ld	a,(CLKFLG)
	or	a
	ret	z			; no chip: what was set, and no time
GK_AGAIN:
	ld	hl,DIGITS
	ld	bc,13*256+0
	call	CLKIN
	ld	hl,DIGITS+13		; it may have changed meanwhile
	ld	bc,1*256+0
	call	CLKIN
	ld	a,(DIGITS)
	ld	hl,DIGITS+13
	cp	(hl)
	jr	nz,GK_AGAIN
	dec	hl
	ld	ix,YEAR
	call	GK_TWO			; year, month, day
	call	GK_TWO
	call	GK_TWO
	dec	hl			; (the day of the week)
	call	GK_TWO			; hour, minute, second
	call	GK_TWO
GK_TWO:
	call	TWODIG
	ld	(ix+0),d
	inc	ix
	ret

; HL := the time, DE := the date, as a directory has them.  IX is kept
NOW:
	push	ix
	call	GETCLK
	pop	ix
	ld	hl,(MONTH)		; L month, H day
	ld	a,(YEAR)
	add	a,a
	ld	d,a
	ld	a,l
	rrca
	rrca
	rrca
	ld	e,a
	and	1
	or	d
	ld	d,a
	ld	a,e
	and	0xE0
	or	h
	ld	e,a
	push	de
	ld	hl,(HOUR)		; L hour, H minute
	ld	a,h
	add	a,a
	add	a,a
	ld	d,l			; hour * 8 + minute / 8
	ld	b,3
NW_SHIFT:
	add	a,a
	rl	d
	djnz	NW_SHIFT
	ld	e,a
	ld	a,(SECOND)
	srl	a
	or	e
	ld	e,a
	ex	de,hl
	pop	de
	ret

; The second part, which goes in another place (sys/dos1.c): at 1300h here,
; for IO.SYS to tell by its page an address of it.  With the usual Disk ROM and
; two drives, the first goes from CA00h to its slot routines, at DD09h, and
; the second from E000h to its last FAT buffer, at E596h.  They leave some
; room there: the drivers of some machines take a few bytes of it.
; No JR goes from one part to the other.
PART1_END:
	.ds	0x12D0-(PART1_END-D1_START)
	.ds	0x1300-0x12D0
PART2:
; What UNDEL needs of a deleted file, on a disk with a volume id: the last copy
; of the FAT as it was, and a mark in the boot sector (command/c/fs.c does the
; same).  The FCB of a delete; then VOLFLG -> the mark, or 0 with no volume id.
; The sector stays in DATBUF until DELEND.
DELBEG:
	call	FCB
	ret	c
	ret	z
	call	FLUSH			; what is not of the delete: all copies
	ld	a,0xFF
	ld	(DATDRV),a
	ld	hl,(DATBUF)
	push	hl
	ld	de,0
	ld	b,1
	call	RDSECS
	pop	hl
	ld	e,32
	add	hl,de
	ld	a,(hl)
	cp	86			; "VOL_ID" of MSX-DOS 2, and its mark at 38
	ld	e,6
	jr	nz,DB_EXT
	inc	hl
	ld	a,(hl)
	dec	hl
	cp	79
	jr	z,DB_SET
DB_EXT:
	add	hl,de			; or the 28h or 29h of the others at 38,
	ld	a,(hl)			; and the mark at 37
	and	0xFE
	cp	0x28
	dec	hl
	jr	z,DB_SAVE
	ld	h,d			; none
	jr	DB_SAVE
DB_SET:
	add	hl,de
DB_SAVE:
	ld	(VOLFLG),hl
	ld	a,h
	ld	(FREEING),a
	or	1			; no carry, not zero: it is a disk
	ret

DELEND:
	call	SAVEALL
	ld	hl,(VOLFLG)
	ld	a,h
	or	a
	jr	z,DM_END
	ld	a,(hl)
	or	a
	jr	nz,DM_END
	inc	(hl)
	ld	hl,(DATBUF)
	ld	de,0
	ld	b,1
	call	WRSECS
DM_END:
	jp	OP_OK2

; C := the copies of the FAT to write
NCOPIES:
	ld	c,(ix+D_NFAT)
	ld	a,(FREEING)
	or	a
	ret	z
	xor	a
	ld	(FREEING),a
	dec	c
	ret	nz
	inc	c
	ret

F_GDATE:
	call	GETCLK
	ld	a,(YEAR)
	ld	c,a
	ld	b,0			; the day of the week: 1-1-1980 was a
	add	a,3			; Tuesday; a year moves it 1, or 2 after
	srl	a			; a leap one
	srl	a
	add	a,c			; year + (year + 3) / 4
	ld	hl,(MONTH)
	add	a,h			; + the day
	inc	a
	ld	e,a
	ld	h,0
	ld	d,h
	push	hl
	ld	bc,MONTHS-1
	add	hl,bc
	ld	a,(hl)			; + the days before the month
	rrca
	rrca
	rrca
	rrca
	and	15
	add	a,e
	ld	e,a
	pop	hl
	ld	a,l
	cp	3
	jr	c,GD_WEEK
	ld	a,(YEAR)
	and	3
	jr	nz,GD_WEEK
	inc	e
GD_WEEK:
	ld	a,e
GD_MOD:
	sub	7
	jr	nc,GD_MOD
	add	a,7
	push	af
	ld	a,(YEAR)
	ld	c,a
	ld	b,0
	ld	hl,1980
	add	hl,bc
	ld	de,(MONTH)
	ld	a,e
	ld	e,d
	ld	d,a
	pop	af
	ret

; for each month: the days before it, modulo 7, and its days - 16
MONTHS:
	.db	0x0F, 0x3C, 0x3F, 0x6E, 0x1F, 0x4E, 0x6F, 0x2F, 0x5E, 0x0F, 0x3E, 0x5F

F_GTIME:
	call	GETCLK
	ld	hl,(HOUR)
	ld	a,l
	ld	l,h
	ld	h,a
	ld	a,(SECOND)
	ld	d,a
	ld	e,0
	xor	a
	ret

F_SDATE:
	push	de
	ld	de,1980
	or	a
	sbc	hl,de
	pop	de
	jr	c,DT_BAD
	ld	a,h
	or	a
	jr	nz,DT_BAD
	ld	a,l
	cp	100
	jr	nc,DT_BAD
	ld	b,l			; B year, D month, E day
	ld	a,d
	dec	a
	cp	12
	jr	nc,DT_BAD
	ld	c,a
	push	bc
	ld	b,0
	ld	hl,MONTHS
	add	hl,bc
	pop	bc
	ld	a,(hl)
	and	15
	add	a,16
	ld	l,a
	ld	a,c
	dec	a
	jr	nz,SD_LAST
	ld	a,b			; February of a leap year
	and	3
	jr	nz,SD_LAST
	inc	l
SD_LAST:
	ld	a,e
	or	a
	jr	z,DT_BAD
	dec	a
	cp	l
	jr	nc,DT_BAD
	ld	a,b
	ld	(YEAR),a
	ld	a,d
	ld	(MONTH),a
	ld	a,e
	ld	(DAY),a
	ld	hl,DAY			; day, month, year to the registers
	ld	c,7			; from 7 on
	jr	DT_SET
DT_BAD:
	jp	RETFF

F_STIME:
	ld	a,h
	cp	24
	jr	nc,DT_BAD
	ld	a,l
	cp	60
	jr	nc,DT_BAD
	ld	a,d
	cp	60
	jr	nc,DT_BAD
	ld	a,(CLKFLG)
	or	a
	jp	z,RETA			; without a chip there is no time
	ld	a,d
	ld	(SECOND),a
	ld	a,l
	ld	(MINUTE),a
	ld	a,h
	ld	(HOUR),a
	ld	hl,SECOND
	ld	c,0
; three numbers, back from HL, in six registers from C on
DT_SET:
	ld	a,(CLKFLG)
	or	a
	jp	z,RETA
	ld	a,c			; the leap year count, and 24 hours
	cp	7
	ld	b,9
	ld	a,(YEAR)
	and	3
	ld	e,a
	ld	a,11
	jr	z,DS_BLOCK1
	ld	a,10
	ld	e,1
DS_BLOCK1:
	ld	d,a
	ld	a,13
	out	(0xB4),a
	ld	a,b
	out	(0xB5),a
	ld	a,d
	out	(0xB4),a
	ld	a,e
	out	(0xB5),a
	ld	a,13
	out	(0xB4),a
	xor	a			; block 0, the clock stopped
	out	(0xB5),a
	ld	b,3
DS_NEXT:
	ld	a,(hl)
	dec	hl
	ld	d,-1
DS_TENS:
	inc	d
	sub	10
	jr	nc,DS_TENS
	add	a,10
	call	DS_OUT
	ld	a,d
	call	DS_OUT
	djnz	DS_NEXT
	ld	a,13
	out	(0xB4),a
	ld	a,8
	out	(0xB5),a
	xor	a
	jp	RETA
DS_OUT:
	ld	e,a
	ld	a,c
	out	(0xB4),a
	ld	a,e
	out	(0xB5),a
	inc	c
	ret

; ---- in and out of the machine

; called by IO.SYS, with the kernel of the Disk ROM still at F37Dh
; the routines of errors and of CTRL+C, again at each start of COMMAND.COM
VECTORS:
	ld	hl,VEC_DISK
	ld	(DISKVE),hl
	ld	hl,VEC_BREAK
	ld	(BREAKV),hl
	ret

; The kernel of the Disk ROM takes over again: BASIC.  Its buffers of the FATs
; are where this code is: the bytes that say they are not read are written by
; a copy of RM_STUB, in the sector buffer of the drivers.
REMOVE:
	call	FLUSHALL
	ld	hl,(ROMBDOS)
	ld	(P3BDOS+1),hl
	ld	hl,0
	push	hl			; the end of the list
	ld	hl,ROMFATS
	ld	bc,(NDRIVES-1)		; B := NDRIVES
	ld	c,0
RM_DRIVE:
	ld	a,c
	call	SETDPB
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	(ix+D_FBUF),e
	ld	(ix+D_FBUF+1),d
	dec	de
	push	de
	inc	c
	djnz	RM_DRIVE
	ld	hl,RM_STUB
	ld	de,(SECBUF)
	push	de
	ld	c,RM_STUB_END-RM_STUB
	ldir
	ret
RM_STUB:
	pop	hl
	ld	a,h
	or	l
	jr	z,RM_ROM
	ld	(hl),0xFF
	jr	RM_STUB
RM_ROM:
	ld	c,0x0D
	jp	P3BDOS
RM_STUB_END:

; The warm start, (0001h): COMMAND.COM is read to 0100h, up to this kernel (it
; may be longer than the TPA).  WARM1: A = FFh at the first start, for
; CONFIG.SYS and AUTOEXEC.BAT.
WARM:
	xor	a
WARM1:
	ld	sp,KSTACK
	ld	(0x80),a
	ld	hl,D1_START+6
	ld	(6),hl
	ld	hl,CONLINE		; its FCB
	push	hl
	ld	d,h
	ld	e,l
	inc	de
	ld	bc,36
	ld	(hl),b
	ldir
	pop	de
	push	de
	inc	de
	ld	hl,CMDNAME
	ld	c,11
	ldir
	pop	de
	push	de
	ld	c,0x0F
	call	BDOS
	pop	de
	inc	a
	jr	z,WM_NONE
	ld	hl,1			; records of a byte
	ld	(CONLINE+F_RS),hl
	ld	h,l
	ld	l,0
	ld	(DMA),hl
	ld	hl,D1_START-0x100
	ld	c,0x27
	call	BDOS
	cp	2			; 0 = read, 1 = end of file
	jr	nc,WM_NONE
	ld	a,(RAMAD1)		; (the Disk ROM may be in page 1)
	ld	h,0x40
	call	0x24
	ei
	jp	0x100
WM_NONE:
	ld	hl,CMDNAME
	call	PRINT
	call	GETKEY
	jr	WARM			; another disk, maybe
CMDNAME:
	.ascii	"COMMAND COM"
	.ascii	" not found"
	.db	13, 10, 0

VEC_DISK:
	.dw	DISKERR
VEC_BREAK:
	.dw	0			; the warm start

DEVS:	.ascii	"CONAUXNULLSTPRN"
	.db	0
MSG_BREAK:
	.ascii	"^C"
MSG_CRLF:
	.db	13, 10, 0
MSG_RUB:
	.db	29, 32, 29, 0
MSG_READ:
	.ascii	" error reading drive "
	.db	0
MSG_WRITE:
	.ascii	" error writing drive "
	.db	0
MSG_ARI:
	.db	13, 10
	.ascii	"Abort, Retry or Ignore? "
	.db	0
MSG_ERRS:
	.ascii	"Write protect"		; 0
	.db	0
	.ascii	"Not ready"		; 2
	.db	0
	.ascii	"Data"			; 4
	.db	0
	.ascii	"Seek"			; 6
	.db	0
	.ascii	"Sector not found"	; 8
	.db	0
	.ascii	"Write"			; 10
	.db	0
	.db	0
MSG_DISK:
	.ascii	"Disk"			; 12
	.db	0

; the variables, which INSTALL clears.  The three of each buffer are together
; (SAVEBUF)
VARS:
SAVHL:	.ds	2
USERSP:	.ds	2
PRTFLG:	.ds	1
LNBUF:	.ds	2
LNMAX:	.ds	1
LNCOL:	.ds	1
INSFLG:	.ds	1
NDRIVES: .ds	1
DRIVE:	.ds	1
SHARED:	.ds	1
FATOWN:	.ds	1
FATKNOWS: .ds	8
ROMFATS: .ds	16			; the buffers of the Disk ROM
CALLIY:	.ds	2
DRVRTN:	.ds	2
CDOPEN:	.ds	1
DIRDTY:	.ds	1
DIRDRV:	.ds	1
	.ds	2
DIRBPT:	.ds	2
DATDTY:	.ds	1
DATDRV:	.ds	1
	.ds	2
DATBPT:	.ds	2
NAME:	.ds	11
NEWNAME: .ds	11
TMPNAME: .ds	11
FREEENT: .ds	1
FN_MASK: .ds	1
DONEANY: .ds	1
VOLFLG:	.ds	2
FREEING: .ds	1
SRNAME:	.ds	11
SRDRV:	.ds	1
SRNEXT:	.ds	1
RECNO:	.ds	4
RECSZ:	.ds	2
NRECS:	.ds	2
POS:	.ds	4
COUNT:	.ds	2
LEFT:	.ds	2
DONE:	.ds	2
ADDR:	.ds	2
WRFLAG:	.ds	1
WANT:	.ds	2
HADTOP:	.ds	1
OLDEND:	.ds	2
WZPOS:	.ds	4
CONPOS:	.ds	1
YEAR:	.ds	1
MONTH:	.ds	1
DAY:	.ds	1
HOUR:	.ds	1
MINUTE:	.ds	1
SECOND:	.ds	1
DIGITS:	.ds	14
ROMBDOS: .ds	2
CONBUF:	.ds	2
CONLINE: .ds	130
; The stack, 256 bytes.  IO.SYS jumps to INSTALL, which is needed only once: it
; is where the stack will be.  DE = the buffer of the FAT for all the drives,
; 0: each one has its own.  The stack is not here yet.
VARS_END:
INSTALL:
	push	de
	ld	hl,VARS
	ld	de,VARS+1
	ld	bc,VARS_END-VARS-1
	ld	(hl),0
	ldir
	ld	a,1
	ld	(MONTH),a		; 1-1-1980, without a clock chip
	ld	(DAY),a
	ld	a,0xFF
	ld	(DIRDRV),a
	ld	(DATDRV),a
	ld	(SRNEXT),a
	ld	(FATOWN),a
	ld	hl,DIRBUF
	ld	(DIRBPT),hl
	ld	hl,DATBUF
	ld	(DATBPT),hl
	ld	hl,DRVTBL
	ld	b,4
	xor	a
IN_COUNT:
	add	a,(hl)
	inc	hl
	inc	hl
	djnz	IN_COUNT
	cp	8
	jr	c,IN_DRIVES
	ld	a,8
IN_DRIVES:
	ld	(NDRIVES),a
	ld	b,a
	pop	de
	ld	a,d
	ld	(SHARED),a
	ld	hl,ROMFATS
	ld	c,0
IN_FAT:
	ld	a,c
	call	SETDPB
	ld	a,(ix+D_FBUF)
	ld	(hl),a
	inc	hl
	ld	a,(ix+D_FBUF+1)
	ld	(hl),a
	inc	hl
	ld	a,d
	or	a
	jr	z,IN_OWN
	ld	(ix+D_FBUF),e
	ld	(ix+D_FBUF+1),d
IN_OWN:
	push	hl
	call	FATFLG
	ld	(hl),0xFF
	pop	hl
	inc	c
	djnz	IN_FAT
	call	DROPALL
	ld	hl,(P3BDOS+1)
	ld	(ROMBDOS),hl
	ld	hl,BDOS
	ld	(P3BDOS+1),hl
	call	VECTORS
	ld	hl,WARM
	ld	(1),hl
	ld	a,0xFF
	jp	WARM1
INSTALL_END:
	.ds	256-(INSTALL_END-INSTALL)
KSTACK:
__endasm;
