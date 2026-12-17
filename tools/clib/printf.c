/* printf and sprintf of the tools: %d %i %u %x %c %s %%, and %l %lu %lx
 * for long. The console is BDOS function 2; built with PUTCHAR_CHPUT (for
 * code that runs with the BIOS in page 0, as FDISK in bank 5), the BIOS
 * CHPUT. */
#include <stdio.h>
#include <stdarg.h>

/* a character to the console; every register the caller needs is kept */
__asm
	.text
	.globl	putchar
putchar:
	ld	hl,2
	add	hl,sp
#ifdef PUTCHAR_CHPUT
	ld	a,(hl)
	push	ix
	push	iy
	call	0x00A2
#else
	ld	e,(hl)
	ld	c,2
	push	ix
	push	iy
	call	5
#endif
	pop	iy
	pop	ix
	ld	hl,0
	ret
__endasm;

static char *out;	/* where sprintf writes; NULL is the console */
static int count;

static void
emit(char c)
{
	if(out != NULL)
		*out++ = c;
	else
		putchar(c);
	count++;
}

static void
number(unsigned long v, unsigned char base, char neg)
{
	char buf[12];
	unsigned char n = 0, d;

	do {
		d = (unsigned char)(v % base);
		buf[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
		v /= base;
	} while(v != 0);
	if(neg)
		emit('-');
	while(n)
		emit(buf[--n]);
}

static int
format(const char *fmt, va_list ap)
{
	char c;
	const char *s;

	count = 0;
	while((c = *fmt++) != 0) {
		if(c != '%') {
			emit(c);
			continue;
		}
		c = *fmt++;
		switch(c) {
		case 'd':
		case 'i': {
			int v = va_arg(ap, int);

			if(v < 0)
				number((unsigned long)(-(long)v), 10, 1);
			else
				number((unsigned long)v, 10, 0);
			break;
		}
		case 'u':
			number(va_arg(ap, unsigned int), 10, 0);
			break;
		case 'x':
			number(va_arg(ap, unsigned int), 16, 0);
			break;
		case 'c':
			emit((char)va_arg(ap, int));
			break;
		case 's':
			for(s = va_arg(ap, const char *); *s; s++)
				emit(*s);
			break;
		case 'l':
			if(*fmt == 'u') {
				fmt++;
				number(va_arg(ap, unsigned long), 10, 0);
			} else if(*fmt == 'x') {
				fmt++;
				number(va_arg(ap, unsigned long), 16, 0);
			} else {
				long v = va_arg(ap, long);

				if(*fmt == 'd' || *fmt == 'i')
					fmt++;
				if(v < 0)
					number((unsigned long)-v, 10, 1);
				else
					number((unsigned long)v, 10, 0);
			}
			break;
		case 0:
			return count;
		default:
			emit(c);
		}
	}
	return count;
}

int
printf(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	out = NULL;
	return format(fmt, ap);
}

int
sprintf(char *buf, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	out = buf;
	n = format(fmt, ap);
	*out = 0;
	out = NULL;
	return n;
}

void
print(char *s)
{
	while(*s)
		putchar(*s++);
}
