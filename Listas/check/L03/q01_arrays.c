/* L03 Q1 (CS:APP 3e PP 3.36): element and total sizes of the five arrays. */
#include <stdio.h>
int    P[5];
short  Q[2];
int  **R[9];
double *S[10];
short  *T[2];
#define ROW(a) printf("%s  elem=%zu  total=%zu  &%s[1]-&%s[0]=%td bytes\n", #a, sizeof a[0], sizeof a, \
                      #a, #a, (char *)&a[1] - (char *)&a[0])
int main(void) { ROW(P); ROW(Q); ROW(R); ROW(S); ROW(T); return 0; }
