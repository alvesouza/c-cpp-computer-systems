// L04 Q2 (Sutter, More Exceptional C++, Item 36): direct vs copy initialization, revisited in C++17.
// Counts the special member calls in the cases where C++17 changed the answer.
#include <cstdio>
#include <type_traits>

struct T {
    static inline int def = 0, copy = 0, move = 0;
    T() { ++def; }
    T(const T&) { ++copy; }
    T(T&&) noexcept { ++move; }
    static void reset() { def = copy = move = 0; }
    static void show(const char* what) { std::printf("%-34s default=%d copy=%d move=%d\n", what, def, copy, move); }
};

T f(T t) { return t; }   // passing (copy-init of t) and returning (copy-init of the result)

struct E { explicit E(int) {} };  // explicit: usable by direct-initialization only

int main() {
    T::reset(); { T r = f(T()); (void)r; }                         T::show("T r = f(T());");
    T::reset(); { T a; T r = f(a); (void)r; }                      T::show("T a; T r = f(a);");
    T::reset(); try { throw T(); } catch (T t) {}         T::show("throw T(); catch (T t)");
    T::reset(); try { throw T(); } catch (const T&) {}    T::show("throw T(); catch (const T&)");
    T::reset(); { T a; T b = a; T c(a); (void)b; (void)c; } T::show("T b = a; T c(a);");
    static_assert(std::is_constructible_v<E, int>);       // E e(1);   direct-init: OK
    static_assert(!std::is_convertible_v<int, E>);        // E e = 1;  copy-init: ill-formed
    std::puts("E e(1) compiles, E e = 1 does not (explicit constructor)");
}
