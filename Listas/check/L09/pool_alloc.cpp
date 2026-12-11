// TC++PL 3e Exercise 19.6[9]: Pool_alloc completed as a C++20 allocator and timed
// against std::allocator.  Build: g++ -std=c++20 -O2 -Wall pool_alloc.cpp -o pool_alloc
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <list>
#include <map>
#include <new>
#include <vector>

// Stroustrup's Pool (TC++PL 3e Sec. 19.4.2), modernised only where C++20 needs it:
// deleted copy, element size rounded up so every element stays suitably aligned.
class Pool {
    struct Link { Link* next; };
    struct Chunk {
        enum { size = 8 * 1024 - 16 };
        Chunk* next;
        alignas(std::max_align_t) char mem[size];
    };
    Chunk* chunks = nullptr;
    const unsigned esize;
    Link* head = nullptr;

    void grow()                      // carve a new chunk into a list of esize pieces
    {
        Chunk* n = new Chunk;
        n->next = chunks;
        chunks = n;
        const int nelem = Chunk::size / esize;
        char* start = n->mem;
        char* last = &start[(nelem - 1) * esize];
        for (char* p = start; p < last; p += esize)
            reinterpret_cast<Link*>(p)->next = reinterpret_cast<Link*>(p + esize);
        reinterpret_cast<Link*>(last)->next = nullptr;
        head = reinterpret_cast<Link*>(start);
    }
public:
    explicit Pool(unsigned sz, unsigned align)
        : esize((std::max<unsigned>(sz, sizeof(Link)) + align - 1) / align * align) {}
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;
    ~Pool()
    {
        while (chunks) { Chunk* p = chunks; chunks = chunks->next; delete p; }
    }
    void* alloc()
    {
        if (head == nullptr) grow();
        Link* p = head;
        head = p->next;
        return p;
    }
    void free(void* b)
    {
        Link* p = static_cast<Link*>(b);
        p->next = head;
        head = p;
    }
};

// Pool_alloc<T>: single objects come from a per-type static Pool (O(1), no header);
// arrays (n > 1) and over-aligned types go to ::operator new. Stateless, so every
// Pool_alloc compares equal, which the standard containers may assume (Sec. 19.4.2).
// The C++98 members of Sec. 19.4.1 (pointer typedefs, address, construct, destroy,
// max_size, rebind) are supplied by std::allocator_traits since C++11; C++20 removed
// them from std::allocator itself. ponytail: not thread-safe (one global free list per T).
template <class T>
struct Pool_alloc {
    using value_type = T;
    static constexpr bool pooled = alignof(T) <= alignof(std::max_align_t);

    Pool_alloc() noexcept = default;
    template <class U> Pool_alloc(const Pool_alloc<U>&) noexcept {}

    static Pool& mem()
    {
        static Pool p(sizeof(T), alignof(T));
        return p;
    }
    T* allocate(std::size_t n)
    {
        if (n == 1 && pooled) return static_cast<T*>(mem().alloc());
        if (n > std::size_t(-1) / sizeof(T)) throw std::bad_array_new_length();
        return static_cast<T*>(::operator new(n * sizeof(T), std::align_val_t(alignof(T))));
    }
    void deallocate(T* p, std::size_t n) noexcept
    {
        if (n == 1 && pooled) { mem().free(p); return; }
        ::operator delete(p, n * sizeof(T), std::align_val_t(alignof(T)));
    }
    template <class U> bool operator==(const Pool_alloc<U>&) const noexcept { return true; }
};

template <class F>
static double best_ms(F f)              // median of 7 runs, milliseconds
{
    std::vector<double> t;
    for (int r = 0; r < 7; ++r) {
        auto a = std::chrono::steady_clock::now();
        f();
        t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
    }
    std::sort(t.begin(), t.end());
    return t[3];
}

template <class Alloc>
static long list_churn()                 // 1e6 push_back, then erase every other, refill
{
    std::list<int, Alloc> l;
    for (int i = 0; i < 1000000; ++i) l.push_back(i);
    for (auto it = l.begin(); it != l.end();) { it = l.erase(it); if (it != l.end()) ++it; }
    for (int i = 0; i < 500000; ++i) l.push_front(i);
    long s = 0;
    for (int x : l) s += x;
    return s;
}

template <class Alloc>
static long map_churn()                  // 2e5 inserts and erases in a std::map
{
    std::map<int, int, std::less<int>, Alloc> m;
    for (int i = 0; i < 200000; ++i) m[(i * 7919) % 200003] = i;
    for (int i = 0; i < 200000; i += 2) m.erase((i * 7919) % 200003);
    return static_cast<long>(m.size());
}

template <class Alloc>
static long raw_churn()                  // 1e7 single-object allocate/deallocate, 1000 live
{
    Alloc a;
    typename Alloc::value_type* live[1000] = {};
    unsigned x = 12345;
    long s = 0;
    for (int i = 0; i < 10000000; ++i) {
        x = x * 1664525u + 1013904223u;
        auto& slot = live[(x >> 8) % 1000];
        if (slot) { s += *slot; a.deallocate(slot, 1); slot = nullptr; }
        else { slot = a.allocate(1); *slot = i; }
    }
    for (auto p : live) if (p) a.deallocate(p, 1);
    return s;
}

int main()
{
    // correctness: same results with both allocators, vector (n > 1) path included
    std::vector<double, Pool_alloc<double>> v(1000, 1.5);
    double vs = 0;
    for (double d : v) vs += d;
    bool ok = vs == 1500.0
              && list_churn<std::allocator<int>>() == list_churn<Pool_alloc<int>>()
              && raw_churn<std::allocator<long>>() == raw_churn<Pool_alloc<long>>()
              && map_churn<std::allocator<std::pair<const int, int>>>()
                     == map_churn<Pool_alloc<std::pair<const int, int>>>();
    std::printf("results equal: %s\n", ok ? "yes" : "NO");

    volatile long sink = 0;
    double l1 = best_ms([&] { sink = sink + list_churn<std::allocator<int>>(); });
    double l2 = best_ms([&] { sink = sink + list_churn<Pool_alloc<int>>(); });
    double m1 = best_ms([&] { sink = sink + map_churn<std::allocator<std::pair<const int, int>>>(); });
    double m2 = best_ms([&] { sink = sink + map_churn<Pool_alloc<std::pair<const int, int>>>(); });
    double r1 = best_ms([&] { sink = sink + raw_churn<std::allocator<long>>(); });
    double r2 = best_ms([&] { sink = sink + raw_churn<Pool_alloc<long>>(); });
    std::printf("raw churn:  std::allocator %.1f ms, Pool_alloc %.1f ms, ratio %.2f\n", r1, r2, r1 / r2);
    std::printf("list churn: std::allocator %.1f ms, Pool_alloc %.1f ms, ratio %.2f\n", l1, l2, l1 / l2);
    std::printf("map churn:  std::allocator %.1f ms, Pool_alloc %.1f ms, ratio %.2f\n", m1, m2, m1 / m2);
    return ok ? 0 : 1;
}
