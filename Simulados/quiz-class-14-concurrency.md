---
quiz: "Class 14 — Concurrency I: threads and synchronization: concepts"
tags:
  threads-races: "Threads and data races"
  locks: "Mutexes, granularity and deadlock"
  waiting: "Condition variables, shared locks and tools"
---

## threads-races

Q: What do the threads of one process share, and what does each keep private?
- They share stacks and registers; each has its own heap and globals
- They share nothing by default; memory must be shared through `mmap`
- They share heap, globals and code; each has its own stack and registers
- They share heap and stacks; each has its own copy of every global
<!-- YW5zOjI= -->
> Threads are control flows inside one address space: heap, globals and code are common, while stack and registers are per thread (and `thread_local` gives one instance per thread).
> Separate copies of globals is what separate processes after `fork` get, not threads.
> Ref: rules/14_concurrency.md, Key concepts; CS:APP3e §12.4 *Shared Variables in Threaded Programs*

Q: Why does `counter++` on a plain `int` executed by two threads lose updates?
- It is a load, an add and a store, and the threads can interleave between them
- It is a single instruction, but the cache delays the second thread's store
- The compiler makes it an atomic add for the first thread that reaches it only
- Each thread increments its own private copy of the global variable instead
<!-- YW5zOjA= -->
> Both threads can load the same old value, add one and store, so one increment vanishes. Beyond the wrong answer, this is a data race and therefore undefined behaviour.
> Even when it compiles to one `add` to memory, that instruction is not atomic without a `lock` prefix; the problem is the interleaving, not cache delay.
> Ref: rules/14_concurrency.md, Key concepts; CS:APP3e §12.4 *Shared Variables in Threaded Programs*

Q: Two threads access a `bool` flag with no synchronisation; one of them writes it. What do C11 and C++11 say about this program?
- It is benign, since a `bool` is one byte and stores to it are atomic
- It has a data race, but the only effect is that a read may be stale
- It is well defined as long as the writer happens to run first in time
- It has a data race, so the behaviour of the whole program is undefined
<!-- YW5zOjM= -->
> A data race is two conflicting accesses not ordered by happens-before; any data race makes the program's behaviour undefined, so the compiler may, for example, hoist the load out of a loop. Use `std::atomic<bool>`.
> "Benign" races on flags are a listed pitfall: hardware atomicity of a byte store does not give the language-level guarantee.
> Ref: rules/14_concurrency.md, Key concepts and Common pitfalls; CS:APP3e §12.4 *Shared Variables in Threaded Programs*

## locks

Q: Besides mutual exclusion, what does a mutex provide in the C++ memory model?
- Fairness: blocked threads acquire the mutex in their arrival order
- Ordering: an unlock synchronizes-with the next lock of that mutex
- Liveness: a thread can never block forever on a single mutex alone
- Durability: data written while holding it reaches storage in one piece
<!-- YW5zOjE= -->
> Because unlock synchronizes-with the next lock, everything written inside one critical section is visible to the next thread that takes the lock.
> Standard mutexes promise no fairness, and a thread can block forever if the owner never unlocks.
> Ref: rules/14_concurrency.md, Key concepts; CS:APP3e §12.5 *Synchronizing Threads with Semaphores*; Williams *C++ Concurrency in Action* 1e ch. 3 *Sharing data between threads*

Q: When does one global lock tend to beat fine-grained locking?
- When many threads update disjoint records, which one lock spreads evenly
- When deadlock is a concern, since fine-grained locks always end in deadlock
- When the data is read-mostly, since a global mutex lets readers overlap
- When contention is low and sections are short, so more locks only add cost
<!-- YW5zOjM= -->
> A global lock is simple but serialises everything; fine-grained locks buy parallelism at the cost of more lock operations and more deadlock risk. With little contention that extra cost buys nothing, so measure throughput as threads increase.
> Disjoint updates are exactly the case where fine-grained locks let threads run in parallel.
> Ref: rules/14_concurrency.md, Key concepts; CS:APP3e §12.6 *Using Threads for Parallelism*

Q: Which technique breaks the circular-wait condition for deadlock?
- Acquiring locks in one global order, for example by address
- Holding each lock for as short a time as possible, then releasing
- Replacing every mutex with a reader/writer lock that allows sharing
- Retrying the lock in a busy loop until the other thread gives up
<!-- YW5zOjA= -->
> Deadlock needs all four Coffman conditions; a global lock order (by address, or by range start for byte-range locks) makes a cycle of waits impossible. `std::scoped_lock` acquires several mutexes deadlock-free.
> Short critical sections reduce contention but do not stop two threads from taking the same two locks in opposite orders.
> Ref: rules/14_concurrency.md, Key concepts; Tanenbaum & Bos *Modern Operating Systems* 4e ch. 6 *Deadlocks*

## waiting

Q: Why must a condition-variable wait sit inside a loop that re-checks its predicate?
- A wait does not release the mutex, so the loop has to unlock it by hand
- A single `notify_one` wakes every waiter, so most must go back to sleep
- Wakeups can be spurious, and another thread may change the state first
- The predicate is only checked at compile time unless it sits in a loop
<!-- YW5zOjI= -->
> A waiter may wake with no notification, or wake after another thread already consumed the item; re-checking the predicate under the lock handles both. `cv.wait(lk, pred)` writes the loop for you.
> `wait` does atomically release the mutex while sleeping and re-acquires it before returning.
> Ref: rules/14_concurrency.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 4 *Synchronizing concurrent operations*

Q: What does `std::shared_mutex` allow?
- One reader and one writer at the same time, no more
- Many readers at the same time, or one writer alone
- Many writers at once, as long as no reader is waiting
- Any number of threads, with ordering left up to them
<!-- YW5zOjE= -->
> A reader/writer lock admits concurrent readers or a single writer; the course warns to watch for writer starvation.
> Concurrent writers would race on the data, which is exactly what any lock must exclude.
> Ref: rules/14_concurrency.md, Key concepts; Williams *C++ Concurrency in Action* 1e ch. 4 *Synchronizing concurrent operations*

Q: What happens when a `std::thread` that is still joinable is destroyed, and how does `std::jthread` differ?
- The program calls `std::terminate`; a `jthread` joins in its destructor instead
- The thread is detached; a `jthread` terminates the whole program instead
- The thread is joined; a `jthread` detaches the running thread silently instead
- The thread is killed; a `jthread` waits only for an explicit stop request instead
<!-- YW5zOjA= -->
> Destroying a joinable `std::thread` calls `std::terminate`, so code must join on every path; `std::jthread` requests stop and joins automatically.
> Neither type silently detaches; implicit detach was rejected because the thread could outlive the data it uses.
> Ref: rules/14_concurrency.md, Common pitfalls; Meyers *Effective Modern C++* ch. 7 *The Concurrency API* (Item 37)

Q: A program passes a ThreadSanitizer run with no reports. What may you conclude?
- That it is race-free on every input, since TSan tries all orders
- That no race exists in your code, though libraries may still race
- That it has no memory errors either, since TSan includes ASan
- Only that no race happened on the paths this run reached
<!-- YW5zOjM= -->
> TSan instruments accesses and reports races that the run actually reaches, with both stacks; untested inputs and schedules can still race.
> TSan cannot be combined with ASan; memory errors need a separate ASan build.
> Ref: rules/14_concurrency.md, Key concepts; CS:APP3e §12.7 *Other Concurrency Issues*
