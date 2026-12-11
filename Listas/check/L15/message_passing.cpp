// L15 (original exercise): message passing. The producer writes data = i, then flag = i, for
// i = 1..N; the consumer reads flag, then data. Under release/acquire, data >= flag is guaranteed
// (the store data = f happens-before the acquire load that read flag == f). Under relaxed it is
// allowed to see data < flag. Counts the stale reads observed.
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread message_passing.cpp -o message_passing
#include <atomic>
#include <cstdio>
#include <thread>

constexpr long N = 20'000'000;

template <std::memory_order ST, std::memory_order LD>
long run() {
    std::atomic<long> data{0}, flag{0};
    long stale = 0;
    std::thread producer([&] {
        for (long i = 1; i <= N; ++i) {
            data.store(i, std::memory_order_relaxed);
            flag.store(i, ST);
        }
    });
    std::thread consumer([&] {
        long f = 0;
        while (f < N) {
            f = flag.load(LD);
            long d = data.load(std::memory_order_relaxed);
            if (d < f) ++stale;
        }
    });
    producer.join(); consumer.join();
    return stale;
}

int main() {
    using std::memory_order;
    std::printf("relaxed flag         : %ld stale reads (data < flag)\n", run<memory_order::relaxed, memory_order::relaxed>());
    std::printf("release/acquire flag : %ld stale reads (data < flag)\n", run<memory_order::release, memory_order::acquire>());
}
