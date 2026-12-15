/* L09 Q11 (OSTEP Ch. 14 homework, Q4): malloc without free before exit. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *p = malloc(10 * sizeof *p);
    if (!p) return 1;
    p[0] = 42;
    printf("allocated 40 bytes at %p, p[0] = %d; exiting without free\n", (void *)p, p[0]);
    return 0;
}
