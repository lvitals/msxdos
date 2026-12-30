/* EDLIN - The line editor
 *
 * This is a port to C of the EDLIN of MS-DOS 2.0 (Vers 2.14, rev. 14:
 * EDLIN.ASM, EDLPROC.ASM and EDLMES.ASM, by M.A. Ulloa, N. Panners and
 * A. Reynolds), adapted to MSX-DOS 2: the files are handled by path
 * with file handles instead of FCBs, and CTRL-C goes through the abort
 * routine (_DEFAB) instead of INT 23h.
 *
 * Syntax: EDLIN [d:][path]filename [/B]
 *
 *   /B loads the file up to its physical end, ^Z characters included
 *   (without it, the first ^Z ends the file).
 *
 * The commands are those of the original, with the same syntax,
 * defaults and messages:
 *
 *   [line]            edit the line (default: the one after the current)
 *   [n]A              append n lines (default: up to 3/4 of the memory)
 *   [l],[l],l[,n]C    copy the lines n times before the third line
 *   [l][,l]D          delete the lines
 *   E                 write the file (the original becomes .BAK) and end
 *   [l]I              insert lines before the line, until CTRL-C or a ^Z
 *   [l][,l]L          list the lines
 *   [l],[l],lM        move the lines before the third line
 *   [l][,l]P          list a page and make its last line the current one
 *   Q                 quit without writing
 *   [l][,l][?]R[old][^Znew]  replace (? asks each time)
 *   [l][,l][?]S[text] search (? asks each time)
 *   [l]Tfilename      merge (transfer) a file before the line
 *   [n]W              write n lines (default: all but 1/4 of the memory)
 *
 *   A line is a number, . (the current line), # (the end of the text),
 *   +n or -n (relative to the current line).  Commands can be chained
 *   on a line with ;.  ^V before a capital letter (or @[\]^_) enters
 *   the control character.
 *
 * As the original, the text is edited in a buffer that takes all the
 * memory the program does not use; the file is written to a .$$$ file
 * as the buffer is emptied, and E renames the original to .BAK and the
 * .$$$ file to the name of the original.  A read only file can only be
 * listed, searched, written (to the .$$$ file) and quit.
 *
 * Differences from the original program:
 *
 * - The editing of a line with ^V characters kept their count: the line
 *   that went into the text had garbage in the place of each of them.
 * - R made the line before the last line changed the current one; it
 *   is the last line changed now.
 * - C and M with a count (the fourth parameter) took the text from the
 *   wrong place when the destination was before the lines; M left the
 *   end of the text without its ^Z and made the wrong line the current
 *   one; and the missing destination gave "Entry error" instead of
 *   "Must specify destination line number".  These follow the fixes of
 *   the EDLIN of MS-DOS 4.0, which also refuses the lines out of the
 *   text.
 * - L and P list a screen of lines, with the width and the lines of the
 *   screen (LINLEN, CRTCNT): in 40 columns as in 80, the long lines
 *   taking more than one screen line (the original listed 23 lines, and
 *   L started 11 lines before the current one: half the screen now).
 * - An empty file is loaded as an empty text (the original read the
 *   byte before the buffer to see whether the text ended with a LF).
 *
 * It runs on MSX-DOS 2 and later; on a DOS 1 kernel it prints "Incorrect
 * DOS version", as the original did on DOS 1.
 *
 * Exit codes: 0 = success, 1 = an error the program has reported.
 */

#include <string.h>
#include <ctype.h>
#include "types.h"
#include "dos_functions.h"
#include "dos_errors.h"


/*   C O N S T A N T S   */

#define QUOTE		0x16	/* ^V, the quote character */
#define EOFCH		0x1A	/* ^Z */
#define STACK_SIZE	512	/* kept free under the stack pointer */
#define NAME_LEN	128	/* the longest path name (+1) */
#define LINLEN		(*(byte *)0xF3B0)	/* the width of the screen */
#define CRTCNT		(*(byte *)0xF3B1)	/* its lines */
#define NUMLEN		8	/* the line number before each line */


/*   M E S S A G E S   */

const char baddrv[] = "Invalid drive or file name\r\n";
const char ndname[] = "File name must be specified\r\n";
const char bad_vers_err[] = "Incorrect DOS version\r\n";
const char opt_err[] = "Invalid Parameter\r\n";
const char ro_err[] = "Invalid operation: R/O file\r\n";
const char bcreat[] = "File Creation Error\r\n";
const char nobak[] = "Cannot edit .BAK file--rename file\r\n";
const char nodir[] = "No room in directory for file\r\n";
const char dskful[] = "Disk full-- write not completed\r\n";
const char memful[] = "\r\nInsufficient memory\r\n";
const char filenm[] = "File not found\r\n";
const char badcom[] = "Entry error\r\n";
const char newfil[] = "New file\r\n";
const char nosuch[] = "Not found\r\n";
const char ask[] = "O.K.? ";
const char toolng[] = "Line too long\r\n";
const char eof[] = "End of input file\r\n";
const char qmes[] = "Abort edit (Y/N)? ";
const char dest[] = "Must specify destination line number\r\n";
const char mrgerr[] = "Not enough room to merge the entire file\r\n";

/* the commands, and those allowed on a read only file */
const char comtab[] = "QTCMWASRDLPIE;\r";
const char rocoms[] = "QWASLP";


/*   V A R I A B L E S   */

extern byte __end[];		/* the first byte after the program (linker) */

uint dos_hl, dos_de, dos_bc;	/* what the last DOS call returned */
uint abort_sp;			/* the stack pointer of the command loop */
uint abort_ix;			/* and the frame pointer of main() */

char fname[NAME_LEN];		/* the file being edited */
char tmpname[NAME_LEN];		/* the same with .$$$ */
char bakname[NAME_LEN];		/* the same with .BAK */
char *item;			/* the last item of fname (the name) */
char *bakitem;			/* the last item of bakname */

byte inh = 0xFF;		/* the handle of the file, FFh if none */
byte outh = 0xFF;		/* the handle of the .$$$ file */
byte exit_code;

/* PARAM1 to PARAM4: the line numbers of the command (0 if not given)
   and the count of C and M */
uint param[4];
#define param1 param[0]
#define param2 param[1]
#define param3 param[2]
#define param4 param[3]

byte *start;			/* the text buffer */
byte *last;			/* its last byte */
byte *endtxt;			/* the ^Z after the text (the last byte of
				   the hole while inserting) */
byte *pointer;			/* the start of the current line */
uint current;			/* the current line */
uint one4th;			/* 1/4 of the buffer */
byte *three4th;			/* 3/4 of the buffer */
uint fl_line;			/* the line findlin()/scanln() reached */
uint amnt_req;			/* the bytes asked for in the last read */

byte combuf[131];		/* the command line, as _BUFIN takes it */
byte editbuf[259];		/* the line being edited or inserted */
char *comline;			/* the next command in combuf */
char *lp;			/* the parser on the command line */
byte ch;			/* the last character it read */

byte txt1[129];			/* the text to find (its length first) */
byte txt2[129];			/* the text to replace it with */
uint oldlen, newlen;		/* the lengths of txt1 and txt2 */
byte *lstfnd;			/* where the search goes on */
byte *numpos;			/* the start of the line of the match */
uint lstnum;			/* the line of lstfnd */
uint srchcnt;			/* the bytes left to search */

bool qflg;			/* ? given: ask for each match */
bool fourth;			/* parsing the fourth parameter */
bool loadmod;			/* /B */
bool roflag;			/* the file is read only */
bool haveof;			/* the whole file is in */
bool ending;			/* E: no "Insufficient memory" */
bool srchflg;			/* searching (not replacing) */
bool olddat;			/* no new text: keep the old one */
bool delflg;			/* the .BAK file has been deleted */
bool inserting;			/* I or T: CTRL-C closes the hole */
byte merge_h = 0xFF;		/* the handle of the T file */


/*   T H E   D O S   */

byte dos(byte fn, byte a, byte b, uint de, uint hl);
uint get_sp(void);
void run_editor(void);
void leave_editor(void);
void to_command(void);
void abort_handler(void);

/* dos: a DOS function with A, B, DE and HL; A comes back, and the
   other registers in dos_bc, dos_de and dos_hl */
__asm
	.text
dos:
	push	ix
	ld	ix,0
	add	ix,sp
	ld	c,(ix+4)
	ld	a,(ix+6)
	ld	b,(ix+8)
	ld	e,(ix+10)
	ld	d,(ix+11)
	ld	l,(ix+12)
	ld	h,(ix+13)
	push	iy
	call	D2CALL
	pop	iy
	ld	(dos_hl),hl
	ld	(dos_de),de
	ld	(dos_bc),bc
	ld	l,a
	ld	h,0
	pop	ix
	ret

get_sp:
	ld	hl,2	; the stack pointer of the caller
	add	hl,sp
	ret
__endasm;

/* The command loop runs on the stack of run_editor(): to_command()
   (after an error) and CTRL-C go back to it there, and leave_editor()
   returns from run_editor(), with the IX of main() back.  The abort routine (_DEFAB) is entered on
   any abort and on the end of the program: it lets the program end
   unless it is CTRL-C or CTRL-STOP, which goes back to the loop (the
   routine may jump instead of returning). */
__asm
	.text
run_editor:
	ld	(abort_sp),sp
	ld	(abort_ix),ix
	ld	hl,2	; editor(2): the setup first
	jr	restart
to_command:
	ld	hl,0	; editor(0): the prompt
restart:
	ld	sp,(abort_sp)
	push	hl
	call	editor
leave_editor:
	ld	sp,(abort_sp)
	ld	ix,(abort_ix)
	ret

abort_handler:
	cp	0x9E	; _CTRLC
	jr	z,ab_break
	cp	0x9F	; _STOP
	ret	nz
ab_break:
	ld	sp,(abort_sp)
	jp	aborted
__endasm;

static void
putch(byte c)
{
	dos(_CONOUT, 0, 0, c, 0);
}

void
prints(const char *s)
{
	while(*s)
		putch(*s++);
}

static void
crlf(void)
{
	putch('\r');
	putch('\n');
}

/* conin: a key, echoed */
byte
conin(void)
{
	return dos(_CONIN, 0, 0, 0, 0);
}

/* bufin: a line into buf (its size at buf[0]), always ended by a CR */
void
bufin(byte *buf)
{
	dos(_BUFIN, 0, 0, (uint)buf, 0);
	buf[2 + buf[1]] = '\r';
}

void
close_h(byte *h)
{
	if(*h != 0xFF)
		dos(_CLOSE, 0, *h, 0, 0);
	*h = 0xFF;
}

/* quit: the end of the program, from anywhere in the editor */
void
quit(byte code)
{
	close_h(&merge_h);
	close_h(&inh);
	close_h(&outh);
	exit_code = code;
	leave_editor();
}

void
comerr1(const char *msg)
{
	prints(msg);
	to_command();
}

void
comerr(void)
{
	comerr1(badcom);
}

void
memerr(void)
{
	comerr1(memful);
}

/* move: n bytes from s to d, which may overlap */
void
move(byte *d, byte *s, uint n)
{
	if(d < s)
		while(n--)
			*d++ = *s++;
	else {
		d += n;
		s += n;
		while(n--)
			*--d = *--s;
	}
}


/*   L I N E S   */

/* scanln: count the lines (in fl_line) of the cnt bytes at p until the
   line n starts, and return where the counting stopped */
byte *
scanln(byte *p, uint cnt, uint n)
{
	while(cnt != 0) {
		do
			cnt--;
		while(*p++ != '\n' && cnt != 0);
		if(++fl_line == n)
			break;
	}
	return p;
}

/* findlin: the start of the line n (0: the end of the text), or of the
   last one if there are fewer; fl_line is the line found */
byte *
findlin(uint n)
{
	byte *p = pointer;

	fl_line = current;
	if(n == fl_line)
		return p;
	if(n < fl_line && n != 0) {
		fl_line = 1;
		p = start;
		if(n == 1)
			return p;
	}
	return scanln(p, endtxt - p, n);
}

/* shownum: the number of the line, with a * for the current one */
void
shownum(uint n)
{
	byte d[5];
	byte i;
	bool lead = true;
	uint v = n;

	putch(' ');
	for(i = 5; i-- != 0; ) {
		d[i] = v % 10;
		v /= 10;
	}
	for(i = 0; i < 5; i++) {
		if(d[i] != 0)
			lead = false;
		putch(lead ? ' ' : '0' + d[i]);
	}
	putch(':');
	putch(n == current ? '*' : ' ');
}

/* display: n lines from p, the first being line, with their numbers;
   control characters as ^X */
void
display(uint line, byte *p, uint n)
{
	uint cnt = endtxt - p;
	byte c;

	if(cnt == 0)
		return;
	for(;;) {
		shownum(line);
		do {
			c = *p++;
			if(c < ' ' && c != '\n' && c != '\r' && c != '\t') {
				putch('^');
				c |= 0x40;
			}
			putch(c);
		} while(--cnt != 0 && c != '\n');
		if(cnt == 0)
			return;
		line++;
		if(--n == 0)
			return;
	}
}

/* fit_lines: how many lines from p fit in a screen less a line (at
   least one), with the long ones taking more than one screen line */
uint
fit_lines(byte *p)
{
	uint lines = 0, col;
	byte rows = CRTCNT - 1, width = LINLEN, used;
	byte c;

	if(width == 0)
		width = 80;
	while(p < endtxt) {
		col = NUMLEN;
		used = 1;
		while(p < endtxt && (c = *p++) != '\n') {
			if(c == '\r')
				continue;
			if(c == '\t')
				col = (col + 8) & ~7;
			else
				col += c < ' ' ? 2 : 1;
			while(col > width) {
				col -= width;
				used++;
			}
		}
		if(used > rows) {
			if(lines == 0)
				lines = 1;
			break;
		}
		rows -= used;
		lines++;
	}
	return lines != 0 ? lines : 1;
}

/* loadbuf: the line at p into editbuf (255 characters at most, with its
   CR); return its length without the CR */
uint
loadbuf(byte *p)
{
	byte *d = editbuf + 2;
	uint n = 255, len = 0xFFFF;
	byte c;

	do {
		c = *p++;
		*d++ = c;
		len++;
	} while(--n != 0 && c != '\r');
	editbuf[1] = (byte)len;
	if(c == '\r')
		return len;
	do
		len++;
	while(*p++ != '\r');
	d[-1] = '\r';
	return len;
}

/* replace: the old bytes at d become the n bytes at s */
void
replace(byte *d, byte *s, uint n, uint old)
{
	byte *e;

	if(n != old) {
		e = endtxt - old + n;
		if(e >= last)
			memerr();
		move(d + n, d + old, endtxt - (d + old) + 1);
		endtxt = e;
	}
	memcpy(d, s, n);
}

/* make_cntrl: a capital letter (or @[\]^_) after ^V is its control
   character */
byte
make_cntrl(byte c)
{
	return (c & 0xE0) == 0x40 ? c & 0x1F : c;
}

/* unquote: remove the ^V characters from the line at s (its length at
   s[-1]), and make what they quote control characters */
void
unquote(byte *s)
{
	byte *p = s;
	uint n = s[-1];

	while(n != 0) {
		n--;
		if(*p++ != QUOTE)
			continue;
		*p = make_cntrl(*p);
		move(p - 1, p, n + 1);	/* the CR too */
		if(n != 0)
			n--;
		s[-1]--;
	}
}


/*   T H E   F I L E   */

/* check_end: if the text at p ends (at p + *cnt) without a LF, add CR LF */
void
check_end(byte *p, uint *cnt)
{
	p += *cnt;
	if(p != start && p[-1] != '\n') {
		p[0] = '\r';
		p[1] = '\n';
		*cnt += 2;
	}
}

/* scan_eof: cut the cnt bytes read at p at the end of the file (the
   first ^Z, or the physical end with /B); true if it is there */
bool
scan_eof(byte *p, uint *cnt)
{
	uint i, n = *cnt;

	if(loadmod) {
		if(n >= amnt_req)
			return false;
		if(n != 0 && p[n - 1] == EOFCH)
			n--;
	} else {
		for(i = 0; i < n && p[i] != EOFCH; i++)
			;
		if(i == n && n != 0)
			return false;
		n = i;
	}
	*cnt = n;
	check_end(p, cnt);
	return true;
}

/* read_in: n bytes of the file at p; return how many came */
uint
read_in(byte *p, uint n)
{
	amnt_req = n;
	if(dos(_READ, 0, inh, (uint)p, n) != 0)
		return 0;
	return dos_hl;
}

void
nomore(void)
{
	prints(eof);
}

/* APPEND: read param1 lines of the file to the end of the text (0: up
   to 3/4 of the buffer) */
void
append(void)
{
	byte *p, *old;
	uint got, cnt, lines;
	long off;

	if(haveof) {
		nomore();
		return;
	}
	p = old = endtxt;
	if(param1 == 0 && p >= three4th)
		return;
	if(p == last)
		memerr();
	got = read_in(p, last - p);
	haveof = got < amnt_req;
	cnt = got;
	if(scan_eof(p, &cnt))
		haveof = true;
	fl_line = 0;
	lines = param1;
	if(lines == 0 && p + cnt > three4th) {
		cnt = p + cnt - three4th;	/* one more line after 3/4 */
		p = three4th;
		lines = 1;
	}
	p = scanln(p, cnt, lines);
	if(p != start && p[-1] != '\n') {
		/* back to the end of the last whole line */
		for(p--; p != start && p[-1] != '\n'; p--)
			;
		fl_line--;
	}
	p[0] = EOFCH;
	p[1] = 0;
	endtxt = p;
	/* the file goes back to the first byte not used */
	off = (long)(uint)p - (long)(uint)old - (long)got;
	if(off != 0)
		dos(_SEEK, 1, inh, (uint)(off >> 16), (uint)off);
	if(lines == fl_line) {
		haveof = false;
		return;
	}
	if(haveof)
		nomore();
	else if(!ending)
		memerr();
}

/* delbak: delete the .BAK file, before the first write */
void
delbak(void)
{
	delflg = true;
	dos(_DELETE, 0, 0, (uint)bakname, 0);
}

/* wrt_upto: write the text up to p to the .$$$ file, and take it out */
void
wrt_upto(byte *p)
{
	uint n;

	if(!delflg)
		delbak();
	n = p - start;
	if(n == 0)
		return;
	if(dos(_WRITE, 0, outh, (uint)start, n) != 0 || dos_hl != n) {
		prints(dskful);
		quit(1);
	}
	move(start, p, endtxt - p + 1);
	endtxt -= n;
	pointer = start;
	current = 1;
}

/* W: write param1 lines (0: all but 1/4 of the buffer) */
void
ewrite(void)
{
	byte *p;

	if(param1 != 0)
		p = findlin(param1 + 1);
	else {
		if((uint)endtxt <= one4th)
			return;
		p = endtxt - one4th;
		if(p <= start)
			return;
		fl_line = 0;
		p = scanln(p, one4th, 1);
	}
	wrt_upto(p);
}

/* E: write everything, the original becomes .BAK, the .$$$ file takes
   its name */
void
ended(void)
{
	ending = true;
	for(;;) {
		wrt_upto(findlin(0));
		if(haveof)
			break;
		param1 = 0xFFFF;
		append();
	}
	dos(_WRITE, 0, outh, (uint)endtxt, 1);	/* the ^Z */
	close_h(&outh);
	close_h(&inh);
	dos(_RENAME, 0, 0, (uint)fname, (uint)bakitem);
	dos(_RENAME, 0, 0, (uint)tmpname, (uint)item);
	quit(0);
}

/* Q: quit without writing, after asking (not for a read only file) */
void
quit_cmd(void)
{
	if(!roflag) {
		prints(qmes);
		if((conin() & 0x5F) != 'Y') {
			crlf();
			return;
		}
		crlf();
	}
	close_h(&outh);
	dos(_DELETE, 0, 0, (uint)tmpname, 0);
	quit(0);
}


/*   C O M M A N D   L I N E   */

void
skip(void)
{
	do
		ch = *lp++;
	while(ch == ' ');
}

void
skip1(void)
{
	if(ch == ' ')
		skip();
}

/* chkrange: the default line n must not be after param2 */
void
chkrange(uint n)
{
	if(param2 != 0 && n > param2)
		comerr();
}

/* getnum: the parameter i, 0 if not given */
uint
getnum(byte i)
{
	uint n;
	int r;
	bool seen = false;

	skip();
	if(i == 3)
		fourth = true;	/* the count: a plain number */
	switch(ch) {
	case '.':
	case '#':
	case '+':
	case '-':
		if(fourth)
			comerr();
	}
	switch(ch) {
	case '.':
		ch = *lp++;
		return current;
	case '#':
		ch = *lp++;
		return 0xFFFE;
	case '+':
		return getnum(i) + current;
	case '-':
		r = (int)(current - getnum(i));
		return r < 0 ? 1 : r;
	}
	n = 0;
	while(ch >= '0' && ch <= '9') {
		if(n >= 6553)
			comerr();	/* ten times this is too big */
		seen = true;
		n = n * 10 + (ch - '0');
		ch = *lp++;
	}
	if(seen && n == 0)
		comerr();
	return n;
}

/* gettext: the text of the command line into t (its length first),
   up to a ^Z or a CR; return the one found.  With no text, t keeps the
   old one if olddat. */
byte
gettext(byte *t, uint *n)
{
	byte *d = t + 1;
	byte c;

	*n = 0;
	for(;;) {
		c = *lp++;
		if(c == QUOTE)
			c = make_cntrl(*lp++);
		else if(c == EOFCH)
			break;
		if(c == '\r')
			break;
		*d++ = c;
		++*n;
	}
	if(*n != 0)
		t[0] = *n;
	else if(olddat)
		*n = t[0];
	else
		t[0] = 0;
	return c;
}


/*   S E A R C H   A N D   R E P L A C E   */

/* fndnext: the next match of txt1 */
bool
fndnext(void)
{
	byte c0 = txt1[1];
	uint cnt = srchcnt, line;
	byte *p = lstfnd, *q, *b;

	for(;;) {
		while(cnt != 0) {
			cnt--;
			if(*p++ == c0)
				break;
			if(cnt == 0)
				return false;
		}
		if(p[-1] != c0)
			return false;
		if(memcmp(p, txt1 + 2, oldlen - 1) == 0)
			break;
	}
	srchcnt = cnt;
	lstfnd = p;
	/* the line of the match */
	line = lstnum;
	q = numpos;
	cnt = p - q;
	for(;;) {
		line++;
		b = q;
		while(cnt != 0) {
			cnt--;
			if(*q++ == '\n')
				goto nextline;
		}
		break;
nextline:	;
	}
	lstnum = line - 1;
	numpos = b;
	return true;
}

/* fndfirst: the texts of S and R, and the first match from param1
   (default: the line after the current one) to param2 */
bool
fndfirst(void)
{
	byte c;
	uint n, b;
	byte *p, *q;

	olddat = true;
	c = gettext(txt1, &n);
	if(n == 0)
		return false;
	if(c == EOFCH)
		olddat = false;	/* R old^Z: the new text is empty */
	oldlen = n;
	if(c == '\r' || srchflg)
		lp--;
	comline = lp;
	c = gettext(txt2, &n);
	if(!srchflg) {
		if(c == '\r')
			lp--;
		comline = lp;
	}
	newlen = n;
	b = param1;
	if(b == 0) {
		b = current + 1;
		chkrange(b);
	}
	p = findlin(b);
	lstfnd = numpos = p;
	lstnum = fl_line;
	b = param2;
	q = findlin(b == 0 ? 0 : b + 1);
	n = q - lstfnd;
	if(n == 0 || n < oldlen)
		return false;
	srchcnt = n;
	return fndnext();
}

/* query: with ?, ask whether this one; CR or Y is yes */
bool
query(void)
{
	byte c;

	if(!qflg)
		return true;
	prints(ask);
	c = conin();
	crlf();
	return c == '\r' || c == 'Y' || c == 'y';
}

/* putcurs: the line n becomes the current one */
void
putcurs(uint n)
{
	pointer = findlin(n);
	current = fl_line;
}

/* outcnt: n characters of the line, counted down in *left */
byte *
outcnt(byte *p, uint n, uint *left)
{
	while(n--) {
		putch(*p++);
		--*left;
	}
	return p;
}

/* S */
void
search(void)
{
	byte *p;
	uint cnt;

	srchflg = true;
	if(fndfirst()) {
		do {
			display(lstnum, numpos, 1);
			p = lstfnd;
			cnt = srchcnt;
			while(cnt != 0) {
				cnt--;
				if(*p++ == '\n')
					break;
			}
			if(p[-1] != '\n')
				break;
			lstfnd = numpos = p;
			srchcnt = cnt;
			lstnum++;
			if(query()) {
				putcurs(lstnum - 1);
				return;
			}
		} while(fndnext());
	}
	prints(nosuch);
}

/* R */
void
replac(void)
{
	byte *p, *d;
	uint left, old;

	srchflg = false;
	if(!fndfirst()) {
		prints(nosuch);
		return;
	}
	do {
		left = loadbuf(numpos) - oldlen + newlen;
		if(left > 254) {
			prints(toolng);
			return;
		}
		shownum(lstnum);
		p = outcnt(numpos, lstfnd - numpos - 1, &left);
		outcnt(txt2 + 1, newlen, &left);
		outcnt(p + oldlen, left + 2, &left);
		if(query()) {
			putcurs(lstnum);
			d = lstfnd - 1;
			lstfnd += newlen - 1;
			old = oldlen - 1;
			srchcnt = srchcnt >= old ? srchcnt - old : 0;
			replace(d, txt2 + 1, newlen, oldlen);
		}
	} while(fndnext());
}


/*   T H E   O T H E R   C O M M A N D S   */

/* P */
void
page(void)
{
	uint b, e, lastlin;

	findlin(0);
	lastlin = fl_line;
	b = param1;
	if(b == 0) {
		b = current;
		if(b != 1)
			b++;
	}
	if(b > lastlin)
		return;
	e = param2;
	if(e == 0)
		e = b + fit_lines(findlin(b)) - 1;
	e++;
	if(e > lastlin)
		e = lastlin;
	if(e <= b)
		return;
	putcurs(e - 1);
	display(b, findlin(b), e - b);
}

/* L */
void
list(void)
{
	uint b = param1;
	byte *p;

	byte half = (CRTCNT - 1) / 2;

	if(b == 0)
		b = current > half ? current - half : 1;
	p = findlin(b);
	if(fl_line != b)
		return;
	display(b, p, param2 + 1 > b ? param2 + 1 - b : fit_lines(p));
}

/* D */
void
delete(void)
{
	uint b = param1;
	byte *p, *q;

	if(b == 0) {
		b = current;
		chkrange(b);
	}
	p = findlin(b);
	if(fl_line != b)
		return;
	q = findlin((param2 != 0 ? param2 : b) + 1);
	if(q <= p)
		comerr();
	current = b;
	pointer = p;
	replace(p, null, 0, q - p);
}

/* edit the line param1 (default: the one after the current) */
void
nocom(void)
{
	uint b = param1, old;
	byte *p;

	comline--;	/* the CR or the ; goes on */
	if(b == 0) {
		b = current + 1;
		chkrange(b);
	}
	p = findlin(b);
	current = fl_line;
	pointer = p;
	if(fl_line != b || p == endtxt)
		return;
	old = loadbuf(p);
	display(b, p, 1);
	shownum(b);
	editbuf[0] = 254;
	bufin(editbuf);
	putch('\n');
	if(editbuf[1] == 0)
		return;
	unquote(editbuf + 2);
	replace(pointer, editbuf + 2, editbuf[1], old);
}

/* the hole for I and T: endtxt is its last byte while it is open */
void
setpts(byte *p, uint line, byte *e)
{
	pointer = p;
	current = line;
	endtxt = e;
}

/* movefile: open the hole at p (the line), moving the rest of the text
   to the end of the buffer */
void
movefile(byte *p, uint line)
{
	uint n = endtxt - p + 1;

	move(last - n + 1, p, n);
	setpts(p, line, last - n);
}

/* end_ins: close the hole */
void
end_ins(void)
{
	uint n = last - endtxt;

	move(pointer, endtxt + 1, n);
	endtxt = pointer + n - 1;
	inserting = false;
}

/* I */
void
insert(void)
{
	uint b = param1, n;
	byte *s = editbuf + 2;

	if(b == 0) {
		b = current;
		chkrange(b);
	}
	movefile(findlin(b), fl_line);
	inserting = true;
	for(;;) {
		shownum(current);
		editbuf[0] = 254;
		bufin(editbuf);
		putch('\n');
		if(*s == EOFCH)
			break;
		unquote(s);
		n = editbuf[1] + 1;	/* with the CR */
		if((uint)(endtxt - pointer) <= n) {
			end_ins();
			memerr();
		}
		memcpy(pointer, s, n);
		pointer[n] = '\n';
		setpts(pointer + n + 1, current + 1, endtxt);
	}
	end_ins();
}

/* T */
void
merge(void)
{
	char name[NAME_LEN];
	char *d = name;
	byte *p;
	uint b, n, got;

	skip();
	while(ch != '\r' && ch != ' ' && ch != ';' && ch != ',' &&
	    d != name + NAME_LEN - 1) {
		*d++ = ch;
		ch = *lp++;
	}
	*d = 0;
	comline = --lp;
	if(dos(_OPEN, 1, 0, (uint)name, 0) != 0)
		comerr1(filenm);
	merge_h = dos_bc >> 8;
	b = param1;
	if(b == 0) {
		b = current;
		chkrange(b);
	}
	movefile(findlin(b), fl_line);
	inserting = true;
	n = endtxt - pointer;
	got = 0;
	if(dos(_READ, 0, merge_h, (uint)pointer, n) == 0)
		got = dos_hl;
	if(got < n) {
		p = pointer + got;
		if(got != 0 && p[-1] == EOFCH)
			p--;
	} else {
		prints(mrgerr);
		p = pointer;
	}
	/* close the hole after the file */
	n = last - endtxt - 1;
	move(p, endtxt + 1, n);
	endtxt = p + n;
	*endtxt = EOFCH;
	inserting = false;
	close_h(&merge_h);
}

/* C and M */
void
blkmove(bool moving)
{
	byte *p1, *p2, *p3, *q;
	uint len, size, n;
	ulong total;

	if(param3 == 0)
		comerr1(dest);
	if(param1 == 0) {
		param1 = current;
		chkrange(param1);
	}
	p1 = findlin(param1);
	if(fl_line != param1)
		comerr();
	if(param2 == 0)
		param2 = current;
	if(param1 > param2 || (param3 > param1 && param3 <= param2))
		comerr();
	findlin(param2);
	if(fl_line != param2)
		comerr();
	p2 = findlin(param2 + 1);
	len = size = p2 - p1;
	if(param4 != 0) {
		total = (ulong)param4 * len;
		if(total > 0xFFFF)
			memerr();
		size = (uint)total;
	}
	if((uint)(last - endtxt) < size)
		memerr();
	p3 = findlin(param3);
	move(p3 + size, p3, endtxt - p3 + 1);
	endtxt += size;
	if(p3 <= p1) {
		p1 += size;
		p2 += size;
	}
	q = p3;
	n = param4 != 0 ? param4 : 1;
	while(n--) {
		memcpy(q, p1, len);
		q += len;
	}
	if(moving) {
		move(p1, p2, endtxt - p2 + 1);
		endtxt -= len;
		if(param3 > param1)
			param3 = param3 + param1 - param2 - 1;
	}
	/* the text has moved under the current line */
	current = 1;
	pointer = start;
	pointer = findlin(param3);
	current = param3;
}


/*   T H E   E D I T O R   */

/* parse: the next command of the line, at comline, and run it */
void
parse(void)
{
	byte i, cmd;
	const char *c;

	param2 = param3 = param4 = 0;
	fourth = false;
	qflg = false;
	lp = comline;
	for(i = 0; i < 4; i++) {
		param[i] = getnum(i);
		skip1();
		if(ch != ',')
			lp--;
	}
	skip();
	if(ch == '?') {
		qflg = true;
		skip();
	}
	cmd = ch;
	if(cmd > 0x5F)
		cmd &= 0x5F;
	for(c = comtab; *c != cmd; c++)
		if(*c == 0)
			comerr();
	if(param2 != 0 && param2 < param1)
		comerr();
	comline = lp;
	if(roflag) {
		for(c = rocoms; *c != cmd; c++)
			if(*c == 0)
				comerr1(ro_err);
	}
	switch(cmd) {
	case '\r':
	case ';':
		nocom();
		break;
	case 'E':
		ended();
		break;
	case 'I':
		insert();
		break;
	case 'P':
		page();
		break;
	case 'L':
		list();
		break;
	case 'D':
		delete();
		break;
	case 'R':
		replac();
		break;
	case 'S':
		search();
		break;
	case 'A':
		append();
		break;
	case 'W':
		ewrite();
		break;
	case 'M':
		blkmove(true);
		break;
	case 'C':
		blkmove(false);
		break;
	case 'T':
		merge();
		break;
	case 'Q':
		quit_cmd();
		break;
	}
}

/* setup: load the file, as much of it as 3/4 of the buffer */
void
setup(void)
{
	uint avail, cnt;

	dos(_DEFAB, 0, 0, (uint)abort_handler, 0);
	endtxt = start;
	if(!haveof) {
		avail = last - start;
		one4th = avail >> 2;
		cnt = one4th + (avail >> 1);
		three4th = start + cnt;
		cnt = read_in(start, cnt);
		scan_eof(start, &cnt);
		endtxt = start + cnt;
	}
	*endtxt = EOFCH;
	pointer = start;
	current = 1;
	param1 = 1;
	if(!haveof)
		append();
}

/* editor: the command loop; how is 0 for the prompt, 1 to go on with
   the commands of the line, 2 to load the file first */
void
editor(byte how)
{
	char *s;

	if(how == 2) {
		setup();
		how = 0;
	}
	for(;;) {
		if(how == 0) {
			inserting = false;
			putch('*');
			combuf[0] = 128;
			bufin(combuf);
			comline = (char *)combuf + 2;
			putch('\n');
		} else {
			/* on to the next command of the line */
			lp = comline;
			skip();
			if(ch == '\r') {
				how = 0;
				continue;
			}
			if(ch != EOFCH && ch != ';')
				lp--;
			comline = lp;
		}
		how = 1;
		parse();
	}
}

/* aborted: CTRL-C; in I or T the hole is closed and the commands of the
   line go on */
void
aborted(void)
{
	crlf();
	if(inserting) {
		close_h(&merge_h);
		end_ins();
		editor(1);
	}
	editor(0);
}


/*   T H E   S T A R T   */

int
startup_error(const char *msg)
{
	prints(msg);
	return 1;
}

extern uint dosentry, d2hook;	/* lib/dos2on1.c and lib/dos2file.c */
void D2CALL(void);
uint d2file(uint fn);

int
main(char **argv, int argc)
{
	char *a, *d, *s, *e;
	byte i, flags;

	dosentry = (uint)D2CALL;	/* it runs on a DOS 1 kernel too */
	d2hook = (uint)d2file;
	dos(_DOSVER, 0, 0, 0, 0);
	if((dos_bc >> 8) < 2)
		return startup_error(bad_vers_err);

	for(i = 0; i < argc; i++) {
		a = argv[i];
		if(*a != '/' && fname[0] == 0) {
			d = fname;
			while(*a != 0 && *a != '/' && d != fname + NAME_LEN - 1)
				*d++ = *a++;
			*d = 0;
		}
		while(*a == '/') {
			if(toupper(a[1]) != 'B')
				return startup_error(opt_err);
			loadmod = true;
			for(a += 2; *a != 0 && *a != '/'; a++)
				;
		}
	}
	if(fname[0] == 0)
		return startup_error(ndname);

	/* the name: the last item of the path */
	if(dos(_PARSE, 0, 0, (uint)fname, 0) != 0 || *(char *)dos_de != 0)
		return startup_error(baddrv);
	flags = dos_bc >> 8;
	if((flags & 0x08) == 0 || (flags & 0x40) != 0)
		return startup_error(ndname);
	if((flags & 0x20) != 0)
		return startup_error(baddrv);
	item = (char *)dos_hl;
	for(e = item; *e != 0 && *e != '.'; e++)
		;
	if(*e == '.' && toupper(e[1]) == 'B' && toupper(e[2]) == 'A' &&
	    toupper(e[3]) == 'K' && e[4] == 0)
		return startup_error(nobak);
	i = e - fname;
	memcpy(tmpname, fname, i);
	strcpy(tmpname + i, ".$$$");
	memcpy(bakname, fname, i);
	strcpy(bakname + i, ".BAK");
	bakitem = bakname + (item - fname);

	if(dos(_ATTR, 0, 0, (uint)fname, 0) == 0 && (dos_hl & 1) != 0)
		roflag = true;

	if(dos(_OPEN, 1, 0, (uint)fname, 0) == 0)
		inh = dos_bc >> 8;
	else {
		/* see that the file can be created: not a directory... */
		haveof = true;
		if(dos(_CREATE, 0, 0, (uint)fname, 0) != 0)
			return startup_error(bcreat);
		dos(_CLOSE, 0, dos_bc >> 8, 0, 0);
		dos(_DELETE, 0, 0, (uint)fname, 0);
		prints(newfil);
	}
	/* the .$$$ file now, to be sure there is room for it */
	while(dos(_CREATE, 0, 0, (uint)tmpname, 0) != 0) {
		if(delflg) {
			close_h(&inh);
			return startup_error(nodir);
		}
		delbak();
	}
	outh = dos_bc >> 8;

	start = __end;
	last = (byte *)(get_sp() - STACK_SIZE);
	run_editor();
	return exit_code;
}
