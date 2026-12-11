// L04 Q9 (Sutter, More Exceptional C++, Item 22): Cargill's Widget. Member-wise assignment cannot
// give the strong guarantee; holding the members behind one pointer (Pimpl) + copy-and-swap can.
#include <cassert>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

static bool fail_t2_copy = false;
struct T1 { std::string v; };
struct T2 {
    std::string v;
    T2(std::string s) : v(std::move(s)) {}
    T2(const T2& o) : v(o.v) { if (fail_t2_copy) throw std::runtime_error("T2 copy"); }
    T2& operator=(const T2& o) { if (fail_t2_copy) throw std::runtime_error("T2 assign"); v = o.v; return *this; }
};

// Naive: assign member by member (what the compiler-generated operator= does).
class NaiveWidget {
public:
    T1 t1_; T2 t2_;
    NaiveWidget(std::string a, std::string b) : t1_{std::move(a)}, t2_(std::move(b)) {}
};

// Pimpl + copy-and-swap.
class Widget {
    struct Impl { T1 t1_; T2 t2_; };
    std::unique_ptr<Impl> pimpl_;
public:
    Widget(std::string a, std::string b) : pimpl_(new Impl{T1{std::move(a)}, T2(std::move(b))}) {}
    Widget(const Widget& o) : pimpl_(new Impl(*o.pimpl_)) {}                 // may throw: fine
    void swap(Widget& o) noexcept { pimpl_.swap(o.pimpl_); }                  // cannot throw
    Widget& operator=(const Widget& o) { Widget tmp(o); swap(tmp); return *this; }
    const std::string& a() const { return pimpl_->t1_.v; }
    const std::string& b() const { return pimpl_->t2_.v; }
};

int main() {
    NaiveWidget n1("old1", "old2"), n2("new1", "new2");
    fail_t2_copy = true;
    try { n1 = n2; } catch (const std::exception&) {}
    std::printf("naive after failed assignment: t1=%s t2=%s\n", n1.t1_.v.c_str(), n1.t2_.v.c_str());
    fail_t2_copy = false;

    Widget w1("old1", "old2"), w2("new1", "new2");
    fail_t2_copy = true;
    try { w1 = w2; } catch (const std::exception&) {}
    std::printf("pimpl after failed assignment: t1=%s t2=%s\n", w1.a().c_str(), w1.b().c_str());
    assert(w1.a() == "old1" && w1.b() == "old2");                           // unchanged: strong
    fail_t2_copy = false;
    w1 = w2;
    std::printf("pimpl after good assignment:   t1=%s t2=%s\n", w1.a().c_str(), w1.b().c_str());
    assert(w1.a() == "new1" && w1.b() == "new2");
}
