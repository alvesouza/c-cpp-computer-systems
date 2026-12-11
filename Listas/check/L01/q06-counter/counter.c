/* Seacord, Effective C, ch. 2, Exercise 1: Listing 2-6 plus a retrieve function.
   counter moves to file scope (static: internal linkage, static storage duration)
   so that both functions can name it; no other translation unit can. */
#include <stdio.h>

static unsigned int counter = 0;

void increment(void) {
  counter++;
  printf("%u ", counter);
}

unsigned int retrieve(void) {
  return counter;
}

int main(void) {
  for (int i = 0; i < 5; i++) {
    increment();
  }
  printf("\nretrieve() = %u\n", retrieve());
  return 0;
}