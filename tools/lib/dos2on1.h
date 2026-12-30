/* dos2on1.c: the MSX-DOS 2 functions on a DOS 1 kernel */
#ifndef DOS2ON1_H
#define DOS2ON1_H

#include "types.h"

enum {
	SectorSize = 512,
	ENotDos = 0xF6, ENoRam = 0xDE, EDrive = 0xDB, ENoFile = 0xD7,
	ENoDir = 0xD6, EParam = 0x8B,
	NotMine = 0x100			/* what a hook says of a function */
};

/* the registers of the call, for d2hook, which leaves there those to give
 * back: A, B, C, DE, HL and IX; L is that of HL */
extern byte d2a, d2b, d2c, d2l;
extern uint d2de, d2hl;
extern byte *d2ix;
extern uint d2hook;		/* uint hook(uint fn) */

uint d2file(uint fn);		/* dos2file.c: files by handle */
void D2CALL(void);

uint d2dparm(void);		/* _DPARM of the drive d2l to d2de */
/* _RDDRV (2Fh) or _WRDRV (30h) of the drive, 0 = A: */
byte d2sectors(uint fn, byte drive, uint sec, byte n, byte *p);
void d2call(uint fn, uint de);	/* a function of the kernel */
byte *D2TOP(void);		/* the sector buffer after the memory */
void d2copy(byte *d, const byte *s, uint n);

#endif
