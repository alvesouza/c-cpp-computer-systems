/* Question 8 (L01): what may gcc -O2 remove or replace under the as-if rule? */
#include <stdio.h>

void delay(void) {
    for (int i = 0; i < 100000000; i++)
        ;
}

void delay_v(void) {
    for (volatile int i = 0; i < 100000000; i++)
        ;
}

int dead_store(int x) {
    int t = x * 3;
    t = x + 1;
    return t;
}

void greet(const char *s) {
    printf("hello\n");
    printf("%s\n", s);
    printf("x");
}