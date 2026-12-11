/* Lab 01 smoke target: prints the data model the abstract machine is mapped onto. */
#include <limits.h>
#include <stdio.h>

int main(void) {
    printf("hello, world (C%ld)\n", __STDC_VERSION__ / 100 % 100 + 0L);
    printf("CHAR_BIT=%d sizeof(int)=%zu sizeof(long)=%zu sizeof(void*)=%zu\n",
           CHAR_BIT, sizeof(int), sizeof(long), sizeof(void *));
    return 0;
}
