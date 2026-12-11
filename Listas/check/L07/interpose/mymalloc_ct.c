/* Compile-time wrappers. Compiled WITHOUT -I. so malloc/free here are the real ones. */
#include <stdio.h>
#include <stdlib.h>

static int n_malloc, n_free;

void *mymalloc(size_t size) { n_malloc++; return malloc(size); }
void myfree(void *ptr)      { n_free++; free(ptr); }

static void report(void) { printf("compile-time: malloc=%d free=%d\n", n_malloc, n_free); }
__attribute__((constructor)) static void init(void) { atexit(report); }
