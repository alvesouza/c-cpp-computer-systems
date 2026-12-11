/* CS:APP 3e Homework Problem 5.17: word-at-a-time memset.
   Exhaustive test against basic_memset for every n in [0, 200) and every start offset in [0, 16),
   then a rough timing (TSC ticks per byte) on a 1 MiB buffer.
   Build: gcc -std=c17 -O2 -fno-tree-loop-distribute-patterns -fno-tree-vectorize -Wall -Wextra hw5_17_memset.c -o hw5_17_memset
   (the first flag stops gcc from replacing basic_memset's loop by a call to the library memset,
   the second stops it from turning the byte loop into 16-byte vector stores: without them the
   "basic" baseline is no longer the byte-at-a-time code the problem is about) */
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include <x86intrin.h>

void *basic_memset(void *s, int c, size_t n) {
    size_t cnt = 0;
    unsigned char *schar = s;
    while (cnt < n) {
        *schar++ = (unsigned char) c;
        cnt++;
    }
    return s;
}

/* Fill n bytes at s with the low byte of c: byte writes up to K-alignment, then
   4x-unrolled K-byte word writes, then byte writes for the tail (K = sizeof(unsigned long)). */
void *word_memset(void *s, int c, size_t n) {
    const size_t K = sizeof(unsigned long);
    unsigned char *p = s;
    unsigned char byte = (unsigned char) c;
    unsigned long word = 0;
    for (size_t i = 0; i < K; i++)            /* K copies of the byte, any K */
        word = (word << 8) | byte;
    /* head: until p is a multiple of K (or n runs out) */
    while (n > 0 && (uintptr_t) p % K != 0) { *p++ = byte; n--; }
    unsigned long *w = (unsigned long *) p;   /* the bytes are only ever written as words or chars */
    while (n >= 4 * K) {                      /* compare n >= 4K, never n - 4K >= 0: size_t is unsigned */
        w[0] = word; w[1] = word; w[2] = word; w[3] = word;
        w += 4; n -= 4 * K;
    }
    while (n >= K) { *w++ = word; n -= K; }
    p = (unsigned char *) w;
    while (n > 0) { *p++ = byte; n--; }       /* tail */
    return s;
}

int main(void) {
    static unsigned char a[256 + 64], b[256 + 64];
    long tests = 0, fails = 0;
    for (size_t off = 0; off < 16; off++)
        for (size_t n = 0; n < 200; n++)
            for (int c = -1; c <= 0x1AB; c += 0xAC) {        /* c = -1, 0xAB, 0x157 (low byte 0x57) */
                memset(a, 0x11, sizeof a); memset(b, 0x11, sizeof b);
                void *r1 = basic_memset(a + off, c, n);
                void *r2 = word_memset(b + off, c, n);
                tests++;
                if (memcmp(a, b, sizeof a) != 0 || (unsigned char *) r1 - a != (unsigned char *) r2 - b) fails++;
            }
    printf("tests: %ld, failures: %ld\n", tests, fails);

    enum { N = 1 << 20, REPS = 31 };
    static unsigned char buf[N + 8];
    double best_b = 1e30, best_w = 1e30;
    for (int r = 0; r < REPS; r++) {
        unsigned long long t0 = __rdtsc(); basic_memset(buf + 1, r, N);
        unsigned long long t1 = __rdtsc(); word_memset(buf + 1, r, N);
        unsigned long long t2 = __rdtsc();
        if ((double)(t1 - t0) / N < best_b) best_b = (double)(t1 - t0) / N;
        if ((double)(t2 - t1) / N < best_w) best_w = (double)(t2 - t1) / N;
    }
    printf("TSC ticks per byte (best of %d, n = %d): basic %.3f, word %.3f (buf[7]=%d)\n",
           REPS, N, best_b, best_w, buf[7]);
    return fails != 0;
}
