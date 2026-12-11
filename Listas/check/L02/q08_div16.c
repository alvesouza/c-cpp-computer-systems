/* CS:APP 3e Practice Problem 2.42: div16 checked against x/16 for all 2^32 ints. */
#include <limits.h>
#include <stdio.h>

int div16(int x) {
    int bias = (x >> 31) & 0xF;   /* 15 if x < 0, else 0 (arithmetic right shift) */
    return (x + bias) >> 4;
}

int main(void) {
    long long bad = 0;
    for (long long v = INT_MIN; v <= INT_MAX; ++v)
        if (div16((int)v) != (int)v / 16) ++bad;
    printf("mismatches over all 2^32 ints: %lld\n", bad);
    printf("div16(-17) = %d, div16(-16) = %d, div16(-1) = %d, div16(17) = %d\n",
           div16(-17), div16(-16), div16(-1), div16(17));
    return bad != 0;
}