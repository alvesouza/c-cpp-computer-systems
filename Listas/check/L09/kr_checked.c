/* K&R 2e Exercise 8-7: the Sec. 8.7 malloc/free with plausibility checks.
   Changes from the book (kr_book.c) are marked "8-7". */
#include <limits.h>
#include <stdio.h>

typedef long Align;
union header {
    struct {
        union header *ptr;
        unsigned size;
    } s;
    Align x;
};
typedef union header Header;

static Header base;
static Header *freep = NULL;
static Header *lowest, *highest;  /* 8-7: bounds of all memory obtained from sbrk */
static unsigned maxalloc;         /* 8-7: largest block morecore ever created (units) */

/* 8-7: largest request whose unit count stays below INT_MAX / sizeof(Header), so
   neither (nbytes + sizeof(Header) - 1) nor morecore's nu * sizeof(Header) can wrap */
#define MAXBYTES ((unsigned)(INT_MAX / sizeof(Header) - 1) * (unsigned)sizeof(Header))

static Header *morecore(unsigned);
void free(void *);

void *malloc(unsigned nbytes)
{
    Header *p, *prevp;
    unsigned nunits;

    if (nbytes == 0 || nbytes > MAXBYTES) {             /* 8-7 */
        fprintf(stderr, "malloc: implausible request of %u bytes\n", nbytes);
        return NULL;
    }
    nunits = (nbytes+sizeof(Header)-1)/sizeof(Header) + 1;
    if ((prevp = freep) == NULL) {
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }
    for (p = prevp->s.ptr; ; prevp = p, p = p->s.ptr) {
        if (p->s.size >= nunits) {
            if (p->s.size == nunits)
                prevp->s.ptr = p->s.ptr;
            else {
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }
            freep = prevp;
            return (void *)(p+1);
        }
        if (p == freep)
            if ((p = morecore(nunits)) == NULL)
                return NULL;
    }
}

#define NALLOC  1024

static Header *morecore(unsigned nu)
{
    char *cp, *sbrk(int);
    Header *up;

    if (nu < NALLOC)
        nu = NALLOC;
    cp = sbrk((int)(nu * sizeof(Header)));
    if (cp == (char *) -1)
        return NULL;
    up = (Header *) cp;
    up->s.size = nu;
    if (lowest == NULL || up < lowest) lowest = up;              /* 8-7 */
    if (up + nu > highest) highest = up + nu;                    /* 8-7 */
    if (nu > maxalloc) maxalloc = nu;                            /* 8-7 */
    free((void *)(up+1));
    return freep;
}

void free(void *ap)
{
    Header *bp, *p;

    if (ap == NULL)                                              /* 8-7: like ISO free */
        return;
    bp = (Header *)ap - 1;
    if (bp < lowest || bp >= highest || bp->s.size == 0          /* 8-7: wild pointer or */
        || bp->s.size > maxalloc || bp + bp->s.size > highest) { /* smashed size field  */
        fprintf(stderr, "free: %p is not a block from malloc\n", ap);
        return;
    }
    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
        if (p == bp) {                                           /* 8-7: else endless loop */
            fprintf(stderr, "free: %p freed twice\n", ap);
            return;
        }
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
            break;
    }
    if ((bp > p && bp < p + p->s.size)                           /* 8-7: inside a free */
        || (bp < p->s.ptr && bp + bp->s.size > p->s.ptr)) {      /* block = double free */
        fprintf(stderr, "free: %p overlaps a free block (double free?)\n", ap);
        return;
    }

    if (bp + bp->s.size == p->s.ptr) {
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else
        bp->s.ptr = p->s.ptr;
    if (p + p->s.size == bp) {
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else
        p->s.ptr = bp;
    freep = p;
}
