/* CS:APP 3e Practice Problem 2.30: tadd_ok without signed overflow, compared with the
   book's version (which computes x+y first: build that file with -fwrapv) and the builtin. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

/* Determine whether arguments can be added without overflow */
int tadd_ok(int x, int y) {
    if (y > 0) return x <= INT_MAX - y;   /* x + y <= INT_MAX */
    return x >= INT_MIN - y;              /* x + y >= INT_MIN (y <= 0) */
}

int tadd_ok_book(int x, int y);           /* q06_book.c, compiled with -fwrapv */

int main(void) {
    int v[] = {INT_MIN, INT_MIN + 1, -2, -1, 0, 1, 2, INT_MAX - 1, INT_MAX};
    int n = (int)(sizeof v / sizeof v[0]), tested = 0;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j, ++tested) {
            long long s = (long long)v[i] + v[j];
            int ref = s >= INT_MIN && s <= INT_MAX, dummy;
            assert(tadd_ok(v[i], v[j]) == ref);
            assert(tadd_ok_book(v[i], v[j]) == ref);
            assert((!__builtin_add_overflow(v[i], v[j], &dummy)) == ref);
        }
    srand(61);
    for (int k = 0; k < 10000000; ++k, ++tested) {
        int x = (int)(((unsigned)rand() << 17) ^ ((unsigned)rand() << 2) ^ (unsigned)rand());
        int y = (int)(((unsigned)rand() << 17) ^ ((unsigned)rand() << 2) ^ (unsigned)rand());
        long long s = (long long)x + y;
        int ref = s >= INT_MIN && s <= INT_MAX;
        assert(tadd_ok(x, y) == ref && tadd_ok_book(x, y) == ref);
    }
    printf("tadd_ok agrees with 64-bit reference on %d pairs\n", tested);
    return 0;
}