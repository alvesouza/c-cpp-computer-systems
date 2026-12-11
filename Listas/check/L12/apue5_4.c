/* APUE Exercise 5.4 (List L12, Question 6), verbatim. Build twice:
   gcc apue5_4.c (char signed on x86: works) and gcc -funsigned-char apue5_4.c (never stops). */
#include <stdio.h>

int
main(void)
{
    char c;

    while ((c = getchar()) != EOF)
        putchar(c);
}
