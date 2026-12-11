/* Compile-time interposition: found before <malloc.h>/<stdlib.h> only via -I. and only
   for the translation units compiled with it. */
#include <stdlib.h>
#define malloc(size) mymalloc(size)
#define free(ptr) myfree(ptr)
void *mymalloc(size_t size);
void myfree(void *ptr);
