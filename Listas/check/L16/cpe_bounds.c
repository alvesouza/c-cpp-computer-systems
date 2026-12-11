/* CS:APP 3e PP 5.5, 5.6, 5.8 and HW 5.13: measure TSC ticks per element of poly, polyh,
   the five associations A1..A5 of aprod, and inner4 (double). TSC ticks are reference-clock
   ticks, not core cycles: with turbo the core runs faster than the TSC, so compare ratios,
   not absolute values, with the book's Haswell numbers.
   Build: gcc -std=c17 -O1 -Wall -Wextra cpe_bounds.c -o cpe_bounds   (-O1: no vectorisation,
   and gcc never reassociates floating point without -ffast-math) */
#include <stdio.h>
#include <stdlib.h>
#include <x86intrin.h>

double poly(double a[], double x, long degree) {
    long i; double result = a[0]; double xpwr = x;
    for (i = 1; i <= degree; i++) { result += a[i] * xpwr; xpwr = x * xpwr; }
    return result;
}
double polyh(double a[], double x, long degree) {
    long i; double result = a[degree];
    for (i = degree - 1; i >= 0; i--) result = a[i] + x * result;
    return result;
}
#define APROD(NAME, EXPR) \
double NAME(double a[], long n) { long i; double x, y, z; double r = 1; \
    for (i = 0; i < n - 2; i += 3) { x = a[i]; y = a[i+1]; z = a[i+2]; r = EXPR; } \
    for (; i < n; i++) r *= a[i]; \
    return r; }
APROD(aprodA1, ((r * x) * y) * z)
APROD(aprodA2, (r * (x * y)) * z)
APROD(aprodA3, r * ((x * y) * z))
APROD(aprodA4, r * (x * (y * z)))
APROD(aprodA5, (r * x) * (y * z))
double inner4(const double *u, const double *v, long length) {
    double sum = 0;
    for (long i = 0; i < length; i++) sum = sum + u[i] * v[i];
    return sum;
}

enum { N = 3000, REPS = 2001 };
static double a[N + 1], b[N + 1];
static volatile double sink;

#define TIME(LABEL, CALL) do { double best = 1e30; k = ticks_per_cycle(); \
    for (int r = 0; r < REPS; r++) { unsigned long long t0 = __rdtsc(); sink = (CALL); \
        unsigned long long t1 = __rdtsc(); double c = (double)(t1 - t0) / N; if (c < best) best = c; } \
    printf("%-8s %6.2f ticks = %5.2f core cycles\n", LABEL, best, best / k); } while (0)

/* Calibration: a chain of dependent 1-cycle integer adds costs 1 core cycle per add, so
   TSC ticks per add = TSC frequency / core frequency during the run. */
static double ticks_per_cycle(void) {
    double best = 1e30;
    for (int r = 0; r < 101; r++) {
        long long v = 0;
        unsigned long long t0 = __rdtsc();
        for (int i = 0; i < 100000; i++)
            __asm__ volatile("add $1, %0\n\tadd $1, %0\n\tadd $1, %0\n\tadd $1, %0" : "+r"(v));
        unsigned long long t1 = __rdtsc();
        double c = (double)(t1 - t0) / 400000.0; if (c < best) best = c;
        sink = (double) v;
    }
    return best;
}

int main(void) {
    double k = ticks_per_cycle();
    printf("calibration before the runs: %.3f TSC ticks per core cycle (re-measured before each function)\n", k);
    for (int i = 0; i <= N; i++) { a[i] = 1.0 + 1e-9 * (i % 7); b[i] = 1.0 - 1e-9 * (i % 5); }
    puts("function  TSC ticks/element (best of 2001 runs, n = 3000)");
    TIME("poly", poly(a, 0.999, N));
    TIME("polyh", polyh(a, 0.999, N));
    TIME("A1", aprodA1(a, N));
    TIME("A2", aprodA2(a, N));
    TIME("A3", aprodA3(a, N));
    TIME("A4", aprodA4(a, N));
    TIME("A5", aprodA5(a, N));
    TIME("inner4", inner4(a, b, N));
    return 0;
}
