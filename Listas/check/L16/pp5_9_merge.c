/* CS:APP 3e Practice Problem 5.9: branchy merge vs conditional-move merge.
   Checks both produce identical output on random data, then times them (TSC ticks per element).
   Build: gcc -std=c17 -O2 -Wall -Wextra pp5_9_merge.c -o pp5_9_merge */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <x86intrin.h>

void merge(long src1[], long src2[], long dest[], long n) {
    long i1 = 0, i2 = 0, id = 0;
    while (i1 < n && i2 < n) {
        if (src1[i1] < src2[i2])
            dest[id++] = src1[i1++];
        else
            dest[id++] = src2[i2++];
    }
    while (i1 < n) dest[id++] = src1[i1++];
    while (i2 < n) dest[id++] = src2[i2++];
}

void merge_cmov(long src1[], long src2[], long dest[], long n) {
    long i1 = 0, i2 = 0, id = 0;
    while (i1 < n && i2 < n) {
        long v1 = src1[i1];
        long v2 = src2[i2];
        long take1 = v1 < v2;
        dest[id++] = take1 ? v1 : v2;
        i1 += take1;
        i2 += (1 - take1);
    }
    while (i1 < n) dest[id++] = src1[i1++];
    while (i2 < n) dest[id++] = src2[i2++];
}

static int cmp(const void *a, const void *b) {
    long x = *(const long *)a, y = *(const long *)b;
    return (x > y) - (x < y);
}

static unsigned long long rng = 88172645463325252ULL;   /* xorshift64: full-range keys, few ties */
static long next_key(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (long)(rng >> 33); }

int main(void) {
    enum { N = 1 << 20, REPS = 21 };
    long *a = malloc(N * sizeof *a), *b = malloc(N * sizeof *b);
    long *d1 = malloc(2 * N * sizeof *d1), *d2 = malloc(2 * N * sizeof *d2);
    for (long i = 0; i < N; i++) { a[i] = next_key(); b[i] = next_key(); }
    qsort(a, N, sizeof *a, cmp);
    qsort(b, N, sizeof *b, cmp);
    merge(a, b, d1, N);
    merge_cmov(a, b, d2, N);
    printf("identical output: %s\n", memcmp(d1, d2, 2 * N * sizeof *d1) == 0 ? "yes" : "NO");
    for (long i = 1; i < 2 * N; i++) if (d1[i - 1] > d1[i]) { puts("NOT SORTED"); return 1; }
    double best[2] = {1e30, 1e30};
    for (int r = 0; r < REPS; r++) {
        unsigned long long t0 = __rdtsc(); merge(a, b, d1, N);
        unsigned long long t1 = __rdtsc(); merge_cmov(a, b, d2, N);
        unsigned long long t2 = __rdtsc();
        double c0 = (double)(t1 - t0) / (2.0 * N), c1 = (double)(t2 - t1) / (2.0 * N);
        if (c0 < best[0]) best[0] = c0;
        if (c1 < best[1]) best[1] = c1;
    }
    printf("TSC ticks per element (best of %d, 2n = %d): branchy %.2f, cmov-style %.2f\n", REPS, 2 * N, best[0], best[1]);
    return 0;
}
