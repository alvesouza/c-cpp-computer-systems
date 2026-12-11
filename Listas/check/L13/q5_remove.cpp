// L13 Q5 (Sutter, More Exceptional C++, Item 2): what remove() removes; remove_nth; why a
// stateful predicate (FlagNth) is wrong: remove_if may copy it.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <iterator>
#include <vector>

static void print(const char* t, const std::vector<int>& v) {
    std::printf("%s:", t);
    for (int x : v) std::printf(" %d", x);
    std::printf("  (size %zu)\n", v.size());
}

// Precondition: n <= distance(first, last). n counts from 0 (n == 2 removes the third element).
template <std::forward_iterator FwdIter>
FwdIter remove_nth(FwdIter first, FwdIter last, std::iter_difference_t<FwdIter> n) {
    assert(n <= std::distance(first, last));
    std::advance(first, n);                 // O(1) for random-access iterators
    if (first == last) return last;
    FwdIter dest = first;
    return std::move(++first, last, dest);   // shift the tail down by one
}

class FlagNth {                              // Sutter's Example 2-3(b)
public:
    explicit FlagNth(std::size_t n) : current_(0), n_(n) {}
    template <class T> bool operator()(const T&) { return ++current_ == n_; }
private:
    std::size_t current_;
    std::size_t n_;                          // const dropped only so the type stays assignable
};

int main() {
    std::vector<int> v{1, 2, 3, 1, 2, 3, 1, 2, 3};
    auto it = std::remove(v.begin(), v.end(), 3);
    std::printf("remove(...,3) returned index %td\n", it - v.begin());
    print("after remove, before erase", v);
    v.erase(it, v.end());
    print("after erase", v);

    std::vector<int> w{1, 2, 3, 1, 2, 3, 1, 2, 3};
    std::erase(w, 3);                          // C++20 one-liner
    print("std::erase(w, 3)", w);

    std::vector<int> a{10, 20, 30, 40, 50, 60, 70, 80, 90};
    a.erase(remove_nth(a.begin(), a.end(), 2), a.end());
    print("remove_nth(.., 2)", a);

    std::vector<int> b{10, 20, 30, 40, 50, 60, 70, 80, 90};
    b.erase(std::remove_if(b.begin(), b.end(), FlagNth(3)), b.end());
    print("remove_if(.., FlagNth(3))", b);
}
