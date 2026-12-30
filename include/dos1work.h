/* The work area of COMMAND.COM in the DOS 1 mode (command/c): below the
 * kernel, out of the reach of the programs, it keeps across their runs
 * the batch file being run, the environment and the current drive and
 * directory, which the DOS 1 kernel does not know.  A program finds it
 * through the DOS entry the shell sets: (0006h) points to that entry
 * (WORK_ENTRY_HEAD, its first bytes), and the work area starts
 * WORK_ENTRY_SIZE bytes after it.  XDIR reads the current directory from
 * here. */
#ifndef DOS1WORK_H
#define DOS1WORK_H

enum {
	SecSize = 512,
	LineMax = 127,
	MaxClusters = 104	/* of a program to run, of a sector at least:
				 * they are listed in the line buffers of BASIC
				 * (LoadList) */
};

/* the batch file being run: it lives across the runs of programs, which
 * load COMMAND.COM again */
struct batch {
	unsigned int magic;		/* BatchMagic while a batch runs */
	unsigned int dir;		/* the directory of the file */
	unsigned char drive;		/* and its drive, 0 = A: */
	unsigned char name[11];
	unsigned int pos;		/* the offset of the next line */
	unsigned char args[LineMax + 1];	/* %1 to %9: its words, each ended by 0 */
	unsigned char nargs;
};
#define BatchMagic	0xB47A

struct work {
	struct batch batch;
	unsigned int cwd;		/* the current directory, by cluster */
	unsigned char path[64];		/* and its name, \ ... */
	unsigned int cwdmagic;
	unsigned char pushd[128];	/* PUSHD: "D:\PATH" each ended by 0 */
	unsigned char iffdepth;		/* IFF blocks open */
	unsigned char iffskip;		/* the one whose lines are skipped, 0:
					 * none */
	unsigned char gosubs;		/* GOSUB: the returns kept */
	unsigned int gosub[8];		/* where the batch file goes on */
	unsigned char echo;		/* ECHO OFF: 0 */
	char env[256];			/* NAME=VALUE, each ended by 0; then 0 */
	unsigned char drive;		/* of the current directory, 0 = A: */
	unsigned char reload[160];	/* the warm start (0000h): it reads
					 * only the DOS 1 part of COMMAND.COM,
					 * with its FCB in workbuf */
	unsigned char stamp[8];		/* its size, date and time when it
					 * was last read whole */
	unsigned int oldwarm;		/* the warm start it replaces */
	unsigned int d1off;		/* where the DOS 1 part is in the file */
};
/* After it, without our DOS 1 kernel: the stack of the DOS entry, for callers
 * with theirs in page 0 or 1. */
#define BDOSSTACK	256

/* What the shell needs only while it runs, at the end of the memory of the
 * programs, right below the DOS entry: they can use it.  fs.c needs only the
 * first two; XDIR, which is also linked with it, has its own. */
struct workbuf {
	unsigned char sec[SecSize];	/* a sector of a file or a directory */
	unsigned char fat[SecSize];	/* a sector of the FAT of the disk in use */
	unsigned char line[2 + LineMax + 1];	/* the typed line (BDOS 0Ah) */
	unsigned char stack[1024];	/* the stack of the commands: the one
					 * the kernel leaves has little room */
};

/* While a program is read over all of that: the list of its clusters, the
 * loader after it and, up to LoadStack, the stack */
#define LoadList	0xF41F		/* KBUF and BUF of BASIC */
#define LoadStack	0xF660
#define CwdMagic	0xC3D1

/* the DOS entry of the programs, at (0006h), which the work area follows:
 * functions 00h and 62h go to the warm start (0000h), the rest to the
 * kernel, with every register kept.  A DOS 1 kernel calls the BIOS with
 * page 0 switched out, so a caller with the stack in page 0 or 1 (the
 * MSX-DOS 2 tools, whose kernel switches stacks itself) is given
 * bdosstack for the call.  Its first bytes, which do not change: */
#define WORK_ENTRY_HEAD	{ 0xF5, 0x79, 0xB7, 0x28, 0x23, 0xFE, 0x62, 0x28, 0x1F }
#define WORK_ENTRY_LEN	9
#define WORK_ENTRY_SIZE	48
#define WORK_ENTRY_KERNEL 29	/* the operand of its call to the kernel */

#endif
