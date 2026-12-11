// L13 Q10 (original): where the bytes of smart pointers and lambdas live.
// Replaces global operator new/delete to count heap allocations. Build with
// -fno-assume-sane-operators-new-delete: gcc 15 otherwise assumes operator new touches no
// global state and caches the counters across the calls.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <new>

static int g_new = 0, g_delete = 0;
void* operator new(std::size_t n) { ++g_new; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc{}; }
void operator delete(void* p) noexcept { if (p) ++g_delete; std::free(p); }
void operator delete(void* p, std::size_t) noexcept { if (p) ++g_delete; std::free(p); }

struct Big {
    std::array<char, 4096> buf{};
    ~Big() { std::printf("  ~Big() runs (new=%d delete=%d so far)\n", g_new, g_delete); }
};

int main() {
    auto del = [](int* p) { delete p; };
    std::printf("sizeof unique_ptr<int>                 = %zu\n", sizeof(std::unique_ptr<int>));
    std::printf("sizeof unique_ptr<int, void(*)(int*)>  = %zu\n", sizeof(std::unique_ptr<int, void (*)(int*)>));
    std::printf("sizeof unique_ptr<int, lambda deleter> = %zu\n", sizeof(std::unique_ptr<int, decltype(del)>));
    std::printf("sizeof shared_ptr<int>                 = %zu\n", sizeof(std::shared_ptr<int>));
    std::printf("sizeof weak_ptr<int>                   = %zu\n", sizeof(std::weak_ptr<int>));

    g_new = g_delete = 0;
    { std::shared_ptr<int> a(new int(42)); }
    std::printf("shared_ptr<int>(new int): allocations=%d deallocations=%d\n", g_new, g_delete);
    g_new = g_delete = 0;
    { auto b = std::make_shared<int>(42); }
    std::printf("make_shared<int>:         allocations=%d deallocations=%d\n", g_new, g_delete);

    std::printf("make_shared<Big> with a weak_ptr that outlives it:\n");
    g_new = g_delete = 0;
    std::weak_ptr<Big> w;
    {
        auto s = std::make_shared<Big>();
        w = s;
    }   // last shared_ptr gone: ~Big runs, but the block stays (weak count > 0)
    std::printf("  after last shared_ptr: expired=%d, deallocations=%d\n", w.expired(), g_delete);
    w.reset();
    std::printf("  after weak_ptr reset:  deallocations=%d\n", g_delete);

    int n = 5, k = 7;
    auto byval  = [n](int x) { return x + n; };
    auto byref  = [&n](int x) { return x + n; };
    auto none   = [](int x) { return x + 1; };
    auto three  = [n, k, m = 9](int x) { return x + n + k + m; };
    std::array<long long, 4> arr{1, 2, 3, 4};   // 32 bytes (long is 4 bytes on Windows)
    auto big    = [arr](int x) { return x + static_cast<int>(arr[0]); };
    std::printf("sizeof [n]=%zu [&n]=%zu []=%zu [n,k,m]=%zu [array<long long,4>]=%zu std::function<int(int)>=%zu\n",
                sizeof(byval), sizeof(byref), sizeof(none), sizeof(three), sizeof(big), sizeof(std::function<int(int)>));
    int (*fp)(int) = none;                 // captureless lambda converts to a function pointer
    std::printf("fp(1)=%d byval(1)=%d byref(1)=%d\n", fp(1), byval(1), byref(1));

    g_new = 0; { std::function<int(int)> f = byval; (void)f(1); }
    std::printf("std::function holding [n]:              allocations=%d\n", g_new);
    g_new = 0; { std::function<int(int)> f = three; (void)f(1); }
    std::printf("std::function holding [n,k,m] (12 B):   allocations=%d\n", g_new);
    g_new = 0; { std::function<int(int)> f = big; (void)f(1); }
    std::printf("std::function holding [array<long long,4>]:  allocations=%d\n", g_new);
}
