---
quiz: "Class 15 — Concurrency II: the memory model, atomics and parallel hardware: foundations"
tags:
  foundations: "Foundations: happens-before and the SC-DRF guarantee"
  formal-setup: "Formal setup: hardware orderings and MESI"
  conditions: "Conditions: release/acquire pairing and CAS loops"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: seq_cst and lock-freedom"
  empirics: "Litmus tests and false-sharing measurements"
---

## foundations

Q: A producer runs (1) `data = 42;` on a plain `int`, then (2) `ready.store(true, release)`; a consumer runs (3) an acquire load of the atomic `ready` that reads `true`, then (4) reads `data`. Writing sb, sw and hb for sequenced-before, synchronizes-with and happens-before, which statement is correct?
- (1) sb (2), and (2) sw (3) whenever (3) runs after (2) in time, and (3) sb (4); so (1) hb (4) with any order on the load, since the release store alone publishes `data`
- (1) sb (2) and (3) sb (4); sw needs only that both accesses to `ready` be atomic, so with relaxed on both sides (1) still hb (4), and the read of `data` returns 42
- (1) sb (2), (2) sw (3) because an acquire load reads the release store's value, and (3) sb (4); so (1) hb (4); with a relaxed load the chain breaks and `data` races
- (1) sb (2), (2) sw (3) because an acquire load reads the release store's value, and (3) sb (4); (1) hb (4) holds on x86 only, where TSO keeps the stores in order
<!-- YW5zOjI= -->
> Definitions: sb is program order within a thread; sw links a release store to an acquire load that reads the value it stored (likewise unlock to lock, thread create and join); hb is the transitive closure of the two. Condition: sw needs both halves of the pair and the load must read that store's value; "later in time" is not a relation the model knows. Result: (1) hb (4), so the read sees 42, and the two accesses to `data` are ordered, so there is no data race. With a relaxed load there is no sw edge, the plain accesses to `data` are unordered, and the program has a data race (undefined behaviour). The guarantee comes from the language model and holds on every architecture; x86 only makes the bug harder to see.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model), Code patterns; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "The C++ (and C11) memory model" and "Proposition: release/acquire message passing is correct"

Q: A program's threads share plain variables and `std::atomic` objects. Which statement correctly connects the model's definition of a data race, the hypotheses of the SC-DRF guarantee and what it delivers?
- A data race is a pair of conflicting non-atomic accesses not ordered by happens-before; if there is none and every atomic uses `seq_cst`, each execution behaves as one interleaving in program order
- A data race is any pair of conflicting accesses, atomic or not, that run at the same time; if there is none, each execution behaves as one interleaving in program order, whatever orders atomics use
- A data race is a pair of conflicting non-atomic accesses not ordered by happens-before; if there is none, each execution behaves as one interleaving in program order, whatever orders atomics use
- A data race is a pair of conflicting non-atomic accesses not ordered by happens-before; if every atomic uses `seq_cst`, each execution behaves as one interleaving in program order, races or not
<!-- YW5zOjA= -->
> Definition: a data race needs conflicting accesses (same location, different threads, at least one write), at least one non-atomic, with no happens-before between them; atomics never race with each other, and "at the same time" plays no role. Result (SC-DRF): a program with no data races whose atomics are all `seq_cst` behaves sequentially consistently. Both hypotheses matter: with weaker orders a race-free program can still show non-SC outcomes (store buffering with acquire/release returns 0 and 0), and with a data race there is no guarantee at all, since the behaviour is undefined. That is why the course says default to `seq_cst` and weaken only with a happens-before argument.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Sequential consistency, C/C++ model); Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Data races and happens-before (C11/C++11)" and "Why release/acquire cannot fix the SB test"

## formal-setup

Q: Hardware may let a later access to one location become visible before a preceding access to another, in four combinations: load→load, load→store, store→store and store→load. Which description of SC, x86-TSO and weak models (AArch64, POWER), and of the litmus test separating each pair, is correct?
- SC forbids all four; TSO allows only load→load; weak models allow all four; store buffering separates SC from TSO and message passing separates TSO from weak models
- SC forbids all four; TSO allows only store→load; weak models allow all four; message passing separates SC from TSO and store buffering separates TSO from weak models
- SC forbids all four; TSO allows store→load and store→store; weak models allow all four; store buffering separates SC from TSO and message passing separates TSO from weak
- SC forbids all four; TSO allows only store→load; weak models allow all four; store buffering separates SC from TSO and message passing separates TSO from weak models
<!-- YW5zOjM= -->
> Definitions: SC means the result equals some interleaving with each thread in program order, so no reordering is visible. x86-TSO adds a store buffer per core: a later load can read memory while an earlier store to another address still waits, so only store→load is relaxed. Weak models reorder all four unless a barrier, an acquire/release instruction or a dependency forbids it. The litmus tests follow: store buffering (each thread stores, then loads the other variable) can return 0 and 0 only if a load passes a store, so it separates SC from TSO. Message passing (store data, store flag; load flag, load data) needs store→store or load→load reordering to fail, which TSO forbids and weak machines allow.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Sequential consistency, x86-TSO, Weak ordering); Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism*; Aula/class-15 deck, "Hardware memory models" and "Litmus tests: the store-buffering (SB) test"

Q: Under MESI, cores 0 and 1 both hold one cache line in state Shared. Core 1 then writes a byte of the line, and afterwards core 0 reads it. Which sequence of states and transfers is correct?
- Core 1 writes in place from S, since its copy is up to date; both copies stay in S, and core 0's read hits and sees the new value, because coherence keeps all copies equal
- Core 1 sends a read-for-ownership, core 0's copy becomes I and core 1's becomes M; core 0's read then misses and gets the line from core 1, and both copies end in S
- Core 1 sends a read-for-ownership, core 0's copy becomes I and core 1's becomes E; core 0's read then misses and gets the line from memory, which is still up to date
- Core 1 writes and marks its copy M, while core 0 keeps its copy in S until it evicts it; core 0's read then hits and returns the old value, which coherence permits
<!-- YW5zOjE= -->
> Definition: M means the only copy, dirty; E the only copy, clean; S possibly several clean copies; I no valid copy. Condition for a write: the writer must hold the line in M or E, so from S it sends a read-for-ownership that invalidates every other copy, and after the write its copy is M (dirty, so memory is stale, which rules out E). Core 0's next read misses; core 1 supplies the line (writing it back), and both end in S. A stale S copy surviving a write would break coherence, which promises one order of writes per location that every core observes. This round trip is the ping-pong that makes shared written lines, contended atomics and false sharing slow.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Coherence (MESI)); Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism*; Aula/class-15 deck, "MESI: four states per cache line" and "MESI, step by step: two cores and one line"

## conditions

Q: A producer writes a plain `int data`, then stores `true` to a `std::atomic<bool> ready`; a consumer loads `ready` in a loop until it reads `true`, then reads `data`. For which memory orders on the store and the load is the read of `data` race-free and guaranteed to see the write?
- A release store with an acquire load, or `seq_cst` on both; with `relaxed` on either side there is no synchronizes-with, so `data` is raced on, even on x86
- A release store with a `relaxed` load, since the release alone keeps the write of `data` before the store; the load's order matters only on weak machines such as ARM
- Any pair where at least one side is acquire or release; the other side may be `relaxed`, since synchronizes-with needs one ordered access in each pair
- A `relaxed` store and a `relaxed` load inside a loop, since the loop waits until `true` arrives and atomics never race; orders only matter for counters
<!-- YW5zOjA= -->
> Condition: a synchronizes-with edge needs a release (or stronger) store and an acquire (or stronger) load that reads the value stored; `seq_cst` includes both. Each half does one job: release keeps earlier accesses before the store, acquire keeps later accesses after the load. Drop either and the compiler or a weak CPU may move the read of `data` before the flag load, or the write of `data` after the flag store; the plain accesses are then unordered, which is a data race and undefined behaviour. The atomics on `ready` themselves never race, which is the trap in the relaxed-loop answer: the flag is fine, but nothing is published through it.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model), Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Message passing with release/acquire" and "memory_order: guarantees and machine code"

Q: A lock-free stack's `push` allocates node `n`, sets `n->next` to the current head, then loops on `head.compare_exchange_weak(n->next, n, release, relaxed)` until it succeeds. Which statement of why this loop is correct is right?
- On failure the CAS leaves `n->next` unchanged, so the loop must re-read `head` itself; spurious failure cannot happen on x86, and release on success is needed only on ARM
- On failure the CAS loads the current head into `n->next`, so a retry links to the new top; `_weak` must become `_strong`, since a spurious failure would push `n` twice
- On failure the CAS loads the current head into `n->next`, so a retry links to the new top; a spurious failure costs one iteration, and release on success publishes `n`'s fields
- On failure the CAS loads the current head into `n->next`, so a retry links to the new top; relaxed on success is enough, since the CAS is a locked instruction ordering everything
<!-- YW5zOjI= -->
> Conditions: `compare_exchange(expected, desired)` stores `desired` only if the object still equals `expected`, and otherwise copies the current value into `expected`. Passing `n->next` as `expected` therefore re-links the node on every failure, so success means `n` was installed on top of exactly the head it points to. `_weak` may fail spuriously (it maps to LL/SC on ARM) but a failure stores nothing, so the loop just retries. Release on success is what makes the node's fields visible to a thread that acquires `head` and follows the pointer. On x86 the `lock cmpxchg` happens to be a full barrier, but the language model, which also binds the compiler, gives relaxed no ordering.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Lock-free); Williams *C++ Concurrency in Action* 2e Ch. 7 *Designing lock-free concurrent data structures*; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 11 *Stacks and elimination*; Aula/class-15 deck, "Compare-and-swap and a lock-free push"

## assumptions

Q: A developer argues that on x86-64 acquire and release are free and a `relaxed` publication flag behaves the same, because TSO never reorders loads with loads or stores with stores. What does TSO actually buy, and what breaks in that argument?
- It buys acquire/release semantics for every plain access, in hardware and in the compiler alike; so the relaxed flag is correct on x86 and fails only after porting to ARM
- It buys acquire/release in hardware, so they compile to a plain `mov`; but the compiler may still reorder relaxed accesses, and on AArch64 the relaxed flag can fail too
- It buys sequential consistency for every plain access, so even `seq_cst` stores compile to a plain `mov`; the relaxed flag works on x86 and fails only on weak models
- It buys nothing for atomics, since x86 reorders all four combinations as weak machines do; the relaxed flag fails on x86 exactly as often as it does on AArch64
<!-- YW5zOjE= -->
> Assumption: the hardware is TSO. What it buys: plain loads already have acquire semantics and plain stores release semantics, so acquire loads and release stores compile to `mov` and cost nothing extra; only store→load needs a barrier, which is why a `seq_cst` store becomes `xchg` (or `mov` plus `mfence`). What breaks: the memory orders also constrain the compiler on every architecture, so a relaxed flag lets the compiler move the data accesses across it, and the program has a data race regardless of the CPU. On AArch64 the hardware reorders too. Testing only on x86 hides exactly this class of bug.
> Ref: rules/15_memory-model-atomics.md, Key concepts (x86-TSO, Cost on x86), Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "What g++ 15.2 emits on x86-64 (real -O2 output)" and "Pitfalls: ordering"

Q: Work–span analysis models a parallel computation as a DAG of unit-cost tasks, with work $T_1$ (total tasks) and span $T_\infty$ (longest path), run by a greedy scheduler on $P$ cores. What do these assumptions buy, and what does the model leave out?
- They buy an exact running time $T_P = T_1/P$ on any machine; the model leaves out only thread-creation overhead, a constant that a large $T_1$ amortizes away
- They buy only the lower bounds $T_P \ge T_1/P$ and $T_P \ge T_\infty$; the greedy assumption adds nothing, since every scheduler reaches the same $T_P$
- They buy an upper bound $T_P \le T_1/P + T_\infty$ valid whatever memory traffic the tasks cause, since unit cost per task already counts every cache miss
- They buy the greedy upper bound $T_P \le T_1/P + T_\infty$ beside the lower bounds; the model ignores memory, so coherence traffic and false sharing cost extra
<!-- YW5zOjM= -->
> Assumptions: unit-cost tasks and a dependency DAG give the lower bounds $T_P \ge T_1/P$ (only $P$ tasks per step) and $T_P \ge T_\infty$ (the longest path is sequential); a greedy scheduler, which never idles a core while a task is ready, adds the upper bound $T_P \le T_1/P + T_\infty$, so speedup is near-linear while $P \ll T_1/T_\infty$. A non-greedy scheduler can leave cores idle, so the greedy assumption is what buys the upper bound. What the model leaves out: memory. Unit cost hides cache misses, coherence traffic on shared lines and false sharing, which is why measured speedup falls short of the bound.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Work/span); MIT 6.172 L6–L8; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 16 *Scheduling and work distribution*; Aula/class-15 deck, "Work and span (MIT 6.172 L7–L8)" and "Proposition: the bounds on T_P"

## formal-results

Q: In the store-buffering test, thread 1 runs `x.store(1); r1 = y.load();` and thread 2 runs `y.store(1); r2 = x.load();` on atomics x and y that start at 0. Which statement of what each memory order guarantees about the outcome r1 = r2 = 0 is correct and complete?
- With `seq_cst` it is forbidden, and with acquire/release it is forbidden too, because each store is released before the other thread's acquire load reads
- With `seq_cst` it is allowed on x86, because TSO lets each load pass its own earlier store; only an explicit `mfence` in the source code can forbid it
- With `seq_cst` it is forbidden, and with `relaxed` it is allowed; acquire/release forbids it as well on x86, where a load can never pass a store
- With `seq_cst` it is forbidden, by the single total order of all `seq_cst` operations; with acquire/release or `relaxed` it is allowed, and x86 shows it
<!-- YW5zOjM= -->
> Result: `seq_cst` adds to acquire/release a single total order of all `seq_cst` operations consistent with program order; in it one store comes first, so the other thread's later load sees 1, and 0 and 0 is impossible. Acquire/release only orders accesses around a synchronizes-with edge, and here each load reads the initial value, not the other thread's store, so no edge forms and 0 and 0 is allowed. On x86 a release store is a plain `mov` that waits in the store buffer while the acquire load passes it, so the outcome actually shows up. The compiler emits `xchg` (or `mov` plus `mfence`) for the `seq_cst` store, so no explicit fence is needed in the source.
> Ref: rules/15_memory-model-atomics.md, Key concepts (C/C++ model, Cost on x86), Code patterns; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Why release/acquire cannot fix the SB test" and "Store buffers: how x86 produces r1 = r2 = 0"

Q: Which statement of the lock-free progress guarantee is correct and complete?
- Every thread completes its operation within a bounded number of its own steps, whatever the others do; so a lock-free stack is never slower than one guarded by a mutex
- At every point some thread completes an operation within a finite number of steps, even if other threads are suspended; one thread may still retry forever under contention
- No thread ever blocks in the kernel, because no mutex is used; so any structure built only from atomics, a spinlock included, is lock-free under this definition
- Some thread completes an operation within a finite number of steps provided no thread is suspended mid-operation; a suspended thread may stall all the others
<!-- YW5zOjE= -->
> Result: lock-free means system-wide progress: whatever the scheduler does, including suspending any thread mid-operation, some thread finishes an operation in finitely many steps. In a CAS loop, a CAS fails only because another thread's CAS succeeded. The quantifiers matter: "some thread", not every thread, so an individual thread can starve under contention (the per-thread bound is the stronger wait-free property); and "even if others are suspended", which is exactly what a spinlock fails, since a descheduled holder stalls every waiter. Nothing in the guarantee is about speed: every failed CAS is a wasted line transfer, and a mutex often wins.
> Ref: rules/15_memory-model-atomics.md, Key concepts (Lock-free); Williams *C++ Concurrency in Action* 2e Ch. 7 *Designing lock-free concurrent data structures*; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 3 *Concurrent objects*; Aula/class-15 deck, "Progress guarantees" and "A spinlock: test-and-test-and-set"

## empirics

Q: A lab runs the store-buffering litmus test (each thread stores 1 to its own atomic, then loads the other's; both start at 0) many times with `relaxed` and with `seq_cst` orders, counting r1 = r2 = 0 outcomes. Which reading of the counts is correct?
- On x86, `relaxed` shows some r1 = r2 = 0 outcomes and `seq_cst` none; a zero count says nothing about other machines, and threads must start together or it rarely shows
- On x86, `relaxed` never shows r1 = r2 = 0, since TSO forbids it; only ARM shows it, and a zero count over a million trials proves the `relaxed` version correct on that machine
- On x86, `relaxed` and `seq_cst` give the same counts, since both compile to a plain `mov`; differences appear only on ARM, where `seq_cst` stores turn into `stlr` instructions
- On x86, `seq_cst` shows a few r1 = r2 = 0 outcomes that shrink with more trials; a nonzero count under `seq_cst` means the compiler is buggy, so the test is rerun at -O0
<!-- YW5zOjA= -->
> Method: the litmus test turns a model claim into a count. TSO allows 0 and 0 for relaxed (and acquire/release) because each store waits in the store buffer, so x86 does produce it; `seq_cst` stores compile to `xchg`, which drains the buffer, so the count is 0. Threats: the window is a few cycles, so threads must be released together (spin on a shared start flag), and the count depends on the machine, which is why the lab reports it per machine. A count of 0 is not proof: "it passed a million runs" is no evidence for an ordering argument, and the model, not one CPU, defines what may happen; TSan checks the language model, not the CPU.
> Ref: rules/15_memory-model-atomics.md, Code patterns, Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*; Aula/class-15 deck, "Running a litmus test (real output, this machine)" and "Litmus testing: method and threats"

Q: To show false sharing, a student times 8 threads, each incrementing its own counter many times, once with the counters packed in `long n[8]` and once with each counter in an `alignas(64)` struct. Which setup makes the comparison sound?
- Use plain `long` increments built at -O2 and compare total times; the packed layout is slower by a fixed factor on every machine, and that factor is the false-sharing cost to report
- Use one thread for both layouts so scheduling noise cancels; false sharing then shows up as a slower packed run, because one core still bounces the line between its own caches
- Make each increment a real memory write, such as a relaxed atomic; report the padded/packed throughput ratio at the core count, and confirm with `perf c2c`
- Use relaxed atomic increments and report the packed/padded ratio at one thread only, since with more threads the coherence traffic adds noise that hides the false-sharing effect
<!-- YW5zOjI= -->
> Method: false sharing needs different cores writing different variables on one line, so the effect appears only with several threads on several cores, and each increment must actually reach memory; at -O2 a plain loop counter can be kept in a register and written once, and then neither layout shows any traffic. Report the throughput ratio of padded to packed at the machine's core count (the lab's measurable output), and check the line size, 64 bytes on current x86-64 parts (`std::hardware_destructive_interference_size` where the library provides it). `perf c2c` attributes cache-to-cache transfers to the line and the fields involved. The coherence traffic is the effect being measured, not noise, and one thread cannot share a line with itself.
> Ref: rules/15_memory-model-atomics.md, Key concepts (False sharing, Coherence (MESI)), Common pitfalls; U. Drepper, "What Every Programmer Should Know About Memory" §6; Aula/class-15 deck, "False sharing" and "Measuring contention and false sharing"
