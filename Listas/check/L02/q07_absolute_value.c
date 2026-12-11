/* Seacord, Effective C, ch. 5, Exercise 3: absolute_value(INT_MIN) computes -INT_MIN,
   which overflows (UB). Fix: return the magnitude as unsigned int, which always fits. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>

unsigned int absolute_value(int a) {
  if (a < 0) {
    return 0u - (unsigned int)a;   /* modulo 2^N: exact for every negative a, INT_MIN too */
  }
  return (unsigned int)a;
}

int main(void) {
  assert(absolute_value(0) == 0u && absolute_value(-7) == 7u && absolute_value(7) == 7u);
  assert(absolute_value(INT_MIN) == (unsigned)INT_MAX + 1u);
  assert(absolute_value(INT_MAX) == (unsigned)INT_MAX);
  printf("absolute_value(INT_MIN) = %u\n", absolute_value(INT_MIN));
  return 0;
}