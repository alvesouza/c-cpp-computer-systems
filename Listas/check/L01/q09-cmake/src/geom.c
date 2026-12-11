#include "geom.h"
#include <assert.h>

long geom_area(long w, long h) {
#if GEOM_INTERNAL_CHECKS
    assert(w >= 0 && h >= 0);
#endif
    return w * h;
}
