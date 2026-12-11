/* CS:APP 3e Practice Problem 2.44: evaluate each expression at its counterexample with the
   book's machine model (build with -fwrapv so signed overflow wraps as on the hardware),
   and check the "always true" ones on edge values and random pairs. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static int A(int x)        { return (x > 0) || (x-1 < 0); }
static int B(int x)        { return (x & 7) != 7 || (x<<29 < 0); }
static int C(int x)        { return (x * x) >= 0; }
static int D(int x)        { return x < 0 || -x <= 0; }
static int E(int x)        { return x > 0 || -x >= 0; }
static int F(int x, int y) { unsigned ux = x, uy = y; return x+y == uy+ux; }
static int G(int x, int y) { unsigned ux = x, uy = y; return x*~y + uy*ux == -x; }

int main(void) {
    printf("A(TMin) = %d, C(65535) = %d (65535*65535 = %d), E(TMin) = %d\n",
           A(INT_MIN), C(65535), 65535 * 65535, E(INT_MIN));
    int edge[] = {INT_MIN, INT_MIN + 1, -65536, -65535, -7, -1, 0, 1, 7, 46341, 65535, INT_MAX};
    int ne = (int)(sizeof edge / sizeof edge[0]), fails = 0;
    for (int i = 0; i < ne; ++i)
        for (int j = 0; j < ne; ++j)
            fails += !B(edge[i]) + !D(edge[i]) + !F(edge[i], edge[j]) + !G(edge[i], edge[j]);
    srand(2044);
    for (int k = 0; k < 5000000; ++k) {
        int x = (int)(((unsigned)rand() << 17) ^ ((unsigned)rand() << 2) ^ (unsigned)rand());
        int y = (int)(((unsigned)rand() << 17) ^ ((unsigned)rand() << 2) ^ (unsigned)rand());
        fails += !B(x) + !D(x) + !F(x, y) + !G(x, y);
    }
    printf("B, D, F, G false on %d of the tested inputs\n", fails);
    return fails != 0;
}