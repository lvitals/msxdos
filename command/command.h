/* What the modules of COMMAND.COM share: the entry points and the work
 * area addresses the program uses, and the control words of the mapper
 * segment that holds the command history and the aliases. The program is
 * one unit (command.c includes the modules, in the order they stay in the
 * file); the variables come after the image and are not in the file. */
#ifndef COMMAND_H
#define COMMAND_H

#include "sdk.h"

/* the version of the DOS kernel in use: 0 is a DOS 1 one */
#define DOS_VER	0xF313

/* the version of the program, as text */
#include "../include/command_version.h"

#define BDOS	0x5	/* MSX-DOS function call entry point. */
#define WRTVDP	0x47	/* Write VDP register (main BIOS, via CALSLT). */
#define LDIRVM	0x5C	/* Copy a block to VRAM (main BIOS, via CALSLT). */
#define ERR_TO_BASIC	0xF245	/* DOS error code that the msxdos kernel */
#define BOOTDRV	0xF2FD	/* Drive MSX-DOS boots from when leaving BASIC. */
#define DATEFMT	0xF30E	/* Country code (determines the date format). */
#define RG0SAV	0xF3DF	/* Shadows of VDP registers 0 and 1 (the screen */
#define RG1SAV	0xF3E0	/* mode bits M3-M5 and M1-M2 respectively). */
#define FORCLR	0xF3E9	/* Foreground colour. */
#define BAKCLR	0xF3EA	/* Background colour. */
#define BDRCLR	0xF3EB	/* Border colour. */
#define CGPNT	0xF91F	/* Slot (1 byte) and address (2 bytes) of the */
#define CGPBAS	0xF924	/* Pattern generator table address of the current */
#define RG9SAV	0xFFE8	/* Shadow of VDP register 9. */
#define RTYCNT	0xFC9A	/* BIOS workarea byte repurposed to remember the */
#define L_SLTWRK	0xFD88	/* Slot workarea table. */
#define RDADDR	0x0	/* History buffer read (cursor) position. */
#define PUTADDR	RDADDR+0x2	/* History buffer write position. */
#define ENDADDR	PUTADDR+0x2	/* End of the history data. */
#define BUFLEN	ENDADDR+0x2	/* Size of the history buffer. */
#define VAREND	BUFLEN+0x2	/* End of the variable swap area. */
#define ALIADDR	VAREND+0x2	/* Start of the alias list. */
#define ALIEND	ALIADDR+0x2	/* End of the alias list. */
#define MAGICW	ALIEND+0x2	/* "C2" once the segment has been */
#define BUFADDR	MAGICW+0x2	/* Start of the free buffer area. */

#endif
