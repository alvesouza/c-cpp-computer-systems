# Unit 15 - Concurrency II: the memory model, atomics and parallel hardware

> **Class** - 15 (deck: Aula/class-15/class-15-memory-model-atomics.pdf; lab: Labs/lab-15-memory-model-atomics/)
> **Main book** - Williams *C++ Concurrency in Action* 2e Ch. 5 *The C++ memory model and operations on atomic types*, Ch. 7 *Designing lock-free concurrent data structures*, Ch. 8 *Designing concurrent code*
> **Other refs** - Gustedt *Modern C* Ch. 19 *Atomic access and memory consistency*; Meyers *Effective Modern C++* Item 40 (`std::atomic` for concurrency, `volatile` for special memory); Hennessy & Patterson 6e Ch. 5 *Thread-Level Parallelism* (coherence, consistency); Andrist & Sehr *C++ High Performance* 2e Ch. 11 *Concurrency*; Zhirkov *Low-Level Programming* Ch. 17 *Multithreading*; Love *LKD* 3e Ch. 9–10 (kernel synchronization); U. Drepper, "What Every Programmer Should Know About Memory" §6 (free: https://people.freebsd.org/~lstewart/articles/cpumemory.pdf); cppreference `std::memory_order` (https://en.cppreference.com/w/cpp/atomic/memory_order); MIT 6.172 L6–L8, L16 *Nondeterministic Programming*, L17 *Synchronization without Locks*; Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 3 *Concurrent objects*, Ch. 10 *Queues, memory management, and the ABA problem*, Ch. 11 *Stacks and elimination*, Ch. 16 *Scheduling and work distribution*, App. B *Hardware basics*; McKenney *perfbook* Ch. 9 *Deferred Processing*, Ch. 15 *Advanced Synchronization: Memory Ordering*, App. C *Why Memory Barriers?*
> **Model course** - MIT 6.172 (Fall 2018, OCW) lectures above and HW10 *Data Synchronization*, HW4 *Cilk & Reducers*; Columbia W4995 bonus lecture (false sharing, atomics, release/acquire); Harvard CS 61 Unit 6 (atomics in Test 5)

---
## Learning goals

- Define sequential consistency, x86 TSO and weak (ARM) ordering, and give the litmus test that separates each.
- Use `std::atomic`/`_Atomic` with `memory_order_relaxed`, `acquire`/`release`, `acq_rel` and `seq_cst`, and justify each choice with a happens-before argument.
- Explain cache coherence (MESI), why atomics on a shared line are slow under contention, and false sharing.
- Implement a spinlock and a lock-free stack; explain ABA and one remedy.
- Analyse parallel work with work/span: $T_1$, $T_\infty$, parallelism $T_1/T_\infty$, and the greedy bound $T_P \le T_1/P + T_\infty$.

## Key concepts

- **Sequential consistency (SC).** All threads see one interleaving consistent with program order. Hardware does not give SC for plain loads/stores.
- **x86-TSO.** Each core has a store buffer: a later load may complete before an earlier store to a different address becomes visible (store→load reordering). Loads are not reordered with loads, stores not with stores. `mfence` or a `lock`-prefixed instruction drains the buffer.
- **Weak ordering (AArch64, POWER).** Loads and stores to different addresses may be reordered in all four combinations; barriers (`dmb`) or acquire/release instructions (`ldar`/`stlr`) restore order.
- **C/C++ model.** Programs without data races behave as if SC (the "SC-DRF" guarantee) when all atomics use `seq_cst`. Weaker orders trade guarantees for speed:
  - `relaxed`: atomicity only, no ordering (counters, statistics).
  - `release` store + `acquire` load reading that value: the store *synchronizes-with* the load, so everything before the release *happens-before* everything after the acquire (message passing).
  - `seq_cst`: acquire/release plus a single total order of all `seq_cst` operations (needed for store-buffering patterns such as Dekker/Peterson).
- **Cost on x86.** Acquire loads and release stores compile to plain `mov`; a `seq_cst` store compiles to `xchg` (or `mov` + `mfence`); read-modify-write ops use `lock` prefixes. On AArch64 they become `ldar`/`stlr`/LSE atomics. Check in Compiler Explorer.
- **`volatile` is not atomic.** It prevents the compiler from eliding accesses (for memory-mapped I/O); it gives no atomicity and no inter-thread ordering.
- **Coherence (MESI).** Lines are Modified/Exclusive/Shared/Invalid per core; a write needs exclusive ownership, invalidating other copies. Contended atomics bounce the line between cores.
- **False sharing.** Independent variables written by different threads on the same cache line (often 64 bytes; `std::hardware_destructive_interference_size`) cause coherence traffic with no logical sharing. Fix: pad/align per-thread data.
- **Lock-free.** Some thread always makes progress; built on compare-and-swap (`compare_exchange_weak`). **ABA:** a CAS succeeds because the value went A→B→A meanwhile; remedies are tagged pointers/counters, hazard pointers, or epoch-based reclamation. Memory reclamation is the hard part.
- **Work/span.** Work $T_1$ (total ops), span $T_\infty$ (critical path). Speedup is bounded by $\min(P, T_1/T_\infty)$. Reducers (Cilk) give each strand a private view and combine them, avoiding contention.

## Common pitfalls

- Using `relaxed` for a flag that publishes data: the reader may see the flag and stale data (on ARM, and in the compiler's view on any platform).
- Testing ordering bugs only on x86, whose TSO hides most of them; test on ARM or reason from the model.
- A spinlock that spins on `exchange` (each try is a write: line ping-pong); spin on a load first (test-and-test-and-set).
- Per-thread counters in a plain array: false sharing.
- Lock-free stack `pop` that dereferences a node another thread already freed.
- Mixing atomic and non-atomic access to the same object.

## Code patterns

```cpp
#include <atomic>
#include <thread>

int data = 0;
std::atomic<bool> ready{false};

void producer() { data = 42; ready.store(true, std::memory_order_release); }
void consumer() {
    while (!ready.load(std::memory_order_acquire)) { /* spin */ }
    // happens-before established: data == 42 is guaranteed here
}
```

```cpp
#include <atomic>
// Store-buffering litmus test: with relaxed (or acquire/release) r1 == r2 == 0 is allowed,
// and x86 TSO can produce it; with seq_cst it is forbidden. Count outcomes over many runs.
std::atomic<int> x{0}, y{0};
int r1, r2;
void t1() { x.store(1, std::memory_order_relaxed); r1 = y.load(std::memory_order_relaxed); }
void t2() { y.store(1, std::memory_order_relaxed); r2 = x.load(std::memory_order_relaxed); }
```

```cpp
#include <atomic>
class Spinlock {                                    // test-and-test-and-set
    std::atomic<bool> locked_{false};
public:
    void lock() {
        for (;;) {
            if (!locked_.exchange(true, std::memory_order_acquire)) return;
            while (locked_.load(std::memory_order_relaxed)) { /* _mm_pause() on x86 */ }
        }
    }
    void unlock() { locked_.store(false, std::memory_order_release); }
};

struct alignas(64) PaddedCounter { std::atomic<long> n{0}; };   // one cache line per thread
```

## Self-check questions

1. Which outcome of the store-buffering test does x86-TSO allow that SC forbids, and which instruction prevents it?
2. Give a happens-before argument for the message-passing example; what breaks if the store is `relaxed`?
3. What does a `seq_cst` store compile to on x86-64, and an acquire load?
4. Why is `volatile bool ready` not a correct publication flag?
5. Explain false sharing with MESI states, and how padding fixes it.
6. Construct an ABA interleaving for a CAS-based stack `pop`.
7. A computation has $T_1 = 10^9$ and $T_\infty = 10^6$. What is its parallelism, and what speedup can 64 cores reach at best?
