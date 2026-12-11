/* Link-time wrappers: gcc -Wl,--wrap,malloc -Wl,--wrap,free prog.o mymalloc_lt.o
   rewrites every undefined reference to malloc in the linked objects into __wrap_malloc,
   and __real_malloc into malloc. */
#include <stdio.h>
#include <stdlib.h>

void *__real_malloc(size_t size);
void __real_free(void *ptr);

static int n_malloc, n_free;

void *__wrap_malloc(size_t size) { n_malloc++; return __real_malloc(size); }
void __wrap_free(void *ptr)      { n_free++; __real_free(ptr); }

static void report(void) { printf("link-time: malloc=%d free=%d\n", n_malloc, n_free); }
__attribute__((constructor)) static void init(void) { atexit(report); }
