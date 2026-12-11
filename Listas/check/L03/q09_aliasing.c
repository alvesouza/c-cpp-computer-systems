/* L03 Q9 (original): strict aliasing. Build at -O0 and -O2 and compare. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* The compiler may assume an int and a float lvalue never designate the same object. */
__attribute__((noinline)) int set_and_read(int *ip, float *fp) {
    *ip = 1;
    *fp = 2.0f;
    return *ip;                        /* at -O2: folded to 'return 1' */
}

/* Well-defined bit reinterpretation: memcpy of the object representation. */
static uint32_t float_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

int main(void) {
    int x = 0;
    int r = set_and_read(&x, (float *)&x);          /* UB: x accessed through a float lvalue */
    printf("set_and_read -> %d (0x%08x)\n", r, (unsigned)r);
    printf("float_bits(2.0f) = 0x%08x\n", (unsigned)float_bits(2.0f));
    return 0;
}
