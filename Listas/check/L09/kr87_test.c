/* Test of K&R Exercise 8-7 (kr_checked.c) against the book version's failure modes.
   Build: gcc -std=c17 -O2 -Wall kr87_test.c -o kr87_test */
#include <limits.h>
#include <stdio.h>

#define malloc kr_malloc
#define free   kr_free
#define sbrk   kr_sbrk

static _Alignas(16) char arena[1 << 20];
static size_t brk_off;
char *sbrk(int n)
{
    if (n < 0 || (size_t)n > sizeof arena - brk_off) return (char *)-1;
    char *p = arena + brk_off;
    brk_off += (size_t)n;
    return p;
}

#include "kr_checked.c"

int main(void)
{
    static int local[4];
    int ok = 1;

    ok &= malloc(0) == NULL;
    ok &= malloc(UINT_MAX) == NULL;          /* book version returns a 1-unit block */
    char *a = malloc(100), *b = malloc(100), *c = malloc(100);
    ok &= a && b && c;
    free(b);
    free(b);                                 /* b is a free-list node: "freed twice" */
    free(a);                                 /* a merges with b */
    free(a);                                 /* a is now inside a free block */
    free(local);                             /* wild pointer */
    free(NULL);
    char *d = malloc(200);                   /* reuses the merged a+b block */
    ok &= d != NULL;
    free(c);
    free(d);
    char *e = malloc(1000);                  /* heap still consistent after the errors */
    ok &= e != NULL;
    free(e);
    puts(ok ? "ALL OK" : "FAILED");
    return !ok;
}
