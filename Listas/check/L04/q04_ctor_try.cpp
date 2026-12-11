// L04 Q4 (Sutter, More Exceptional C++, Item 17): a constructor function try block sees the
// exception of a base or member constructor, after the constructed parts are destroyed, and
// cannot absorb it: falling off the end of the handler rethrows.
#include <cstdio>
#include <stdexcept>

struct A { A() { std::puts("A::A()"); } ~A() { std::puts("A::~A()"); } };
struct B { B() { std::puts("B::B() throws"); throw std::runtime_error("B failed"); } };

class C : private A {
    B b_;
public:
    C()
    try : A(), b_() {
        std::puts("C body (never reached)");
    } catch (const std::exception& e) {
        std::printf("C handler: caught '%s'\n", e.what());
        // no throw here: the exception is rethrown automatically at the end of the handler
    }
};

int main() {
    try {
        C c;
        std::puts("c constructed (never printed)");
    } catch (const std::exception& e) {
        std::printf("main: caught '%s' again -> c never existed\n", e.what());
    }
}
