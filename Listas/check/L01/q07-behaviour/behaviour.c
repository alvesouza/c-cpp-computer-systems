/* Prints the implementation's choice for the implementation-defined items of Question 7,
   and the (unspecified) argument evaluation order this build happens to use.
   The undefined items (c), (f), (h) are deliberately NOT executed. */
#include <limits.h>
#include <stdio.h>

static int g(void) { puts("g called"); return 1; }
static int h(void) { puts("h called"); return 2; }
static int f(int a, int b) { return a + b; }

int main(void) {
    printf("(a) sizeof(long) = %zu, sizeof(void *) = %zu\n", sizeof(long), sizeof(void *));
    printf("(b) f(g(), h()) = %d (order above is unspecified)\n", f(g(), h()));
    printf("(d) -1 >> 1 = %d\n", -1 >> 1);
    unsigned u = UINT_MAX;
    printf("(e) UINT_MAX + 1 = %u\n", u + 1);
    printf("(g) CHAR_MIN = %d, (char)200 as int = %d\n", CHAR_MIN, (int)(char)200);
    return 0;
}