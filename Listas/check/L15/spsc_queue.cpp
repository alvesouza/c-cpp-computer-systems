// L15 Q8 (Herlihy et al. 2e, Exercise 10.2): the two-thread lock-free queue of Fig. 10.21 in C++.
// head and tail are std::atomic; the producer's tail store is release and the consumer's tail load
// is acquire (symmetrically for head). 10^7 items through a 1024-slot ring; the consumer checks that
// it receives 0, 1, 2, ... in order. Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread spsc_queue.cpp
#include <atomic>
#include <cstdio>
#include <thread>
#include <vector>

template <class T>
class TwoThreadLockFreeQueue {
    std::atomic<long> head{0}, tail{0};
    std::vector<T> items;
public:
    explicit TwoThreadLockFreeQueue(std::size_t capacity) : items(capacity) {}
    void enq(T x) {                                   // called by the single enqueuer only
        long t = tail.load(std::memory_order_relaxed);   // own variable: no ordering needed
        while (t - head.load(std::memory_order_acquire) == (long)items.size()) {}   // full: spin
        items[t % items.size()] = x;                  // plain write of the slot ...
        tail.store(t + 1, std::memory_order_release); // ... published by the release store
    }
    T deq() {                                         // called by the single dequeuer only
        long h = head.load(std::memory_order_relaxed);
        while (tail.load(std::memory_order_acquire) - h == 0) {}   // empty: spin
        T x = items[h % items.size()];                // happens-after the producer's slot write
        head.store(h + 1, std::memory_order_release); // slot may now be reused by the producer
        return x;
    }
};

int main() {
    constexpr long kN = 10'000'000;
    TwoThreadLockFreeQueue<long> q(1024);
    long bad = 0;
    std::thread prod([&] { for (long i = 0; i < kN; ++i) q.enq(i); });
    std::thread cons([&] { for (long i = 0; i < kN; ++i) if (q.deq() != i) ++bad; });
    prod.join(); cons.join();
    std::printf("items = %ld, out of order or wrong = %ld\n", kN, bad);
    return bad != 0;
}
