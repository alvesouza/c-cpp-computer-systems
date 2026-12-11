/* Listing 1.2 after following the diagnostics: header added, main returns int.
   The initializer is kept as in Listing 1.2 (the "third difference"). */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  double A[5] = {
     9.0,
     2.9,
     3.E+25,
     .00007,
  };

    for (int i = 0; i < 5; ++i) {
       printf("element %d is %g, \tits square is %g\n",
              i,
              A[i],
              A[i]*A[i]);
    }

    return EXIT_SUCCESS;
}