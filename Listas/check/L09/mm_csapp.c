/* Glue: the CS:APP 3e Sec. 9.9.12 allocator (memlib.c = Fig. 9.41, mm_book.c = Figs.
   9.43-9.47, both verbatim) + the PP 9.8/9.9 solution (pp9_8_9.c) + a heap checker.
   Build: gcc -std=c17 -O2 -Wall trace_test.c mm_csapp.c -o csapp_test */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_HEAP (64 * (1 << 20))      /* glue: csapp.h / memlib.h constants */
#define Malloc malloc

#include "memlib.c"
size_t mem_heapsize(void) { return (size_t)(mem_brk - mem_heap); }

static char *heap_listp;               /* glue: declarations the figures omit */
static void *extend_heap(size_t words);
static void *coalesce(void *bp);
static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);

#include "mm_book.c"
#include "pp9_8_9.c"

/* Heap checker: every block has header == footer, size multiple of 8 and >= 16,
   payload 8-aligned, and no two consecutive free blocks (coalescing invariant).
   Returns the number of free blocks, or -1 on the first violation. */
int mm_check(void)
{
    int nfree = 0, prev_free = 0;
    for (char *bp = NEXT_BLKP(heap_listp); GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) {
        unsigned size = GET_SIZE(HDRP(bp));
        if (GET(HDRP(bp)) != GET(FTRP(bp)) || size % 8 || size < 16 || (size_t)bp % 8)
            return -1;
        int is_free = !GET_ALLOC(HDRP(bp));
        if (is_free && prev_free) return -1;
        nfree += is_free;
        prev_free = is_free;
    }
    return nfree;
}
