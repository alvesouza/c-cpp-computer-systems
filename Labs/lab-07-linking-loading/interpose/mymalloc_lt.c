/* mymalloc_lt.c --- link-time wrappers for  gcc -Wl,--wrap,malloc -Wl,--wrap,free
   (CS:APP 3e §7.13.2): undefined references to malloc in the linked objects go to
   __wrap_malloc; __real_malloc goes to the real malloc.
   TODO (Task 5b): same counters and exit report as Task 5a, prefixed "link-time:". */
#include <stdio.h>
#include <stdlib.h>

void *__real_malloc(size_t size);
void __real_free(void *ptr);

void *__wrap_malloc(size_t size)
{
    return __real_malloc(size);
}

void __wrap_free(void *ptr)
{
    __real_free(ptr);
}
