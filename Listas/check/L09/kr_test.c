/* K&R 2e Sec. 8.7 allocator (kr_book.c, verbatim) + Exercise 8-6 (calloc) and
   Exercise 8-8 (bfree) solutions, with a test. The book's names are renamed by macros
   so they do not clash with the C library; sbrk is a shim over a static arena because
   MinGW has no sbrk.  Build: gcc -std=c17 -O2 -Wall kr_test.c -o kr_test */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define malloc kr_malloc
#define free   kr_free
#define calloc kr_calloc
#define sbrk   kr_sbrk

static _Alignas(16) char arena[1 << 20];   /* the "operating system" memory */
static size_t brk_off;
char *sbrk(int n)                           /* shim: same contract as UNIX sbrk */
{
    if (n < 0 || (size_t)n > sizeof arena - brk_off) return (char *)-1;
    char *p = arena + brk_off;
    brk_off += (size_t)n;
    return p;
}

union header;                               /* glue: the book declares morecore at block */
static union header *morecore(unsigned);    /* scope before its static definition       */
void free(void *);                          /* glue: <stdlib.h> would declare it */
#include "kr_book.c"

/* Exercise 8-6: calloc(n, size) -> n objects of size bytes, zeroed, or NULL. */
void *calloc(unsigned n, unsigned size)
{
    unsigned nb;
    char *p;

    if (size != 0 && n > UINT_MAX / size)   /* n*size would wrap: refuse */
        return NULL;
    nb = n * size;
    if ((p = malloc(nb)) != NULL)
        memset(p, 0, nb);
    return p;
}

/* Exercise 8-8: bfree(p, n) adds an arbitrary array of n chars to the free list.
   Returns the number of Header units added (0 if the array is too small). */
unsigned bfree(char *p, unsigned n)
{
    uintptr_t a = (uintptr_t)p, al = _Alignof(Header);
    uintptr_t start = (a + al - 1) & ~(al - 1);     /* first aligned byte */
    Header *hp;

    if (start - a >= n || (n - (start - a)) / sizeof(Header) < 2)
        return 0;                                   /* need a header + 1 unit */
    if (freep == NULL) {                            /* free() assumes a list exists */
        base.s.ptr = freep = &base;
        base.s.size = 0;
    }
    hp = (Header *)start;
    hp->s.size = (unsigned)((n - (start - a)) / sizeof(Header));
    free((void *)(hp + 1));
    return hp->s.size;
}

int main(void)
{
    static char pool[1000];
    int ok = 1;

    /* bfree before any malloc: the pool becomes the only free memory */
    unsigned units = bfree(pool + 1, 999);           /* deliberately misaligned */
    printf("sizeof(Header)=%zu  bfree(pool+1, 999) added %u units\n", sizeof(Header), units);
    char *q = malloc(100);                           /* must come from the pool */
    ok &= q >= pool && q + 100 <= pool + sizeof pool && brk_off == 0;
    printf("malloc(100) served from pool: %s (sbrk used %zu bytes)\n",
           (q >= pool && q < pool + sizeof pool) ? "yes" : "no", brk_off);

    int *z = calloc(1000, sizeof(int));              /* too big for pool: uses sbrk */
    int allzero = z != NULL;
    for (int i = 0; z && i < 1000; i++) allzero &= z[i] == 0;
    ok &= allzero;
    printf("calloc(1000, 4) zeroed: %s\n", allzero ? "yes" : "no");

    void *big = calloc(UINT_MAX / 2 + 2, 2);         /* n*size wraps to 2 */
    ok &= big == NULL;
    printf("calloc(UINT_MAX/2+2, 2) -> %s\n", big ? "non-NULL (BUG)" : "NULL (overflow caught)");

    /* Exercise 8-7 motivation: the book's malloc does not check plausibility */
    size_t before = brk_off;
    void *huge = malloc(UINT_MAX);
    printf("book malloc(UINT_MAX) -> %s; header claims %u units, sbrk supplied %zu bytes\n",
           huge ? "non-NULL" : "NULL", huge ? ((Header *)huge - 1)->s.size : 0u,
           brk_off - before);

    free(q);
    free(z);
    puts(ok ? "ALL OK" : "FAILED");
    return !ok;
}
