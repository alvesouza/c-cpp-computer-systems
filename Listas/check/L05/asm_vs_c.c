/* L05 check: runs the book's assembly (book_asm.s) against the C written in the answer key.
 * Build (PowerShell, MSYS2 first on PATH):
 *   gcc -O1 -Wall -Wextra -Wl,--image-base=0x400000 -Wl,--disable-dynamicbase \
 *       asm_vs_c.c book_asm.s -o asm_vs_c.exe
 * Windows is LLP64, so the book's `long` is written `long long` here; the book functions
 * use System V argument registers, hence sysv_abi on their declarations.
 * Prints one line per question and exits 1 on the first mismatch. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SYSV __attribute__((sysv_abi))
typedef long long i64;
typedef unsigned long long u64;

SYSV void decode1_asm(i64 *xp, i64 *yp, i64 *zp);
SYSV int t14a_asm(i64 a);
SYSV int t14b_asm(short a);
SYSV int t14c_asm(unsigned char a);
SYSV int t14d_asm(int a);
SYSV i64 decode2_asm(i64 x, i64 y, i64 z);
SYSV i64 loop_asm(i64 x, int n);
SYSV i64 switch_prob_asm(i64 x, i64 n);

/* ---- C from the answer key ---- */
static void decode1(i64 *xp, i64 *yp, i64 *zp) {
    i64 x = *xp, y = *yp, z = *zp;
    *yp = x; *zp = y; *xp = z;
}
static i64 decode2(i64 x, i64 y, i64 z) {
    i64 t = y - z;                            /* answer key: return (x * t) ^ -(t & 1); */
    return (i64)(((u64)x * (u64)t) ^ (u64)-(t & 1));  /* u64 product: wraps like imulq */
}
static i64 loop_c(i64 x, i64 n) {
    i64 result = 0, mask;
    for (mask = 1; mask != 0; mask = (i64)((u64)mask << (n & 63)))
        result |= (x & mask);
    return result;
}
static i64 switch_prob(i64 x, i64 n) {
    i64 result = x;
    switch (n) {
    case 60:
    case 62: result = x * 8; break;
    case 63: result = x >> 3; break;
    case 64: x = x * 15;  /* fall through */
    case 65: x = x * x;   /* fall through */
    default: result = x + 75;
    }
    return result;
}

static u64 rng = 0x9E3779B97F4A7C15ULL;   /* fixed seed: deterministic */
static u64 next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

#define CHECK(cond, ...) do { if (!(cond)) { printf("MISMATCH: " __VA_ARGS__); puts(""); exit(1); } } while (0)

/* Practice Problem 3.14: which (type, comparison) pairs reproduce each sequence? */
enum { LT, LE, EQ, NE, GT, GE };
static const char *opname[] = {"<", "<=", "==", "!=", ">", ">="};
static int cmp_s(i64 a, int op) { return op==LT ? a<0 : op==LE ? a<=0 : op==EQ ? a==0 : op==NE ? a!=0 : op==GT ? a>0 : a>=0; }
static int cmp_u(u64 a, int op) { return op==LT ? 0 : op==LE ? a==0 : op==EQ ? a==0 : op==NE ? a!=0 : op==GT ? a>0 : 1; }

static void q14(void) {
    static const u64 edge[] = {0, 1, 2, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x7FFFFFFF,
                               0x80000000, 0xFFFFFFFF, 0x7FFFFFFFFFFFFFFF, 0x8000000000000000, ~0ULL};
    const char *seq[] = {"A testq/setge", "B testw/sete", "C testb/seta", "D testl/setle"};
    const int width[] = {64, 16, 8, 32};
    for (int s = 0; s < 4; s++) {
        printf("3.14 %-14s matches:", seq[s]);
        for (int sign = 1; sign >= 0; sign--)
            for (int op = 0; op < 6; op++) {
                int ok = 1;
                for (int k = 0; k < 15 + 2000 && ok; k++) {
                    u64 v = k < 15 ? edge[k] : next();
                    int w = width[s], got, want;
                    u64 uv = w == 64 ? v : v & ((1ULL << w) - 1);
                    i64 sv = w == 64 ? (i64)v : (i64)(uv ^ (1ULL << (w-1))) - (i64)(1ULL << (w-1));
                    switch (s) {
                    case 0: got = t14a_asm((i64)v); break;
                    case 1: got = t14b_asm((short)v); break;
                    case 2: got = t14c_asm((unsigned char)v); break;
                    default: got = t14d_asm((int)v); break;
                    }
                    want = sign ? cmp_s(sv, op) : cmp_u(uv, op);
                    ok = got == want;
                }
                if (ok) printf(" %s%d %s 0;", sign ? "int" : "uint", width[s], opname[op]);
            }
        puts("");
    }
}

int main(void) {
    for (int k = 0; k < 100000; k++) {
        i64 a = (i64)next(), b = (i64)next(), c = (i64)next();
        i64 x1 = a, y1 = b, z1 = c, x2 = a, y2 = b, z2 = c;
        decode1_asm(&x1, &y1, &z1); decode1(&x2, &y2, &z2);
        CHECK(x1 == x2 && y1 == y2 && z1 == z2, "decode1");
        CHECK(decode2_asm(a, b % 1000000, c % 1000000) == decode2(a, b % 1000000, c % 1000000), "decode2 %lld %lld %lld", a, b, c);
        int n = (int)(next() % 63) + 1;          /* n % 64 == 0 never terminates in the asm */
        CHECK(loop_asm(a, n) == loop_c(a, n), "loop x=%lld n=%d", a, n);
        for (i64 m = 50; m <= 70; m++)
            CHECK(switch_prob_asm(a % 100000, m) == switch_prob(a % 100000, m), "switch n=%lld", m);
    }
    puts("3.5  decode1: asm == C on 100000 random triples");
    puts("3.58 decode2: asm == C on 100000 random triples");
    puts("3.60 loop:    asm == C on 100000 random (x, n), n in 1..63");
    puts("3.63 switch_prob: asm == C on 100000 random x, every n in 50..70");
    printf("3.60 loop(0x5555, 2) = %#llx, loop(-1, 4) = %#llx\n",
           (u64)loop_asm(0x5555, 2), (u64)loop_asm(-1, 4));
    printf("3.63 switch_prob(10, n), n = 59..66:");
    for (i64 m = 59; m <= 66; m++) printf(" %lld", switch_prob_asm(10, m));
    puts("");
    q14();
    return 0;
}
