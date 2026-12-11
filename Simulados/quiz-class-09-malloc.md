---
quiz: "Class 09 — Dynamic memory allocation: writing a malloc: concepts"
tags:
  alloc-basics: "Contract, goals and fragmentation"
  free-lists: "Free lists, boundary tags and placement"
  debug-cpp: "Debugging allocators and C++ allocation"
---

## alloc-basics

Q: What does `malloc(n)` promise its caller on x86-64 with glibc?
- A pointer to exactly n bytes, zero-filled and aligned to the size of the type
- A pointer aligned for any type to at least n bytes, or NULL on failure
- A pointer aligned to 8 bytes to exactly n bytes, or a crash when memory runs out
- A pointer to at least n bytes at the lowest free address, aligned to the page size
<!-- YW5zOjE= -->
> The contract is alignment for any type (16 bytes on x86-64 glibc), at least $n$ usable bytes, or `NULL`. The block may be larger than asked, and nothing zero-fills it (that is `calloc`).
> Eight-byte alignment is a classic allocator bug, not the contract: `long double` and SSE types need 16.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: Which statement about `free` matches the C allocation contract?
- Freeing a null pointer is undefined, but glibc safely ignores a second free
- Any heap address may be freed, including a pointer into the middle of a block
- A double free is detected and reported at run time by every conforming libc
- Freeing a null pointer is a no-op, but freeing a block twice is undefined
<!-- YW5zOjM= -->
> `free(NULL)` does nothing by definition; freeing twice, or freeing anything `malloc` did not return, is undefined behaviour.
> Detecting double frees is what a debugging allocator adds; the standard library is not required to do it.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: A heap has enough total free bytes to satisfy a request, yet no single free block is large enough. What is this called?
- External fragmentation: the free space is split into blocks too small to use
- Internal fragmentation: padding and headers waste space inside allocated blocks
- Low throughput: the allocator spends too long walking its list of free blocks
- Alignment waste: each payload is rounded up to the next 16-byte boundary
<!-- YW5zOjA= -->
> External fragmentation is free space scattered into pieces that are each too small. Internal fragmentation is waste *inside* allocated blocks (padding, headers, minimum block size), which is the tempting confusion.
> Coalescing on `free` is the main defence against external fragmentation.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

## free-lists

Q: Why can the low 4 bits of a block's size header hold flags such as the allocated bit?
- Blocks never exceed 4 KiB, so the size fits in the upper bits of the header word
- The hardware ignores the low 4 bits of any address used to load a block header
- Block sizes are multiples of the 16-byte alignment, so those bits are always zero
- Sizes are stored in words, so byte counts below 16 are never needed in a header
<!-- YW5zOjI= -->
> With 16-byte alignment every block size is a multiple of 16, so its low four bits are zero and can carry flags; `SIZE(p)` masks them off and `ALLOC(p)` reads bit 0.
> Storing sizes in words in one place and bytes in another is a listed pitfall, not the reason the bits are free.
> Ref: rules/09_malloc.md, Key concepts and Code patterns; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: In an implicit-list allocator, what does a footer (boundary tag) copied from the header let `free` do?
- Find the previous block in constant time and coalesce with it if it is free
- Detect writes past the end of the payload, the way a canary would catch them
- Skip reading the header whenever the block size is a power of two
- Link the block into an explicit free list without storing extra pointers
<!-- YW5zOjA= -->
> The previous block's footer sits just before the current header, so `free` reads its size and allocated bit in $O(1)$ and can merge in all four neighbour cases.
> A footer is metadata the allocator reads, not a guard value; overflow detection is the job of a canary in a debugging allocator.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: Compared with an implicit free list, why does an explicit free list make the search faster, and what does it cost?
- The search walks only allocated blocks; the pointers live in the headers, so blocks get no larger
- The search hashes the size straight to a fitting block, at the cost of one global table of sizes
- The search walks every block but skips footers; dropping the footers makes coalescing slower
- The search walks only free blocks; the next/prev pointers in free payloads raise the minimum block size
<!-- YW5zOjM= -->
> An explicit list links only the free blocks, storing `next`/`prev` inside their unused payload. A free block must be large enough to hold header, footer and two pointers, so the minimum block size grows.
> Walking only allocated blocks would be useless for finding free space, which is why that option is wrong.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: An explicit free list can insert freed blocks at its head (LIFO) or in address order. Which trade-off does the course describe?
- Address order inserts in constant time; LIFO needs a search but fragments less
- LIFO inserts in constant time; address order needs a search but fragments less
- Both insert in constant time; they differ only in how many footers they need
- LIFO fragments less, because a recently freed block is still in the cache
<!-- YW5zOjE= -->
> Pushing at the head is $O(1)$; keeping the list sorted by address costs a search on each free but, with first fit, gives utilisation close to best fit.
> Cache warmth is an argument for LIFO speed, not for lower fragmentation.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

Q: What do segregated fits, as used in glibc's bins, achieve?
- One sorted free list finds the exact best fit in constant time per request
- Separate heaps per thread remove all external fragmentation from a program
- An array of free lists by size class approximates best fit at first-fit speed
- Rounding every block to a power of two removes any need for coalescing
<!-- YW5zOjI= -->
> Each size class has its own list, so a first-fit search within the right class lands on a block close to the requested size, approximating best fit without scanning the whole heap.
> Per-thread caches exist in glibc, but they reduce contention; they do not remove external fragmentation.
> Ref: rules/09_malloc.md, Key concepts; CS:APP3e §9.9 *Dynamic Memory Allocation*

## debug-cpp

Q: How does the CS 61 Pset 1 debugging allocator detect a write just past the end of a payload?
- It makes the page after the payload read-only, so the write faults at once
- It compares header and footer sizes and reports any mismatch on each malloc
- It records the address of every store and checks it against the block bounds
- It places a canary after the payload and checks on free that it is unchanged
<!-- YW5zOjM= -->
> The layout is `[meta][payload][canary]`; a boundary write changes the canary, which `free` checks. Metadata before the payload (size, file, line, magic) catches wild and double frees.
> Guard pages are a real technique, but this allocator uses canaries, a small version of what ASan's allocator does.
> Ref: rules/09_malloc.md, Key concepts and Code patterns; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*

Q: In C++, what does the expression `new T` do in terms of the allocation machinery?
- Calls `operator new(sizeof(T))` for raw memory, then runs the constructor in it
- Calls `malloc(sizeof(T))` and zero-fills the block, so no constructor needs to run
- Runs the constructor on the stack, then copies the object into a fresh heap block
- Calls `operator new(sizeof(T))` lazily, only when the object is first written
<!-- YW5zOjA= -->
> `new T` separates allocation (`operator new`) from construction; that split is what lets a class-specific `operator new` route small objects to a pool.
> No zero-fill or copy is involved: the constructor runs directly in the memory `operator new` returns.
> Ref: rules/09_malloc.md, Key concepts; Meyers *Effective C++* 3e ch. 8 *Customizing new and delete* (Items 49–52); Alexandrescu *Modern C++ Design* ch. 4 *Small-Object Allocation*
