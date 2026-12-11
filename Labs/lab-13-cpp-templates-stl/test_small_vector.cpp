// Lab 13 test: randomized differential test of small_vector against std::vector, plus the lab's
// target checks. Prints one PASS/FAIL line per check; exit status = number of failed checks.
// With the starter small_vector.hpp the SBO and concept checks FAIL by design (README, "Starter state").
#include "alloc_count.hpp"
#include "small_vector.hpp"

#include <algorithm>
#include <concepts>
#include <cstdio>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int g_failed = 0;

void check(bool ok, const char* name) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++g_failed;
}

template <class SV, class V>
bool same(const SV& a, const V& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
}

/// Runs `steps` random operations on a small_vector<T, N> and a std::vector<T> in lockstep and returns
/// false at the first state where they differ. make(rng) produces a fresh element value.
template <class T, std::size_t N, class Make>
bool differential(unsigned seed, int steps, Make make) {
    std::mt19937 rng(seed);
    small_vector<T, N> sv;
    std::vector<T> v;
    for (int step = 0; step < steps; ++step) {
        switch (rng() % 10) {
        case 0: case 1: { T x = make(rng); sv.push_back(x); v.push_back(x); break; }
        case 2: case 3: { T x = make(rng); T y = x; sv.push_back(std::move(x)); v.push_back(std::move(y)); break; }
        case 4: { T x = make(rng); sv.emplace_back(x); v.emplace_back(x); break; }
        case 5: if (!v.empty()) { sv.pop_back(); v.pop_back(); } break;
        case 6: if (!v.empty()) { std::size_t i = rng() % v.size(); sv.push_back(sv[i]); v.push_back(v[i]); } break;  // aliasing
        case 7: { std::size_t n = rng() % 40; sv.reserve(n); v.reserve(n); break; }
        case 8: { small_vector<T, N> c = sv; small_vector<T, N> m = std::move(c); sv = m; sv = std::move(m); break; }
        case 9: if (rng() % 8 == 0) { sv.clear(); v.clear(); } break;
        }
        if (!same(sv, v) || sv.capacity() < sv.size()) {
            std::printf("      diverged at step %d\n", step);
            return false;
        }
    }
    return true;
}

/// Element whose copy constructor throws on the countdown-th copy; its move is NOT noexcept, so
/// growth must copy (std::move_if_noexcept) and the strong guarantee is testable. Counts live objects.
struct Thrower {
    static inline int countdown = -1;  // < 0: never throw
    static inline int live = 0;
    int v;
    explicit Thrower(int x) : v(x) { ++live; }
    Thrower(const Thrower& o) : v(o.v) {
        if (countdown >= 0 && countdown-- == 0) throw std::runtime_error("copy");
        ++live;
    }
    Thrower(Thrower&& o) : Thrower(static_cast<const Thrower&>(o)) { o.v = -999; }  // may throw; marks the source moved-from
    Thrower& operator=(const Thrower&) = default;
    ~Thrower() { --live; }
    bool operator==(const Thrower&) const = default;
};

/// For sizes 0..max_size and every throw position k, push_back must either succeed or leave the
/// vector exactly as before (strong guarantee), with no leaked elements.
template <std::size_t N>
bool strong_guarantee(int max_size) {
    for (int sz = 0; sz <= max_size; ++sz) {
        for (int k = 0; k <= sz + 1; ++k) {
            {
                small_vector<Thrower, N> sv;
                for (int i = 0; i < sz; ++i) sv.push_back(Thrower(i));
                std::vector<Thrower> before(sv.begin(), sv.end());
                Thrower extra(-1);
                Thrower::countdown = k;
                try {
                    sv.push_back(extra);
                    Thrower::countdown = -1;
                    before.push_back(extra);
                } catch (const std::runtime_error&) {
                    Thrower::countdown = -1;
                }
                if (!same(sv, before)) return false;
            }
            if (Thrower::live != 0) return false;
        }
    }
    return true;
}

}  // namespace

int main() {
    const AllocStats start;

    auto rand_string = [](std::mt19937& r) { return std::string(r() % 40, static_cast<char>('a' + r() % 26)); };
    auto rand_int = [](std::mt19937& r) { return static_cast<int>(r()); };
    check(differential<std::string, 4>(1, 200000, rand_string), "differential vs std::vector, std::string, N=4");
    check(differential<int, 8>(2, 200000, rand_int), "differential vs std::vector, int, N=8");
    check(differential<std::string, 1>(3, 50000, rand_string), "differential vs std::vector, std::string, N=1");

    check(strong_guarantee<4>(12), "strong guarantee of push_back for every throw position (N=4)");

    {
        small_vector<std::unique_ptr<int>, 2> sv;
        for (int i = 0; i < 5; ++i) sv.push_back(std::make_unique<int>(i));
        small_vector<std::unique_ptr<int>, 2> moved = std::move(sv);
        check(moved.size() == 5 && *moved[4] == 4, "move-only element type (unique_ptr) works");
    }

    // TODO(2) target: copying a small_vector of a move-only type must not even be declared.
    check(!std::copy_constructible<small_vector<std::unique_ptr<int>, 2>>,
          "concepts: small_vector<unique_ptr<int>,2> is not copy_constructible");

    {
        const AllocStats before;
        { small_vector<int, 8> sv; for (int i = 0; i < 8; ++i) sv.push_back(i); }
        check((AllocStats{} - before).allocs == 0, "SBO: 8 push_backs into small_vector<int,8> allocate 0 times");
    }
    {
        const AllocStats before;
        { small_vector<int, 8> sv; for (int i = 0; i < 9; ++i) sv.push_back(i); }
        check((AllocStats{} - before).allocs == 1, "SBO: the 9th push_back into small_vector<int,8> allocates exactly once");
    }

    const AllocStats leak = AllocStats{} - start;
    check(leak.allocs == leak.frees, "no leaks: operator new calls == operator delete calls");
    std::printf("%d check(s) failed\n", g_failed);
    return g_failed;
}
