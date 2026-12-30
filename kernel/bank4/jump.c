#include "kernel.h"

__asm
	.text
/* Jump table to routines called from outside this bank. */
/* Must be the first module of the bank after the header and the routines */
/* of the compiler, at KJUMP, and match the definition in data.h. */

/* See KBDOS in kinit.c, and ?CALL4 in doshead.c. */

	jp	Q_F_GENV
	jp	Q_F_SENV
	jp	Q_F_FENV

	jp	Q_F_FOPEN
	jp	Q_F_FCLOSE
	jp	Q_F_SFIRST
	jp	Q_F_SNEXT
	jp	Q_F_RDSEQ
	jp	Q_F_WRSEQ
	jp	Q_F_FMAKE
	jp	Q_F_FDEL
	jp	Q_F_FREN
	jp	Q_F_RDRND
	jp	Q_F_WRRND
	jp	Q_F_WRZER
	jp	Q_F_FSIZE
	jp	Q_F_SETRND
	jp	Q_F_RDBLK
	jp	Q_F_WRBLK

	jp	Q_F_GPART
	jp	Q_AUTODRV
	jp	Q_MKDPB

	jp	Q_F_GDRVR
	jp	Q_F_GDLI
	jp	Q_F_CDRVR
	jp	Q_F_MAPDRV
	jp	Q_F_Z80MODE

	jp	Q_REMAPALL

	jp	Q_DOSV1

	jp	Q_CMAPDRV
	jp	Q_CLOCKDRV
	jp	Q_CUSR
	jp	Q_CCURDRV
	jp	Q_CMSXDOS
	jp	Q_CCHDRV
	jp	Q_CDRVINFO
	jp	Q_CDRIVERS

	jp	Q_F_GDATE
	jp	Q_F_SDATE
	jp	Q_F_GTIME
	jp	Q_F_STIME

	jp	Q_CLK_INIT
	jp	Q_GT_DATE_TIME

	jp	Q_ALLSEG
	jp	Q_FRESEG
	jp	Q_FREUSEG

	jp	Q_F_LOCK
	jp	Q_F_FOUT
	jp	Q_F_RALLOC
	jp	Q_F_DSPACE

	jp	Q_GET_BOOT_DRIVES_COUNT
	jp	Q_AUTO_ASPART
	jp	Q_F_GETCLUS

	jp	Q_F_RAMD
	jp	Q_ZAP_RAMD

	jp	Q_F_DRVRO
	jp	Q_COEM_RAM
	jp	Q_CBAS_DRV
	jp	Q_CBAS_ALL
	jp	Q_CTIMI_RAM

	jp	Q_FREE32
__endasm;
