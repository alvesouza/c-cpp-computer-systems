/* Randomised trace driver shared by the L09 allocator checks (PP 9.8/9.9, HW 9.18).
   Fills every payload with a per-block byte pattern, re-checks it before each free,
   runs the allocator's mm_check() every 97 operations, and reports the peak
   utilisation U = max aggregate payload / final heap size. Fixed seed: deterministic.
   Usage: test [small]   (small = only 1..12-byte requests) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void mem_init(void);
size_t mem_heapsize(void);
int mm_init(void);
void *mm_malloc(size_t size);
void mm_free(void *bp);
int mm_check(void);

#define SLOTS 512
#define OPS   200000

static unsigned long long rng = 88172645463325252ull;   /* xorshift64, fixed seed */
static unsigned rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (unsigned)rng; }

int main(int argc, char **argv)
{
    int small = argc > 1; (void)argv;               /* "small": only 1..12-byte requests */
    static char *p[SLOTS];
    static size_t n[SLOTS];
    size_t live = 0, peak = 0;

    mem_init();
    if (mm_init() != 0) { puts("mm_init failed"); return 1; }
    for (long op = 0; op < OPS; op++) {
        int i = (int)(rnd() % SLOTS);
        if (p[i]) {
            for (size_t k = 0; k < n[i]; k++)
                if (p[i][k] != (char)(i + k)) { printf("payload corrupted at op %ld\n", op); return 1; }
            mm_free(p[i]);
            live -= n[i];
            p[i] = NULL;
        } else {
            n[i] = small ? 1 + rnd() % 12
                  : (rnd() % 4 == 0) ? 1 + rnd() % 2000 : 1 + rnd() % 64;
            p[i] = mm_malloc(n[i]);
            if (!p[i]) { printf("out of memory at op %ld\n", op); return 1; }
            if ((size_t)p[i] % 8) { printf("misaligned payload at op %ld\n", op); return 1; }
            for (size_t k = 0; k < n[i]; k++) p[i][k] = (char)(i + k);
            live += n[i];
            if (live > peak) peak = live;
        }
        if (op % 97 == 0 && mm_check() < 0) { printf("heap check failed at op %ld\n", op); return 1; }
    }
    printf("ops=%d ok; peak payload=%zu heap=%zu U=%.3f\n",
           OPS, peak, mem_heapsize(), (double)peak / (double)mem_heapsize());
    return 0;
}
