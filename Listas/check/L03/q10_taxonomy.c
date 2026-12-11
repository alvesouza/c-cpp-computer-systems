/* L03 Q10 (original): five bugs, one per UB family. Each function is called only when its
   number is passed on the command line, so the program runs without UB by default. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int read_past(int n) { int buf[8] = {0}; return buf[n]; }        /* (a) n == 8 */
int *dangling(void) { int local = 5; return &local; }           /* (b) */
void twice(void) { char *p = malloc(16); free(p); free(p); }    /* (c) */
int uninit(int c) { int x; if (c) x = 1; return x; }            /* (d) c == 0 */
int bump(int v) { return v + 1; }                               /* (e) v == INT_MAX */

int main(int argc, char **argv) {
    int k = argc > 1 ? atoi(argv[1]) : 0;
    switch (k) {
    case 1: printf("%d\n", read_past(8)); break;
    case 2: printf("%p\n", (void *)dangling()); break;
    case 3: twice(); puts("freed twice"); break;
    case 4: printf("%d\n", uninit(0)); break;
    case 5: printf("%d\n", bump(INT_MAX)); break;
    default: puts("pass 1..5 to run one bug");
    }
    return 0;
}
