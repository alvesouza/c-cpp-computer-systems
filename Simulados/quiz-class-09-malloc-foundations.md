---
quiz: "Class 09 — Dynamic memory allocation: writing a malloc: foundations"
tags:
  foundations: "Foundations: block format, valid free, utilisation"
  formal-setup: "Formal setup: heap sentinels and free-list layout"
  conditions: "Conditions: heap invariants and checked frees"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: search costs and the utilisation bound"
  empirics: "Measuring and debugging allocators"
---

## foundations

Q: An allocator lays out each block as an 8-byte header holding `size | a` (size a multiple of 16, bit 0 = allocated), then the payload, padding and an 8-byte footer, and returns `bp`, the payload address; `free(p)` receives no size. Which statement correctly connects the block format, the condition for a valid `free`, and what happens when it fails?
- `free` reads the header 8 bytes below `p` to learn the size; that word is a header only if `p` came from `malloc` and is not yet freed, so for an interior or stack pointer it reads a stray word as a size: undefined behaviour
- `free` scans the heap from its first block until it reaches the block that contains `p`, so any pointer into a live block is accepted; under the C contract only freeing the same block twice is undefined behaviour
- `free` rounds `p` down to a multiple of 16 and reads the header there, so any pointer into the first 16 bytes of a payload is a valid one, while pointers further inside a block or into the stack are undefined behaviour
- `free` reads the header word 8 bytes below `p` to learn the size and checks the allocated bit first, so a second free of a block is detected and ignored; only a pointer the allocator never returned is undefined behaviour
<!-- YW5zOjA= -->
> Definition: the allocator is a data structure stored inside the heap; the header just below the payload is how `free` recovers the size it is not given (`HDRP(bp) = bp - WSIZE`). Condition: the C contract allows `free(p)` only for `p == NULL` or a pointer returned by `malloc`/`calloc`/`realloc` and not yet freed. Only then is the word below `p` a header; for any other pointer the allocator reads garbage as a size and corrupts the heap, which is why the standard calls it undefined behaviour rather than an error the allocator must report. The last option is the tempting one: a plain allocator does not promise to detect a double free (the bit may already have been reused by coalescing), so freeing twice is undefined too. No allocator scans for the enclosing block, and alignment rounding of an already 16-aligned `p` returns `p` itself.
> Ref: rules/09_malloc.md, Key concepts (Contract, Implicit free list); CS:APP3e §9.9 *Dynamic Memory Allocation*, CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-09 deck, "The contract (C17 <stdlib.h>)" and "Answer to question 5: a header word"

Q: Peak utilisation is $U_k = \max_{i\le k} P_i / H_k$, with $P_i$ the live payload after request $i$ and $H_k$ the heap size after request $k$. An implicit-list allocator marks a freed block free but never merges it with free neighbours. Which statement correctly connects the missing invariant, the kind of fragmentation and the effect on $U_k$?
- Adjacent free blocks may now coexist, and since each still carries a header and a footer the waste is internal fragmentation; $U_k$ is unchanged because $H_k$ grows only when the payload grows
- Adjacent free blocks may now coexist, but first fit still finds a fit whenever the total free space suffices; $U_k$ is unchanged, and only throughput suffers from the longer walk over the list
- Adjacent free blocks may now coexist, so a request larger than each piece but smaller than their sum finds no fit; the heap must grow, raising $H_k$ and lowering $U_k$ at the same peak payload
- Adjacent free blocks may now coexist, so a request larger than each piece but smaller than their sum finds no fit; the allocator then returns `NULL`, and $U_k$ rises because $H_k$ stays fixed
<!-- YW5zOjI= -->
> Definition: external fragmentation is enough free bytes in total but no single free block large enough. Condition: with immediate coalescing the heap keeps the invariant "no two adjacent free blocks", so contiguous free space is always one block. Drop it and two neighbouring 32-byte holes cannot serve a 48-byte request. Result: the allocator extends the heap with `sbrk`, so $H_k$ rises while the peak payload $\max_{i\le k} P_i$ does not, and $U_k$ falls. The "internal fragmentation" option misnames the waste: headers and footers exist with or without coalescing, and what is lost here is free space split into unusable pieces. An allocator returns `NULL` only when the kernel refuses more memory, not as its first response to a missed fit.
> Ref: rules/09_malloc.md, Key concepts (Goals in tension, Fragmentation), Common pitfalls; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Coalescing: the false-fragmentation problem" and "Goal 2: peak memory utilization"

## formal-setup

Q: An implicit-list heap starts with an allocated prologue block (header and footer both `8/1`, read as size/allocated) and ends with an epilogue header `0/1`; `find_fit` loops while the block size is greater than 0, and `coalesce` reads the footer of the block just below and the header of the block just after. What do these two sentinels buy, and what breaks without them?
- The prologue stores the address of the first free block and the epilogue the heap size, so `find_fit` can start at a free block; without them every search would have to rescan the allocated prefix of the heap
- The prologue looks allocated to the first real block and the epilogue looks allocated to the last, so `coalesce` never merges past an end; the size-0 epilogue stops `find_fit`; without them both read outside the heap
- The prologue looks allocated to the first real block and the epilogue looks free to the last, so a freed last block always merges into new space when the heap grows; without them `sbrk` would leave a gap between blocks
- The prologue and epilogue only pad the heap so that every payload is 16-aligned; without them the first payload would sit 8 bytes off alignment, while `coalesce` and the `find_fit` loop would work as before
<!-- YW5zOjE= -->
> Definition: in the implicit-list model the heap itself is the list, `next = bp + size`, and the footer just below a header gives the previous block. The two ends are the edge cases: the first block has no previous footer and the last has no next header. The allocated prologue makes case "previous allocated" hold for the first block, and the allocated epilogue makes "next allocated" hold for the last, so the four coalescing cases need no bounds tests. Its size 0 is also the loop's stop condition. Without them, case 2 or 3 reads outside the heap (a pitfall the deck lists). The epilogue is allocated, not free: when the heap grows, the new free block overwrites the old epilogue and a fresh one is written after it, then `coalesce` merges with a free last block through its footer. Alignment padding is a separate word.
> Ref: rules/09_malloc.md, Key concepts (Implicit free list, Boundary tags); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "The CS:APP heap invariant (Fig.~9.42)" and "Pitfalls: tags and edges"

Q: An explicit-list allocator on x86-64 keeps an 8-byte header and an 8-byte footer on every block, stores 8-byte `pred` and `succ` pointers in the payload of free blocks, and keeps every block size a multiple of 16. Which statement about the minimum block size and about how `free` finds the blocks to coalesce with is correct?
- The minimum block is 48 bytes, since the two pointers need their own 16-aligned slot after the header; `free` finds the blocks to merge with by following `pred` and `succ`, which point to the address neighbours
- The minimum block is 16 bytes, since the pointers reuse the header and footer words of a free block; `free` finds the blocks to merge with through the boundary tags, then unlinks the merged neighbours
- The minimum block is 32 bytes, since header, two pointers and footer take 8 bytes each; `free` finds the blocks to merge with by following `pred` and `succ`, which in a LIFO list point to the address neighbours
- The minimum block is 32 bytes, since header, two pointers and footer take 8 bytes each; `free` finds the blocks to merge with through the boundary tags, then unlinks the free neighbours from the list
<!-- YW5zOjM= -->
> Definition: an explicit list links only free blocks through `pred`/`succ` stored in their payload, which costs nothing for live data but sets a floor on block size: a free block must hold header, two pointers and footer, $8+8+8+8 = 32$ bytes, already a multiple of 16. The header and footer cannot double as pointers, since they carry the size that the boundary tags need. Second point: list order is not address order (LIFO puts the most recently freed block first, wherever it sits), so the address neighbours still come from the boundary tags. A merged free neighbour must be unlinked from the list before the merged block is inserted, or the list points into the middle of a larger block.
> Ref: rules/09_malloc.md, Key concepts (Explicit free list, Boundary tags), Self-check questions; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Explicit free lists: link only the free blocks" and "Insertion policy: LIFO or address order"

## conditions

Q: While debugging an allocator that uses boundary tags, an explicit free list and immediate coalescing on every `free`, a heap checker runs after each operation. Which set of invariants should it check?
- Every payload is 16-aligned, every header equals its footer, no two adjacent blocks are both allocated, and every allocated block is on exactly one list
- Every payload is 16-aligned, every header equals its footer, no two adjacent blocks are both free, and every free block is on exactly one free list
- Every payload is 8-aligned, every header equals its footer, no two adjacent blocks are both free, and every free block is at least as large as the largest request
- Every payload is 16-aligned, every allocated header equals its footer, free blocks may be adjacent until the next `malloc`, and every block appears on some list
<!-- YW5zOjE= -->
> Conditions: each invariant is one the design promises. Alignment: `malloc` must return memory aligned for any type, 16 bytes on x86-64 (`alignof(max_align_t)`), so 8 is not enough. Header equals footer: otherwise `PREV_BLKP` jumps to a wrong address (the "stale footer" pitfall). No two adjacent free blocks: that is exactly what immediate coalescing guarantees, so a violation means a missed merge. Every free block on exactly one list, and only free blocks: a missing one is a leak of free space, a duplicate or an allocated block on the list is the next `malloc` handing out live memory. Adjacent allocated blocks are normal, and free blocks smaller than some request are normal too.
> Ref: rules/09_malloc.md, Key concepts (Boundary tags, Explicit free list), Common pitfalls; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Pitfalls: corruption far from the bug" and "Verifying it: a heap checker plus a random trace"

Q: A debugging allocator puts a metadata struct (size, magic, file, line) just before each payload and a canary just after it, and also keeps an out-of-band table of live blocks. In `dbg_free(ptr)`, which order of checks is correct, and why?
- Return on a null pointer, then confirm through the table that `ptr` is a live block, and only then read the metadata just before `ptr` and the canary; reading first would touch memory the allocator never handed out
- Read the metadata just before `ptr` first and accept the block when the magic says live, then check the canary; the table serves only the leak report, since a valid magic number already proves that `ptr` is a block
- Check the canary first, as a boundary write is the most common bug, then read the magic just before `ptr`; a null pointer is rejected as an invalid free, because the C contract makes freeing it undefined
- Confirm through the table that `ptr` is a live block, then mark it freed and hand it to the base allocator before reading the canary, so that a second free of the same pointer is caught later by its stale magic
<!-- YW5zOjA= -->
> Condition: a free is valid only for `NULL` (a legal no-op) or a live block this allocator returned. The metadata lives at `(struct meta *)ptr - 1`, which is meaningful only once `ptr` is known to be such a block; for a wild pointer it may be unmapped or belong to someone else, so the checker itself would invoke undefined behaviour or crash. Hence: null, then out-of-band lookup, then in-band metadata and canary, then unlink and release (through a quarantine of recently freed pointers, which is also what tells a double free from an invalid one). An in-band magic number alone can be forged by a stray write or left over in recycled memory, which is why the table is the authority. The last option is the pitfall the course names: once a block goes back to the base allocator, its metadata may be overwritten by free-list pointers, so a later "stale magic" check reads memory that is no longer yours.
> Ref: rules/09_malloc.md, Key concepts (Contract, Debugging allocator), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-09 deck, "Worked example 6: method — membership, not magic" and "Worked example 6: the free path (Listas/check/L09/dbg_alloc.c)"

## assumptions

Q: Allocators of the CS:APP kind work under a list of constraints: handle any sequence of requests, answer each one immediately, keep metadata in the heap, align every block, and never move an allocated block. What does the last constraint cost, and why can a C allocator not drop it?
- It costs throughput, since blocks cannot be moved into faster memory; dropping it is impossible because the hardware ties each virtual page to one physical frame for the whole life of the process
- It costs internal fragmentation, since blocks must keep their padding forever; dropping it is impossible because `realloc` is defined never to move a block, so any move would break that contract
- It costs external fragmentation, since holes cannot be closed; dropping it is possible in C, because the allocator can rewrite each pointer it finds by scanning the stack and the heap for the old address
- It costs external fragmentation, since holes cannot be closed; dropping it would allow compaction, but the allocator cannot find and update the pointers the program holds, so each one would dangle
<!-- YW5zOjM= -->
> Assumption: the program owns its pointers and may store them anywhere (locals, globals, inside other blocks, cast to integers), and the allocator sees none of them. That forces the "never move" constraint. What it costs: free holes between live blocks cannot be squeezed out, so external fragmentation can only be fought with placement and coalescing. Dropping it would allow compaction, as moving collectors in managed languages do, but there the runtime knows exactly where every pointer is. In C, a scan for the old address cannot tell a pointer from an integer that happens to equal it, which is why C collectors (CS:APP's mark-and-sweep) are conservative and never move blocks. `realloc` is allowed to move a block and returns the new address; the frame-mapping claim mixes up virtual memory with heap layout.
> Ref: rules/09_malloc.md, Key concepts (Goals in tension, Fragmentation); CS:APP3e §9.9 *Dynamic Memory Allocation*, CS:APP3e §9.10 *Garbage Collection*; Aula/class-09 deck, "Constraints on an allocator (CS:APP 9.9.3)" and "Garbage collection in one frame (CS:APP 9.10)"

Q: An optimised boundary-tag allocator keeps footers only in free blocks and stores in each header a bit saying whether the block just below it is allocated. What assumption makes dropping footers from allocated blocks safe, and what must the allocator now maintain?
- It assumes allocated blocks are never merged with a free neighbour, which holds because only `free` coalesces; nothing else changes, since each header still describes its own block
- It assumes blocks are freed in the reverse order of allocation, so the previous block is always allocated when one is freed; the bit then serves only to check that this order holds
- It assumes the previous block's footer is read only when that block is free, which is the only case that merges with it; every `malloc`, split and `free` must then update the next block's bit
- It assumes the previous block's footer is read only when that block is free, which is the only case that merges with it; the bit is set once when a block is created and never changes afterwards
<!-- YW5zOjI= -->
> Assumption: the footer exists only so that `free` can find the start of the previous block in $O(1)$, and `free` needs that only to merge with a *free* previous block (cases 3 and 4). If the header says the previous block is allocated, the footer is never read, so allocated blocks can drop it, saving 8 bytes of internal fragmentation per live block. The price is an extra invariant: the bit in each header must mirror the allocation state of the block before it, so whenever a block changes state (allocated by `malloc`, split by `place`, freed and coalesced) the following block's bit must be rewritten. A stale bit sends `coalesce` to read a footer that is really payload. No order of frees is assumed.
> Ref: rules/09_malloc.md, Key concepts (Boundary tags), Common pitfalls; CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Optimization: footers only in free blocks" and "Pitfalls: tags and edges"

## formal-results

Q: Consider four designs, all with boundary tags: an implicit list with first fit, an explicit list with LIFO insertion, an explicit list with address-ordered insertion, and segregated fits. Which statement of their per-operation costs is correct and complete?
- `malloc` searches all blocks, only free blocks, only free blocks, and about one size class; `free` is $O(1)$ in all but the address-ordered list, where insertion costs $O(\text{free blocks})$
- `malloc` searches all blocks, only free blocks, only free blocks, and about one size class; `free` is $O(1)$ in all four, since boundary tags find both neighbours with one load each
- `malloc` searches only the free blocks in all four, as allocated blocks are skipped by their bit; `free` is $O(1)$ in all but the address-ordered list, where insertion costs $O(\text{free blocks})$
- `malloc` searches all blocks, all blocks, only free blocks, and about one size class; `free` is $O(1)$ in all but the LIFO list, where insertion must first find the head in $O(\text{free blocks})$
<!-- YW5zOjA= -->
> Result: the cost of `malloc` is the length of what it walks. The implicit list walks every block, since the "next" link is `bp + size` and allocated blocks sit in the chain (skipping them by their bit still costs a visit); explicit lists walk only free blocks; segregated fits walk about one class. The cost of `free` has two parts: finding the neighbours, $O(1)$ with boundary tags in every design, and inserting into a list. LIFO and segregated insertion are $O(1)$ at the head, but address order must find the right spot, $O(\text{free blocks})$. The "all four $O(1)$" option keeps the first part and forgets the second, which is the hypothesis that matters. These counts hide the machine cost: each step is a dependent load and a possible cache miss.
> Ref: rules/09_malloc.md, Key concepts (Implicit free list, Explicit free list, Segregated fits); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Cost model: what each design pays" and "Insertion policy: LIFO or address order"

Q: Peak utilisation is $U_k = \max_{i\le k} P_i / H_k$, where $P_i$ is the live payload after request $i$ and $H_k$ the heap size after request $k$. Which statement about the bound $U_k \le 1$ is correct and complete?
- It holds for every $k$ and every allocator, because each live payload lies inside the heap, so $P_k \le H_k$; the maximum over $i$ changes nothing, as the payload $P$ never decreases
- It holds only for allocators without headers or footers, because metadata counts in $P_i$; with a header in every block, $U_k$ can exceed 1 whenever the blocks are small
- It holds for every $k$ when the heap never shrinks, since $P_i \le H_i \le H_k$ for each $i \le k$; if the heap could shrink, an old peak could exceed the current $H_k$
- It holds for every $k$ when the heap never shrinks, since $P_k \le H_k$; using the peak rather than the current payload makes $U_k$ smaller, so it only tightens the bound
<!-- YW5zOjI= -->
> Result with its hypothesis: payload must live inside the heap, so $P_i \le H_i$ at each step; the bound on the *peak* needs $H_i \le H_k$ for all $i \le k$, i.e. a heap that never shrinks, which is the CS:APP setting (freed memory usually stays mapped). Without that hypothesis, a heap that returns its top to the kernel after a peak could make $\max_{i\le k} P_i > H_k$. The "$P_k \le H_k$" options argue from the current payload, but the peak $\max_{i\le k} P_i \ge P_k$ makes $U_k$ larger, not smaller, so that step does not prove the bound; and payload does decrease when blocks are freed. Metadata is overhead counted in $H_k$, never in $P_i$, which is why headers lower $U_k$.
> Ref: rules/09_malloc.md, Key concepts (Goals in tension); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Goal 2: peak memory utilization" and "The heap in the address space"

## empirics

Q: A student wants to show that a segregated-fits allocator beats an implicit-list first-fit one. Which measurement plan matches how the course says allocators should be judged?
- Time a loop of a million `malloc(16)` and `free` pairs on each allocator and report requests per second; utilisation needs no measurement, as segregated fits approximate best fit by construction
- Count the steps each search takes on paper with the cost-model table and report the asymptotic ratio; running real traces adds timing noise that only hides the difference between the two designs
- Run both on the lab traces, on different machines to cover more hardware, and report throughput only; utilisation is the same for both, since it depends on the trace and not on the allocator
- Run both through the trace driver on the same traces and the same machine, report throughput and peak utilisation, repeat the timing runs, and keep the heap checker out of the timed builds
<!-- YW5zOjM= -->
> Method: the Malloc Lab driver replays recorded request traces and reports both goals, throughput (ops/s) and peak utilisation $U_k$, because a design can win one by losing the other. Same traces and same machine make the comparison fair; repeated timing runs control noise; the heap checker is a debugging aid that walks the whole heap and would swamp the timing. A `malloc(16)`/`free` loop is one unrepresentative trace: it reuses one block and says nothing about fragmentation. The cost-model table gives step counts, not cache misses, and the deck says not to trust it for numbers. Utilisation depends on placement, splitting and coalescing, so it differs between allocators on the same trace.
> Ref: rules/09_malloc.md, Key concepts (Goals in tension); CS:APP3e §9.9 *Dynamic Memory Allocation*; Aula/class-09 deck, "Measuring utilization: traces and the driver" and "Measuring throughput"

Q: A program links its own explicit-free-list allocator, built from the CS:APP code, that carves blocks out of its own heap area. The program writes through a pointer to a block it already freed; the write lands on that block's `succ` pointer, and a crash happens several calls later inside `malloc`. Which approach best localises the bug, and why?
- Take a backtrace at the crash inside `malloc`, since the faulting load names the corrupted list node; the frame that called `malloc` there is then the code that wrote through the freed pointer
- Run the allocator's own heap checker after every operation, which flags the corrupted list at the first call after the write; ASan misses the write, as it poisons only the system allocator's blocks
- Add a canary after each payload and check it on `free`, which reports the write once the block is freed again, since in a free block the `succ` pointer is stored in the word right after the old payload
- Rebuild with ASan, which poisons each freed block and reports the bad write itself as a heap use-after-free with the free stack, so no check inside the allocator is needed for this kind of bug
<!-- YW5zOjE= -->
> Method and its threat: free-list corruption shows up far from its cause, so the crash site and its backtrace point at an innocent caller of `malloc`. A heap checker run after every operation (aligned blocks, header equals footer, no two adjacent free blocks, every free block on exactly one list) turns "crashes later" into "fails at the first operation after the bad write", which bounds the bug to one step. The tempting ASan option is wrong here: ASan wraps the system allocator, poisoning and quarantining only the blocks its own `free` receives, while this allocator's heap is one region ASan sees as ordinary addressable memory, so the write goes unreported. As the deck puts it, when you replace `malloc`, your heap checker is the sanitizer. A canary sits after the payload and catches only overflows past its end; `succ` lives inside the old payload of a free block.
> Ref: rules/09_malloc.md, Key concepts (Explicit free list, Debugging allocator), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-09 deck, "Tools that find heap bugs" and "Pitfalls: corruption far from the bug"
