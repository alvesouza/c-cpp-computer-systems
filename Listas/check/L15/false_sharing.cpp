// H&P 6e Exercise 5.28: four threads sum word_count. Compares
//   (orig)    interleaved indices p+4i, partial sums in a shared int sum[4]  (the book's code)
//   (b)       blocked ranges [p*n/4, (p+1)*n/4), shared int sum[4]
//   (c)       blocked ranges, sum padded to one 64-byte line per thread
//   (local)   blocked ranges, accumulate in a local, write sum[p] once
// sum[] is accessed through a volatile pointer so that, as in the book's code, every update is a
// store to memory (otherwise the compiler would keep sum[p] in a register and hide the effect).
// Build: g++ -std=c++20 -O2 -Wall -Wextra -pthread false_sharing.cpp -o false_sharing
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <thread>
#include <vector>

constexpr long n = 1L << 24;                 // divisible by 4
struct alignas(64) Padded { int v; };

static double time_ms(const std::function<void(int)> &work) {
    double best = 1e30;
    for (int rep = 0; rep < 5; ++rep) {
        auto t0 = std::chrono::steady_clock::now();
        std::vector<std::thread> ts;
        for (int p = 0; p <= 3; p++) ts.emplace_back(work, p);
        for (auto &t : ts) t.join();
        auto t1 = std::chrono::steady_clock::now();
        best = std::min(best, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return best;
}

int main() {
    std::vector<int> word_count(n);
    for (long i = 0; i < n; i++) word_count[i] = int(i % 3);
    long long expect = 0;
    for (long i = 0; i < n; i++) expect += word_count[i];
    const int *wc = word_count.data();

    alignas(64) int shared_sum[4];
    volatile int *sum = shared_sum;
    Padded padded[4];

    double t_orig = time_ms([&](int p) {
        sum[p] = 0;
        for (long i = 0; i < n / 4; i++) sum[p] = sum[p] + wc[p + 4 * i];
    });
    long long tot_orig = (long long) sum[0] + sum[1] + sum[2] + sum[3];

    double t_b = time_ms([&](int p) {
        sum[p] = 0;
        for (long i = p * n / 4; i < (p + 1) * n / 4; i++) sum[p] = sum[p] + wc[i];
    });
    long long tot_b = (long long) sum[0] + sum[1] + sum[2] + sum[3];

    double t_c = time_ms([&](int p) {
        volatile int *s = &padded[p].v;
        *s = 0;
        for (long i = p * n / 4; i < (p + 1) * n / 4; i++) *s = *s + wc[i];
    });
    long long tot_c = (long long) padded[0].v + padded[1].v + padded[2].v + padded[3].v;

    double t_l = time_ms([&](int p) {
        int acc = 0;
        for (long i = p * n / 4; i < (p + 1) * n / 4; i++) acc += wc[i];
        sum[p] = acc;
    });
    long long tot_l = (long long) sum[0] + sum[1] + sum[2] + sum[3];

    std::printf("n = %ld, expected total %lld\n", n, expect);
    std::printf("orig  (interleaved, shared sum[4]) : %8.2f ms  total %lld\n", t_orig, tot_orig);
    std::printf("(b)   (blocked, shared sum[4])     : %8.2f ms  total %lld\n", t_b, tot_b);
    std::printf("(c)   (blocked, padded sums)       : %8.2f ms  total %lld\n", t_c, tot_c);
    std::printf("local (blocked, local accumulator) : %8.2f ms  total %lld\n", t_l, tot_l);
    return !(tot_orig == expect && tot_b == expect && tot_c == expect && tot_l == expect);
}
