// L04 Q10 (original): the repaired MyString (rule of five; copy-and-swap) and its tests.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <utility>
#include <vector>

class MyString {
    char* s_;
    std::size_t n_;
public:
    explicit MyString(const char* s = "") : s_(new char[std::strlen(s) + 1]), n_(std::strlen(s)) {
        std::memcpy(s_, s, n_ + 1);
    }
    MyString(const MyString& o) : s_(new char[o.n_ + 1]), n_(o.n_) { std::memcpy(s_, o.s_, n_ + 1); }
    MyString(MyString&& o) noexcept : s_(std::exchange(o.s_, nullptr)), n_(std::exchange(o.n_, 0)) {}
    MyString& operator=(MyString o) noexcept { swap(o); return *this; }   // copy or move happens in o
    ~MyString() { delete[] s_; }
    void swap(MyString& o) noexcept { std::swap(s_, o.s_); std::swap(n_, o.n_); }
    const char* c_str() const noexcept { return s_ ? s_ : ""; }           // moved-from: empty
    std::size_t size() const noexcept { return n_; }
};

int main() {
    MyString a("hello"), b("world");
    a = a;                                          // self-assignment: copy made first, then swap
    assert(std::strcmp(a.c_str(), "hello") == 0);
    b = a;                                          // copy assignment
    assert(std::strcmp(b.c_str(), "hello") == 0 && b.c_str() != a.c_str());
    MyString c = std::move(a);                      // move: steals the buffer
    assert(std::strcmp(c.c_str(), "hello") == 0 && a.size() == 0 && std::strcmp(a.c_str(), "") == 0);
    a = MyString("again");                          // a moved-from object can be assigned to
    assert(std::strcmp(a.c_str(), "again") == 0);
    static_assert(std::is_nothrow_move_constructible_v<MyString>);
    std::vector<MyString> v;
    for (int i = 0; i < 100; ++i) v.push_back(MyString("x"));  // growth moves (noexcept), no leaks/double frees
    std::printf("all MyString checks passed; v.size()=%zu\n", v.size());
}
