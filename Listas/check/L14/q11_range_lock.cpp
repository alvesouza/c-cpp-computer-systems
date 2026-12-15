// Byte-range lock table (the idea behind CS 61 Pset 6), cited by the class-14 deck frame
// "Byte-range locks: tested". It was the solution program of the former original Question 11 of
// list L14 (replaced by OSTEP Ch. 29 HW Q4 on 2026-12-12); reconstructed from that solution.
// 8 std::jthreads x 20000 random ranges over 256 plain counters; offset in [0,256), length 1..16,
// 75% write locks (increment every counter in the range), 25% read locks (only read).
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread q11_range_lock.cpp -o q11_range_lock
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

class RangeLock {
    struct R { std::int64_t off, len; bool write; };
    std::mutex m_;
    std::condition_variable cv_;
    std::vector<R> held_;
    // Conflict iff the half-open ranges overlap and at least one of the two is a write.
    bool conflicts(std::int64_t off, std::int64_t len, bool write) const {
        for (const R& r : held_)
            if (off < r.off + r.len && r.off < off + len && (write || r.write)) return true;
        return false;
    }
public:
    // Blocks until [off, off+len) can be held in the requested mode.
    void lock(std::int64_t off, std::int64_t len, bool write) {
        std::unique_lock lk(m_);
        cv_.wait(lk, [&] { return !conflicts(off, len, write); });   // loops until the predicate holds
        held_.push_back({off, len, write});
    }
    // Releases one hold equal to (off, len, write) and wakes every waiter (their predicates differ).
    void unlock(std::int64_t off, std::int64_t len, bool write) {
        {
            std::lock_guard lk(m_);
            for (auto it = held_.begin(); it != held_.end(); ++it)
                if (it->off == off && it->len == len && it->write == write) { held_.erase(it); break; }
        }
        cv_.notify_all();
    }
};

int main() {
    constexpr int kThreads = 8, kOps = 20000, kBytes = 256;
    RangeLock rl;
    std::vector<long> counter(kBytes, 0);                       // plain longs: protected only by rl
    std::vector<std::vector<long>> mine(kThreads, std::vector<long>(kBytes, 0));
    {
        std::vector<std::jthread> ts;
        for (int t = 0; t < kThreads; ++t)
            ts.emplace_back([&, t] {
                std::mt19937 rng(1000 + t);
                std::uniform_int_distribution<int> off(0, kBytes - 1), len(1, 16), pct(0, 99);
                for (int i = 0; i < kOps; ++i) {
                    std::int64_t o = off(rng), l = std::min<std::int64_t>(len(rng), kBytes - o);
                    bool w = pct(rng) < 75;
                    rl.lock(o, l, w);
                    long sink = 0;
                    for (std::int64_t b = o; b < o + l; ++b) {
                        if (w) { ++counter[b]; ++mine[t][b]; } else sink += counter[b];
                    }
                    (void)sink;
                    rl.unlock(o, l, w);
                }
            });
    }                                                            // jthreads join here
    long total = 0;
    bool ok = true;
    for (int b = 0; b < kBytes; ++b) {
        long expect = 0;
        for (int t = 0; t < kThreads; ++t) expect += mine[t][b];
        ok = ok && counter[b] == expect;
        total += counter[b];
    }
    std::printf("byte increments = %ld, every byte matches its expected count: %s\n", total, ok ? "yes" : "NO");
    return ok ? 0 : 1;
}
