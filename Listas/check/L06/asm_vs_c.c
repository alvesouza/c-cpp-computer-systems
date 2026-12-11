/* L06 check: runs the book's assembly (book_asm.s) against the answer-key C.
 * Build (PowerShell, MSYS2 first on PATH):  gcc -O1 -Wall -Wextra asm_vs_c.c book_asm.s -o asm_vs_c.exe
 * Windows is LLP64: the book's `long` is `long long` here; book functions use sysv_abi. */
#include <stdio.h>
#include <stdlib.h>

#define SYSV __attribute__((sysv_abi))
typedef long long i64;
typedef unsigned long long u64;

SYSV i64 rfun_asm(u64 x);
SYSV short e1_asm(i64, i64, short *P, i64 i);
SYSV short *e2_asm(i64, i64, short *P, i64 i);
SYSV short e3_asm(i64, i64, short *P, i64 i);
SYSV short e4_asm(i64, i64, short *P, i64 i);
SYSV short *e5_asm(i64, i64, short *P, i64 i);

/* Practice Problem 3.35, answer key */
static i64 rfun(u64 x) {
    if (x == 0)
        return 0;
    u64 nx = x >> 2;
    i64 rv = rfun(nx);
    return (i64)(x + (u64)rv);
}

static u64 rng = 0x2545F4914F6CDD1DULL;   /* fixed seed */
static u64 next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

#define CHECK(c, ...) do { if (!(c)) { printf("MISMATCH: " __VA_ARGS__); puts(""); exit(1); } } while (0)

int main(void) {
    for (int k = 0; k < 100000; k++) {
        u64 x = next();
        CHECK(rfun_asm(x) == rfun(x), "rfun %llu", x);
    }
    printf("3.35 rfun: asm == C on 100000 random x; rfun(100) = %lld, rfun(0xFFFF) = %lld\n",
           rfun_asm(100), rfun_asm(0xFFFF));

    short P[64];
    for (int k = 0; k < 64; k++) P[k] = (short)(1000 + k);
    for (i64 i = 1; i <= 8; i++) {            /* keeps every index inside P */
        CHECK(e1_asm(0, 0, P, i) == P[1], "P[1]");
        CHECK(e2_asm(0, 0, P, i) == P + 3 + i, "P+3+i");
        CHECK(e3_asm(0, 0, P, i) == P[i * 6 - 5], "P[i*6-5]");
        CHECK(e4_asm(0, 0, P, i) == P[2], "P[2]");
        CHECK(e5_asm(0, 0, P, i) == &P[i + 2], "&P[i+2]");
    }
    puts("3.37 all five expressions: asm == C for i = 1..8");
    return 0;
}
