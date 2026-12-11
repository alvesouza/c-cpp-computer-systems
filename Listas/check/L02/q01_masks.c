/* CS:APP 3e Practice Problem 2.12: masks that work for any word size w >= 8. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    uint32_t x = 0x87654321u;           /* 32-bit, as in the book's reference values */
    uint32_t a = x & 0xFF, b = x ^ ~0xFFu, c = x | 0xFF;
    printf("A %#010x  B %#010x  C %#010x\n", (unsigned)a, (unsigned)b, (unsigned)c);
    assert(a == 0x00000021u && b == 0x789ABC21u && c == 0x876543FFu);
    uint64_t y = 0x0123456787654321u;   /* the same expressions on a 64-bit word */
    printf("w=64: A %#018llx  B %#018llx  C %#018llx\n", (unsigned long long)(y & 0xFF),
           (unsigned long long)(y ^ ~(uint64_t)0xFF), (unsigned long long)(y | 0xFF));
    return 0;
}