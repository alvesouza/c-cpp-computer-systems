/* CS:APP 3e Practice Problem 5.10: effect of overlapping copy_array calls.
   Build: gcc -std=c17 -O1 -Wall -Wextra pp5_10_copy.c -o pp5_10_copy */
#include <stdio.h>

void copy_array(long *src, long *dest, long n) {
    long i;
    for (i = 0; i < n; i++)
        dest[i] = src[i];
}

static long a[1000];
static void init(void) { for (long i = 0; i < 1000; i++) a[i] = i; }

int main(void) {
    int okA = 1, okB = 1, okD = 1;
    init(); copy_array(a + 1, a, 999);                 /* part A */
    for (long i = 0; i <= 998; i++) okA &= a[i] == i + 1;
    okA &= a[999] == 999;
    init(); copy_array(a, a + 1, 999);                 /* part B */
    for (long i = 0; i <= 999; i++) okB &= a[i] == 0;
    init(); copy_array(a, a, 999);                     /* part D */
    for (long i = 0; i < 1000; i++) okD &= a[i] == i;
    printf("A: a[i]==i+1 for 0<=i<=998, a[999]==999: %s\n", okA ? "yes" : "NO");
    printf("B: a[i]==0 for 0<=i<=999: %s\n", okB ? "yes" : "NO");
    printf("D: array unchanged: %s\n", okD ? "yes" : "NO");
    return !(okA && okB && okD);
}
