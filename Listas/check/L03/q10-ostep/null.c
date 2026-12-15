/* L03 Q10 (OSTEP Ch. 14 homework, Q1-Q3): a pointer to int set to NULL, then dereferenced. */
#include <stdio.h>

int main(void) {
    int *p = NULL;
    printf("about to dereference p = %p\n", (void *)p);
    fflush(stdout);
    int v = *p;                 /* UB: null-pointer dereference */
    printf("read %d\n", v);
    return 0;
}
