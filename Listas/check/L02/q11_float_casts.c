/* CS:APP 3e Practice Problem 2.54: exhaustive checks of A (all ints), D and E (all finite
   floats), and the counterexamples for B, C and H. */
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    long long badA = 0, badD = 0, badE = 0, badF = 0, badG = 0;
    for (long long v = INT_MIN; v <= INT_MAX; ++v) {
        int x = (int)v;
        badA += x != (int)(double)x;
    }
    for (uint64_t b = 0; b <= UINT32_MAX; ++b) {
        uint32_t u = (uint32_t)b; float f;
        memcpy(&f, &u, sizeof f);
        if (!isfinite(f)) continue;
        badD += f != (float)(double)f;
        badE += f != -(-f);
        double d = f;                       /* sample of doubles for G */
        badG += !(d * d >= 0.0);
    }
    badF += !(1.0/2 == 1/2.0);
    int x = INT_MAX;
    volatile double d = 1e40;
    volatile float f = 1.0e20f;
    volatile double one = 1.0;
    printf("A false for %lld ints; D false for %lld floats; E false for %lld floats; "
           "F false %lld; G false for %lld doubles\n", badA, badD, badE, badF, badG);
    printf("B: x = INT_MAX -> (int)(float)x = %d, equal: %d\n", (int)(float)x, x == (int)(float)x);
    printf("C: d = 1e40 -> (double)(float)d = %g, equal: %d\n", (double)(float)d, d == (double)(float)d);
    printf("H: f = 1e20, d = 1 -> (f+d)-f = %g, equal: %d\n", (f + one) - f, (f + one) - f == one);
    return 0;
}