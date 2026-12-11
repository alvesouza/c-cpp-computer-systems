/* CS:APP 3e Practice Problem 2.23. fun2 as printed shifts a negative or too-large value
   left in int: for words with bit 7 set, ((int)word << 24) overflows int (UB in C17).
   fun2_ok does the left shift in unsigned, converts (implementation-defined, modulo 2^32 on
   gcc) and then shifts right arithmetically (implementation-defined, arithmetic on gcc). */
#include <assert.h>
#include <stdio.h>

int fun1(unsigned word) { return (int) ((word << 24) >> 24); }
int fun2_ok(unsigned word) { return ((int) (word << 24)) >> 24; }

int main(void) {
    unsigned w[] = {0x00000076u, 0x87654321u, 0x000000C9u, 0xEDCBA987u};
    int f1[] = {0x76, 0x21, 0xC9, 0x87};
    int f2[] = {0x76, 0x21, -55, -121};          /* 0xFFFFFFC9 = -55, 0xFFFFFF87 = -121 */
    for (int i = 0; i < 4; ++i) {
        printf("%#010x  fun1 %#010x (%4d)  fun2 %#010x (%4d)\n", w[i],
               (unsigned)fun1(w[i]), fun1(w[i]), (unsigned)fun2_ok(w[i]), fun2_ok(w[i]));
        assert(fun1(w[i]) == f1[i] && fun2_ok(w[i]) == f2[i]);
    }
    for (unsigned b = 0; b < 256; ++b)           /* B: low byte as unsigned / signed char */
        assert(fun1(b) == (int)(unsigned char)b && fun2_ok(b) == (int)(signed char)b);
    return 0;
}