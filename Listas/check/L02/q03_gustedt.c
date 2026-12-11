/* Gustedt, Modern C, ch. 5, [Exs 12]-[Exs 15]: unsigned identities checked exhaustively
   for 16-bit operands and on the edges of 32-bit unsigned; INT_MIN + INT_MAX == -1. */
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    for (uint32_t i = 0; i <= 0xFFFF; ++i) {
        uint16_t A = (uint16_t)i;
        assert((uint16_t)(A + (uint16_t)~A) == UINT16_MAX);         /* [Exs 12] */
        assert((uint16_t)(A + (uint16_t)~A) == (uint16_t)-1);       /* [Exs 13] */
        assert((uint16_t)(A + (uint16_t)((uint16_t)~A + 1)) == 0);  /* [Exs 14] */
    }
    unsigned edge[] = {0u, 1u, 240u, UINT_MAX / 2, UINT_MAX / 2 + 1, UINT_MAX};
    for (size_t k = 0; k < sizeof edge / sizeof edge[0]; ++k) {
        unsigned A = edge[k];
        assert(A + ~A == UINT_MAX && A + ~A == -1u && A + (~A + 1) == 0u);
    }
    assert(INT_MIN + INT_MAX == -1);                                /* [Exs 15] */
    printf("240: ~A = %u, -A = %u (unsigned 16-bit: %u, %u)\n", ~240u, -240u,
           (unsigned)(uint16_t)~240u, (unsigned)(uint16_t)-240u);
    printf("INT_MIN + INT_MAX = %d; all identities hold\n", INT_MIN + INT_MAX);
    return 0;
}