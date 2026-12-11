// L15 (original exercise on MOS 4e Fig. 2-24): Peterson's algorithm with std::atomic under three
// memory-order choices. Two threads each enter/leave the critical region ITER times; inside it an
// occupancy counter detects a mutual-exclusion violation (two threads inside at once).
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread peterson.cpp -o peterson
#include <atomic>
#include <cstdio>
#include <thread>

constexpr long ITER = 2'000'000;

template <std::memory_order ST, std::memory_order LD>
long run() {
    std::atomic<int> turn{0};
    std::atomic<bool> interested[2] = {false, false};
    std::atomic<int> in_cs{0};
    std::atomic<long> violations{0};
    auto body = [&](int process) {
        int other = 1 - process;
        long v = 0;
        for (long k = 0; k < ITER; ++k) {
            interested[process].store(true, ST);                       // enter_region
            turn.store(process, ST);
            while (turn.load(LD) == process && interested[other].load(LD)) { /* spin */ }
            if (in_cs.fetch_add(1, std::memory_order_relaxed) != 0) ++v; // critical region
            in_cs.fetch_sub(1, std::memory_order_relaxed);
            interested[process].store(false, ST);                      // leave_region
        }
        violations += v;
    };
    std::thread t0(body, 0), t1(body, 1);
    t0.join(); t1.join();
    return violations.load();
}

int main() {
    using std::memory_order;
    std::printf("iterations per thread: %ld\n", ITER);
    std::printf("relaxed stores / relaxed loads : %ld violations\n",
                run<memory_order::relaxed, memory_order::relaxed>());
    std::printf("release stores / acquire loads : %ld violations\n",
                run<memory_order::release, memory_order::acquire>());
    std::printf("seq_cst stores / seq_cst loads : %ld violations\n",
                run<memory_order::seq_cst, memory_order::seq_cst>());
}
