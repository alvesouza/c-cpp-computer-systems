// L13 Q2 (TC++PL 3e 13.9[15]): three differences between a function template and a macro.
#include <cstdio>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
template <class T> T max_t(T a, T b) { return a > b ? a : b; }

#define SQUARE(x) x * x                       // unparenthesised on purpose
template <class T> T square_t(T x) { return x * x; }

namespace geo { struct Box { int w; int area() const { return w * w; } }; }

int main() {
    // 1. Evaluation: a macro argument is substituted textually, so i++ runs twice.
    int i = 5, j = 3;
    int m1 = MAX(i++, j);
    std::printf("macro:    MAX(i++, j) = %d, i afterwards = %d\n", m1, i);
    i = 5;
    int m2 = max_t(i++, j);
    std::printf("template: max_t(i++, j) = %d, i afterwards = %d\n", m2, i);

    // 2. Precedence: the macro expands to 1 + 2 * 1 + 2.
    std::printf("macro:    SQUARE(1 + 2) = %d; template: square_t(1 + 2) = %d\n", SQUARE(1 + 2), square_t(1 + 2));

    // 3. Types: the template deduces T and refuses mixed types; the macro compares
    //    anything, converting silently (here -1 becomes 4294967295u).
    unsigned u = 1;
    std::printf("macro:    MAX(-1, 1u) = %u\n", MAX(-1, u));
    // max_t(-1, u);   // error: deduced conflicting types for parameter 'T' ('int' and 'unsigned int')

    // 4. Scope: a template obeys namespaces and overloading; a macro named like a
    //    member function would rewrite geo::Box::area everywhere after its #define.
    std::printf("scope:    Box{4}.area() = %d\n", geo::Box{4}.area());

    // 5. Identity: a template specialisation is a real function with an address.
    int (*pf)(int, int) = max_t<int>;
    std::printf("address:  (*pf)(2, 7) = %d\n", pf(2, 7));
}
