// L13 Q9 (TC++PL 3e 17.8[22]): space overhead of each standard container on this implementation.
// A counting allocator records the bytes each container requests from the heap for N ints.
// (malloc's own per-block header is NOT included: it adds roughly 16 bytes per block on top.)
#include <cstddef>
#include <cstdio>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

static std::size_t g_bytes = 0, g_blocks = 0;

template <class T> struct Counting {
    using value_type = T;
    Counting() = default;
    template <class U> Counting(const Counting<U>&) {}
    T* allocate(std::size_t n) { g_bytes += n * sizeof(T); ++g_blocks; return std::allocator<T>{}.allocate(n); }
    void deallocate(T* p, std::size_t n) { g_bytes -= n * sizeof(T); --g_blocks; std::allocator<T>{}.deallocate(p, n); }
    template <class U> bool operator==(const Counting<U>&) const { return true; }
};

template <class C, class Fill>
static void report(const char* name, std::size_t n, Fill fill) {
    g_bytes = g_blocks = 0;
    {
        C c;
        fill(c, n);
        double per = static_cast<double>(sizeof(C) + g_bytes) / static_cast<double>(n);
        std::printf("%-22s sizeof=%3zu heap=%8zu B in %5zu blocks  (%.2f B/element, payload 4)\n",
                    name, sizeof(C), g_bytes, g_blocks, per);
    }
}

int main() {
    const std::size_t N = 1000;
    using I = int;
    using P = std::pair<const int, int>;
    auto push = [](auto& c, std::size_t n) { for (std::size_t i = 0; i < n; ++i) c.push_back(static_cast<I>(i)); };
    auto ins  = [](auto& c, std::size_t n) { for (std::size_t i = 0; i < n; ++i) c.insert(static_cast<I>(i)); };
    auto insm = [](auto& c, std::size_t n) { for (std::size_t i = 0; i < n; ++i) c.emplace(static_cast<I>(i), 0); };
    report<std::vector<I, Counting<I>>>("vector<int>", N, push);
    report<std::vector<I, Counting<I>>>("vector<int> reserved", N,
        [](auto& c, std::size_t n) { c.reserve(n); for (std::size_t i = 0; i < n; ++i) c.push_back(static_cast<I>(i)); });
    report<std::deque<I, Counting<I>>>("deque<int>", N, push);
    report<std::list<I, Counting<I>>>("list<int>", N, push);
    report<std::forward_list<I, Counting<I>>>("forward_list<int>", N,
        [](auto& c, std::size_t n) { for (std::size_t i = 0; i < n; ++i) c.push_front(static_cast<I>(i)); });
    report<std::set<I, std::less<I>, Counting<I>>>("set<int>", N, ins);
    report<std::map<I, I, std::less<I>, Counting<P>>>("map<int,int>", N, insm);
    report<std::unordered_set<I, std::hash<I>, std::equal_to<I>, Counting<I>>>("unordered_set<int>", N, ins);
    report<std::unordered_map<I, I, std::hash<I>, std::equal_to<I>, Counting<P>>>("unordered_map<int,int>", N, insm);
}
