/* The book's buggy version, run with length 0: it reads far past the array. */
#include <stdio.h>

/* WARNING: This is buggy code */
float sum_elements(float a[], unsigned length) {
    int i;
    float result = 0;

    for (i = 0; i <= length-1; i++)
        result += a[i];
    return result;
}

int main(void) {
    static float a[4] = {1, 2, 3, 4};
    printf("%g\n", sum_elements(a, 0));
    return 0;
}