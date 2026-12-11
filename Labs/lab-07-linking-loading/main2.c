/* main2.c --- calls addvec only, so a static link must not pull multvec.o (CS:APP Fig. 7.7). */
#include <stdio.h>
#include "vector.h"

int x[2] = {1, 2};
int y[2] = {3, 4};
int z[2];

int main(void)
{
    addvec(x, y, z, 2);
    printf("z = [%d %d], addcnt = %d\n", z[0], z[1], addcnt);
    return 0;
}
