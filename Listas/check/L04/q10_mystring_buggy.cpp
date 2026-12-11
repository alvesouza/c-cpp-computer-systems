// L04 Q10 (original): the defective MyString of the statement, kept to show the compiler's diagnostics.
// Build: g++ -std=c++20 -Wall -Wextra -c q10_mystring_buggy.cpp   (expected to FAIL: see main)
#include <cstring>

class MyString {
    char* s_;
    std::size_t n_;
public:
    MyString(const char* s) : s_(new char[std::strlen(s) + 1]), n_(std::strlen(s)) {
        std::strcpy(s_, s);
    }
    ~MyString() { delete s_; }
    MyString& operator=(const MyString& o) {
        delete[] s_;
        s_ = new char[o.n_ + 1];
        std::strcpy(s_, o.s_);
        n_ = o.n_;
        return *this;
    }
    MyString(MyString&& o) : s_(o.s_), n_(o.n_) {}
    const char* c_str() const { return s_; }
};

int main() {
    MyString a("hello");
    MyString b = a;
    b = b;
    MyString c = static_cast<MyString&&>(a);
    return c.c_str()[0] == 'h' ? 0 : 1;
}
