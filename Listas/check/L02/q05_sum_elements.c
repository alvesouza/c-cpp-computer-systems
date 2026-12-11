/* CS:APP 3e Practice Problem 2.25: the buggy loop and the fix. */
#include <stdio.h>

float sum_elements_fixed(float a[], unsigned length) {
    float result = 0;
    for (unsigned i = 0; i < length; i++)
        result += a[i];
    return result;
}

int main(void) {
    float a[] = {1.5f, 2.5f, 4.0f};
    unsigned length = 0;
    printf("length-1 with length = 0: %u\n", length - 1);
    printf("fixed: n=0 -> %g, n=3 -> %g\n", sum_elements_fixed(a, 0), sum_elements_fixed(a, 3));
    return 0;
}