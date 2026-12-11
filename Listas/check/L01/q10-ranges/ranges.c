/* K&R Exercise 2-1: ranges of the integer types from <limits.h> and by direct computation,
   then (the harder part) float and double from <float.h> and by computation.
   Direct computation avoids signed overflow (UB): every maximum is obtained from an
   unsigned all-ones pattern shifted right once, and every minimum as -max - 1
   (two's complement: guaranteed since C23 and true on every gcc target). */
#include <float.h>
#include <limits.h>
#include <stdio.h>

#define SHOW_U(name, T, HMAX) \
    printf("%-15s header: 0 .. %llu   computed: 0 .. %llu\n", name, \
           (unsigned long long)(HMAX), (unsigned long long)(T)~(T)0)

#define SHOW_S(name, T, UT, HMIN, HMAX) do { \
    T mx = (T)((UT)~(UT)0 >> 1); \
    T mn = (T)(-mx - 1); \
    printf("%-15s header: %lld .. %lld   computed: %lld .. %lld\n", name, \
           (long long)(HMIN), (long long)(HMAX), (long long)mn, (long long)mx); \
} while (0)

/* One function per floating type; volatile forces every step to be rounded to the type.
   eps: halve until 1 + eps/2 rounds back to 1.
   max: double until the next step overflows (inf - inf is NaN, not 0), then add halves
        of the top power of two while the sum stays finite and still changes.
   min (smallest normalized): halve while h + h*eps is still distinguishable from h;
        below the normalized range h*eps underflows and the test fails. */
#define FLOAT_RANGE_FN(fn, T) \
static void fn(T *pmin, T *pmax, T *peps) { \
    volatile T eps = 1, big = 1, small = 1, next; \
    for (;;) { next = 1 + eps / 2; if (next == 1) break; eps /= 2; } \
    for (;;) { next = big * 2; if (next - next != 0) break; big = next; } \
    for (volatile T add = big / 2; add != 0; add /= 2) { \
        next = big + add; \
        if (next - next != 0 || next == big) break; \
        big = next; \
    } \
    for (;;) { \
        volatile T h = small / 2, g = h + h * eps; \
        if (g == h) break; \
        small = h; \
    } \
    *pmin = small; *pmax = big; *peps = eps; \
}
FLOAT_RANGE_FN(float_range, float)
FLOAT_RANGE_FN(double_range, double)

int main(void) {
    printf("char is %s (CHAR_MIN = %d)\n", CHAR_MIN < 0 ? "signed" : "unsigned", CHAR_MIN);
    SHOW_S("signed char", signed char, unsigned char, SCHAR_MIN, SCHAR_MAX);
    SHOW_U("unsigned char", unsigned char, UCHAR_MAX);
    SHOW_S("short", short, unsigned short, SHRT_MIN, SHRT_MAX);
    SHOW_U("unsigned short", unsigned short, USHRT_MAX);
    SHOW_S("int", int, unsigned, INT_MIN, INT_MAX);
    SHOW_U("unsigned int", unsigned, UINT_MAX);
    SHOW_S("long", long, unsigned long, LONG_MIN, LONG_MAX);
    SHOW_U("unsigned long", unsigned long, ULONG_MAX);

    float fmin, fmax, feps;
    double dmin, dmax, deps;
    float_range(&fmin, &fmax, &feps);
    double_range(&dmin, &dmax, &deps);
    printf("float   header:   min %.9g max %.9g eps %.9g\n", FLT_MIN, FLT_MAX, FLT_EPSILON);
    printf("float   computed: min %.9g max %.9g eps %.9g  (equal: %d)\n", fmin, fmax, feps,
           fmin == FLT_MIN && fmax == FLT_MAX && feps == FLT_EPSILON);
    printf("double  header:   min %.17g max %.17g eps %.17g\n", DBL_MIN, DBL_MAX, DBL_EPSILON);
    printf("double  computed: min %.17g max %.17g eps %.17g  (equal: %d)\n", dmin, dmax, deps,
           dmin == DBL_MIN && dmax == DBL_MAX && deps == DBL_EPSILON);
    return 0;
}