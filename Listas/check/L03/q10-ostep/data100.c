/* L03 Q10 (OSTEP Ch. 14 homework, Q5): int data[100] from malloc, then data[100] = 0. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *data = malloc(100 * sizeof *data);
    if (!data) return 1;
    data[100] = 0;              /* UB: writes one element past the end of the block */
    puts("data[100] = 0 done");
    free(data);
    puts("free done");
    return 0;
}
