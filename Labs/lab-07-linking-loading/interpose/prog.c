/* prog.c --- the program whose allocations are counted. Do not edit for Tasks 5a-5c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>                  /* the system header, or interpose/malloc.h under -I interpose */

int main(void)
{
    int *a = malloc(10 * sizeof *a);
    char *b = malloc(100);
    char *c = strdup("hello");        /* this malloc happens inside the C library */
    free(a);
    a = malloc(20 * sizeof *a);
    printf("%s\n", c);
    free(a);
    free(c);
    (void)b;                          /* b is leaked on purpose: the wrappers must report it */
    return 0;
}
