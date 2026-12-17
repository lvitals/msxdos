#include "kernel.h"

__asm
	.globl	ERR_MSG, ROM_MSG
	.text
start:
/* This file contains all the  text  messages  used  by  the  ROM  resident */
/* sections  of  code,  and  the RAM resident DOS kernel.  The messages may be */
/* changed for another language.  All of the messages are accessed by  calling */
/* the  routines  "ERR_MSG"  (for  error messages) or "ROM_MSG" (for all other */
/* messages), and these routines may be changed  provided  that  the  function */
/* remains the same. */

/* The specification of these routines is: */

/* Parameters:    A = Message number (for ROM_MSG) */
/* Error code (for ERR_MSG) */
/* DE = Pointer to message buffer */
/* Results:       A = 00h if match was found (Z-flag set) */
/* HL = Pointer to terminating null byte of copied ASCIIZ */
/* message string */
/* = unchanged if no match was found (Z-flag clear) */
/* HL = Undefined for ROM_MSG */
/* = Pointer to terminating null byte of copied "System */
/* error " or "User error " message string for ERR_MSG. */
/* Corrupts:     AF,HL */

#define KNJMSG 1	/* English/Kanji(Japanese) bilingual version */

ERR_MSG:
	ld	hl,ERR_MSG_TABLE	/* Look error code up in the */
	call	get_message	/* table and return if message */
	ret	z	/* is found. */

	push	af	/* If no message is found then */
	cp	0x40	/* return "System error " */
	ld	a,__SYS_ER	/* for codes above 3Fh and */
	jr	nc,default_err	/* "User error " for 3Fh */
	ld	a,__USR_ER	/* and below. */
default_err:
	call	ROM_MSG
	pop	af
	ret

ROM_MSG:
	ld	hl,ROM_MSG_TABLE
get_message:
	push	bc
	push	de
	ld	e,a
#if KNJMSG
	ld	a,(KANJTABLE)	/* !!!! AT THE MOMENT !!!! */
	or	a	/* In Kanji mode? */
	jr	z,message_loop	/* No */

	ld	a,(MFLAGS)	/* Force English errors flag set? */
	and	8
	jr	nz,message_loop

	dec	hl	/* Chain on to the next */
	ld	a,(hl)	/* message table (Kanji) */
	dec	hl
	ld	l,(hl)
	ld	h,a

#endif
message_loop:
	ld	a,(hl)	/* Look at next item in */
	or	a	/* the table. */
	ld	a,e
	jr	z,msg_not_found	/* Exit if end of table. */
	sub	(hl)
	inc	hl
	ld	c,(hl)
	ld	b,0
	inc	hl	/* HL -> start of string */
	jr	z,got_message	/* Exit if numbers match */
	add	hl,bc	/* Step past this message to */
	jr	message_loop	/* next one in the table. */

got_message:
	pop	de
	push	de	/* Copy down this message and */
	ldir	/* leave HL pointing past the */
	ex	de,hl	/* terminating null byte. */
msg_not_found:
	pop	de	/* Return A unchanged if failed */
	pop	bc
	or	a	/* Set Z-flag if found */
	ret

/* ---------------------------------------- */

	.dw	ROM_KMSG_TABLE
ROM_MSG_TABLE:

/* msg	NORAM,	<"Not enough memory"> */
/* __TOOMD = 1: in the headers */
	.db	__TOOMD
	.db	length__1
start__1:
	.ascii	"Driver table is corrupted:"
	.db	13, 10
	.ascii	"Too many drives allocated"
	.db	0
length__1 = .-start__1
/* __NOEMP = 2: in the headers */
	.db	__NOEMP
	.db	length__2
start__2:
	.ascii	"Driver table is corrupted:"
	.db	13, 10
	.ascii	"Unexpected non-empty"
	.db	13, 10
	.ascii	"entry found"
	.db	0
length__2 = .-start__2
/* __BADDI = 3: in the headers */
	.db	__BADDI
	.db	length__3
start__3:
	.ascii	"Boot error: disk controller"
	.db	13, 10
	.ascii	"ID does not match size of"
	.db	13, 10
	.ascii	"driver table"
	.db	0
length__3 = .-start__3
/* __INITE = 4: in the headers */
	.db	__INITE
	.db	length__4
start__4:
	.ascii	"Boot error:"
	.db	13, 10
	.ascii	"Kernel initialization code"
	.db	13, 10
	.ascii	"failed, code: "
	.db	0
length__4 = .-start__4
/* __BHIM = 5: in the headers */
	.db	__BHIM
	.db	length__5
start__5:
	.ascii	"Boot error:"
	.db	13, 10
	.ascii	"Not enough memory for"
	.db	13, 10
	.ascii	"BASIC variables"
	.db	0
length__5 = .-start__5

/* __FMT1 = 6: in the headers */
	.db	__FMT1
	.db	length__6
start__6:
	.ascii	"Drive name? ("
	.db	0
length__6 = .-start__6
/* __FMT2 = 7: in the headers */
	.db	__FMT2
	.db	length__7
start__7:
	.ascii	") "
	.db	0
length__7 = .-start__7
/* __STRIKE = 8: in the headers */
	.db	__STRIKE
	.db	length__8
start__8:
	.ascii	"Strike a key when ready "
	.db	0
length__8 = .-start__8
/* __ABORT = 9: in the headers */
	.db	__ABORT
	.db	length__9
start__9:
	.ascii	"Aborted"
	.db	0
length__9 = .-start__9
/* __FORMAT = 10: in the headers */
	.db	__FORMAT
	.db	length__10
start__10:
	.ascii	"Format complete"
	.db	0
length__10 = .-start__10

/* __PRM1 = 11: in the headers */
	.db	__PRM1
	.db	length__11
start__11:
	.ascii	"Insert disk for drive "
	.db	0
length__11 = .-start__11
/* __PRM2 = 12: in the headers */
	.db	__PRM2
	.db	length__12
start__12:
	.db	58
	.db	0
length__12 = .-start__12
/* __PRM3 = 13: in the headers */
	.db	__PRM3
	.db	length__13
start__13:
	.ascii	"and strike a key when ready "
	.db	0
length__13 = .-start__13

/* __ASTS = 14: in the headers */
	.db	__ASTS
	.db	length__14
start__14:
	.ascii	"*** "
	.db	0
length__14 = .-start__14

/* __SYS_ER = 15: in the headers */
	.db	__SYS_ER
	.db	length__15
start__15:
	.ascii	"System error "
	.db	0
length__15 = .-start__15
/* __USR_ER = 16: in the headers */
	.db	__USR_ER
	.db	length__16
start__16:
	.ascii	"User error "
	.db	0
length__16 = .-start__16

	.db	0	/* End of table */

/* ---------------------------------------- */

	.dw	ERR_KMSG_TABLE
ERR_MSG_TABLE:

/* The following errors are those which a disk error  routine  may  normally */
/* expect  to  be  passed,  although such a routine should be general enough to */
/* handle any error code. */

	.db	E_NCOMP
	.db	length__17
start__17:
	.ascii	"Incompatible disk"
	.db	0
length__17 = .-start__17
	.db	E_WRERR
	.db	length__19
start__19:
	.ascii	"Write error"
	.db	0
length__19 = .-start__19
	.db	E_DISK
	.db	length__21
start__21:
	.ascii	"Disk error"
	.db	0
length__21 = .-start__21
	.db	E_NRDY
	.db	length__23
start__23:
	.ascii	"Not ready"
	.db	0
length__23 = .-start__23
	.db	E_VERFY
	.db	length__25
start__25:
	.ascii	"Verify error"
	.db	0
length__25 = .-start__25
	.db	E_DATA
	.db	length__27
start__27:
	.ascii	"Data error"
	.db	0
length__27 = .-start__27
	.db	E_RNF
	.db	length__29
start__29:
	.ascii	"Sector not found"
	.db	0
length__29 = .-start__29
	.db	E_WPROT
	.db	length__31
start__31:
	.ascii	"Write protected disk"
	.db	0
length__31 = .-start__31
	.db	E_UFORM
	.db	length__33
start__33:
	.ascii	"Unformatted disk"
	.db	0
length__33 = .-start__33
	.db	E_NDOS
	.db	length__35
start__35:
	.ascii	"Not a DOS disk"
	.db	0
length__35 = .-start__35
	.db	E_WDISK
	.db	length__37
start__37:
	.ascii	"Wrong disk"
	.db	0
length__37 = .-start__37
	.db	E_WFILE
	.db	length__39
start__39:
	.ascii	"Wrong disk for file"
	.db	0
length__39 = .-start__39
	.db	E_SEEK
	.db	length__41
start__41:
	.ascii	"Seek error"
	.db	0
length__41 = .-start__41
	.db	E_IFAT
	.db	length__43
start__43:
	.ascii	"Bad file allocation table"
	.db	0
length__43 = .-start__43
	.db	E_IFORM
	.db	length__45
start__45:
	.ascii	"Cannot format this drive"
	.db	0
length__45 = .-start__45

/* The following errors are those which may be returned by KBDOS functions. */

	.db	E_INTER
	.db	length__47
start__47:
	.ascii	"Internal error"
	.db	0
length__47 = .-start__47

	.db	E_NORAM
	.db	length__49
start__49:
	.ascii	"Not enough memory"
	.db	0
length__49 = .-start__49
	.db	E_IBDOS
	.db	length__51
start__51:
	.ascii	"Invalid MSX-DOS call"
	.db	0
length__51 = .-start__51

	.db	E_IDRV
	.db	length__53
start__53:
	.ascii	"Invalid drive"
	.db	0
length__53 = .-start__53
	.db	E_IFNM
	.db	length__55
start__55:
	.ascii	"Invalid filename"
	.db	0
length__55 = .-start__55
	.db	E_IPATH
	.db	length__57
start__57:
	.ascii	"Invalid pathname"
	.db	0
length__57 = .-start__57
	.db	E_PLONG
	.db	length__59
start__59:
	.ascii	"Pathname too long"
	.db	0
length__59 = .-start__59

	.db	E_NOFIL
	.db	length__61
start__61:
	.ascii	"File not found"
	.db	0
length__61 = .-start__61
	.db	E_NODIR
	.db	length__63
start__63:
	.ascii	"Directory not found"
	.db	0
length__63 = .-start__63
	.db	E_DRFUL
	.db	length__65
start__65:
	.ascii	"Root directory full"
	.db	0
length__65 = .-start__65
	.db	E_DKFUL
	.db	length__67
start__67:
	.ascii	"Disk full"
	.db	0
length__67 = .-start__67
	.db	E_DUPF
	.db	length__69
start__69:
	.ascii	"Duplicate filename"
	.db	0
length__69 = .-start__69
	.db	E_DIRE
	.db	length__71
start__71:
	.ascii	"Invalid directory move"
	.db	0
length__71 = .-start__71
	.db	E_FILRO
	.db	length__73
start__73:
	.ascii	"Read only file"
	.db	0
length__73 = .-start__73
	.db	E_DIRNE
	.db	length__75
start__75:
	.ascii	"Directory not empty"
	.db	0
length__75 = .-start__75
	.db	E_IATTR
	.db	length__77
start__77:
	.ascii	"Invalid attributes"
	.db	0
length__77 = .-start__77
	.db	E_DOT
	.db	length__79
start__79:
	.ascii	"Invalid . or .. operation"
	.db	0
length__79 = .-start__79
	.db	E_SYSX
	.db	length__81
start__81:
	.ascii	"System file exists"
	.db	0
length__81 = .-start__81
	.db	E_DIRX
	.db	length__83
start__83:
	.ascii	"Directory exists"
	.db	0
length__83 = .-start__83
	.db	E_FILEX
	.db	length__85
start__85:
	.ascii	"File exists"
	.db	0
length__85 = .-start__85
	.db	E_FOPEN
	.db	length__87
start__87:
	.ascii	"File is already in use"
	.db	0
length__87 = .-start__87

	.db	E_OV64K
	.db	length__89
start__89:
	.ascii	"Cannot transfer above 64k"
	.db	0
length__89 = .-start__89
	.db	E_FILE
	.db	length__91
start__91:
	.ascii	"File allocation error"
	.db	0
length__91 = .-start__91
	.db	E_EOF
	.db	length__93
start__93:
	.ascii	"End of file"
	.db	0
length__93 = .-start__93
	.db	E_ACCV
	.db	length__95
start__95:
	.ascii	"File access violation"
	.db	0
length__95 = .-start__95

	.db	E_IPROC
	.db	length__97
start__97:
	.ascii	"Invalid process id"
	.db	0
length__97 = .-start__97
	.db	E_NHAND
	.db	length__99
start__99:
	.ascii	"No spare file handles"
	.db	0
length__99 = .-start__99
	.db	E_IHAND
	.db	length__101
start__101:
	.ascii	"Invalid file handle"
	.db	0
length__101 = .-start__101
	.db	E_NOPEN
	.db	length__103
start__103:
	.ascii	"File handle not open"
	.db	0
length__103 = .-start__103
	.db	E_IDEV
	.db	length__105
start__105:
	.ascii	"Invalid device operation"
	.db	0
length__105 = .-start__105

	.db	E_IENV
	.db	length__107
start__107:
	.ascii	"Invalid environment string"
	.db	0
length__107 = .-start__107
	.db	E_ELONG
	.db	length__109
start__109:
	.ascii	"Environment string too long"
	.db	0
length__109 = .-start__109

	.db	E_IDATE
	.db	length__111
start__111:
	.ascii	"Invalid date"
	.db	0
length__111 = .-start__111
	.db	E_ITIME
	.db	length__113
start__113:
	.ascii	"Invalid time"
	.db	0
length__113 = .-start__113

	.db	E_RAMDX
	.db	length__115
start__115:
	.ascii	"RAM disk (drive H:) already exists"
	.db	0
length__115 = .-start__115
	.db	E_NRAMD
	.db	length__117
start__117:
	.ascii	"RAM disk does not exist"
	.db	0
length__117 = .-start__117

	.db	E_HDEAD
	.db	length__119
start__119:
	.ascii	"File handle has been deleted"
	.db	0
length__119 = .-start__119
	.db	E_ISBFN
	.db	length__121
start__121:
	.ascii	"Invalid sub-function number"
	.db	0
length__121 = .-start__121
	.db	E_IFCB
	.db	length__123
start__123:
	.ascii	"Invalid File Control Block"
	.db	0
length__123 = .-start__123

	.db	E_IDRVR
	.db	length__125
start__125:
	.ascii	"Invalid disk driver"
	.db	0
length__125 = .-start__125
	.db	E_IDEVN
	.db	length__127
start__127:
	.ascii	"Invalid device number"
	.db	0
length__127 = .-start__127
	.db	E_IPART
	.db	length__129
start__129:
	.ascii	"Invalid partition number"
	.db	0
length__129 = .-start__129
	.db	E_PUSED
	.db	length__131
start__131:
	.ascii	"Partition is already in use"
	.db	0
length__131 = .-start__131
	.db	E_FMNT
	.db	length__133
start__133:
	.ascii	"File is mounted"
	.db	0
length__133 = .-start__133
	.db	E_BFSZ
	.db	length__135
start__135:
	.ascii	"Bad file size"
	.db	0
length__135 = .-start__135
	.db	E_ICLUS
	.db	length__137
start__137:
	.ascii	"Invalid cluster number or sequence"
	.db	0
length__137 = .-start__137
	.db	E_INITE
	.db	length__139
start__139:
	.ascii	"Initialization error"
	.db	0
length__139 = .-start__139
	.db	E_NOCMD
	.db	length__141
start__141:
	.ascii	"No command interpreter found"
	.db	0
length__141 = .-start__141
	.db	E_IDOSV
	.db	length__143
start__143:
	.ascii	"Incompatible DOS version"
	.db	0
length__143 = .-start__143

/* The following are errors which the KBDOS may pass to the  ABORT  routine. */
/* Of  cource  a  user  abort routine may see any other error but these are the */
/* ones which are generated internally and may require special case handling. */

	.db	E_STOP
	.db	length__145
start__145:
	.ascii	"Ctrl-STOP pressed"
	.db	0
length__145 = .-start__145
	.db	E_CTRLC
	.db	length__147
start__147:
	.ascii	"Ctrl-C pressed"
	.db	0
length__147 = .-start__147
	.db	E_ABORT
	.db	length__149
start__149:
	.ascii	"Disk operation aborted"
	.db	0
length__149 = .-start__149
	.db	E_OUTERR
	.db	length__151
start__151:
	.ascii	"Error on standard output"
	.db	0
length__151 = .-start__151
	.db	E_INERR
	.db	length__153
start__153:
	.ascii	"Error on standard input"
	.db	0
length__153 = .-start__153

/* The following errors are those generated by COMMAND2.COM.  These will not */
/* be  returned from KBDOS functions, but user application programs may find it */
/* useful to return some of these errors. */

	.db	E_BADCOM
	.db	length__155
start__155:
	.ascii	"Wrong version of command"
	.db	0
length__155 = .-start__155
	.db	E_BADCMD
	.db	length__157
start__157:
	.ascii	"Unrecognized command"
	.db	0
length__157 = .-start__157
	.db	E_BUFUL
	.db	length__159
start__159:
	.ascii	"Command too long"
	.db	0
length__159 = .-start__159

	.db	E_IPARM
	.db	length__161
start__161:
	.ascii	"Invalid parameter"
	.db	0
length__161 = .-start__161
	.db	E_INP
	.db	length__163
start__163:
	.ascii	"Too many parameters"
	.db	0
length__163 = .-start__163
	.db	E_NOPAR
	.db	length__165
start__165:
	.ascii	"Missing parameter"
	.db	0
length__165 = .-start__165
	.db	E_IOPT
	.db	length__167
start__167:
	.ascii	"Invalid option"
	.db	0
length__167 = .-start__167
	.db	E_BADNO
	.db	length__169
start__169:
	.ascii	"Invalid number"
	.db	0
length__169 = .-start__169

	.db	E_NOHELP
	.db	length__171
start__171:
	.ascii	"File for HELP not found"
	.db	0
length__171 = .-start__171
	.db	E_BADVER
	.db	length__173
start__173:
	.ascii	"Wrong version of MSX-DOS"
	.db	0
length__173 = .-start__173

	.db	E_NOCAT
	.db	length__175
start__175:
	.ascii	"Cannot concatenate destination file"
	.db	0
length__175 = .-start__175
	.db	E_BADEST
	.db	length__177
start__177:
	.ascii	"Cannot create destination file"
	.db	0
length__177 = .-start__177
	.db	E_COPY
	.db	length__179
start__179:
	.ascii	"File cannot be copied onto itself"
	.db	0
length__179 = .-start__179
	.db	E_OVDEST
	.db	length__181
start__181:
	.ascii	"Cannot overwrite previous destination file"
	.db	0
length__181 = .-start__181

	.db	E_INSDSK
	.db	length__183
start__183:
	.ascii	"Insert MSX-DOS2 disk in drive "
	.db	7, 58
	.db	0
length__183 = .-start__183
	.db	E_PRAK
	.db	length__185
start__185:
	.ascii	"Press any key to continue... "
	.db	0
length__185 = .-start__185

	.db	0	/* End of table */

/* ---------------------------------------- */

ROM_KMSG_TABLE:

/* msg	NORAM,	<"メモリが足りません"> */
/* msg	TOOMD,	<"Driver table is corrupted:",13,10,"Too many drives allocated"> */
/* __TOOMD = 1: in the headers */
	.db	__TOOMD
	.db	length__187
start__187:
	.db	131, 104, 131, 137, 131, 67, 131, 111, 130, 204, 131, 101, 129, 91, 131, 117, 131, 139, 130, 170, 137, 243, 130, 234, 130, 196, 130, 162, 130, 220, 130, 183, 58, 13, 10, 131, 104, 131, 137, 131, 67, 131, 117, 130, 204, 138, 132, 130, 232, 147, 150, 130, 196, 130, 170, 145, 189, 130, 183, 130, 172, 130, 220, 130, 183
	.db	0
length__187 = .-start__187

/* msg	NOEMP,	<"Driver table is corrupted:",13,10,"Unexpected non-empty",13,10,"entry found"> */
/* __NOEMP = 2: in the headers */
	.db	__NOEMP
	.db	length__188
start__188:
	.db	131, 104, 131, 137, 131, 67, 131, 111, 130, 204, 131, 101, 129, 91, 131, 117, 131, 139, 130, 170, 137, 243, 130, 234, 130, 196, 130, 162, 130, 220, 130, 183, 58, 13, 10, 151, 92, 145, 122, 138, 79, 130, 204, 148, 241, 139, 243, 130, 204, 131, 71, 131, 147, 131, 103, 131, 138, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 181, 130, 189
	.db	0
length__188 = .-start__188
/* msg	BADDI,	<"Boot error: disk controller",13,10,"ID does not match size of",13,10,"driver table"> */
/* __BADDI = 3: in the headers */
	.db	__BADDI
	.db	length__189
start__189:
	.db	139, 78, 147, 174, 131, 71, 131, 137, 129, 91, 129, 70, 13, 10, 131, 102, 131, 66, 131, 88, 131, 78, 131, 82, 131, 147, 131, 103, 131, 141, 129, 91, 131, 137, 148, 212, 141, 134, 131, 104, 131, 137, 131, 67, 131, 111, 129, 91, 131, 101, 129, 91, 131, 117, 131, 139, 130, 204, 131, 84, 131, 67, 131, 89, 130, 198, 136, 234, 146, 118, 130, 181, 130, 220, 130, 185, 130, 241
	.db	0
length__189 = .-start__189
/* msg	INITE,	<"Boot error:",13,10,"Kernel initialization code",13,10,"failed, code: "> */
/* __INITE = 4: in the headers */
	.db	__INITE
	.db	length__190
start__190:
	.db	139, 78, 147, 174, 131, 71, 131, 137, 129, 91, 129, 70, 13, 10, 131, 74, 129, 91, 131, 108, 131, 139, 130, 204, 143, 137, 138, 250, 137, 187, 131, 82, 129, 91, 131, 104, 130, 201, 142, 184, 148, 115, 130, 181, 130, 220, 130, 181, 130, 189, 129, 66, 32, 131, 82, 129, 91, 131, 104, 58, 32
	.db	0
length__190 = .-start__190
/* msg	BHIM,   <"Boot error:",13,10,"Not enough memory for",13,10,"BASIC variables"> */
/* __BHIM = 5: in the headers */
	.db	__BHIM
	.db	length__191
start__191:
	.db	139, 78, 147, 174, 131, 71, 131, 137, 129, 91, 129, 70, 13, 10, 66, 65, 83, 73, 67, 149, 207, 144, 148, 130, 204, 131, 129, 131, 130, 131, 138, 130, 170, 145, 171, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__191 = .-start__191

/* __FMT1 = 6: in the headers */
	.db	__FMT1
	.db	length__192
start__192:
	.db	131, 104, 131, 137, 131, 67, 131, 117, 150, 188, 130, 205, 63, 32, 40
	.db	0
length__192 = .-start__192
/* __FMT2 = 7: in the headers */
	.db	__FMT2
	.db	length__193
start__193:
	.ascii	") "
	.db	0
length__193 = .-start__193
/* __STRIKE = 8: in the headers */
	.db	__STRIKE
	.db	length__194
start__194:
	.db	137, 189, 130, 169, 131, 76, 129, 91, 130, 240, 137, 159, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 32
	.db	0
length__194 = .-start__194
/* __ABORT = 9: in the headers */
	.db	__ABORT
	.db	length__195
start__195:
	.db	145, 197, 130, 191, 144, 216, 130, 231, 130, 234, 130, 220, 130, 181, 130, 189
	.db	0
length__195 = .-start__195
/* __FORMAT = 10: in the headers */
	.db	__FORMAT
	.db	length__196
start__196:
	.db	131, 116, 131, 72, 129, 91, 131, 125, 131, 98, 131, 103, 130, 170, 138, 174, 151, 185, 130, 181, 130, 220, 130, 181, 130, 189
	.db	0
length__196 = .-start__196

/* __PRM1 = 11: in the headers */
	.db	__PRM1
	.db	length__197
start__197:
	.db	131, 104, 131, 137, 131, 67, 131, 117
	.db	0
length__197 = .-start__197
/* __PRM2 = 12: in the headers */
	.db	__PRM2
	.db	length__198
start__198:
	.db	58, 151, 112, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 240, 147, 252, 130, 234, 130, 196
	.db	0
length__198 = .-start__198
/* __PRM3 = 13: in the headers */
	.db	__PRM3
	.db	length__199
start__199:
	.db	137, 189, 130, 169, 131, 76, 129, 91, 130, 240, 137, 159, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162
	.db	0
length__199 = .-start__199

/* __ASTS = 14: in the headers */
	.db	__ASTS
	.db	length__200
start__200:
	.ascii	"*** "
	.db	0
length__200 = .-start__200

/* __SYS_ER = 15: in the headers */
	.db	__SYS_ER
	.db	length__201
start__201:
	.db	131, 86, 131, 88, 131, 101, 131, 128, 131, 71, 131, 137, 129, 91, 32
	.db	0
length__201 = .-start__201
/* __USR_ER = 16: in the headers */
	.db	__USR_ER
	.db	length__202
start__202:
	.db	131, 134, 129, 91, 131, 85, 129, 91, 131, 71, 131, 137, 129, 91, 32
	.db	0
length__202 = .-start__202

	.db	0	/* End of table */

ERR_KMSG_TABLE:

/* The following errors are those which a disk error  routine  may  normally */
/* expect  to  be  passed,  although such a routine should be general enough to */
/* handle any error code. */

	.db	E_NCOMP
	.db	length__203
start__203:
	.db	130, 177, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 205, 142, 103, 151, 112, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__203 = .-start__203
	.db	E_WRERR
	.db	length__205
start__205:
	.db	143, 145, 130, 171, 141, 158, 130, 221, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__205 = .-start__205
	.db	E_DISK
	.db	length__207
start__207:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__207 = .-start__207
	.db	E_NRDY
	.db	length__209
start__209:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 147, 252, 130, 193, 130, 196, 130, 162, 130, 220, 130, 185, 130, 241
	.db	0
length__209 = .-start__209
	.db	E_VERFY
	.db	length__211
start__211:
	.db	144, 179, 130, 181, 130, 173, 143, 145, 130, 171, 141, 158, 130, 220, 130, 234, 130, 220, 130, 185, 130, 241, 130, 197, 130, 181, 130, 189
	.db	0
length__211 = .-start__211
	.db	E_DATA
	.db	length__213
start__213:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 204, 131, 102, 129, 91, 131, 94, 130, 170, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__213 = .-start__213
	.db	E_RNF
	.db	length__215
start__215:
	.db	131, 90, 131, 78, 131, 94, 129, 91, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__215 = .-start__215
	.db	E_WPROT
	.db	length__217
start__217:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 143, 145, 130, 171, 141, 158, 130, 221, 149, 219, 140, 236, 130, 179, 130, 234, 130, 196, 130, 162, 130, 220, 130, 183
	.db	0
length__217 = .-start__217
	.db	E_UFORM
	.db	length__219
start__219:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 131, 116, 131, 72, 129, 91, 131, 125, 131, 98, 131, 103, 130, 179, 130, 234, 130, 196, 130, 162, 130, 220, 130, 185, 130, 241
	.db	0
length__219 = .-start__219
	.db	E_NDOS
	.db	length__221
start__221:
	.db	77, 83, 88, 45, 68, 79, 83, 131, 102, 131, 66, 131, 88, 131, 78, 130, 197, 130, 205, 130, 160, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__221 = .-start__221
	.db	E_WDISK
	.db	length__223
start__223:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183
	.db	0
length__223 = .-start__223
	.db	E_WFILE
	.db	length__225
start__225:
	.db	130, 177, 130, 204, 131, 116, 131, 64, 131, 67, 131, 139, 151, 112, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 197, 130, 205, 130, 160, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__225 = .-start__225
	.db	E_SEEK
	.db	length__227
start__227:
	.db	131, 86, 129, 91, 131, 78, 131, 71, 131, 137, 129, 91, 130, 197, 130, 183
	.db	0
length__227 = .-start__227
	.db	E_IFAT
	.db	length__229
start__229:
	.db	70, 65, 84, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__229 = .-start__229
	.db	E_IFORM
	.db	length__231
start__231:
	.db	130, 177, 130, 204, 131, 104, 131, 137, 131, 67, 131, 117, 130, 205, 131, 116, 131, 72, 129, 91, 131, 125, 131, 98, 131, 103, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__231 = .-start__231

/* The following errors are those which may be returned by KBDOS functions. */

	.db	E_INTER
	.db	length__233
start__233:
	.db	68, 79, 83, 130, 170, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__233 = .-start__233

	.db	E_NORAM
	.db	length__235
start__235:
	.db	131, 129, 131, 130, 131, 138, 129, 91, 149, 115, 145, 171, 130, 197, 130, 183
	.db	0
length__235 = .-start__235
	.db	E_IBDOS
	.db	length__237
start__237:
	.db	150, 179, 140, 248, 130, 200, 77, 83, 88, 45, 68, 79, 83, 131, 116, 131, 64, 131, 147, 131, 78, 131, 86, 131, 135, 131, 147, 148, 212, 141, 134, 130, 197, 130, 183
	.db	0
length__237 = .-start__237

	.db	E_IDRV
	.db	length__239
start__239:
	.db	150, 179, 140, 248, 130, 200, 131, 104, 131, 137, 131, 67, 131, 117, 150, 188, 130, 197, 130, 183
	.db	0
length__239 = .-start__239
	.db	E_IFNM
	.db	length__241
start__241:
	.db	149, 115, 144, 179, 130, 200, 131, 116, 131, 64, 131, 67, 131, 139, 150, 188, 130, 197, 130, 183
	.db	0
length__241 = .-start__241
	.db	E_IPATH
	.db	length__243
start__243:
	.db	150, 179, 140, 248, 130, 200, 131, 112, 131, 88, 150, 188, 130, 197, 130, 183
	.db	0
length__243 = .-start__243
	.db	E_PLONG
	.db	length__245
start__245:
	.db	131, 112, 131, 88, 150, 188, 130, 170, 146, 183, 137, 223, 130, 172, 130, 220, 130, 183
	.db	0
length__245 = .-start__245

	.db	E_NOFIL
	.db	length__247
start__247:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__247 = .-start__247
	.db	E_NODIR
	.db	length__249
start__249:
	.db	131, 102, 131, 66, 131, 140, 131, 78, 131, 103, 131, 138, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__249 = .-start__249
	.db	E_DRFUL
	.db	length__251
start__251:
	.db	131, 139, 129, 91, 131, 103, 131, 102, 131, 66, 131, 140, 131, 78, 131, 103, 131, 138, 130, 170, 130, 162, 130, 193, 130, 207, 130, 162, 130, 197, 130, 183
	.db	0
length__251 = .-start__251
	.db	E_DKFUL
	.db	length__253
start__253:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 130, 170, 130, 162, 130, 193, 130, 207, 130, 162, 130, 197, 130, 183
	.db	0
length__253 = .-start__253
	.db	E_DUPF
	.db	length__255
start__255:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 150, 188, 130, 170, 143, 100, 149, 161, 130, 181, 130, 196, 130, 162, 130, 220, 130, 183
	.db	0
length__255 = .-start__255
	.db	E_DIRE
	.db	length__257
start__257:
	.db	131, 102, 131, 66, 131, 140, 131, 78, 131, 103, 131, 138, 130, 170, 136, 218, 147, 174, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__257 = .-start__257
	.db	E_FILRO
	.db	length__259
start__259:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 147, 199, 130, 221, 143, 111, 130, 181, 144, 234, 151, 112, 130, 197, 130, 183
	.db	0
length__259 = .-start__259
	.db	E_DIRNE
	.db	length__261
start__261:
	.db	131, 102, 131, 66, 131, 140, 131, 78, 131, 103, 131, 138, 130, 170, 139, 243, 130, 197, 130, 205, 130, 160, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__261 = .-start__261
	.db	E_IATTR
	.db	length__263
start__263:
	.db	150, 179, 140, 248, 130, 200, 145, 174, 144, 171, 130, 197, 130, 183
	.db	0
length__263 = .-start__263
	.db	E_DOT
	.db	length__265
start__265:
	.db	46, 130, 226, 46, 46, 130, 201, 145, 206, 130, 181, 130, 196, 130, 205, 145, 128, 141, 236, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__265 = .-start__265
	.db	E_SYSX
	.db	length__267
start__267:
	.db	131, 86, 131, 88, 131, 101, 131, 128, 131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 138, 249, 130, 201, 130, 160, 130, 232, 130, 220, 130, 183
	.db	0
length__267 = .-start__267
	.db	E_DIRX
	.db	length__269
start__269:
	.db	131, 102, 131, 66, 131, 140, 131, 78, 131, 103, 131, 138, 130, 170, 138, 249, 130, 201, 130, 160, 130, 232, 130, 220, 130, 183
	.db	0
length__269 = .-start__269
	.db	E_FILEX
	.db	length__271
start__271:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 138, 249, 130, 201, 130, 160, 130, 232, 130, 220, 130, 183
	.db	0
length__271 = .-start__271
	.db	E_FOPEN
	.db	length__273
start__273:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 142, 103, 151, 112, 146, 134, 130, 197, 130, 183
	.db	0
length__273 = .-start__273

	.db	E_OV64K
	.db	length__275
start__275:
	.db	54, 52, 75, 130, 240, 137, 122, 130, 166, 130, 233, 147, 93, 145, 151, 130, 205, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__275 = .-start__275
	.db	E_FILE
	.db	length__277
start__277:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 204, 138, 132, 147, 150, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__277 = .-start__277
	.db	E_EOF
	.db	length__279
start__279:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 204, 143, 73, 130, 237, 130, 232, 130, 197, 130, 183
	.db	0
length__279 = .-start__279
	.db	E_ACCV
	.db	length__281
start__281:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 131, 65, 131, 78, 131, 90, 131, 88, 136, 217, 143, 237, 130, 197, 130, 183
	.db	0
length__281 = .-start__281

	.db	E_IPROC
	.db	length__283
start__283:
	.db	150, 179, 140, 248, 130, 200, 131, 118, 131, 141, 131, 90, 131, 88, 73, 68, 130, 197, 130, 183
	.db	0
length__283 = .-start__283
	.db	E_NHAND
	.db	length__285
start__285:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 131, 110, 131, 147, 131, 104, 131, 139, 130, 170, 145, 171, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__285 = .-start__285
	.db	E_IHAND
	.db	length__287
start__287:
	.db	150, 179, 140, 248, 130, 200, 131, 116, 131, 64, 131, 67, 131, 139, 131, 110, 131, 147, 131, 104, 131, 139, 130, 197, 130, 183
	.db	0
length__287 = .-start__287
	.db	E_NOPEN
	.db	length__289
start__289:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 131, 110, 131, 147, 131, 104, 131, 139, 130, 170, 131, 73, 129, 91, 131, 118, 131, 147, 130, 179, 130, 234, 130, 196, 130, 162, 130, 220, 130, 185, 130, 241
	.db	0
length__289 = .-start__289
	.db	E_IDEV
	.db	length__291
start__291:
	.db	150, 179, 140, 248, 130, 200, 131, 102, 131, 111, 131, 67, 131, 88, 131, 73, 131, 121, 131, 140, 129, 91, 131, 86, 131, 135, 131, 147, 130, 197, 130, 183
	.db	0
length__291 = .-start__291

	.db	E_IENV
	.db	length__293
start__293:
	.db	150, 179, 140, 248, 130, 200, 138, 194, 139, 171, 149, 207, 144, 148, 130, 197, 130, 183
	.db	0
length__293 = .-start__293
	.db	E_ELONG
	.db	length__295
start__295:
	.db	138, 194, 139, 171, 149, 207, 144, 148, 130, 170, 146, 183, 137, 223, 130, 172, 130, 220, 130, 183
	.db	0
length__295 = .-start__295

	.db	E_IDATE
	.db	length__297
start__297:
	.db	150, 179, 140, 248, 130, 200, 147, 250, 149, 116, 130, 175, 130, 197, 130, 183
	.db	0
length__297 = .-start__297
	.db	E_ITIME
	.db	length__299
start__299:
	.db	150, 179, 140, 248, 130, 200, 142, 158, 138, 212, 130, 197, 130, 183
	.db	0
length__299 = .-start__299

	.db	E_RAMDX
	.db	length__301
start__301:
	.db	82, 65, 77, 32, 68, 73, 83, 75, 40, 131, 104, 131, 137, 131, 67, 131, 117, 72, 58, 41, 130, 205, 138, 249, 130, 201, 130, 160, 130, 232, 130, 220, 130, 183
	.db	0
length__301 = .-start__301
	.db	E_NRAMD
	.db	length__303
start__303:
	.db	82, 65, 77, 32, 68, 73, 83, 75, 130, 170, 130, 160, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__303 = .-start__303

	.db	E_HDEAD
	.db	length__305
start__305:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 143, 193, 139, 142, 130, 179, 130, 234, 130, 196, 130, 162, 130, 220, 130, 183
	.db	0
length__305 = .-start__305
	.db	E_ISBFN
	.db	length__307
start__307:
	.db	150, 179, 140, 248, 130, 200, 131, 84, 131, 117, 131, 116, 131, 64, 131, 147, 131, 78, 131, 86, 131, 135, 131, 147, 148, 212, 141, 134, 130, 197, 130, 183
	.db	0
length__307 = .-start__307
	.db	E_IFCB
	.db	length__309
start__309:
	.db	150, 179, 140, 248, 130, 200, 70, 67, 66, 130, 197, 130, 183
	.db	0
length__309 = .-start__309

/* TODO: Check these translations */
	.db	E_IDRVR
	.db	length__311
start__311:
	.db	150, 179, 140, 248, 130, 200, 131, 102, 131, 66, 131, 88, 131, 78, 131, 104, 131, 137, 131, 67, 131, 111, 130, 197, 130, 183
	.db	0
length__311 = .-start__311
	.db	E_IDEVN
	.db	length__313
start__313:
	.db	150, 179, 140, 248, 130, 200, 131, 102, 131, 111, 131, 67, 131, 88, 130, 197, 130, 183
	.db	0
length__313 = .-start__313
	.db	E_IPART
	.db	length__315
start__315:
	.db	150, 179, 140, 248, 130, 200, 131, 112, 129, 91, 131, 101, 131, 66, 131, 86, 131, 135, 131, 147, 148, 212, 141, 134
	.db	0
length__315 = .-start__315
	.db	E_PUSED
	.db	length__317
start__317:
	.db	131, 112, 129, 91, 131, 101, 131, 66, 131, 86, 131, 135, 131, 147, 130, 170, 142, 103, 151, 112, 146, 134, 130, 197, 130, 183
	.db	0
length__317 = .-start__317
	.db	E_FMNT
	.db	length__319
start__319:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 131, 125, 131, 69, 131, 147, 131, 103, 130, 179, 130, 234, 130, 196, 130, 162, 130, 220, 130, 183
	.db	0
length__319 = .-start__319
	.db	E_BFSZ
	.db	length__321
start__321:
	.db	150, 179, 140, 248, 130, 200, 131, 116, 131, 64, 131, 67, 131, 139, 131, 84, 131, 67, 131, 89
	.db	0
length__321 = .-start__321
	.db	E_ICLUS
	.db	length__323
start__323:
	.db	150, 179, 140, 248, 130, 200, 131, 78, 131, 137, 131, 88, 131, 94, 129, 91, 148, 212, 141, 134, 130, 220, 130, 189, 130, 205, 131, 86, 129, 91, 131, 80, 131, 147, 131, 88
	.db	0
length__323 = .-start__323
	.db	E_INITE
	.db	length__325
start__325:
	.db	143, 137, 138, 250, 137, 187, 131, 71, 131, 137, 129, 91
	.db	0
length__325 = .-start__325
	.db	E_NOCMD
	.db	length__327
start__327:
	.db	131, 82, 131, 125, 131, 147, 131, 104, 131, 67, 131, 147, 131, 94, 131, 118, 131, 138, 131, 94, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__327 = .-start__327
	.db	E_IDOSV
	.db	length__329
start__329:
	.db	68, 79, 83, 130, 204, 131, 111, 129, 91, 131, 87, 131, 135, 131, 147, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183
	.db	0
length__329 = .-start__329

/* The following are errors which the KBDOS may pass to the  ABORT  routine. */
/* Of  cource  a  user  abort routine may see any other error but these are the */
/* ones which are generated internally and may require special case handling. */

	.db	E_STOP
	.db	length__331
start__331:
	.db	67, 116, 114, 108, 45, 83, 84, 79, 80, 130, 170, 137, 159, 130, 179, 130, 234, 130, 220, 130, 181, 130, 189
	.db	0
length__331 = .-start__331
	.db	E_CTRLC
	.db	length__333
start__333:
	.db	67, 116, 114, 108, 45, 67, 130, 170, 137, 159, 130, 179, 130, 234, 130, 220, 130, 181, 130, 189
	.db	0
length__333 = .-start__333
	.db	E_ABORT
	.db	length__335
start__335:
	.db	131, 102, 131, 66, 131, 88, 131, 78, 147, 252, 143, 111, 151, 205, 130, 170, 145, 197, 130, 191, 144, 216, 130, 231, 130, 234, 130, 220, 130, 181, 130, 189
	.db	0
length__335 = .-start__335
	.db	E_OUTERR
	.db	length__337
start__337:
	.db	149, 87, 143, 128, 143, 111, 151, 205, 130, 197, 131, 71, 131, 137, 129, 91, 130, 170, 139, 78, 130, 171, 130, 220, 130, 181, 130, 189
	.db	0
length__337 = .-start__337
	.db	E_INERR
	.db	length__339
start__339:
	.db	149, 87, 143, 128, 147, 252, 151, 205, 130, 197, 131, 71, 131, 137, 129, 91, 130, 170, 139, 78, 130, 171, 130, 220, 130, 181, 130, 189
	.db	0
length__339 = .-start__339

/* The following errors are those generated by COMMAND.COM.  These will  not */
/* be  returned from KBDOS functions, but user application programs may find it */
/* useful to return some of these errors. */

	.db	E_BADCOM
	.db	length__341
start__341:
	.db	131, 82, 131, 125, 131, 147, 131, 104, 130, 204, 131, 111, 129, 91, 131, 87, 131, 135, 131, 147, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183
	.db	0
length__341 = .-start__341
	.db	E_BADCMD
	.db	length__343
start__343:
	.db	131, 82, 131, 125, 131, 147, 131, 104, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183
	.db	0
length__343 = .-start__343
	.db	E_BUFUL
	.db	length__345
start__345:
	.db	131, 82, 131, 125, 131, 147, 131, 104, 130, 170, 146, 183, 130, 183, 130, 172, 130, 220, 130, 183
	.db	0
length__345 = .-start__345

	.db	E_IPARM
	.db	length__347
start__347:
	.db	150, 179, 140, 248, 130, 200, 131, 112, 131, 137, 131, 129, 129, 91, 131, 94, 130, 197, 130, 183
	.db	0
length__347 = .-start__347
	.db	E_INP
	.db	length__349
start__349:
	.db	131, 112, 131, 137, 131, 129, 129, 91, 131, 94, 130, 170, 145, 189, 130, 183, 130, 172, 130, 220, 130, 183
	.db	0
length__349 = .-start__349
	.db	E_NOPAR
	.db	length__351
start__351:
	.db	131, 112, 131, 137, 131, 129, 129, 91, 131, 94, 130, 170, 149, 115, 145, 171, 130, 181, 130, 196, 130, 162, 130, 220, 130, 183
	.db	0
length__351 = .-start__351
	.db	E_IOPT
	.db	length__353
start__353:
	.db	150, 179, 140, 248, 130, 200, 131, 73, 131, 118, 131, 86, 131, 135, 131, 147, 142, 119, 146, 232, 130, 197, 130, 183
	.db	0
length__353 = .-start__353
	.db	E_BADNO
	.db	length__355
start__355:
	.db	150, 179, 140, 248, 130, 200, 144, 148, 146, 108, 130, 197, 130, 183
	.db	0
length__355 = .-start__355

	.db	E_NOHELP
	.db	length__357
start__357:
	.db	72, 69, 76, 80, 131, 116, 131, 64, 131, 67, 131, 139, 130, 170, 140, 169, 130, 194, 130, 169, 130, 232, 130, 220, 130, 185, 130, 241
	.db	0
length__357 = .-start__357
	.db	E_BADVER
	.db	length__359
start__359:
	.db	77, 83, 88, 45, 68, 79, 83, 130, 204, 131, 111, 129, 91, 131, 87, 131, 135, 131, 147, 130, 170, 136, 225, 130, 162, 130, 220, 130, 183
	.db	0
length__359 = .-start__359

	.db	E_NOCAT
	.db	length__361
start__361:
	.db	149, 161, 142, 202, 144, 230, 131, 116, 131, 64, 131, 67, 131, 139, 130, 205, 140, 139, 141, 135, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__361 = .-start__361
	.db	E_BADEST
	.db	length__363
start__363:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 240, 141, 236, 144, 172, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__363 = .-start__363
	.db	E_COPY
	.db	length__365
start__365:
	.db	142, 169, 149, 170, 142, 169, 144, 103, 130, 201, 130, 205, 131, 82, 131, 115, 129, 91, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__365 = .-start__365
	.db	E_OVDEST
	.db	length__367
start__367:
	.db	131, 116, 131, 64, 131, 67, 131, 139, 130, 204, 143, 100, 130, 203, 143, 145, 130, 171, 130, 170, 130, 197, 130, 171, 130, 220, 130, 185, 130, 241
	.db	0
length__367 = .-start__367

	.db	E_INSDSK
	.db	length__369
start__369:
	.db	77, 83, 88, 45, 68, 79, 83, 50, 32, 130, 204, 131, 102, 131, 66, 131, 88, 131, 78, 130, 240, 131, 104, 131, 137, 131, 67, 131, 117, 32, 7, 58, 32, 130, 201, 147, 252, 130, 234, 130, 196
	.db	0
length__369 = .-start__369
	.db	E_PRAK
	.db	length__371
start__371:
	.db	137, 189, 130, 169, 131, 76, 129, 91, 130, 240, 137, 159, 130, 181, 130, 196, 137, 186, 130, 179, 130, 162, 32
	.db	0
length__371 = .-start__371

	.db	0	/* End of table */
__endasm;
