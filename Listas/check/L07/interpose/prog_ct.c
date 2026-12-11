/* Same program as prog.c, but including "malloc.h" so the macros apply (CS:APP §7.13.1 shape). */
#include <stdio.h>
#include <string.h>
#include "malloc.h"

int main(void)
{
    int *a = malloc(10 * sizeof *a);
    char *b = malloc(100);
    char *c = strdup("hello");
    free(a);
    a = malloc(20 * sizeof *a);
    printf("%s\n", c);
    free(a); free(b); free(c);
    return 0;
}
