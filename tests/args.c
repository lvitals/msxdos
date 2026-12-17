/* A program for the tests: the words of its command line, numbered, and
 * a line of its own. It uses only the console output, so any kernel
 * runs it. */
#include <stdio.h>

int
main(char **argv, int argc)
{
	int i;

	printf("ARGS %d\r\n", argc);
	for(i = 0; i < argc; i++)
		printf("%d=%s\r\n", i + 1, argv[i]);
	return 0;
}
