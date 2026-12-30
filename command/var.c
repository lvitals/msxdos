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

/* The runtime variables, allocated past the end of the binary image */
/* (they are not part of the COMMAND.COM file). */

/* Based on COMMAND.COM 2.31, copyright (1986) IS Systems Ltd, and on */
/* the COMMAND2.COM 2.40/2.41 additions by Fokke Post, whose source code was */
/* released as freeware in 2003. */

VARIABLES = .	/* First address past the binary image */

STACK = VARIABLES + 0
BOOTSTRAP = VARIABLES + 256
EXECID = VARIABLES + 264
EXITADDR = VARIABLES + 265
WARMBOOT = VARIABLES + 267
CMDCHR1 = VARIABLES + 269
CMDCHR2 = VARIABLES + 270
BATPAGE = VARIABLES + 271
MAPPAGE = VARIABLES + 272
TMPPAGE = VARIABLES + 273
SHRAMFL = VARIABLES + 274
MSXVER = VARIABLES + 275
MAPADDR = VARIABLES + 276
MAPTAB = VARIABLES + 278
STRCODE = VARIABLES + 280
LANG = VARIABLES + 281
HINTMSG = VARIABLES + 282
YENFLAG = VARIABLES + 283
PIPEADDR = VARIABLES + 284
NEXTADDR = VARIABLES + 286
INHNDL = VARIABLES + 288
OUTHNDL = VARIABLES + 289
PIPEID = VARIABLES + 290
PIPEFN = VARIABLES + 291
IFFADDR = VARIABLES + 303
IFFLIST = VARIABLES + 305
GOSUBADDR = VARIABLES + 322
GOSUBLIST = VARIABLES + 324
FILECNT = VARIABLES + 340
FILETOT1 = VARIABLES + 342
FILETOT2 = VARIABLES + 344
BATHNDL = VARIABLES + 346
REDIRID2 = VARIABLES + 347
ERRCODE = VARIABLES + 348
ORIGLINE = VARIABLES + 349
LINEADDR = VARIABLES + 479
BATBUF = VARIABLES + 481
BATLINLEN = VARIABLES + 737
BATLINADDR = VARIABLES + 739
REDIRID = VARIABLES + 741
ENDTPA = VARIABLES + 742
DIRBUF = VARIABLES + 744	/* 67 bytes: "A:\\" and the 64 of a _GETCD path */
LINEBUF = VARIABLES + 811
BUFFER2 = VARIABLES + 1067
BUFFER1 = VARIABLES + 1198
PATHLEN = VARIABLES + 1329
ABORTERR = VARIABLES + 1330
LINEADDR2 = VARIABLES + 1331
VALUEL = VARIABLES + 1333
VALUEH = VARIABLES + 1335
FILESFND = VARIABLES + 1337
CNTFILE = VARIABLES + 1339
ATTRIB1 = VARIABLES + 1341
ATTRIB2 = VARIABLES + 1342
OPTADDR = VARIABLES + 1343
LASTITEM = VARIABLES + 1345
SRCHADDR = VARIABLES + 1347
SRCHADDR2 = VARIABLES + 1349
DESTADDR = VARIABLES + 1351
UNKNOWN2 = VARIABLES + 1353
FILEDATE = VARIABLES + 1355
FILETIME = VARIABLES + 1357
FDFLAGS = VARIABLES + 1359
REDIRST = VARIABLES + 1360	/* IY: the ones after it are also (IY+n) */
XTRACRLF = VARIABLES + 1361
UNUSED2 = VARIABLES + 1362
OPTFLAG1 = VARIABLES + 1363
OPTFLAG2 = VARIABLES + 1364
OPTFLAG3 = VARIABLES + 1365
OPTFLAG4 = VARIABLES + 1366
UNKNOWN3 = VARIABLES + 1367
DIRFLAG = VARIABLES + 1368
CURDRIVE = VARIABLES + 1369
PRSFLAGS = VARIABLES + 1370
LOGDRV = VARIABLES + 1371
LOGDRV2 = VARIABLES + 1372
COLMAX2 = VARIABLES + 1373
ROWMAX = VARIABLES + 1374
COLMAX = VARIABLES + 1375
COLCNT = VARIABLES + 1376
BUFINSF = VARIABLES + 1377
DATEFORM = VARIABLES + 1378
TIMEFORM = VARIABLES + 1379
TYPHNDL = VARIABLES + 1380
NULHNDL = VARIABLES + 1381
VFYSTATE = VARIABLES + 1382
COPYID = VARIABLES + 1383
DESTFLAGS = VARIABLES + 1384
FILEBUF = VARIABLES + 1385
POSITION = VARIABLES + 1396
INSFLAG = VARIABLES + 1398
APPENDF = VARIABLES + 1399
INSPOS = VARIABLES + 1400
ALISTATE = VARIABLES + 1401
SEPSTATE = VARIABLES + 1402
MININSPOS = VARIABLES + 1403
TABSKIP = VARIABLES + 1404
ENVDATA = VARIABLES + 1405
ENVNAME = VARIABLES + 1660
XBUF1 = VARIABLES + 1915
XBUF2 = VARIABLES + 2170
XBUF3 = VARIABLES + 2425
DIRKMODE = VARIABLES + 2680
/* K (DIRK off); 1 = all in K from DIRKTHR up; */
/* FF = all in bytes. */
DIRKTHR = VARIABLES + 2681
DIRKSFX = VARIABLES + 2685
DIRKTMP = VARIABLES + 2688
/* ATTRIB: 0 when listing; /R: the level, the files found, the */
/* subdirectory being looked for, the index of each level, the directory */
/* and the last item of the filespec. */
ATRLIST = VARIABLES + 2692
ATRLVL = VARIABLES + 2693
ATRFND = VARIABLES + 2694
ATRDIR = VARIABLES + 2696
ATRIDX = VARIABLES + 2698
ATRPATH = VARIABLES + 2762
ATRPAT = VARIABLES + 2826
ATRCB = VARIABLES + 2839

/* The FIBs, last: they are not used while COMMAND's segment is in page 2, */
/* so they may be above 8000h. ENVDATA and ENVNAME, which the alias routines */
/* fill with that segment in page 2, must end below 8000h: these 192 bytes */
/* moved from before them leave room for the code to grow. */
FIB1 = VARIABLES + 2841
FIB2 = VARIABLES + 2905
FIB3 = VARIABLES + 2969

/* The buffer of COPY, TYPE, HELP and FORMAT, up to the top of the TPA: after */
/* all the variables, as the search goes on in FIB1 for the next file */
WORKBUF = VARIABLES + 3033

/* Total: 3033 bytes (keep MAX_COM_SIZE in the Makefile in sync) */
__endasm;
