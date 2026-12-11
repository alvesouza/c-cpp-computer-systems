// MOS 4e ch. 8 Problem 7: test-and-set lock (spins on the atomic exchange, like Fig. 2-25's TSL loop)
// vs test-and-test-and-set (spins on a plain load, exchanges only when the lock looks free).
// T threads each do ITER lock/increment/unlock; the final counter must equal T*ITER.
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread spinlock.cpp -o spinlock
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

struct TAS {
    std::atomic<bool> locked{false};
    void lock() { while (locked.exchange(true, std::memory_order_acquire)) { } }
    void unlock() { locked.store(false, std::memory_order_release); }
};
struct TTAS {
    std::atomic<bool> locked{false};
    void lock() {
        for (;;) {
            if (!locked.exchange(true, std::memory_order_acquire)) return;
            while (locked.load(std::memory_order_relaxed)) { }   // pure read: line stays Shared
        }
    }
    void unlock() { locked.store(false, std::memory_order_release); }
};

constexpr long ITER = 1'000'000;

template <class Lock>
void bench(const char *name, int T) {
    double best = 1e30; long long last = 0;
    for (int rep = 0; rep < 3; ++rep) {
        Lock lk; long long counter = 0;
        auto t0 = std::chrono::steady_clock::now();
        std::vector<std::thread> ts;
        for (int t = 0; t < T; ++t)
            ts.emplace_back([&] { for (long k = 0; k < ITER; ++k) { lk.lock(); ++counter; lk.unlock(); } });
        for (auto &t : ts) t.join();
        auto t1 = std::chrono::steady_clock::now();
        best = std::min(best, std::chrono::duration<double, std::milli>(t1 - t0).count());
        last = counter;
    }
    std::printf("%-5s T=%d: %8.1f ms (best of 3), counter %lld (expected %lld)\n",
                name, T, best, last, (long long) T * ITER);
}

int main() {
    for (int T : {1, 2, 4, 8}) { bench<TAS>("TAS", T); bench<TTAS>("TTAS", T); }
}
