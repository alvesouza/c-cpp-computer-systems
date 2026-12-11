/* CS:APP 3e Practice Problem 5.3: count calls of min, max, incr, square in fragments A-C
   for x = 10, y = 100. Build: gcc -std=c17 -O0 -Wall -Wextra pp5_3_calls.c -o pp5_3_calls */
#include <stdio.h>

static long n_min, n_max, n_incr, n_square;
long min(long x, long y) { n_min++; return x < y ? x : y; }
long max(long x, long y) { n_max++; return x < y ? y : x; }
void incr(long *xp, long v) { n_incr++; *xp += v; }
long square(long x) { n_square++; return x*x; }

static void report(const char *name, long t) {
    printf("%s: min=%ld max=%ld incr=%ld square=%ld (t=%ld)\n", name, n_min, n_max, n_incr, n_square, t);
    n_min = n_max = n_incr = n_square = 0;
}

int main(void) {
    long x = 10, y = 100, i, t;
    t = 0;
    for (i = min(x, y); i < max(x, y); incr(&i, 1))
        t += square(i);
    report("A", t);
    t = 0;
    for (i = max(x, y) - 1; i >= min(x, y); incr(&i, -1))
        t += square(i);
    report("B", t);
    t = 0;
    long low = min(x, y);
    long high = max(x, y);
    for (i = low; i < high; incr(&i, 1))
        t += square(i);
    report("C", t);
    return 0;
}
