/* The console output of the tools (tools/clib/printf.c):
 * %d %i %u %x %c %s %%, and %l %lu %lx for long. */
#ifndef LIBC_STDIO_H
#define LIBC_STDIO_H
#include <stddef.h>
int printf(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);
int putchar(int c);
#endif
