---
quiz: "Class 14 — Concurrency I: threads and synchronization: foundations"
tags:
  foundations: "Foundations: data races, critical sections and waiting"
  formal-setup: "Formal setup: interleavings and semaphores"
  conditions: "Conditions: race freedom and deadlock freedom"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: Amdahl's law and the deadlock conditions"
  empirics: "Testing and measuring threaded code"
---

## foundations

Q: Two threads each run `for (i = 0; i < n; ++i) ++counter;` on a shared plain `long counter` that starts at 0. Which statement correctly connects the definition of a data race, the condition a fix must establish and the result?
- It is a data race because the threads interleave load, add and store; the only consequence is lost increments, so the total lies between $n$ and $2n$, and a mutex fixes it by mutual exclusion alone
- It is a data race because the conflicting accesses are not ordered by synchronization, so the whole program is undefined; a mutex orders them, as each unlock synchronizes with the next lock, giving $2n$
- It is a data race only where `++counter` compiles to three instructions; on x86-64 a single `add` to memory is already atomic, so the program is defined there and prints $2n$ without any lock
- It is not a data race if `counter` is declared `volatile`, since every access then goes to memory; a mutex is still needed to reach $2n$, but the program is defined either way, only miscounted
<!-- YW5zOjE= -->
> Definition: a data race is two accesses to the same location from different threads, at least one a write, not ordered by synchronization (happens-before). Result: any data race makes the behaviour of the whole program undefined, not just the count; the compiler may, for instance, keep `counter` in a register for the whole loop. Condition for a fix: every pair of conflicting accesses must be ordered. A mutex does that in two ways: mutual exclusion, and memory ordering, since an unlock synchronizes with the next lock of the same mutex, so each increment sees the previous one. A memory-destination `add` without a `lock` prefix is still a read and a write that another core can split, and `volatile` neither makes an access atomic nor orders it.
> Ref: rules/14_concurrency.md, Key concepts (Data race, Critical sections and mutexes), Common pitfalls; CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*, §12.5 *Synchronizing Threads with Semaphores*); Aula/class-14 deck, "Data race: the definition" and "A race, found and fixed"

Q: A bounded buffer uses one mutex `m`, a count of items, and condition variables `not_full` and `not_empty`. A consumer must never pop from an empty buffer and no wakeup may be lost. Which consumer protocol is correct, and why?
- Check that the count is positive before taking `m`, then lock and wait once with `if`; the wait releases `m` and sleeps as one step, so a single check after waking is enough
- Lock `m` and wait with `if (count == 0)`; the wait releases `m` and sleeps as one step, and producers notify only when an item exists, so one check after waking suffices
- Lock `m` and loop `while (count == 0)` waiting; a producer may change the count without `m` before notifying, since the consumer re-checks the predicate in its loop anyway
- Lock `m` and loop `while (count == 0)` waiting; the wait releases `m` and sleeps as one step, producers change the count under `m`, and a woken consumer re-checks first
<!-- YW5zOjM= -->
> Definition: `wait(lk)` atomically releases the mutex and sleeps, then re-acquires the mutex before returning; that atomicity is why it takes the lock as an argument, and it closes the gap in which a notification could fall (the same fix as `sigsuspend`). Conditions: wait in a loop on the predicate, because wakeups can be spurious and another consumer may take the item between the notify and this thread's return; and change the predicate's state under the same mutex, or the change and the notify can both land between the consumer's check and its sleep, losing the wakeup. Result: `wait(lk, pred)` is exactly that loop. A check before locking reads shared state with no lock (a data race) and can be stale immediately.
> Ref: rules/14_concurrency.md, Key concepts (Condition variables), Code patterns (bounded queue), Common pitfalls; Williams *C++ Concurrency in Action* 2e Ch. 4 *Synchronizing concurrent operations*; Aula/class-14 deck, "Condition variables: waiting for a predicate" and "The lost wake-up, and why if is wrong"

## formal-setup

Q: Two threads each execute load, update and store (L, U, S) on a shared counter, and the course models their executions as paths through a progress graph. Which formulation of the execution model and of a lost update is correct?
- An execution is any interleaving that keeps each thread's own order L, U, S; an update is lost when both threads are between L and S at once, the unsafe region a mutex forbids
- An execution is any interleaving of the six steps in any order; an update is lost whenever a step of one thread falls between two steps of the other, which a mutex forbids
- An execution is any interleaving that keeps each thread's own order L, U, S; an update is lost only when both stores happen at the same instant, which a mutex prevents
- An execution keeps each thread's own order and runs its three steps back to back, since threads switch only at system calls; no update is lost without true parallelism
<!-- YW5zOjA= -->
> Definition: each thread's instructions keep their program order, and the scheduler (or a second core) may interleave the two sequences in any way; a progress graph draws every such interleaving as a monotone path. The critical section is the L–U–S sequence that touches the shared variable, and the unsafe region is the set of states where both threads are inside it. A path through that region lets both threads load the same old value, and one store overwrites the other. A mutex makes the region unreachable. Program order within a thread is never violated in this model, and a preemptive scheduler can switch at any instruction, so one core suffices to lose an update; simultaneous stores are not needed.
> Ref: rules/14_concurrency.md, Key concepts (Data race), Self-check questions; CS:APP3e Ch. 12 *Concurrent Programming* (§12.5 *Synchronizing Threads with Semaphores*); Aula/class-14 deck, "A lost update, step by step" and "Progress graphs (CS:APP 12.5.1)"

Q: A semaphore is a counter $s \ge 0$ with operations $P(s)$ and $V(s)$. A bounded buffer of $N$ slots uses semaphores mutex, slots and items; a producer runs $P(\text{slots})$, $P(\text{mutex})$, inserts, $V(\text{mutex})$, $V(\text{items})$. Which definition and initial values are correct?
- $P(s)$ waits until $s > 0$, then sets $s \leftarrow s - 1$; $V(s)$ sets $s \leftarrow s + 1$ and wakes a waiter; initially mutex $= 0$, slots $= N$, items $= 0$
- $P(s)$ sets $s \leftarrow s + 1$ and wakes a waiter; $V(s)$ waits until $s > 0$, then sets $s \leftarrow s - 1$; initially mutex $= 1$, slots $= N$, items $= 0$
- $P(s)$ waits until $s > 0$, then sets $s \leftarrow s - 1$; $V(s)$ sets $s \leftarrow s + 1$ and wakes a waiter; initially mutex $= 1$, slots $= N$, items $= 0$
- $P(s)$ waits until $s > 0$, then sets $s \leftarrow s - 1$; $V(s)$ sets $s \leftarrow s + 1$ and wakes a waiter; initially mutex $= 1$, slots $= 0$, items $= N$
<!-- YW5zOjI= -->
> Definition: $P$ is "wait, then take one" and $V$ is "give one back and wake a waiter"; the test and decrement in $P$ are one indivisible step, which is what keeps $s \ge 0$. Initial values: a binary semaphore starting at 1 acts as a mutex (the first $P$ enters, the next blocks); slots counts free slots, so it starts at $N$ and producers block when it reaches 0; items counts filled slots, so it starts at 0 and consumers block on an empty buffer. A mutex semaphore starting at 0 blocks every thread forever, and swapping slots and items lets consumers take $N$ items that were never produced. Swapping $P$ and $V$ turns waiting into signalling.
> Ref: rules/14_concurrency.md, Key concepts (Semaphores); CS:APP3e Ch. 12 *Concurrent Programming* (§12.5 *Synchronizing Threads with Semaphores*); Aula/class-14 deck, "Semaphores and deadlock: definitions" and "The bounded buffer with semaphores (CS:APP 12.5.4)"

## conditions

Q: `transfer(Account& a, Account& b, long x)` locks `a.m`, then `b.m`, then moves `x` from `a` to `b`. One thread calls `transfer(p, q, 1)` while another calls `transfer(q, p, 1)`. Which change guarantees that the two calls cannot deadlock, and why?
- Keep the order as written, `a.m` then `b.m`, in every call; deadlock needs all four conditions, and the code already lacks one, as neither thread can preempt the other's lock
- Add a short sleep between the two lock calls; deadlock needs both threads to hold their first lock at the same instant, and the delay makes that interleaving impossible
- Take `a.m`, then spin on `try_lock` for `b.m` without releasing `a.m`; hold-and-wait remains, but a spinning thread never sleeps in the kernel, so no cycle forms
- Lock the two mutexes in one global order, by address, in every call, or use `std::scoped_lock`; either removes circular wait, one of the four conditions deadlock needs
<!-- YW5zOjM= -->
> Condition: deadlock needs mutual exclusion, hold-and-wait, no preemption and circular wait. Here the two calls take the same pair of locks in opposite orders, so each can hold its first lock and wait forever for the other's: a cycle in the wait-for graph. A global rank (address order, compared with `std::less` since raw `<` between unrelated objects is unspecified) makes every thread acquire in increasing rank, so no cycle can form; `std::scoped_lock lk(a.m, b.m)` uses a deadlock-avoidance algorithm instead. "No preemption" holds, it is not lacking: a mutex cannot be taken away. A sleep only makes the bad interleaving rarer, and spinning while holding `a.m` waits just as forever as blocking.
> Ref: rules/14_concurrency.md, Key concepts (Deadlock), Code patterns (transfer); Tanenbaum & Bos *MOS* 4e Ch. 6 *Deadlocks*; Williams *C++ Concurrency in Action* 2e Ch. 3 *Sharing data between threads*; Aula/class-14 deck, "Deadlock: the wait-for graph" and "Two accounts: ordering by hand, or std::scoped_lock"

Q: Thread T1 writes a plain `int x` while holding mutex `m`. Which list gives exactly the concurrent accesses to `x` by a thread T2 that form a data race with that write?
- Only a write by T2 with no lock held; reads never race, because a data race needs two writes to the same memory location
- A read or a write by T2 with no lock held, or under a different mutex `m2`; an access by T2 while holding `m` is ordered by the lock
- A read or a write by T2 with no lock held; holding any mutex at all, `m` or `m2`, orders T2's access after T1's write, so neither races
- A read or a write by T2 with no lock, under `m2` or under `m`; a lock gives mutual exclusion but no ordering, so only atomics avoid it
<!-- YW5zOjE= -->
> Condition for race freedom: every pair of conflicting accesses (same location, different threads, at least one a write) must be ordered by synchronization. A read conflicts with a write, so an unlocked read races. Taking `m` orders T2's access with T1's: one critical section ends with an unlock that synchronizes with the other's lock. A different mutex `m2` creates no relation with `m`, so an access under `m2` is as unordered as an unlocked one; mutual exclusion is per mutex. The protection is a protocol, "x is guarded by m", that every access must follow. A mutex does provide ordering as well as exclusion, which is why lock-protected plain variables are correct.
> Ref: rules/14_concurrency.md, Key concepts (Data race, Critical sections and mutexes), Self-check questions; CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*); Aula/class-14 deck, "Data race: the definition" and "Mutexes and condition variables: definitions"

## assumptions

Q: Correctness arguments for threaded code assume that the scheduler may interleave the threads' steps in any order, including running them truly in parallel. What does this assumption buy, and what goes wrong when a program is argued correct under a weaker one?
- It buys a worst-case bound on lock overhead; a program argued only under a weaker scheduling model is still correct, just slower than the bound predicts
- It buys deadlock freedom, since every thread is eventually scheduled; a program argued only under a weaker model may hang but never computes a wrong value
- It buys an argument covering every run; a program argued only for the interleavings seen in testing can fail on a rare one, under load or on more cores
- It buys nothing for C or C++ code, whose threads switch only at system calls and lock calls; a program argued under a weaker model behaves the same everywhere
<!-- YW5zOjI= -->
> Assumption: an adversarial scheduler, which may switch at any instruction or run threads on separate cores. What it buys: if the argument holds for every interleaving, it holds for every run, on any machine and under any load. What breaks without it: "it worked in testing" means only that the tested runs avoided the bad interleaving; a rare one shows up under load, with more cores or a different scheduler, and a data race is undefined behaviour besides. The assumption is about safety (no wrong state), not progress, so it does not deliver deadlock freedom. Preemptive kernels can switch threads at any instruction, not only at system calls.
> Ref: rules/14_concurrency.md, Key concepts (Data race), Common pitfalls; CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*, §12.5 *Synchronizing Threads with Semaphores*); Aula/class-14 deck, "Problem 3: the bug that hides" and "A lost update, step by step"

Q: Replacing a `std::mutex` with a `std::shared_mutex`, so that readers take a `std::shared_lock`, is expected to raise the throughput of a read-mostly table. Which assumptions does that expectation rest on, and what happens when they fail?
- Reads dominate and read sections are long enough to overlap; with very short reads on many cores the lock's shared counter bounces between caches and can lose to a mutex
- Reads dominate and a shared lock costs nothing to take, since readers write no shared state; with very short reads the shared lock still wins, as readers never block each other
- Writes dominate and write sections are short, since writers still exclude everyone; with many readers the shared lock behaves just like a mutex, and the expectation still holds
- Reads dominate and the table fits in one cache line; with a larger table every reader must take the exclusive lock, so the shared lock then serializes readers like a mutex
<!-- YW5zOjA= -->
> Assumptions: many readers can run together only if reads dominate and each read section lasts long enough that readers actually overlap. What breaks: taking a shared lock still writes the lock's reader count, so short read sections on many cores turn into a cache line bouncing between cores, and the shared mutex can be slower than a plain one. A steady stream of readers can also starve writers, depending on the policy. "Readers write no shared state" is the tempting error: the readers do not write the table, but they do write the lock. The size of the table plays no role in which lock a reader takes.
> Ref: rules/14_concurrency.md, Key concepts (Reader/writer locks, Granularity); Williams *C++ Concurrency in Action* 2e Ch. 3 *Sharing data between threads*; Aula/class-14 deck, "Semaphores and reader-writer locks" and "Misconceptions"

## formal-results

Q: A fraction $p$ of a program's work parallelizes over $n$ cores and the rest is serial. Which statement of Amdahl's law, with its hypotheses, is correct and complete?
- $S(n) = 1/((1-p) + p/n)$, assuming the parallel part splits perfectly with no overhead; it is an upper bound, and $S(n) \to 1/(1-p)$ as $n \to \infty$
- $S(n) = 1/((1-p) + p/n)$, assuming the parallel part splits perfectly; it is attained exactly in practice, and as $n \to \infty$ the speedup grows without bound
- $S(n) = 1/(p + (1-p)/n)$, assuming the parallel part splits perfectly with no overhead; it is an upper bound, and $S(n) \to 1/p$ as $n \to \infty$
- $S(n) = (1-p) + p\,n$, assuming the parallel part splits perfectly with no overhead; it is an upper bound, and $S(n)$ grows linearly in $n$ with slope $p$
<!-- YW5zOjA= -->
> Result: normalising the serial time to 1, the parallel time is at least $(1-p) + p/n$, so $S(n) = 1/((1-p) + p/n)$ and, as $n \to \infty$, $S \to 1/(1-p)$; with $p = 0.9$ no number of cores gives more than $10\times$. Hypotheses: the fraction $p$ splits perfectly over $n$ cores with no creation, imbalance, contention or cache-line costs, which is why the formula is a bound and measured speedup sits below it. Time inside contended critical sections counts as serial. Swapping $p$ and $1-p$ attaches the $1/n$ to the serial part, and the linear form ignores that the serial part's time never shrinks; Amdahl's law fixes the workload and asks how its time falls.
> Ref: rules/14_concurrency.md, Key concepts (Granularity); CS:APP3e Ch. 12 *Concurrent Programming* (§12.6 *Using Threads for Parallelism*); Aula/class-14 deck, "Proposition: Amdahl's law" and "Exercise 1 — answer"

Q: Which statement of the conditions for deadlock among threads that acquire mutexes is correct and complete?
- Deadlock occurs whenever mutual exclusion, hold-and-wait, no preemption and circular wait all hold; breaking one makes it unlikely, but some interleaving can still deadlock
- Deadlock can occur only if circular wait holds; the other three are properties of every mutex and cannot be changed, so lock ordering is the only possible prevention
- Deadlock can occur only if mutual exclusion, hold-and-wait, no preemption and circular wait all hold; each is necessary, so breaking any one of them prevents deadlock
- Deadlock can occur only if mutual exclusion, hold-and-wait, no preemption and circular wait all hold; breaking one makes it rarer, but only a timeout can prevent it
<!-- YW5zOjI= -->
> Result: the four Coffman conditions are each necessary, so a deadlock implies all four, and removing any one rules deadlock out. That is what licenses the fixes: a global lock order removes circular wait; acquiring all locks at once, or releasing what you hold when `try_lock` fails, removes hold-and-wait. The quantifier matters: "only if" states necessity, and any claim that breaking one condition merely makes deadlock rarer or unlikely denies the very necessity that makes prevention provable. Hold-and-wait can be broken in code, so lock ordering is not the only remedy; timeouts only detect and back off.
> Ref: rules/14_concurrency.md, Key concepts (Deadlock); Tanenbaum & Bos *MOS* 4e Ch. 6 *Deadlocks*; Aula/class-14 deck, "Semaphores and deadlock: definitions" and "Proposition: the lock-ordering rule"

## empirics

Q: A student checks a program in which two threads increment a shared `long` with no lock using ThreadSanitizer. Which setup and reading of the result is correct?
- Build with `-fsanitize=thread,address -g` to catch races and memory errors at once; TSan reports the race only on a run where updates are lost, since it checks the final total
- Build with `-fsanitize=thread -g` on Linux or WSL2, without ASan; TSan reports both accesses with their stacks even on a run that prints the right total, since it checks ordering
- Build with `-fsanitize=thread -g` on MinGW gcc or Linux alike; TSan reports the race only if the threads overlap in time on that run, so a run on one core always comes back clean
- Build with `-fsanitize=thread -g` on Linux or WSL2, without ASan; a run with no reports proves the program race-free, since TSan instruments every access the binary can execute
<!-- YW5zOjE= -->
> Method: TSan instruments every memory access and synchronization operation and tracks happens-before between threads; two conflicting accesses with no happens-before relation are reported with both stack traces, whether or not that run's output was wrong. Conditions of use: it cannot be combined with ASan, and MinGW gcc does not support it, so use Linux or WSL2. Threat: it sees only the accesses the run actually executes, so a clean run proves nothing about paths not taken; pair it with stress tests under load. It does not need the threads to overlap in time or the count to come out wrong, which is why it finds races that "worked in testing".
> Ref: rules/14_concurrency.md, Key concepts (ThreadSanitizer), Code patterns, Self-check questions; CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*); Aula/class-14 deck, "ThreadSanitizer (Linux/WSL2; described)" and "A race, found and fixed"

Q: A lab reports the throughput of a locked hash table at 1, 2, 4 and 8 threads, for coarse and fine locking, and quotes a speedup. Which methodology makes these numbers meaningful?
- Divide the 8-thread throughput by the 1-thread throughput of the same locked program; that ratio is the speedup and should match Amdahl's bound when the code is correct
- Run each configuration once on whatever machine is at hand; lock contention is deterministic, so repeated runs and the machine's core count add nothing to the result
- Use more threads than cores to expose contention and quote the best run; cache-line transfers between cores are a fixed cost that the throughput ratio cancels out
- Quote speedup against the best serial program, repeat runs on a stated machine up to its core count, and expect results below Amdahl's bound from lock and cache costs
<!-- YW5zOjM= -->
> Method: the baseline for speedup is the best serial program, because the parallel program on one thread still pays for locks it does not need and flatters the ratio. Runs are repeated because scheduling and timing vary; the machine and its core count are stated because contention and cache-line transfers depend on them, and threads beyond the core count measure time-slicing, not parallelism. Expectation: Amdahl's law is an upper bound, so measured speedup sits below it, by thread creation, load imbalance, serial time in contended critical sections and the lock word's cache line moving between cores. Quoting the best run hides the variance the comparison needs.
> Ref: rules/14_concurrency.md, Key concepts (Granularity); CS:APP3e Ch. 12 *Concurrent Programming* (§12.6 *Using Threads for Parallelism*); Guntheroth *Optimized C++* Ch. 12 *Optimize Concurrency*; Aula/class-14 deck, "Measuring throughput (the lab's table)" and "Speedup and efficiency (CS:APP 12.6)"
