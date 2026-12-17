/* The few functions of the C library the tools use. */
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

extern char __end[];		/* the first byte after the program (linker) */
static char *heap;

size_t
strlen(const char *s)
{
	const char *p = s;

	while(*p)
		p++;
	return (size_t)(p - s);
}

char *
strcpy(char *d, const char *s)
{
	char *r = d;

	while((*d++ = *s++) != 0)
		;
	return r;
}

char *
strcat(char *d, const char *s)
{
	strcpy(d + strlen(d), s);
	return d;
}

char *
strncat(char *d, const char *s, size_t n)
{
	char *p = d + strlen(d);

	while(n-- && *s)
		*p++ = *s++;
	*p = 0;
	return d;
}

int
strcmp(const char *a, const char *b)
{
	while(*a && *a == *b)
		a++, b++;
	return (unsigned char)*a - (unsigned char)*b;
}

void *
memcpy(void *d, const void *s, size_t n)
{
	char *p = d;
	const char *q = s;

	while(n--)
		*p++ = *q++;
	return d;
}

void *
memset(void *d, int c, size_t n)
{
	char *p = d;

	while(n--)
		*p++ = (char)c;
	return d;
}

int
memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *p = a, *q = b;

	for(; n--; p++, q++)
		if(*p != *q)
			return *p - *q;
	return 0;
}

long
atol(const char *s)
{
	long v = 0;
	char neg = 0;

	while(*s == ' ')
		s++;
	if(*s == '-')
		neg = 1, s++;
	while(*s >= '0' && *s <= '9')
		v = v * 10 + (*s++ - '0');
	return neg ? -v : v;
}

int
atoi(const char *s)
{
	return (int)atol(s);
}

int toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int isdigit(int c) { return c >= '0' && c <= '9'; }

void *
malloc(size_t n)
{
	char *p;

	if(heap == NULL)
		heap = __end;
	p = heap;
	heap += n;
	return p;
}
