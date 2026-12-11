/* mymalloc_ct.c --- compile-time wrappers. Compiled WITHOUT -I interpose, so malloc/free below
   are the real ones.
   TODO (Task 5a): count calls and outstanding bytes; print one line at exit:
       compile-time: malloc=<n> free=<n> outstanding=<bytes>
   Hint: free() gets no size; keep a small table of live (pointer, size) pairs. */
#include <stdio.h>
#include <stdlib.h>

void *mymalloc(size_t size)
{
    return malloc(size);
}

void myfree(void *ptr)
{
    free(ptr);
}
