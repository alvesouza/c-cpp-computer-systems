// L15 Q10 (Herlihy et al. 2e, Exercise 11.3): the lock-free stack of Section 11.2 without a garbage
// collector. Nodes live in a fixed array and are recycled through per-thread pools; the top is one
// 64-bit atomic word holding (node index, stamp), the C++ analogue of AtomicStampedReference: every
// successful CAS increments the stamp, so a stale CAS (ABA) fails.
// Test: 4 threads x 10^6 rounds of push(own value) then pop(); every pushed value must be popped
// exactly once (checked with per-value counters).
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread pool_stack.cpp
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

constexpr std::uint32_t kNil = 0xFFFFFFFFu;

struct Node { long value; std::atomic<std::uint32_t> next; };

class LockFreeStack {
    std::vector<Node> nodes;                     // the node array: never freed while the stack lives
    std::atomic<std::uint64_t> top;              // (stamp << 32) | index
    static std::uint64_t pack(std::uint32_t idx, std::uint32_t stamp) { return (std::uint64_t)stamp << 32 | idx; }
    static std::uint32_t idx(std::uint64_t w) { return (std::uint32_t)w; }
    static std::uint32_t stamp(std::uint64_t w) { return (std::uint32_t)(w >> 32); }
public:
    explicit LockFreeStack(std::size_t capacity) : nodes(capacity), top(pack(kNil, 0)) {}
    // tryPush/push of Fig. 11.2, with the pool index in place of `new Node(value)`.
    void push(std::uint32_t n, long value) {
        nodes[n].value = value;
        std::uint64_t old = top.load(std::memory_order_relaxed);
        do nodes[n].next.store(idx(old), std::memory_order_relaxed);
        while (!top.compare_exchange_weak(old, pack(n, stamp(old) + 1),
                                          std::memory_order_release, std::memory_order_relaxed));
    }
    // tryPop/pop of Fig. 11.4; returns the node index (kNil if empty). The caller recycles the node.
    std::uint32_t pop() {
        std::uint64_t old = top.load(std::memory_order_acquire);
        while (idx(old) != kNil) {
            // Reading next of a node another thread may already have popped and reused is harmless:
            // the node memory stays valid (pool), and the stamp makes the CAS below fail in that case.
            std::uint32_t next = nodes[idx(old)].next.load(std::memory_order_relaxed);
            if (top.compare_exchange_weak(old, pack(next, stamp(old) + 1),
                                          std::memory_order_acquire, std::memory_order_acquire))
                return idx(old);
        }
        return kNil;
    }
    long value(std::uint32_t n) const { return nodes[n].value; }
};

int main() {
    constexpr int kThreads = 4, kRounds = 1'000'000, kPool = 8;      // 8 preallocated nodes per thread
    LockFreeStack s(kThreads * kPool);
    std::vector<std::atomic<int>> seen(kThreads * (long)kRounds);
    std::vector<char> pushed(kThreads * (long)kRounds, 0);          // entry v written only by v's thread
    std::vector<std::thread> ts;
    for (int t = 0; t < kThreads; ++t)
        ts.emplace_back([&, t] {
            std::vector<std::uint32_t> pool;                        // thread-local pool of free nodes
            for (int k = 0; k < kPool; ++k) pool.push_back(t * kPool + k);
            for (long r = 0; r < kRounds; ++r) {
                long v = t * (long)kRounds + r;
                if (!pool.empty()) {                                 // pool empty: skip this push
                    std::uint32_t n = pool.back(); pool.pop_back();
                    pushed[v] = 1;
                    s.push(n, v);
                }
                std::uint32_t m = s.pop();                           // may be another thread's node
                if (m != kNil) { seen[s.value(m)].fetch_add(1, std::memory_order_relaxed); pool.push_back(m); }
            }
        });
    for (auto& th : ts) th.join();
    long npushed = 0, ok = 0, bad = 0, left = 0;
    for (std::uint32_t m; (m = s.pop()) != kNil;) seen[s.value(m)].fetch_add(1), ++left;
    for (std::size_t v = 0; v < seen.size(); ++v) {
        npushed += pushed[v];
        (seen[v].load() == pushed[v] ? ok : bad)++;
    }
    std::printf("pushed %ld values; every pushed value popped exactly once, none invented: %s"
                " (mismatches %ld, left on stack at end %ld)\n", npushed, bad ? "NO" : "yes", bad, left);
    return bad != 0;
}
