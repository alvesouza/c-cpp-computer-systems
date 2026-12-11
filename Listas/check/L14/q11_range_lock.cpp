// L14 Q11 (original): a byte-range lock table with std::mutex + std::condition_variable.
// Two requests conflict iff their ranges overlap and at least one is a write lock.
#include <cstdio>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

class RangeLock {
public:
    // Block until [off, off+len) can be held in the requested mode, then hold it.
    void lock(std::int64_t off, std::int64_t len, bool write) {
        std::unique_lock lk(m_);
        cv_.wait(lk, [&] { return !conflicts(off, len, write); });   // predicate loop
        held_.push_back({off, len, write});
    }
    // Release a range previously locked with exactly these arguments.
    void unlock(std::int64_t off, std::int64_t len, bool write) {
        {
            std::lock_guard lk(m_);
            for (auto it = held_.begin(); it != held_.end(); ++it)
                if (it->off == off && it->len == len && it->write == write) { held_.erase(it); break; }
        }
        cv_.notify_all();          // waiters wait for different ranges: wake all, each re-checks
    }
private:
    struct R { std::int64_t off, len; bool write; };
    bool conflicts(std::int64_t off, std::int64_t len, bool write) const {
        for (const R& r : held_)
            if (off < r.off + r.len && r.off < off + len && (write || r.write)) return true;
        return false;
    }
    std::mutex m_;
    std::condition_variable cv_;
    std::vector<R> held_;          // ponytail: linear scan, an interval tree if many ranges are held
};

int main() {
    constexpr int kBytes = 256, kThreads = 8, kIters = 20000;
    RangeLock rl;
    std::vector<long> counter(kBytes, 0);          // plain longs: protected only by the range locks
    std::vector<long> expected(kBytes, 0);
    std::mutex exp_m;
    {
        std::vector<std::jthread> ts;
        for (int t = 0; t < kThreads; ++t)
            ts.emplace_back([&, t] {
                std::mt19937 rng(1000 + t);
                std::vector<long> mine(kBytes, 0);
                for (int i = 0; i < kIters; ++i) {
                    int off = static_cast<int>(rng() % kBytes);
                    int len = 1 + static_cast<int>(rng() % 16);
                    if (off + len > kBytes) len = kBytes - off;
                    bool write = rng() % 4 != 0;      // 75 % writers
                    rl.lock(off, len, write);
                    if (write) for (int b = off; b < off + len; ++b) { ++counter[b]; ++mine[b]; }
                    else { long s = 0; for (int b = off; b < off + len; ++b) s += counter[b]; (void)s; }
                    rl.unlock(off, len, write);
                }
                std::lock_guard lk(exp_m);
                for (int b = 0; b < kBytes; ++b) expected[b] += mine[b];
            });
    }   // jthreads join here
    long total = 0;
    bool ok = true;
    for (int b = 0; b < kBytes; ++b) { total += counter[b]; ok = ok && counter[b] == expected[b]; }
    std::printf("byte increments = %ld, every byte matches its expected count: %s\n", total, ok ? "yes" : "NO");
    return ok ? 0 : 1;
}
