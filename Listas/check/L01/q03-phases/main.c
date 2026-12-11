#include <stdio.h>
#include "twice.h"

int counter = 1;          /* initialised global */
static int hidden;        /* internal linkage, zero-initialised */

int main(void) {
    hidden = twice(21);
    printf("%d %d\n", hidden, counter);
    return 0;
}
