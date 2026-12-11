// L04 Q1 (TC++PL 3e, 10.6[15]): print "Initialize" / "Clean up" around main without touching main.
// A namespace-scope object is constructed before main starts and destroyed after main returns.
#include <iostream>

struct Init_cleanup {
    Init_cleanup() { std::cout << "Initialize\n"; }
    ~Init_cleanup() { std::cout << "Clean up\n"; }
} init_cleanup_object;   // static storage duration: ctor before main, dtor after main returns

int main()
{
        std::cout << "Hello, world!\n";
}
