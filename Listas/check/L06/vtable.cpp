// L06 Question 10 (original): where the vptr lives and which vtable slot p->g() uses.
// Build: g++ -std=c++20 -O2 -Wall -Wextra vtable.cpp -o vtable.exe
//   asm: g++ -std=c++20 -O2 -mabi=sysv -S -fno-asynchronous-unwind-tables vtable.cpp -o -
// Reading the vtable by hand is outside the C++ standard (it relies on the Itanium C++ ABI
// that g++ uses, MinGW included); it is done here only to observe the layout.
#include <cstddef>
#include <cstdio>

struct Base {
    virtual ~Base() = default;
    virtual int f() const { return 1; }
    virtual int g() const { return 2; }
    int x = 0;
};

struct Derived final : Base {
    int f() const override { return 10; }
    int g() const override { return 20; }
};

int call_g(const Base *p) { return p->g(); }

int main() {
    Base b;
    Derived d;
    std::printf("sizeof(Base) = %zu, x at offset %td\n", sizeof(Base),
                reinterpret_cast<char *>(&b.x) - reinterpret_cast<char *>(&b));
    void *const *vb = *reinterpret_cast<void *const *const *>(&b);
    void *const *vd = *reinterpret_cast<void *const *const *>(&d);
    using Fn = int (*)(const Base *);
    std::printf("Base vtable:    slot2() = %d, slot3() = %d\n",
                reinterpret_cast<Fn>(vb[2])(&b), reinterpret_cast<Fn>(vb[3])(&b));
    std::printf("Derived vtable: slot2() = %d, slot3() = %d\n",
                reinterpret_cast<Fn>(vd[2])(&d), reinterpret_cast<Fn>(vd[3])(&d));
    std::printf("call_g(&b) = %d, call_g(&d) = %d\n", call_g(&b), call_g(&d));
}
