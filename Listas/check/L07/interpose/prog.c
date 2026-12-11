/* Original exercise (L07): the program whose malloc calls are counted. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    int *a = malloc(10 * sizeof *a);
    char *b = malloc(100);
    char *c = strdup("hello");        /* malloc happens inside the C library */
    free(a);
    a = malloc(20 * sizeof *a);
    printf("%s\n", c);
    free(a); free(b); free(c);
    return 0;
}
