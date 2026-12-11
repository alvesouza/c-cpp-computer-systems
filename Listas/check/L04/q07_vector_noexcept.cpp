// L04 Q7 (original): std::vector growth copies unless the move constructor is noexcept.
#include <cstdio>
#include <vector>

template <bool NoexceptMove> struct S {
    static inline int copies = 0, moves = 0;
    S() = default;
    S(const S&) { ++copies; }
    S(S&&) noexcept(NoexceptMove) { ++moves; }
};

template <bool N> void run(const char* name) {
    std::vector<S<N>> v;
    for (int i = 0; i < 5; ++i) {
        v.push_back(S<N>{});
        std::printf("  push %d: size=%zu capacity=%zu\n", i + 1, v.size(), v.capacity());
    }
    std::printf("%s: copies=%d moves=%d\n", name, S<N>::copies, S<N>::moves);
}

int main() {
    run<true>("noexcept move    ");
    run<false>("throwing move    ");
}
