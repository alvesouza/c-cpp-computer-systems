---
quiz: "Class 14 — Concurrency I: threads and synchronization: concepts"
tags:
  foundations: "Foundations: the lock-ordering proof and range-lock conflicts"
  threads-races: "Threads, lifetimes and data races"
  locks: "Locks and thread safety"
  thread-use: "Thread lifecycle and what threads buy"
---

## foundations

Q: The lock-ordering rule says: given a total order on all mutexes, a program is deadlock-free if every thread acquires its mutexes in increasing order. The proof assumes threads $T_1, \ldots, T_k$ are deadlocked, with $T_i$ holding mutex $m_i$ and waiting for $m_{i+1}$ (indices mod $k$). Which step produces the contradiction?
- $T_i$ acquires in increasing order and already holds $m_i$, so it can only wait for a larger mutex: $m_1 < m_2 < \cdots < m_k < m_1$, impossible in a total order
- $T_i$ releases in reverse order, so it must have released $m_i$ before waiting for $m_{i+1}$; no thread then holds anything while waiting, and hold-and-wait fails
- The order is total, so at most one thread can hold a mutex at any moment; $T_i$ and $T_{i+1}$ can then never hold $m_i$ and $m_{i+1}$ at the same time
- $T_i$ waits for $m_{i+1}$, so the scheduler must in time take $m_{i+1}$ from $T_{i+1}$ and hand it to $T_i$; no preemption then fails and the cycle breaks
<!-- YW5zOjA= -->
> Formal result and the hypothesis it uses: a deadlock is a cycle in which each thread holds one mutex and waits for the next. Acquiring in increasing order means a thread that holds $m_i$ can only be waiting for something ranked above it, so each edge of the cycle goes up: $m_i < m_{i+1}$. Following the cycle back to the start gives $m_1 < m_1$, which no total order allows. Without the ordering hypothesis, `transfer(a, b)` and `transfer(b, a)` produce exactly such a two-edge cycle.
> The tempting release-order step is not what the proof uses: threads still hold one mutex while waiting for another (hold-and-wait is allowed), a total order says nothing about how many threads hold locks, and a mutex is never preempted.
> Ref: rules/14_concurrency.md, Key concepts (Deadlock); Tanenbaum & Bos *MOS* 4e Ch. 6 *Deadlocks*; Aula/class-14 deck, "Proposition: the lock-ordering rule" and "Worked example 3: check and interpretation"

Q: A byte-range lock grants half-open ranges $[s, e)$ of a file (start included, end excluded) in read or write mode. A request for $[s, e)$ meets a held range $[h_s, h_e)$. When must the request wait, and what does the lock's internal mutex protect?
- When $s \le h_e$ and $h_s \le e$, in any mode; the internal mutex is held while the range is in use, so disjoint ranges are serialized as well
- When $s < h_e$ and $h_s < e$ and at least one of the two is a write; the mutex guards only the table of held ranges, so disjoint ranges run in parallel
- When $s < h_e$ and $h_s < e$ and both of the two are writes; the mutex guards only the table of held ranges, so overlapping reads and writes run together
- When $s = h_s$, in any mode, since held ranges are keyed by start offset; the mutex guards only the table of held ranges, so other starts run in parallel
<!-- YW5zOjE= -->
> Conflict condition: two half-open ranges overlap exactly when each starts before the other ends, $s < h_e \wedge h_s < e$; with $\le$, adjacent ranges such as $[0, 4)$ and $[4, 8)$ would wrongly block each other. Two readers never conflict, but a reader overlapping a writer could see a half-written range, so the conflict needs at least one write. The mutex protects only the metadata (the list of held ranges); once a range is granted the mutex is released, which is what lets disjoint ranges be used in parallel.
> The tempting "both writes" rule drops the read/write conflict, and holding the internal mutex for the whole use would turn the range lock back into one global lock.
> Ref: rules/14_concurrency.md, Key concepts (Byte-range locks); Kerrisk *TLPI* Ch. 55 *File Locking*; Aula/class-14 deck, "Byte-range locks (the idea behind Pset 6)"

## threads-races

Q: What do the threads of one process share, and what does each keep private?
- They share stacks and registers; each has its own heap and globals
- They share nothing by default; memory must be shared through `mmap`
- They share heap, globals and code; each has its own stack and registers
- They share heap and stacks; each has its own copy of every global
<!-- YW5zOjI= -->
> Threads are control flows inside one address space: heap, globals and code are common, while stack and registers are per thread (and `thread_local` gives one instance per thread). The stacks are not protected from each other, though: a pointer to a local is usable from another thread while the frame lives.
> Separate copies of globals is what separate processes after `fork` get, not threads.
> Ref: rules/14_concurrency.md, Key concepts (Threads); CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*); Aula/class-14 deck, "Threads: one address space, many control flows"

Q: Two threads access a `bool` flag with no synchronisation; one of them writes it. What do C11 and C++11 say about this program?
- It is benign, since a `bool` is one byte and stores to it are atomic
- It has a data race, but the only effect is that a read may be stale
- It is well defined as long as the writer happens to run first in time
- It has a data race, so the behaviour of the whole program is undefined
<!-- YW5zOjM= -->
> A data race is two conflicting accesses, at least one not atomic, not ordered by happens-before; any data race makes the program's behaviour undefined, so the compiler may, for example, hoist the load out of a loop. Use `std::atomic<bool>`.
> "Benign" races on flags are a listed pitfall: hardware atomicity of a byte store does not give the language-level guarantee.
> Ref: rules/14_concurrency.md, Key concepts (Data race), Common pitfalls; CS:APP3e Ch. 12 *Concurrent Programming* (§12.4 *Shared Variables in Threaded Programs*); Aula/class-14 deck, "Data race: the definition" and "Pitfalls: synchronization"

Q: In C, `main` declares a local `struct someStruct buf;`, passes `&buf` to `pthread_create`, then calls `pthread_exit(NULL)` while the new thread still reads the struct. What is the problem?
- None: `pthread_exit` in `main` first waits for all other threads, so `buf` stays alive
- The whole process ends at once, as a return from `main` would, so the thread never runs
- `buf` lives in `main`'s stack frame, which may be reused once the main thread has exited
- Threads cannot touch each other's stacks, so the new thread faults on its first read of it
<!-- YW5zOjI= -->
> `pthread_exit` ends only the main thread; the process keeps running until its last thread exits, so the other thread really does go on reading `*pbuf` after `main`'s frame is gone: a dangling pointer, undefined behaviour. Fixes: allocate `buf` on the heap, make it `static`, or join the thread before leaving `main`.
> The tempting "threads cannot touch each other's stacks" is false: stacks share one address space and are not protected from each other, which is exactly why the pointer is valid at first and dangles later.
> Ref: rules/14_concurrency.md, Key concepts (Threads); Kerrisk *TLPI* Ch. 29–33 (threads); Aula/class-14 deck, "Exercise 2 — answer" and "Pitfalls: lifetime and threads"

## locks

Q: When does one global lock tend to beat fine-grained locking?
- When many threads update disjoint records, which one lock spreads evenly
- When deadlock is a concern, since fine-grained locks always end in deadlock
- When the data is read-mostly, since a global mutex lets readers overlap
- When contention is low and sections are short, so more locks only add cost
<!-- YW5zOjM= -->
> A global lock is simple but serialises everything; fine-grained locks buy parallelism at the cost of more lock operations, more memory and more deadlock risk. With little contention and tiny critical sections that extra cost buys nothing, so measure throughput as threads increase.
> Disjoint updates are exactly the case where fine-grained locks let threads run in parallel.
> Ref: rules/14_concurrency.md, Key concepts (Granularity), Self-check questions; CS:APP3e Ch. 12 *Concurrent Programming* (§12.6 *Using Threads for Parallelism*); Aula/class-14 deck, "Lock granularity" and "Mutexes: what a lock costs"

Q: What does `std::shared_mutex` allow?
- One reader and one writer at the same time, no more
- Many readers at the same time, or one writer alone
- Many writers at once, as long as no reader is waiting
- Any number of threads, with ordering left up to them
<!-- YW5zOjE= -->
> A reader/writer lock admits concurrent readers (`std::shared_lock`) or a single writer (`std::unique_lock`); the course warns to watch for writer starvation.
> Concurrent writers would race on the data, which is exactly what any lock must exclude.
> Ref: rules/14_concurrency.md, Key concepts (Reader/writer locks); Williams *C++ Concurrency in Action* 2e Ch. 3 *Sharing data between threads*; Aula/class-14 deck, "Semaphores and reader-writer locks"

Q: Why is `strtok` unsafe to call from several threads, and what is the usual fix?
- It allocates each token on the heap without a lock; the fix is to free every token at once
- It runs as a signal handler behind the scenes; the fix is to block signals around each call
- It keeps hidden state across calls; the fix is `strtok_r`, where the caller holds that state
- It returns a pointer into a static result buffer; the fix is to copy each token under a lock
<!-- YW5zOjI= -->
> `strtok` remembers its position in a static variable between calls, so two threads tokenizing different strings overwrite each other's position. The `_r` version moves that state into an argument the caller owns, so each thread keeps its own.
> The tempting "static result buffer" describes a different class of thread-unsafe function (`ctime`, `gethostbyname`); `strtok` returns pointers into the caller's own string, and a lock around each call would not help, since the hidden position survives between calls.
> Ref: rules/14_concurrency.md, Main book (§12.7 *Other Concurrency Issues*); CS:APP3e Ch. 12 *Concurrent Programming* (§12.7 *Other Concurrency Issues*); Aula/class-14 deck, "Thread safety of functions (CS:APP 12.7)"

## thread-use

Q: What happens when a `std::thread` that is still joinable is destroyed, and how does `std::jthread` differ?
- The program calls `std::terminate`; a `jthread` joins in its destructor instead
- The thread is detached; a `jthread` terminates the whole program instead
- The thread is joined; a `jthread` detaches the running thread silently instead
- The thread is killed; a `jthread` waits only for an explicit stop request instead
<!-- YW5zOjA= -->
> Destroying a joinable `std::thread` calls `std::terminate`, so code must join on every path; `std::jthread` requests stop and then joins in its destructor.
> Neither type silently detaches or kills a thread: killing a thread that holds a lock would leave the lock held forever, which is why cancellation is cooperative through a `stop_token`.
> Ref: rules/14_concurrency.md, Common pitfalls; Meyers *Effective Modern C++* Ch. 7 *The Concurrency API* (Items 35–39); Aula/class-14 deck, "Thread lifecycle" and "std::jthread and cooperative cancellation"

Q: A server spends 12 ms of CPU on each request, and one request in three also sleeps 75 ms waiting for the disk. Why does a multithreaded version serve more requests per second, even on one core?
- Each thread gets its own share of the disk, so the 75 ms wait shrinks as threads are added
- While one thread sleeps on the disk, others use the CPU, so the CPU becomes the only limit
- The threads run their 12 ms of work at the same time on one core, as each has its own registers
- The kernel caches the block per thread, so after one request no thread waits on the disk again
<!-- YW5zOjE= -->
> Single-threaded, each request holds the server for its whole latency, a mean of 37 ms (about 27 requests/s); with threads, disk waits overlap other requests' processing and the CPU, at 12 ms per request, is the limit (about 83 requests/s). The gain comes from overlapping waiting with work, not from extra CPUs.
> The tempting "work runs at the same time on one core" is wrong: one core executes one thread at a time; private registers only let the scheduler switch between threads.
> Ref: rules/14_concurrency.md, Key concepts (Threads); CS:APP3e Ch. 12 *Concurrent Programming* (§12.3 *Concurrent Programming with Threads*); Aula/class-14 deck, "Problem 1: a server that waits for the disk" and "Worked example 5: single- vs. multithreaded server"
