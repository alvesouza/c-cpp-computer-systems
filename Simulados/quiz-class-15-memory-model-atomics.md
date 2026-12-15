---
quiz: "Class 15 — Concurrency II: the memory model, atomics and parallel hardware: concepts"
tags:
  foundations: "Foundations: coherence, consistency and what a data race lets the compiler assume"
  ordering: "Memory orders, fences and volatile"
  hardware: "Coherence costs: false sharing and spinlocks"
  lockfree-span: "Lock-free stacks and work/span"
  testing: "Testing ordering bugs: litmus tests and TSan"
---

## foundations

Q: A multicore machine implements MESI correctly, so its caches are coherent. Which statement about what coherence guarantees, and what it leaves to the memory consistency model, is correct?
- Coherence gives one order of writes for each location and across locations, so a coherent machine is sequentially consistent; consistency models matter only to compilers
- Coherence gives all cores one order of the writes to each single location; when a write to x becomes visible relative to accesses to y is the consistency model's job
- Coherence gives one order of writes only for atomic objects, while plain variables may be seen in different write orders by different cores; consistency covers the atomics
- Coherence makes every write visible to all cores at the instant it executes, so the store buffer is part of coherence; consistency covers only the compiler's reorderings
<!-- YW5zOjE= -->
> Definitions: coherence is about one location (all cores agree on a single order of its writes, and a read returns the latest one in that order); consistency, the memory model, is about different locations. The two are independent: an x86 machine is coherent through MESI, yet its store buffers let a later load pass an earlier store to another address, so the store-buffering test returns 0 and 0, which SC forbids. That is why coherence alone cannot justify a cross-variable argument such as message passing or Peterson's algorithm.
> The tempting "coherent, hence SC" answer is the misconception the deck lists: coherence orders writes per location only, and the store buffer sits before the coherent caches, outside the protocol.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Coherence (MESI), Sequential consistency, x86-TSO); Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism*; Aula/class-15 deck, "Coherence vs.\ consistency (H&P 6e ch.~5)" and "Misconceptions"

Q: g++ 15.2 at -O2 compiles `void wait_plain() { while (!ready_plain) { } }`, where `ready_plain` is a plain global `bool` that another thread is meant to set, to a single `ret`. Which reasoning from the C++ memory model justifies this?
- A concurrent write to `ready_plain` would be a data race, hence UB, so the compiler may assume the flag never changes; an endless side-effect-free loop is UB too, so it may assume the loop ends
- A plain `bool` load is already atomic on x86, so the compiler may hoist it out of the loop as it does for atomics; the `ret` is fine because TSO makes the other thread's store visible before the call
- The compiler sees that `ready_plain` is zero-initialized and folds the loop away; declaring it `volatile` is the fix the model requires, since `volatile` makes its accesses ordered between threads
- The optimizer may delete the loop only because of a bug in g++ 15.2 at -O2; the C++ model requires every load of a global that another thread writes to be performed, exactly as at -O0
<!-- YW5zOjA= -->
> Definition at work: a data race is two conflicting accesses, at least one non-atomic, not ordered by happens-before, and a program with one has undefined behaviour. The compiler therefore optimizes as if the program were race-free: no other thread can write `ready_plain` during the loop, the load can be done once, and a side-effect-free loop that never ends is itself undefined, so it may assume the loop finishes at once. The `std::atomic<bool>` version with an acquire load re-reads the flag every iteration, because the model now allows another thread to write it.
> The `volatile` answer is the tempting one: `volatile` would keep the loads, but it creates no happens-before, so concurrent access is still a data race in C++; the fix is `std::atomic`.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model, `volatile` is not atomic); Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Problem 1: a flag loop that the compiler deletes (real g++ 15.2 -O2)" and "Data races and happens-before (C11/C++11)"

## ordering

Q: What does `memory_order_relaxed` guarantee for an atomic operation?
- Ordering of all earlier writes, but no atomicity for read-modify-writes
- A single total order of all relaxed operations made by every thread
- Atomicity of that operation, with no ordering of other memory accesses
- Atomicity and acquire ordering, but no release ordering for stores
<!-- YW5zOjI= -->
> Relaxed operations are indivisible and each location has a single modification order, so a relaxed `fetch_add` counter never loses an increment; but they order no other memory access, which suits counters and statistics.
> A single total order is what `seq_cst` adds, not relaxed. Using relaxed for a flag that publishes data is a listed pitfall: the reader may see the flag and stale data.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model), Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "relaxed is for counters, not for flags"

Q: Why is `volatile bool ready` not a correct flag for publishing data between threads?
- `volatile` makes the flag atomic, but only on x86, so the code breaks on ARM builds
- `volatile` forces every access out to DRAM, which is correct but far too slow to use
- `volatile` is fine for flags and fails only when the flag is wider than one word
- `volatile` only stops the compiler eliding accesses; it adds no atomicity or order
<!-- YW5zOjM= -->
> `volatile` is for memory-mapped I/O and signal-handler cases: the compiler must perform each access, but it emits no barrier (a `volatile int` load is a plain `mov`), does not order the surrounding non-volatile accesses and creates no happens-before relation, so concurrent access is still a data race. Use `std::atomic`.
> `volatile` is not atomic on any platform in the language's sense; x86's strong ordering only hides the bug.
> Ref: rules/15_memory-model-atomics.md, Key concepts (`volatile` is not atomic); Meyers *Effective Modern C++* Item 40; Aula/class-15 deck, "volatile is not atomic"

Q: Peterson's mutual exclusion, written with `std::atomic` release stores and acquire loads, lets both threads into the critical section on an x86-64 machine. Which change restores mutual exclusion, and why?
- Make the wait loop's loads `relaxed` and keep the release stores, since the release order alone keeps each thread's `interested` store visible before its wait loop reads
- Put a `seq_cst` fence between the stores and the wait loop, or make every access `seq_cst`, since the bug is a store passing a later load, which only `seq_cst` orders
- Declare `turn` and `interested` `volatile` as well, since `volatile` makes the compiler emit every access in program order, which is all that Peterson's correctness proof assumes
- Use `acq_rel` on the stores and the loads, since combining both halves orders every access around them and yields the single total order that Peterson's proof relies on
<!-- YW5zOjE= -->
> Peterson's entry protocol is the store-buffering pattern: each thread stores to its own flag, then loads the other's. Release only keeps earlier accesses before a store, and acquire only keeps later accesses after a load; neither stops a later load from passing an earlier store, which is exactly what x86's store buffer does. `seq_cst` adds one total order of all `seq_cst` operations, and a `seq_cst` fence between the store and the load restores store→load order (g++ emits `lock or [rsp], 0`). Measured on the deck's machine: release/acquire gave violations, `seq_cst` gave 0.
> The `acq_rel` answer is tempting, but `acq_rel` applies to read-modify-writes and still provides no single total order; it is no stronger than release plus acquire for this pattern.
> Ref: rules/15_memory-model-atomics.md, Key concepts (x86-TSO, C/C++ model); Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Fences" and "Worked example 5: the TSO execution"

## hardware

Q: Eight threads each increment their own element of a plain array `long counts[8]`. Why does this scale badly?
- The counters are not atomic, so the hardware serialises the writes with a bus lock
- The array lives on the heap, so each write must pass through the allocator's lock
- They share one cache line, so each write takes ownership and invalidates the others
- The counters are adjacent, so the prefetcher loads them into every core twice over
<!-- YW5zOjI= -->
> There is no data race, since each thread writes its own element, but the 64 bytes form one cache line. Under MESI a write needs the line in Modified or Exclusive state, so every increment invalidates the other seven copies and the line ping-pongs: false sharing. Fix: one line per thread (`alignas(64)`), or count in a local variable and store once.
> Plain stores take no bus lock; the cost is coherence traffic on the shared line.
> Ref: rules/15_memory-model-atomics.md, Key concepts (False sharing, Coherence (MESI)), Common pitfalls; Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism*; Aula/class-15 deck, "False sharing" and "Exercise 4 — answer"

Q: A spinlock that loops on `locked.exchange(true)` (test-and-set) slows down sharply as waiting threads are added, while one that first spins on `locked.load()` (test-and-test-and-set) does not. Why?
- Each `exchange` is a write, so every attempt takes the line in M and invalidates the other waiters; a load spin keeps the line in S
- Each `exchange` sleeps in the kernel when the lock is held, so waiters pay a context switch; a load spin stays in user space throughout
- Each `exchange` uses `seq_cst` order, which flushes every cache to DRAM; a load spin uses relaxed order and reads only the store buffer
- Each `exchange` can fail spuriously under contention, so waiters retry many times; a load spin never fails and needs fewer attempts
<!-- YW5zOjA= -->
> An `exchange` is a read-modify-write, a locked instruction that needs the line exclusively, so every waiter's attempt steals it in M and the line ping-pongs even while the lock stays held. Spinning on a load keeps a Shared copy in every waiter's cache; traffic happens only when the holder releases the lock.
> No cache is flushed to DRAM by any memory order: the cost is coherence traffic between caches, not memory writes.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Coherence (MESI)), Common pitfalls; Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism*; Aula/class-15 deck, "A spinlock: test-and-test-and-set" and "Pitfalls: performance"

## lockfree-span

Q: What is the ABA problem in a lock-free stack built on compare-and-swap?
- A CAS fails forever because two threads keep swapping the values A and B
- A CAS reads A but writes B, since its compare and its swap are not atomic
- A CAS succeeds on node A but its store lands on node B, a neighbouring one
- A CAS succeeds because the value went from A to B and back to A in between
<!-- YW5zOjM= -->
> CAS compares values, not histories: if A was popped, B freed and A pushed back meanwhile, the stale `next` it installs points to a node the stack no longer owns. Remedies: a tagged pointer (a version counter bumped on every CAS), hazard pointers, or epoch-based reclamation.
> A CAS is a single atomic instruction (`lock cmpxchg` on x86); the problem is that equal values do not mean nothing changed.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Lock-free); Williams *C++ Concurrency in Action* 2e Ch. 7 *Designing lock-free concurrent data structures*; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 10 *Queues, memory management, and the ABA problem*; Aula/class-15 deck, "Pop and the ABA problem" and "Fixing ABA: tags and safe reclamation"

Q: A parallel sum adds $n$ numbers by divide and conquer: split the array in halves, sum the halves in parallel, then add the two results. Modelled as a DAG of unit additions, what are its work $T_1$ and span $T_\infty$?
- $T_1 = \Theta(n \log n)$ and $T_\infty = \Theta(\log n)$
- $T_1 = \Theta(n)$ and $T_\infty = \Theta(\log n)$
- $T_1 = \Theta(n)$ and $T_\infty = \Theta(n)$
- $T_1 = \Theta(\log n)$ and $T_\infty = \Theta(1)$
<!-- YW5zOjE= -->
> Work counts every addition: the tree of sums has $n-1$ of them, so $T_1 = \Theta(n)$. Span is the longest dependency path, one addition per level of a tree of depth $\log_2 n$, so $T_\infty = \Theta(\log n)$ and the parallelism $T_1/T_\infty$ grows like $n/\log n$.
> The $\Theta(n \log n)$ work answer counts $n$ additions per level, but the levels shrink geometrically ($n/2 + n/4 + \dots$), so the total stays linear.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Work/span); MIT 6.172 L6–L8; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 16 *Scheduling and work distribution*; Aula/class-15 deck, "Work and span (MIT 6.172 L7–L8)" and "Worked example 6: work, span and the greedy bound"

## testing

Q: A message-passing program publishes a plain `int` through an atomic flag written with a `relaxed` store. On an x86-64 laptop it printed 0 stale reads in many runs, yet ThreadSanitizer reports a data race. Which reading is correct?
- TSan is wrong here: it flags every relaxed operation as a race, while the hardware result shows the program is correct on x86 and needs a fix only on ARM
- TSan simulates a weak ARM-like CPU, so it reports the stale reads AArch64 would show; on x86 the relaxed store is correct, because it compiles to an `xchg`
- TSan tracks happens-before as the C++ model defines it, and a relaxed store gives no synchronizes-with edge; x86 hides the bug because TSO keeps stores in order
- TSan measures the timing between the two threads' accesses, so it reports a race only because its instrumentation slows the producer; plain runs show the truth
<!-- YW5zOjI= -->
> TSan instruments every access and tracks happens-before with vector clocks, so it checks the language model, not the CPU: with a relaxed store there is no synchronizes-with edge, the two accesses to the plain `int` are unordered, and that is a data race. On x86 both the relaxed and the release store are a plain `mov` and TSO keeps stores in order, so the bug stays latent; tests can show a bug exists, while correctness comes from a happens-before argument.
> TSan does not simulate any hardware, and a relaxed store on x86 is a plain `mov`; `xchg` is what a `seq_cst` store becomes.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model), Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "ThreadSanitizer and other tools (described)" and "Litmus testing: method and threats"
