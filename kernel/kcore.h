/* The calls into the core of the kernel (bank 2) from the banks that run in
 * page 1 (1, 4 and 6): they use only these names, so that the way the core
 * is reached depends on the memory model and not on each call site
 * (docs/en/internals/kernel.md, "The memory-model layer").  With the model of today the core is in
 * page 0 during any call and every name is the routine itself.
 *
 * `dostool xref` checks, at every build of the kernel, that no other
 * reference from those banks to a global of bank 2 is left. */
#ifndef KCORE_H
#define KCORE_H


/* bank2/buf.c */
#define K_BF_FAT32           Q_BF_FAT32
#define K_BF_SECTOR          Q_BF_SECTOR
#define K_DIRT_CACHE         Q_DIRT_CACHE
#define K_FL_LOG             Q_FL_LOG
#define K_FL_PHYS            Q_FL_PHYS
#define K_FL_UD              Q_FL_UD
#define K_INV_PHYS           Q_INV_PHYS
#define K_INV_UD             Q_INV_UD

/* bank2/char.c */
#define K_CHAR_INIT          Q_CHAR_INIT
#define K_CN_IN              Q_CN_IN
#define K_CN_OUT             Q_CN_OUT
#define K_CON_IN_REDIR       Q_CON_IN_REDIR
#define K_CON_OUT            Q_CON_OUT
#define K_CON_OUT_1          Q_CON_OUT_1
#define K_ECHO_TEST          Q_ECHO_TEST

/* bank2/del.c */
#define K_DEL_FIB            Q_DEL_FIB
#define K_REN_FIB            Q_REN_FIB

/* bank2/dev.c */
#define K_DEV_AUX            Q_DEV_AUX	/* a pointer in the device table (kinit1.c) */
#define K_DEV_CON            Q_DEV_CON	/* a pointer in the device table (kinit1.c) */
#define K_DEV_LST            Q_DEV_LST	/* a pointer in the device table (kinit1.c) */
#define K_DEV_NUL            Q_DEV_NUL	/* a pointer in the device table (kinit1.c) */

/* bank2/err.c */
#define K_GE_BANK_VAR        GE_BANK_VAR	/* written into: an operand in the code of the core */

/* bank2/fat.c */
#define K_CLU_TO_SEC         Q_CLU_TO_SEC
#define K_FAT_INIT           Q_FAT_INIT
#define K_FAT_LOOKUP         Q_FAT_LOOKUP
#define K_FNDFAT             Q_FNDFAT
#define K_IS_F32             Q_IS_F32
#define K_RDFATENTRY         Q_RDFATENTRY
#define K_ZERO_CLUSTER       Q_ZERO_CLUSTER

/* bank2/files.c */
#define K_RDWR_FAB           Q_RDWR_FAB
#define K_RD_FAB             Q_RD_FAB
#define K_WR_FAB             Q_WR_FAB

/* bank2/find.c */
#define K_CHKMNT             Q_CHKMNT
#define K_FILL_FIB           Q_FILL_FIB
#define K_FND_FIRST          Q_FND_FIRST
#define K_FND_NEXT           Q_FND_NEXT
#define K_F_FFIRST           Q_F_FFIRST
#define K_PUT_DVARS          Q_PUT_DVARS
#define K_O_FIB              Q_O_FIB

/* bank2/handles.c */
#define K_CLOSE_FAB          Q_CLOSE_FAB
#define K_ENSURE_FAB         Q_ENSURE_FAB
#define K_FR_LINK            Q_FR_LINK
#define K_F_JOIN             Q_F_JOIN
#define K_OPEN_FAB           Q_OPEN_FAB

/* bank2/kbios.c */
#define K_CHR_OUT            Q_CHR_OUT

/* bank2/kinit.c */
#define K_ALL_P2             Q_ALL_P2
#define K_FR_P2              Q_FR_P2

/* bank2/misc.c */
#define K_ALLF16             Q_ALLF16
#define K_F_ASSIGN           Q_F_ASSIGN
#define K_F_BUFFER           Q_F_BUFFER

/* bank2/path.c */
#define K_CHK_16_CHAR        Q_CHK_16_CHAR
#define K_CHK_CHAR           Q_CHK_CHAR
#define K_PAR_PATH           Q_PAR_PATH
#define K_SQ_NAME            Q_SQ_NAME

/* bank2/rw.c */
#define K_SEG_LDIR           Q_SEG_LDIR

/* bank2/seg.c */
#define K_ALL_SEG            Q_ALL_SEG
#define K_FRE_SEG            Q_FRE_SEG

/* bank2/val.c */
#define K_BUILD_UPB          Q_BUILD_UPB
#define K_BUILR_UPB          Q_BUILR_UPB
#define K_CALL_UNIT          Q_CALL_UNIT
#define K_CP_FLSTR           Q_CP_FLSTR
#define K_FIND_UPB           Q_FIND_UPB
#define K_GET_VOLID          Q_GET_VOLID
#define K_LG_TO_PHYS         Q_LG_TO_PHYS
#define K_NEW_UPB            Q_NEW_UPB
#define K_READ_UNIT          Q_READ_UNIT
#define K_VAL_FIB            Q_VAL_FIB
#define K_ZAP_ALL            Q_ZAP_ALL
#define K_ZAP_CD             Q_ZAP_CD

#endif
