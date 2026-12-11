// Lab 13 benchmark: sizeof, allocation counts and push_back throughput of small_vector vs
// std::vector / std::deque / std::list. Build optimised (RelWithDebInfo or Release); report the
// medians together with the machine, compiler and flags in RESULTS.md.
#include "alloc_count.hpp"
#include "small_vector.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <list>
#include <vector>

namespace {

/// Trivially copyable element of exactly S bytes: varies the element size, and each S is a new
/// instantiation of every container template (template bloat, README task 5).
template <std::size_t S>
struct Blob {
    unsigned char b[S];
};

volatile unsigned char g_sink;

/// Median time in ns per push_back of n elements into a fresh C, over `reps` repetitions.
template <class C>
double ns_per_push(std::size_t n, int reps) {
    using T = typename C::value_type;
    std::vector<double> t;
    for (int r = 0; r < reps; ++r) {
        auto t0 = std::chrono::steady_clock::now();
        {
            C c;
            T x{};
            for (std::size_t i = 0; i < n; ++i) {
                x.b[0] = static_cast<unsigned char>(i);
                c.push_back(x);
            }
            g_sink = c.back_byte();
        }
        auto t1 = std::chrono::steady_clock::now();
        t.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(n));
    }
    std::sort(t.begin(), t.end());
    return t[t.size() / 2];
}

/// Thin wrapper so every container exposes the last element's first byte the same way.
template <class Base>
struct Probe : Base {
    unsigned char back_byte() const {
        auto it = this->end();
        return (*--it).b[0];
    }
};

/// operator new calls made while pushing n ints into a fresh C (including its destruction).
template <class C>
std::size_t allocs_for(std::size_t n) {
    const AllocStats before;
    {
        C c;
        for (std::size_t i = 0; i < n; ++i) c.push_back(static_cast<int>(i));
    }
    return (AllocStats{} - before).allocs;
}

template <std::size_t S>
void throughput_row(std::size_t n, int reps) {
    double sv = ns_per_push<Probe<small_vector<Blob<S>, 16>>>(n, reps);
    double v = ns_per_push<Probe<std::vector<Blob<S>>>>(n, reps);
    double d = ns_per_push<Probe<std::deque<Blob<S>>>>(n, reps);
    double l = ns_per_push<Probe<std::list<Blob<S>>>>(n, reps);
    std::printf("%5zu B  %12.2f %12.2f %12.2f %12.2f\n", S, sv, v, d, l);
}

}  // namespace

int main() {
    std::printf("== sizeof (bytes)\n");
    std::printf("small_vector<int,8>        %zu\n", sizeof(small_vector<int, 8>));
    std::printf("small_vector<int,16>       %zu\n", sizeof(small_vector<int, 16>));
    std::printf("small_vector<Blob<64>,8>   %zu\n", sizeof(small_vector<Blob<64>, 8>));
    std::printf("std::vector<int>           %zu\n", sizeof(std::vector<int>));
    std::printf("std::deque<int>            %zu\n", sizeof(std::deque<int>));
    std::printf("std::list<int>             %zu\n", sizeof(std::list<int>));

    std::printf("\n== operator new calls to push_back n ints\n");
    std::printf("%8s %16s %12s %12s %12s\n", "n", "small_vec<int,8>", "vector", "deque", "list");
    for (std::size_t n : {1u, 8u, 9u, 100u, 10000u}) {
        std::printf("%8zu %16zu %12zu %12zu %12zu\n", n, allocs_for<small_vector<int, 8>>(n),
                    allocs_for<std::vector<int>>(n), allocs_for<std::deque<int>>(n), allocs_for<std::list<int>>(n));
    }

    const std::size_t n = 1u << 18;
    const int reps = 9;
    std::printf("\n== push_back throughput, n = %zu, median of %d runs, ns per element\n", n, reps);
    std::printf("%7s  %12s %12s %12s %12s\n", "elem", "small_vec16", "vector", "deque", "list");
    throughput_row<8>(n, reps);
    throughput_row<64>(n, reps);
    throughput_row<256>(n, reps);
}
