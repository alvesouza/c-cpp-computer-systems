/* L16 (worked example in the solution of Q11, Bakhvalov Ch. 9 Q2): dot product -- scalar, 4 scalar accumulators, and AVX2+FMA with
   4 vector accumulators. Checks results against a long double reference and times each
   (TSC ticks per element, best of REPS). Build (x86-64 with AVX2+FMA):
   gcc -std=c17 -O2 -fno-tree-vectorize -mavx2 -mfma -Wall -Wextra dot_avx2.c -o dot_avx2
   (-fno-tree-vectorize keeps dot_scalar and dot_acc4 scalar, so the three versions differ only in
   the way the source is written; -std=c17 implies -ffp-contract=off: no silent FMA contraction) */
#include <immintrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <x86intrin.h>

float dot_scalar(const float *x, const float *y, long n) {
    float s = 0;
    for (long i = 0; i < n; i++) s += x[i] * y[i];          /* one chain: add latency bound */
    return s;
}

float dot_acc4(const float *x, const float *y, long n) {
    float s0 = 0, s1 = 0, s2 = 0, s3 = 0; long i = 0;
    for (; i + 4 <= n; i += 4) {
        s0 += x[i] * y[i]; s1 += x[i+1] * y[i+1]; s2 += x[i+2] * y[i+2]; s3 += x[i+3] * y[i+3];
    }
    for (; i < n; i++) s0 += x[i] * y[i];
    return (s0 + s1) + (s2 + s3);
}

float dot_avx2(const float *x, const float *y, long n) {
    __m256 acc0 = _mm256_setzero_ps(), acc1 = _mm256_setzero_ps();
    __m256 acc2 = _mm256_setzero_ps(), acc3 = _mm256_setzero_ps();
    long i = 0;
    for (; i + 32 <= n; i += 32) {                            /* 4 independent FMA chains */
        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i),      _mm256_loadu_ps(y + i),      acc0);
        acc1 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i + 8),  _mm256_loadu_ps(y + i + 8),  acc1);
        acc2 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i + 16), _mm256_loadu_ps(y + i + 16), acc2);
        acc3 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i + 24), _mm256_loadu_ps(y + i + 24), acc3);
    }
    for (; i + 8 <= n; i += 8)
        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i), acc0);
    __m256 acc = _mm256_add_ps(_mm256_add_ps(acc0, acc1), _mm256_add_ps(acc2, acc3));
    __m128 lo = _mm256_castps256_ps128(acc), hi = _mm256_extractf128_ps(acc, 1);
    __m128 s4 = _mm_add_ps(lo, hi);                           /* 8 lanes -> 4 */
    __m128 s2 = _mm_add_ps(s4, _mm_movehl_ps(s4, s4));        /* 4 -> 2 */
    __m128 s1 = _mm_add_ss(s2, _mm_shuffle_ps(s2, s2, 1));    /* 2 -> 1 */
    float s = _mm_cvtss_f32(s1);
    for (; i < n; i++) s += x[i] * y[i];                      /* scalar tail */
    return s;
}

enum { N = 4099, REPS = 20001 };                              /* N odd: exercises every tail */
static float x[N], y[N];
static volatile float sink;

#define TIME(LABEL, F) do { double best = 1e30; k = ticks_per_cycle(); \
    for (int r = 0; r < REPS; r++) { unsigned long long t0 = __rdtsc(); sink = F(x, y, N); \
        unsigned long long t1 = __rdtsc(); double c = (double)(t1 - t0) / N; if (c < best) best = c; } \
    printf("%-8s %.3f ticks = %.3f core cycles per element\n", LABEL, best, best / k); } while (0)

/* Calibration: dependent 1-cycle integer adds -> TSC ticks per core cycle during the run. */
static double ticks_per_cycle(void) {
    double best = 1e30;
    for (int r = 0; r < 101; r++) {
        long long v = 0;
        unsigned long long t0 = __rdtsc();
        for (int i = 0; i < 100000; i++)
            __asm__ volatile("add $1, %0\n\tadd $1, %0\n\tadd $1, %0\n\tadd $1, %0" : "+r"(v));
        unsigned long long t1 = __rdtsc();
        double c = (double)(t1 - t0) / 400000.0; if (c < best) best = c;
        sink = (float) v;
    }
    return best;
}

int main(void) {
    double k = ticks_per_cycle();
    printf("calibration before the runs: %.3f TSC ticks per core cycle (re-measured before each function)\n", k);
    srand(7);
    long double ref = 0;
    for (long i = 0; i < N; i++) {
        x[i] = (float) rand() / RAND_MAX - 0.5f; y[i] = (float) rand() / RAND_MAX - 0.5f;
        ref += (long double) x[i] * y[i];
    }
    float r0 = dot_scalar(x, y, N), r1 = dot_acc4(x, y, N), r2 = dot_avx2(x, y, N);
    printf("reference %.7Lf\nscalar    %.7f\nacc4      %.7f\navx2      %.7f\n", ref, r0, r1, r2);
    int ok = fabsl(r0 - ref) < 1e-3L && fabsl(r1 - ref) < 1e-3L && fabsl(r2 - ref) < 1e-3L;
    printf("all within 1e-3 of reference: %s\n", ok ? "yes" : "NO");
    puts("TSC ticks per element (best of 20001, n = 4099)");
    TIME("scalar", dot_scalar);
    TIME("acc4", dot_acc4);
    TIME("avx2x4", dot_avx2);
    return !ok;
}
