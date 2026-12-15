# Unit 14 - Concurrency I: threads and synchronization (C and C++)

> **Class** - 14 (deck: Aula/class-14/class-14-concurrency.pdf; lab: Labs/lab-14-concurrency/)
> **Main book** - CS:APP3e Ch. 12 *Concurrent Programming* (§12.3 *Concurrent Programming with Threads*, §12.4 *Shared Variables in Threaded Programs*, §12.5 *Synchronizing Threads with Semaphores*, §12.6 *Using Threads for Parallelism*, §12.7 *Other Concurrency Issues*)
> **Other refs** - Williams *C++ Concurrency in Action* 2e Ch. 2 *Managing threads*, 3 *Sharing data between threads*, 4 *Synchronizing concurrent operations*, 6 *Designing lock-based concurrent data structures*, 10 *Parallel algorithms* (the 1e is also on disk); Stroustrup *A Tour of C++* 2e Ch. 15 *Concurrency*; Meyers *Effective Modern C++* Ch. 7 *The Concurrency API* (Items 35–39); Kerrisk *TLPI* Ch. 29–33 (threads), Ch. 55 *File Locking*; Stevens & Rago *APUE* 3e Ch. 11 *Threads*, Ch. 12 *Thread Control*; Tanenbaum & Bos *MOS* 4e §2.3 *Interprocess Communication*, §2.5 *Classical IPC Problems*, Ch. 6 *Deadlocks*; Guntheroth *Optimized C++* Ch. 12 *Optimize Concurrency*; Gustedt *Modern C* Ch. 18 *Threads*; CS 61 lecture notes *Synchronization 1–3*; Arpaci-Dusseau *Operating Systems: Three Easy Pieces* Ch. 26–32 (threads, locks, lock-based data structures, condition variables, semaphores, common concurrency problems); Herlihy et al. *The Art of Multiprocessor Programming* 2e Ch. 2 *Mutual exclusion*, Ch. 7 *Spin locks and contention*, Ch. 8 *Monitors and blocking synchronization*, Ch. 9 *Linked lists: The role of locking*; McKenney *Is Parallel Programming Hard, And, If So, What Can You Do About It?* (perfbook) Ch. 5 *Counting*, Ch. 6 *Partitioning and Synchronization Design*, Ch. 7 *Locking*
> **Model course** - Harvard CS 61 Unit 6 (Synchronization), Pset 6 Flockchain (https://cs61.seas.harvard.edu/site/2026/Flockchain/), Sections 9–10; Brown CSCI 0300 Project 5A Concurrent Store; CMU 15-213 *Concurrent Programming* / *Synchronization* lectures (Ch. 12)

---
## Learning goals

- Create, join and detach threads with pthreads, C11 `<threads.h>` and C++ `std::thread`/`std::jthread`.
- Define a data race and explain why it is undefined behaviour in C11/C++11, not just a wrong answer.
- Protect shared state with mutexes; choose lock granularity; avoid deadlock by lock ordering or `std::scoped_lock`.
- Use condition variables correctly (predicate loop, spurious wakeups) to build a bounded buffer.
- Use reader/writer locks and byte-range locks; detect races with ThreadSanitizer.

## Key concepts

- **Threads** share the address space (heap, globals, code) and have private stacks and registers. A thread-local variable (`thread_local`, `_Thread_local`) has one instance per thread.
- **Data race.** Two accesses to the same memory location from different threads, at least one a write, not ordered by happens-before (Unit 15). Any data race makes the whole program's behaviour undefined; `count++` on a plain `int` from two threads is load–add–store and loses updates.
- **Critical sections and mutexes.** A mutex gives mutual exclusion and also memory ordering (unlock *synchronizes-with* the next lock). Use RAII guards: `std::lock_guard`, `std::unique_lock`, `std::scoped_lock` (locks several mutexes deadlock-free).
- **Granularity.** One global lock: simple, serialises everything. Fine-grained (per bucket, per record, per byte range): more parallelism, more lock overhead and more deadlock risk. Measure throughput as threads increase.
- **Deadlock.** Coffman conditions: mutual exclusion, hold-and-wait, no preemption, circular wait. Break circular wait with a global lock order (e.g. by address or range start).
- **Condition variables.** `wait` atomically releases the mutex and sleeps; always wait in a loop on a predicate (`cv.wait(lk, [&]{ return !q.empty(); })`); notify after changing the predicate under the lock.
- **Semaphores** (CS:APP P/V): counting synchronisation; C++20 has `std::counting_semaphore`.
- **Reader/writer locks.** `std::shared_mutex`: many readers or one writer; watch for writer starvation.
- **Byte-range locks ("flocks").** Lock a range `[off, off+len)` of a file; two ranges conflict if they overlap and at least one is a write lock. POSIX `fcntl(F_SETLKW)` provides advisory record locks (TLPI Ch. 55); Pset 6 builds them for `io61`.
- **ThreadSanitizer.** `-fsanitize=thread` instruments accesses and reports races that the run reaches, with both stacks. It cannot be combined with ASan, and it is not available for MinGW gcc: use Linux/WSL2.

## Common pitfalls

- `std::thread` destroyed while joinable calls `std::terminate` (use `std::jthread` or join on all paths, EMC++ Item 37).
- `if (!ready) cv.wait(lk);` instead of a loop: spurious wakeups and lost signals.
- Returning a reference to data protected by a mutex, then using it after unlocking.
- Inconsistent lock order across functions (A then B here, B then A there).
- Holding a lock while doing I/O or calling unknown callbacks.
- "Benign" races on flags or counters: still UB; use `std::atomic` (Unit 15).

## Code patterns

```cpp
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <utility>

// Bounded blocking queue (producer/consumer).
template <class T>
class BoundedQueue {
    std::mutex m_;
    std::condition_variable not_full_, not_empty_;
    std::deque<T> q_;
    const std::size_t cap_;
public:
    explicit BoundedQueue(std::size_t cap) : cap_(cap) {}
    void push(T v) {
        std::unique_lock lk(m_);
        not_full_.wait(lk, [&] { return q_.size() < cap_; });
        q_.push_back(std::move(v));
        not_empty_.notify_one();
    }
    T pop() {
        std::unique_lock lk(m_);
        not_empty_.wait(lk, [&] { return !q_.empty(); });
        T v = std::move(q_.front()); q_.pop_front();
        not_full_.notify_one();
        return v;
    }
};
```

```cpp
#include <mutex>
struct Account { std::mutex m; long balance = 0; };
void transfer(Account& a, Account& b, long x) {
    std::scoped_lock lk(a.m, b.m);      // deadlock-avoiding acquisition of both
    a.balance -= x; b.balance += x;
}
```

```bash
g++ -std=c++20 -g -O1 -fsanitize=thread race.cpp -o race && ./race     # Linux / WSL2
```

## Self-check questions

1. Why does `counter++` from two threads lose updates? Write the three instructions involved.
2. Define a data race precisely. Is a race on a `bool` flag UB?
3. Why must a condition-variable wait sit in a loop?
4. Give a lock order that makes a set of byte-range locks deadlock-free.
5. When does a global lock beat fine-grained locking?
6. What does TSan report, and why can a clean TSan run still hide a race?
7. What is the difference between `std::thread` and `std::jthread` on destruction?
