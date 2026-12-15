/* L03 Q10 (OSTEP Ch. 14 homework, Q6): allocate an array, free it, print one element. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *data = malloc(100 * sizeof *data);
    if (!data) return 1;
    for (int i = 0; i < 100; i++) data[i] = i;
    free(data);
    printf("data[42] after free = %d\n", data[42]);   /* UB: use after free */
    return 0;
}
