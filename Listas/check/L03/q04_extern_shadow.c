/* L03 Q4 (Gustedt, Modern C, Listing 13.2, ch. 13 Exs 4): which value is printed? */
#include <stdio.h>

unsigned i = 1;

int main(void) {
  unsigned i = 2;                     /* A new object */
  if (i) {
    extern unsigned i;                /* An existing object */
    printf("%u\n", i);
  } else {
    printf("%u\n", i);
  }
}
