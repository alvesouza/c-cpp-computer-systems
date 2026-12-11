/* CS:APP 3e Homework 9.18: the Sec. 9.9.12 allocator with footers only in FREE blocks.
   Header word = size | PREV_ALLOC (bit 1) | ALLOC (bit 0). Allocated blocks keep only
   the header, so their minimum size drops from 16 to 8 bytes (4-byte header + payload,
   rounded to 8); free blocks keep header + footer (also 8 bytes minimum).
   Build: gcc -std=c17 -O2 -Wall trace_test.c mm_nofooter.c -o nofooter_test */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_HEAP (64 * (1 << 20))
#define Malloc malloc
#include "memlib.c"
size_t mem_heapsize(void) { return (size_t)(mem_brk - mem_heap); }

#define WSIZE      4
#define DSIZE      8
#define CHUNKSIZE (1<<12)
#define MAX(x, y) ((x) > (y)? (x) : (y))

#define PACK(size, prev, alloc) ((size) | ((prev) << 1) | (alloc))
#define GET(p)       (*(unsigned int *)(p))
#define PUT(p, val)  (*(unsigned int *)(p) = (val))
#define GET_SIZE(p)  (GET(p) & ~0x7u)
#define GET_ALLOC(p) (GET(p) & 0x1u)
#define GET_PREV(p)  ((GET(p) >> 1) & 0x1u)
#define SET_PREV(p, prev) PUT(p, (GET(p) & ~0x2u) | ((prev) << 1))

#define HDRP(bp)      ((char *)(bp) - WSIZE)
#define FTRP(bp)      ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)   /* free blocks only */
#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)))
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE((char *)(bp) - DSIZE)) /* only if prev is free */

static char *heap_listp;

/* Merge bp (already marked free, footer written) with free neighbours. The block
   before any free block is allocated (invariant), so the result has PREV_ALLOC = 1. */
static void *coalesce(void *bp)
{
    unsigned prev_alloc = GET_PREV(HDRP(bp));
    unsigned next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    unsigned size = GET_SIZE(HDRP(bp));

    if (!next_alloc)
        size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
    if (!prev_alloc) {
        bp = PREV_BLKP(bp);
        size += GET_SIZE(HDRP(bp));
    }
    PUT(HDRP(bp), PACK(size, 1u, 0u));
    PUT(FTRP(bp), PACK(size, 1u, 0u));
    return bp;
}

static void *extend_heap(size_t words)
{
    char *bp;
    size_t size = (words % 2) ? (words + 1) * WSIZE : words * WSIZE;
    if ((bp = mem_sbrk((int)size)) == (void *)-1)   /* (long) cast of the book truncates on LLP64 */
        return NULL;
    unsigned prev = GET_PREV(HDRP(bp));            /* old epilogue knows its predecessor */
    PUT(HDRP(bp), PACK((unsigned)size, prev, 0u));
    PUT(FTRP(bp), PACK((unsigned)size, prev, 0u));
    PUT(HDRP(NEXT_BLKP(bp)), PACK(0u, 0u, 1u));    /* new epilogue: predecessor is free */
    return coalesce(bp);
}

int mm_init(void)
{
    if ((heap_listp = mem_sbrk(4 * WSIZE)) == (void *)-1)
        return -1;
    PUT(heap_listp, 0);
    PUT(heap_listp + 1 * WSIZE, PACK(DSIZE, 1u, 1u));   /* prologue header */
    PUT(heap_listp + 2 * WSIZE, PACK(DSIZE, 1u, 1u));   /* prologue footer */
    PUT(heap_listp + 3 * WSIZE, PACK(0u, 1u, 1u));      /* epilogue, prev = prologue */
    heap_listp += 2 * WSIZE;
    return extend_heap(CHUNKSIZE / WSIZE) == NULL ? -1 : 0;
}

static void *find_fit(size_t asize)
{
    for (char *bp = heap_listp; GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp))
        if (!GET_ALLOC(HDRP(bp)) && asize <= GET_SIZE(HDRP(bp)))
            return bp;
    return NULL;
}

static void place(void *bp, size_t asize)
{
    unsigned csize = GET_SIZE(HDRP(bp));
    unsigned prev = GET_PREV(HDRP(bp));

    if (csize - asize >= DSIZE) {                      /* remainder >= minimum block */
        PUT(HDRP(bp), PACK((unsigned)asize, prev, 1u)); /* no footer */
        char *rest = NEXT_BLKP(bp);
        PUT(HDRP(rest), PACK(csize - (unsigned)asize, 1u, 0u));
        PUT(FTRP(rest), PACK(csize - (unsigned)asize, 1u, 0u));
        /* block after rest already has PREV_ALLOC = 0 (it followed a free block) */
    } else {
        PUT(HDRP(bp), PACK(csize, prev, 1u));
        SET_PREV(HDRP(NEXT_BLKP(bp)), 1u);
    }
}

void *mm_malloc(size_t size)
{
    if (size == 0 || size > (1u << 30))
        return NULL;
    size_t asize = DSIZE * ((size + WSIZE + DSIZE - 1) / DSIZE);   /* header only */
    char *bp = find_fit(asize);
    if (bp == NULL && (bp = extend_heap(MAX(asize, CHUNKSIZE) / WSIZE)) == NULL)
        return NULL;
    place(bp, asize);
    return bp;
}

void mm_free(void *bp)
{
    unsigned size = GET_SIZE(HDRP(bp));
    unsigned prev = GET_PREV(HDRP(bp));
    PUT(HDRP(bp), PACK(size, prev, 0u));
    PUT(FTRP(bp), PACK(size, prev, 0u));
    SET_PREV(HDRP(NEXT_BLKP(bp)), 0u);
    coalesce(bp);
}

/* Checker: sizes multiple of 8 and >= 8; free blocks have header == footer; each
   block's PREV_ALLOC bit equals the real state of its predecessor; no two adjacent
   free blocks. Returns the number of free blocks, or -1 on the first violation. */
int mm_check(void)
{
    int nfree = 0;
    unsigned prev_alloc = 1;                       /* prologue */
    char *bp;
    for (bp = NEXT_BLKP(heap_listp); GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) {
        unsigned size = GET_SIZE(HDRP(bp)), alloc = GET_ALLOC(HDRP(bp));
        if (size % 8 || size < 8 || (size_t)bp % 8 || GET_PREV(HDRP(bp)) != prev_alloc)
            return -1;
        if (!alloc && (GET(HDRP(bp)) != GET(FTRP(bp)) || !prev_alloc))
            return -1;
        nfree += !alloc;
        prev_alloc = alloc;
    }
    return GET_PREV(HDRP(bp)) == prev_alloc ? nfree : -1;   /* epilogue */
}
