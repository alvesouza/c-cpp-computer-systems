// L04 Q3 (original): which special members does the compiler declare, and what do they do?
#include <cstdio>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

struct Tracker {                                  // reports whether it was copied or moved
    static inline int copies = 0, moves = 0;
    Tracker() = default;
    Tracker(const Tracker&) { ++copies; }
    Tracker(Tracker&&) noexcept { ++moves; }
    Tracker& operator=(const Tracker&) { ++copies; return *this; }
    Tracker& operator=(Tracker&&) noexcept { ++moves; return *this; }
};

struct A { std::string a; int* p = nullptr; Tracker t; };   // nothing user-declared
struct B { Tracker t; ~B() {} };                             // user-declared destructor
struct C { Tracker t; C() = default; C(C&&) = default; };    // user-declared move constructor
struct D { std::unique_ptr<int> p; Tracker t; };             // member is move-only

template <class X> void move_one(const char* name) {
    Tracker::copies = Tracker::moves = 0;
    X x; X y = std::move(x); (void)y;
    std::printf("%s: X y = std::move(x) -> Tracker copies=%d moves=%d\n", name, Tracker::copies, Tracker::moves);
}

int main() {
    static_assert(std::is_copy_constructible_v<A> && std::is_nothrow_move_constructible_v<A>);
    static_assert(std::is_copy_constructible_v<B> && std::is_move_constructible_v<B>);
    static_assert(!std::is_nothrow_move_constructible_v<B>);  // "move" of B is its copy ctor
    static_assert(!std::is_copy_constructible_v<C> && !std::is_copy_assignable_v<C>);
    static_assert(!std::is_move_assignable_v<C>);              // move assignment not declared, copy deleted
    static_assert(!std::is_copy_constructible_v<D> && std::is_nothrow_move_constructible_v<D>);
    move_one<A>("A"); move_one<B>("B"); move_one<C>("C"); move_one<D>("D");
    int v = 7;
    A a1{"x", &v, {}}; A a2 = a1;                                  // shallow copy of the raw pointer
    std::printf("A copy shares p: %s\n", a1.p == a2.p ? "yes" : "no");
}
