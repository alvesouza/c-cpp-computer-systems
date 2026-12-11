/* malloc.h --- compile-time interposition (CS:APP 3e section 7.13.1). prog.c includes <malloc.h>;
   compiled with -I interpose it gets this file instead of the system header. */
#include <stdlib.h>
#define malloc(size) mymalloc(size)
#define free(ptr) myfree(ptr)
void *mymalloc(size_t size);
void myfree(void *ptr);
