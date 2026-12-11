/* APUE Exercise 5.2 (List L12, Question 7): Figure 5.5 with MAXLINE 4. err_sys replaced by perror+exit. */
#include <stdio.h>
#include <stdlib.h>

#define MAXLINE 4

int
main(void)
{
    char buf[MAXLINE];

    while (fgets(buf, MAXLINE, stdin) != NULL)
        if (fputs(buf, stdout) == EOF) {
            perror("output error"); exit(1);
        }

    if (ferror(stdin)) {
        perror("input error"); exit(1);
    }

    exit(0);
}
