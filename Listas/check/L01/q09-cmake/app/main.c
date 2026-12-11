#include <stdio.h>
#include "geom.h"

int main(void) {
#ifdef GEOM_INTERNAL_CHECKS
    puts("app sees GEOM_INTERNAL_CHECKS");
#endif
    printf("GEOM_API_VERSION=%d area=%ld\n", GEOM_API_VERSION, geom_area(6, 7));
    return 0;
}
