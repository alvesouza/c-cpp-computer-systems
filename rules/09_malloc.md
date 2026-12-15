# Unit 09 - Dynamic memory allocation: writing a malloc

> **Class** - 09 (deck: Aula/class-09/class-09-malloc.pdf; lab: Labs/lab-09-malloc/)
> **Main book** - CS:APP3e §9.9 *Dynamic Memory Allocation*, §9.10 *Garbage Collection*, §9.11 *Common Memory-Related Bugs in C Programs*
> **Other refs** - K&R 2e §8.7 *Example—A Storage Allocator*; Kerrisk *The Linux Programming Interface* Ch. 7 *Memory Allocation*; Alexandrescu *Modern C++ Design* Ch. 4 *Small-Object Allocation*; Meyers *Effective C++* 3e Ch. 8 *Customizing new and delete* (Items 49–52); Meyers *More Effective C++* Item 8; Guntheroth *Optimized C++* Ch. 6 *Optimize Dynamically Allocated Variables*, Ch. 13 *Optimize Memory Management*; Andrist & Sehr *C++ High Performance* 2e Ch. 7 *Memory Management*; Seacord *Secure Coding in C and C++* 2e Ch. 4 *Dynamic Memory Management*; MIT 6.172 L11 *Storage Allocation*, L12 *Parallel Storage Allocation*; Arpaci-Dusseau *Operating Systems: Three Easy Pieces* Ch. 14 *Interlude: Memory API*, Ch. 17 *Free-Space Management*; Gregg *Systems Performance* 2e Ch. 7 *Memory* (§7.2.8 *Allocators*)
> **Model course** - Harvard CS 61 Unit 1, Pset 1 Malloc (https://cs61.seas.harvard.edu/site/2026/Malloc/) and Sections 1–3 (allocation metadata, internal metadata, allocator debugging); CMU 15-213 *Dynamic Memory Allocation* lectures (§9.9–9.12) and Malloc Lab

---
## Learning goals

- Describe the heap: `brk`/`sbrk` growth, `mmap` for large blocks, and what `malloc`/`free`/`realloc` promise.
- Implement an allocator with headers and footers, an implicit then an explicit free list, splitting and immediate coalescing (boundary tags).
- Compare placement policies (first, next, best fit, segregated fits) by utilisation and throughput.
- Build a **debugging** allocator: statistics, double-free and wild-free detection, boundary-write canaries, leak reports.
- Connect C++ `operator new`/`delete`, placement new, and pool/small-object allocators to the same machinery.

## Key concepts

- **Contract.** `malloc(n)` returns a pointer aligned for any type (16 bytes on x86-64 glibc) to at least $n$ bytes, or `NULL`. `free(NULL)` is a no-op. Freeing anything not returned by `malloc`, or freeing twice, is UB.
- **Goals in tension.** Throughput (ops/s) vs peak utilisation $U_k = \max_{i\le k} P_i / H_k$, where $P_i$ is the aggregate payload and $H_k$ the heap size.
- **Fragmentation.** Internal (padding, headers, minimum block size); external (enough total free bytes but no single block large enough).
- **Implicit free list.** Each block has a header word `size | allocated-bit` (sizes are multiples of the alignment, so the low bits are free). Find = linear walk over all blocks: $O(\text{blocks})$.
- **Boundary tags.** A footer copy of the header lets `free` find the previous block in $O(1)$ and coalesce with both neighbours (four cases). Optimisation: allocated blocks drop the footer and keep a "previous allocated" bit.
- **Explicit free list.** Free blocks store `next`/`prev` pointers in their payload; find walks only free blocks. LIFO insertion is fast; address-ordered insertion fragments less.
- **Segregated fits.** An array of free lists by size class; approximates best fit at first-fit speed. glibc uses bins plus per-thread caches; large requests use `mmap` directly.
- **Debugging allocator (CS 61 Pset 1).** Store metadata (size, file, line, magic) before the payload and a canary after it; keep a set of active allocations to reject wild and double frees; report leaks at exit. This is a small version of what ASan's allocator does.
- **C++.** `new T` calls `operator new(sizeof(T))` then the constructor; class-specific `operator new` can route small objects to a pool (MCD Ch. 4). `std::pmr::monotonic_buffer_resource` and pool resources are standard arenas (C++17).

## Common pitfalls

- Returning blocks aligned to 8 instead of 16 bytes.
- Computing sizes in words in one place and bytes in another.
- Forgetting to coalesce on `free` (external fragmentation explodes) or coalescing with an allocated neighbour.
- Integer overflow in `size + overhead` for huge requests: check before adding.
- `realloc` that loses data when it moves the block, or leaks the old block on failure.
- Debug allocator: detecting a double free by reading metadata in memory you already returned to the free list.

## Code patterns

```c
#include <stddef.h>
#include <stdint.h>

#define ALIGN      16u
#define WSIZE      sizeof(size_t)
#define PACK(sz,a) ((sz) | (a))
#define GET(p)     (*(size_t *)(p))
#define PUT(p,v)   (*(size_t *)(p) = (v))
#define SIZE(p)    (GET(p) & ~(size_t)0xF)
#define ALLOC(p)   (GET(p) & 0x1)
#define HDRP(bp)   ((char *)(bp) - WSIZE)
#define FTRP(bp)   ((char *)(bp) + SIZE(HDRP(bp)) - 2 * WSIZE)
#define NEXT_BLKP(bp) ((char *)(bp) + SIZE(HDRP(bp)))
#define PREV_BLKP(bp) ((char *)(bp) - SIZE((char *)(bp) - 2 * WSIZE))

static size_t adjust(size_t n) {               /* payload + header/footer, rounded up */
    if (n > SIZE_MAX - 2 * WSIZE - ALIGN) return 0;   /* overflow guard */
    size_t a = (n + 2 * WSIZE + ALIGN - 1) & ~(size_t)(ALIGN - 1);
    return a < 2 * ALIGN ? 2 * ALIGN : a;      /* min block 32 B: room for free-list links */
}
```

```c
/* Debugging-allocator metadata (Pset 1 shape). */
typedef struct meta {
    size_t size; const char *file; int line;
    uint64_t magic;                 /* checked on free: catches wild frees */
    struct meta *prev, *next;       /* active list: leak report, double-free check */
} meta;
/* layout: [meta][payload size bytes][canary bytes] -> boundary write = canary changed */
```

```cpp
#include <memory_resource>
#include <vector>
std::byte buf[1 << 16];
std::pmr::monotonic_buffer_resource arena{buf, sizeof buf};
std::pmr::vector<int> v{&arena};        // allocations bump a pointer; freed all at once
```

## Self-check questions

1. Why can the low 4 bits of a block size hold flags?
2. Draw the four coalescing cases with boundary tags; how many memory reads does each need?
3. Explain why first fit with an address-ordered free list fragments less than LIFO.
4. What is the minimum block size of an explicit-list allocator on x86-64 with 16-byte alignment?
5. How does a debugging allocator distinguish a double free from a wild free?
6. When does glibc's `malloc` use `mmap` instead of growing the heap, and why?
7. What does `new T[n]` store that `new T` does not, and why does `delete` vs `delete[]` matter?
