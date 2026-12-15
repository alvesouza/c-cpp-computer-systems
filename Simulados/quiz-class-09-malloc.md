---
quiz: "Class 09 — Dynamic memory allocation: writing a malloc: concepts"
tags:
  foundations: "Foundations: the realloc contract and the reachability graph"
  alloc-basics: "Contract, goals and fragmentation"
  free-lists: "Headers, size classes and segregated storage"
  debug-cpp: "Debugging allocators and C++ allocation"
---

## foundations

Q: Under the C17 contract, `realloc(p, n)` returns a block of `n` bytes holding the old contents up to the smaller of the two sizes, may move the block, and returns `NULL` on failure. Which reading of that contract is correct, and what does it imply for the statement `p = realloc(p, 2 * n);`?
- On failure `realloc` frees the old block before returning `NULL`, so the statement loses the data but leaks nothing; the safe idiom copies the contents to a stack buffer before the call
- On success the block never moves when it grows, as the allocator extends it in place, so other pointers into it stay valid; the statement is then safe as long as the result is checked
- On failure the old block is left untouched, so the statement is harmless: the old contents stay reachable through `p`, and after a success other pointers into the block remain valid
- On failure the old block is left untouched and still owned, so the statement overwrites the only pointer to it and leaks it; on success any other pointer into the old block may dangle
<!-- YW5zOjM= -->
> Condition: on failure `realloc` returns `NULL` and the old block is untouched and still owned by the caller. The assignment overwrites the only copy of the pointer with `NULL`, so the block can no longer be freed: a leak. The right idiom keeps the old pointer until success: `void *q = realloc(p, 2 * n); if (!q) { /* p still valid */ } else p = q;`. On success the block may move, so every other pointer into the old block dangles. The tempting "harmless" option reads the failure rule correctly but forgets that the assignment has already replaced `p` with `NULL`. A failed `realloc` does not free, and growth in place happens only when the next block is free and large enough.
> Ref: rules/09_malloc.md, Key concepts (Contract), Common pitfalls; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "The contract (C17 <stdlib.h>)" and "Pitfall: realloc"

Q: CS:APP models the heap for garbage collection as a directed graph: nodes are blocks, an edge means a block holds a pointer to another, and the roots are registers, stack slots and globals. Which statement about what a collector may reclaim, and about collectors for C, is correct?
- A block is garbage when no other block points to it, so a cycle of blocks pointing at each other is kept forever; C collectors are exact, since the compiler records which words hold pointers
- A block is garbage when the program has not touched it for a while, so idle blocks get reclaimed; C collectors are conservative, since they may free a block still reached only through an integer
- A block is garbage when no path from a root reaches it, so unreachable cycles are reclaimed too; C collectors are conservative, since a word that looks like a pointer keeps its target alive
- A block is garbage when no path from a root reaches it, so unreachable cycles are reclaimed too; C collectors are exact, since they may move blocks and rewrite every pointer to them
<!-- YW5zOjI= -->
> Definition: reachability from the roots is what makes a block live; Mark&Sweep marks every block reachable from a root and sweeps the rest, cycles included. C does not tag words with types, so an `int` can look like a pointer; a C collector must treat it as one, which keeps every reachable block and possibly some garbage. That is what conservative means. The tempting "conservative" distractor gets the direction backwards: a conservative collector never frees a reachable block, it only fails to free some garbage. "No other block points to it" is the reference-counting view, which leaks cycles; and C blocks cannot be moved, since the allocator may never modify a live block.
> Ref: rules/09_malloc.md, Main book (§9.10 *Garbage Collection*); CS:APP3e §9.10 *Garbage Collection*; Aula/class-09 deck, "Garbage collection in one frame (CS:APP 9.10)" and "Constraints on an allocator (CS:APP 9.9.3)"

## alloc-basics

Q: What does `malloc(n)` promise its caller on x86-64 with glibc?
- A pointer to exactly n bytes, zero-filled and aligned to the size of the type
- A pointer aligned for any type to at least n bytes, or NULL on failure
- A pointer aligned to 8 bytes to exactly n bytes, or a crash when memory runs out
- A pointer to at least n bytes at the lowest free address, aligned to the page size
<!-- YW5zOjE= -->
> The contract is alignment for any type (16 bytes on x86-64 glibc), at least $n$ usable bytes, or `NULL`. The block may be larger than asked, and nothing zero-fills it (that is `calloc`).
> Eight-byte alignment is a classic allocator bug, not the contract: `long double` and SSE types need 16.
> Ref: rules/09_malloc.md, Key concepts (Contract); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "The contract (C17 <stdlib.h>)" and "Why a heap at all?"

Q: A heap has enough total free bytes to satisfy a request, yet no single free block is large enough. What is this called?
- External fragmentation: the free space is split into blocks too small to use
- Internal fragmentation: padding and headers waste space inside allocated blocks
- Low throughput: the allocator spends too long walking its list of free blocks
- Alignment waste: each payload is rounded up to the next 16-byte boundary
<!-- YW5zOjA= -->
> External fragmentation is free space scattered into pieces that are each too small. Internal fragmentation is waste *inside* allocated blocks (padding, headers, minimum block size), which is the tempting confusion.
> Coalescing on `free` is the main defence against external fragmentation.
> Ref: rules/09_malloc.md, Key concepts (Fragmentation); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "External fragmentation" and "Internal fragmentation"

## free-lists

Q: Why can the low 4 bits of a block's size header hold flags such as the allocated bit?
- Blocks never exceed 4 KiB, so the size fits in the upper bits of the header word
- The hardware ignores the low 4 bits of any address used to load a block header
- Block sizes are multiples of the 16-byte alignment, so those bits are always zero
- Sizes are stored in words, so byte counts below 16 are never needed in a header
<!-- YW5zOjI= -->
> With 16-byte alignment every block size is a multiple of 16, so its low four bits are zero and can carry flags; `SIZE(p)` masks them off and `ALLOC(p)` reads bit 0.
> Storing sizes in words in one place and bytes in another is a listed pitfall, not the reason the bits are free.
> Ref: rules/09_malloc.md, Key concepts (Implicit free list), Code patterns; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Answer to question 5: a header word"

Q: What do segregated fits, as used in glibc's bins, achieve?
- One sorted free list finds the exact best fit in constant time per request
- Separate heaps per thread remove all external fragmentation from a program
- An array of free lists by size class approximates best fit at first-fit speed
- Rounding every block to a power of two removes any need for coalescing
<!-- YW5zOjI= -->
> Each size class has its own list, so a first-fit search within the right class lands on a block close to the requested size, approximating best fit without scanning the whole heap.
> Per-thread caches exist in glibc, but they reduce contention; they do not remove external fragmentation.
> Ref: rules/09_malloc.md, Key concepts (Segregated fits); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Segregated free lists: one list per size class" and "Segregated fits"

Q: An allocator uses simple segregated storage: each size class holds blocks of one size cut from its own chunks, `free` pushes a block back on its class list, and blocks are never split, coalesced or moved between classes. A program allocates many blocks of one class and frees them all, then does the same for the next class, never returning to an earlier class. What happens?
- Each phase reuses the chunks freed in the phase before, since a free block of any class can serve a smaller request; peak utilisation stays close to that of a single phase
- Each phase needs fresh chunks for its own class while the earlier chunks sit idle on unused lists; the heap grows every phase, and utilisation falls roughly like one over the phases
- Each phase needs fresh chunks for its own class, but `free` returns the chunks of finished phases to the kernel; the heap stays near one phase's size and utilisation stays high
- Each phase fails once its first chunk is used up, since a class owns only one chunk; the allocator then returns `NULL` although most of the heap is free, a form of internal fragmentation
<!-- YW5zOjE= -->
> This is CS:APP Practice Problem 9.10. Simple segregated storage never splits, never coalesces and never moves memory between classes, so free blocks of an old class can serve only that class. The peak live payload is one phase's worth while the heap is the sum over all phases: peak utilisation falls like $1/(\text{number of phases})$, severe external fragmentation. The tempting "reuses the chunks" option describes segregated fits, which split, coalesce and move blocks between classes. `free` keeps blocks on a list inside the process; a class that runs out simply gets another chunk.
> Ref: rules/09_malloc.md, Key concepts (Segregated fits, Fragmentation); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Worked example 5: breaking simple segregated storage" and "Worked example 5: answer and interpretation"

## debug-cpp

Q: How does the CS 61 Pset 1 debugging allocator detect a write just past the end of a payload?
- It makes the page after the payload read-only, so the write faults at once
- It compares header and footer sizes and reports any mismatch on each malloc
- It records the address of every store and checks it against the block bounds
- It places a canary after the payload and checks on free that it is unchanged
<!-- YW5zOjM= -->
> The layout is `[meta][payload][canary]`; a boundary write changes the canary, which `free` checks. Metadata before the payload (size, file, line) plus an out-of-band list of live blocks catches wild and double frees.
> Guard pages are a real technique, but this allocator uses canaries, a small version of what ASan's allocator does.
> Ref: rules/09_malloc.md, Key concepts (Debugging allocator), Code patterns; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-09 deck, "Worked example 6: a debugging allocator — problem" and "Worked example 6: method — membership, not magic"

Q: In C++, what does the expression `new T` do in terms of the allocation machinery?
- Calls `operator new(sizeof(T))` for raw memory, then runs the constructor in it
- Calls `malloc(sizeof(T))` and zero-fills the block, so no constructor needs to run
- Runs the constructor on the stack, then copies the object into a fresh heap block
- Calls `operator new(sizeof(T))` lazily, only when the object is first written
<!-- YW5zOjA= -->
> `new T` separates allocation (`operator new`) from construction; that split is what lets a class-specific `operator new` route small objects to a pool.
> No zero-fill or copy is involved: the constructor runs directly in the memory `operator new` returns.
> Ref: rules/09_malloc.md, Key concepts (C++); Meyers *Effective C++* 3e Ch. 8 *Customizing new and delete* (Items 49–52); Alexandrescu *Modern C++ Design* Ch. 4 *Small-Object Allocation*; Aula/class-09 deck, "new = allocate + construct (real g++ 15.2 output)"

Q: With g++ on x86-64, `struct T { int x; ~T(); };` has a user-provided destructor and `struct P { int x; };` has none. What does `new T[n]` do that `new P[n]` does not, and why must memory from `new T[n]` be released with `delete[]`?
- It zero-fills the `n` elements before it runs the constructors; `delete[]` is needed because plain `delete` would skip the zero-fill check and report a false leak
- It stores the element count just before the array and returns the address past it; `delete[]` reads that count to run `n` destructors, while `delete` passes an address 8 bytes off
- It calls `operator new` once per element so each `T` gets its own header; `delete[]` walks the `n` blocks in turn, while `delete` frees only the first and leaks the rest of the array
- It stores the element count in the allocator's block header, so no size is passed to it; `delete[]` reads that header, while `delete` reads the footer and runs only one destructor
<!-- YW5zOjE= -->
> The g++ output shows it: `new T[n]` asks `operator new[]` for $4n + 8$ bytes, stores $n$ in the first 8 (the array cookie) and returns the address past it; `new P[n]` asks for $4n$ bytes and stores nothing, since a trivially destructible type needs no destructor calls. `delete[]` reads the cookie to run $n$ destructors and frees the real block start; plain `delete` on that pointer hands the allocator an address 8 bytes past the block it returned, which is undefined behaviour. The tempting "block header" option confuses the C++ cookie with the allocator's own header, which C++ cannot read. There is one allocation, not one per element, and no zero-fill.
> Ref: rules/09_malloc.md, Self-check questions (7); Meyers *More Effective C++* Item 8; Aula/class-09 deck, "new T[n]: the array cookie (real g++ 15.2 output)" and "Pitfalls: corruption far from the bug"
