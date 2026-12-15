/* L09 Q11 (OSTEP Ch. 14 homework, Q7): pass a pointer into the middle of a block to free. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *data = malloc(100 * sizeof *data);
    if (!data) return 1;
    puts("calling free(data + 50)");
    fflush(stdout);
    free(data + 50);            /* UB: not a pointer returned by malloc */
    puts("free(data + 50) returned");
    return 0;
}
