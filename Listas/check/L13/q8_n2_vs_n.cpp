// L13 Q8 (TC++PL 3e 18.13[1]): an O(N*N) algorithm that beats an O(N) one for N > 10.
// Task: does an array of N ints contain a duplicate? (no duplicates present: worst case)
//   quadratic: compare every pair in place (N(N-1)/2 comparisons, no allocation)
//   linear:    insert into std::unordered_set (expected O(1) per insert, one node allocation each)
// Prints median ns per call over repeated trials for several N.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <random>
#include <unordered_set>
#include <vector>

static bool dup_quadratic(const std::vector<int>& a) {
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = i + 1; j < a.size(); ++j)
            if (a[i] == a[j]) return true;
    return false;
}

static bool dup_hash(const std::vector<int>& a) {
    std::unordered_set<int> seen;
    for (int x : a)
        if (!seen.insert(x).second) return true;
    return false;
}

template <class F>
static double median_ns(F f, const std::vector<int>& a) {
    const int reps = std::max(20, 200000 / static_cast<int>(a.size()));
    std::vector<double> t;
    volatile bool sink = false;
    for (int trial = 0; trial < 9; ++trial) {
        auto t0 = std::chrono::steady_clock::now();
        for (int r = 0; r < reps; ++r) sink = sink ^ f(a);
        auto t1 = std::chrono::steady_clock::now();
        t.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count() / reps);
    }
    std::sort(t.begin(), t.end());
    return t[t.size() / 2];
}

int main() {
    std::mt19937 rng(12345);
    std::printf("%6s %14s %14s %8s\n", "N", "quadratic ns", "hash-set ns", "ratio");
    for (int n : {8, 16, 32, 64, 128, 256, 512, 1024, 2048}) {
        std::vector<int> a(n);
        std::iota(a.begin(), a.end(), 0);
        std::shuffle(a.begin(), a.end(), rng);
        double q = median_ns(dup_quadratic, a), h = median_ns(dup_hash, a);
        std::printf("%6d %14.0f %14.0f %8.2f\n", n, q, h, q / h);
    }
}
