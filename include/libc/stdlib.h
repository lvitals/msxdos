#ifndef LIBC_STDLIB_H
#define LIBC_STDLIB_H
#include <stddef.h>
int atoi(const char *s);
long atol(const char *s);
/* memory from the end of the program up; never given back */
void *malloc(size_t n);
#endif
