// L04 Q5 (Sutter, More Exceptional C++, Item 20): f(new T1, new T2) can leak when one constructor
// throws. Counts live objects to see what this compiler does, then shows the leak-free forms.
#include <cstdio>
#include <memory>
#include <stdexcept>

static int live1 = 0, live2 = 0;
static bool throw1 = false, throw2 = false;
struct T1 { T1() { if (throw1) throw std::runtime_error("T1"); ++live1; } ~T1() { --live1; } };
struct T2 { T2() { if (throw2) throw std::runtime_error("T2"); ++live2; } ~T2() { --live2; } };

void f(T1* a, T2* b) { delete a; delete b; }                       // takes ownership
void g(std::unique_ptr<T1> a, std::unique_ptr<T2> b) { (void)a; (void)b; }

template <class Call> void trial(const char* name, bool t1, bool t2, Call call) {
    throw1 = t1; throw2 = t2; live1 = live2 = 0;
    try { call(); } catch (const std::exception& e) {
        std::printf("%-44s threw %s -> live T1=%d live T2=%d%s\n", name, e.what(), live1, live2,
                    (live1 || live2) ? "  LEAK" : "");
        return;
    }
    std::printf("%-44s no exception, live T1=%d T2=%d\n", name, live1, live2);
}

int main() {
    trial("f(new T1, new T2), T2() throws", false, true, [] { f(new T1, new T2); });
    trial("f(new T1, new T2), T1() throws", true, false, [] { f(new T1, new T2); });
    trial("g(unique_ptr(new T1), unique_ptr(new T2)), T2", false, true,
          [] { g(std::unique_ptr<T1>(new T1), std::unique_ptr<T2>(new T2)); });
    trial("g(unique_ptr(new T1), unique_ptr(new T2)), T1", true, false,
          [] { g(std::unique_ptr<T1>(new T1), std::unique_ptr<T2>(new T2)); });
    trial("g(make_unique<T1>(), make_unique<T2>()), T2", false, true,
          [] { g(std::make_unique<T1>(), std::make_unique<T2>()); });
    trial("g(make_unique<T1>(), make_unique<T2>()), T1", true, false,
          [] { g(std::make_unique<T1>(), std::make_unique<T2>()); });
}
