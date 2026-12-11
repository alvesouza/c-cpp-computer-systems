---
quiz: "Class 15 — Concurrency II: the memory model, atomics and parallel hardware: concepts"
tags:
  ordering: "Hardware ordering: SC, TSO and weak models"
  cpp-atomics: "C++ memory orders and volatile"
  hw-lockfree: "Coherence, false sharing, lock-free and work/span"
---

## ordering

Q: What is sequential consistency (SC)?
- All threads see one interleaving that respects each thread's program order
- Each thread sees its own writes in order, but other threads' writes in any order at all
- Every load returns the most recent store to its address in real, physical time
- Stores become visible in order, but a load may complete before an earlier store
<!-- YW5zOjA= -->
> SC means the execution looks like one global interleaving in which each thread's operations keep their program order. Hardware does not give SC for plain loads and stores.
> Letting a load complete before an earlier store is the x86-TSO relaxation, which is exactly what SC forbids.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*; Hennessy & Patterson 6e ch. 5 *Thread-Level Parallelism*

Q: Which reordering does the x86-TSO memory model allow?
- A later store becoming visible before an earlier store to another address
- A later load completing before an earlier load from another address
- A later store becoming visible before an earlier load from another address
- A load completing before an earlier store to another address is visible
<!-- YW5zOjM= -->
> Each x86 core has a store buffer, so a store can wait there while a later load to a different address completes: store→load reordering. Loads are not reordered with loads, nor stores with stores.
> Store→store reordering is allowed on weak models such as AArch64 and POWER, not on x86.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*; Hennessy & Patterson 6e ch. 5 *Thread-Level Parallelism*

Q: Thread 1 runs `x = 1; r1 = y;` and thread 2 runs `y = 1; r2 = x;` with relaxed atomics, x and y starting at 0. Which statement is correct?
- Both r1 and r2 reading 0 is impossible on x86, since stores never reorder
- Both r1 and r2 may read 0, x86 can produce it, and `seq_cst` forbids it
- Both r1 and r2 may read 0, but `acquire`/`release` already forbids it
- Both r1 and r2 may read 0 only on ARM, since x86 gives full SC ordering
<!-- YW5zOjE= -->
> This is the store-buffering litmus test: each store can sit in its core's store buffer while the following load reads the old value, so x86-TSO produces r1 == r2 == 0. Only `seq_cst` (a single total order, `mfence` or a `lock`ed instruction on x86) forbids it.
> Acquire/release does not help here: it orders a release store with later acquire loads of the *same* variable, not a store followed by a load of a different one.
> Ref: rules/15_memory-model-atomics.md, Key concepts and Code patterns; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*

## cpp-atomics

Q: What does `memory_order_relaxed` guarantee for an atomic operation?
- Ordering of all earlier writes, but no atomicity for read-modify-writes
- A single total order of all relaxed operations made by every thread
- Atomicity of that operation, with no ordering of other memory accesses
- Atomicity and acquire ordering, but no release ordering for stores
<!-- YW5zOjI= -->
> Relaxed operations are indivisible but order nothing else, which suits counters and statistics.
> Using relaxed for a flag that publishes data is a listed pitfall: the reader may see the flag and stale data.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*

Q: A producer writes `data = 42`, then stores `true` to an atomic `ready` with release; a consumer spins until an acquire load of `ready` sees `true`, then reads `data`. Why is 42 guaranteed?
- The acquire load flushes every core's cache, so the consumer sees all of memory as fresh
- The release store synchronizes-with the acquire load, so the write happens-before the read
- The release store acts as a full fence on every CPU, so no reordering is possible at all
- The atomic `ready` makes `data` atomic too, since both are defined in the same file
<!-- YW5zOjE= -->
> An acquire load that reads the value of a release store synchronizes-with it; everything sequenced before the release then happens-before everything after the acquire. That is the message-passing pattern.
> No cache flush is involved: coherence keeps caches consistent, and the guarantee comes from the ordering rule, not from flushing.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*

Q: Why is `volatile bool ready` not a correct flag for publishing data between threads?
- `volatile` makes the flag atomic, but only on x86, so the code breaks on ARM builds
- `volatile` forces every access out to DRAM, which is correct but far too slow to use
- `volatile` is fine for flags and fails only when the flag is wider than one word
- `volatile` only stops the compiler eliding accesses; it adds no atomicity or order
<!-- YW5zOjM= -->
> `volatile` is for memory-mapped I/O: the compiler must perform each access, but it creates no happens-before relation, so a race on it is still a data race. Use `std::atomic`.
> `volatile` is not atomic on any platform in the language's sense; x86's strong ordering only hides the bug.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Meyers *Effective Modern C++* Item 40

Q: On x86-64, what does an acquire load of a `std::atomic<int>` compile to?
- A plain `mov`, since TSO already gives every load acquire ordering
- A `lock`-prefixed `mov`, which drains the store buffer before loading
- An `mfence` followed by a plain `mov` from the atomic's address
- An `xchg` with the same value, which acts as a full memory fence
<!-- YW5zOjA= -->
> x86 never reorders a load with later loads or stores, so acquire loads and release stores are plain `mov`s; only `seq_cst` stores (`xchg`, or `mov` + `mfence`) and read-modify-writes (`lock` prefix) cost more.
> `xchg` is what a `seq_cst` store becomes, not an acquire load.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 5 *The C++ memory model and operations on atomic types*

## hw-lockfree

Q: Eight threads each increment their own element of a plain array `long counts[8]`. Why does this scale badly?
- The counters are not atomic, so the hardware serialises the writes with a bus lock
- The array lives on the heap, so each write must pass through the allocator's lock
- They share one cache line, so each write takes ownership and invalidates the others
- The counters are adjacent, so the prefetcher loads them into every core twice over
<!-- YW5zOjI= -->
> Under MESI a write needs the line in Modified/Exclusive state, invalidating other copies; eight counters in one 64-byte line bounce between cores although no data is logically shared. Pad each to its own line, for example `alignas(64)`.
> Plain stores take no bus lock; the cost is coherence traffic on the shared line, which is false sharing.
> Ref: rules/15_memory-model-atomics.md, Key concepts and Common pitfalls; Hennessy & Patterson 6e ch. 5 *Thread-Level Parallelism*

Q: What is the ABA problem in a lock-free stack built on compare-and-swap?
- A CAS fails forever because two threads keep swapping the values A and B
- A CAS reads A but writes B, since its compare and its swap are not atomic
- A CAS succeeds on node A but its store lands on node B, a neighbouring one
- A CAS succeeds because the value went from A to B and back to A in between
<!-- YW5zOjM= -->
> The CAS only checks that the head still equals A; if A was popped, freed and reused in the meantime, the stale `next` it installs corrupts the stack. Remedies: tagged pointers or counters, hazard pointers, epoch-based reclamation.
> A CAS is a single atomic instruction; the problem is that equal values do not mean nothing changed.
> Ref: rules/15_memory-model-atomics.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 7 *Designing lock-free concurrent data structures*

Q: A parallel computation has work $T_1$ (total operations) and span $T_\infty$ (critical path). On $P$ processors, what bounds its speedup?
- The smaller of $P$ and its parallelism $T_1/T_\infty$
- The larger of $P$ and its parallelism $T_1/T_\infty$
- The span $T_\infty$ divided by the processor count $P$
- The work $T_1$ alone, whatever the processor count $P$
<!-- YW5zOjA= -->
> Speedup cannot exceed the number of processors, nor the parallelism $T_1/T_\infty$, since the critical path must run serially; so it is bounded by $\min(P, T_1/T_\infty)$.
> Taking the larger of the two ignores that either limit alone caps the speedup.
> Ref: rules/15_memory-model-atomics.md, Learning goals and Key concepts; Williams *C++ Concurrency in Action* 1e ch. 8 *Designing concurrent code*
