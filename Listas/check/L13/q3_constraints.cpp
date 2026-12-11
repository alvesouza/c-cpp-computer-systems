// L13 Q3 (TC++PL 3e 13.9[16]): make the compiler check template-argument constraints for every
// class template that is used to construct an object. (a) the pre-C++20 "constraints function
// called from the constructor" scheme, (b) the C++20 concept on the class template.
#include <concepts>
#include <cstdio>
#include <iostream>
#include <vector>

// (a) C++98-style constraint classes (Stroustrup's Derived_from / Can_compare idiom).
template <class T, class B> struct Derived_from {
    static void constraints(T* p) { B* pb = p; (void)pb; }
    Derived_from() { void (*p)(T*) = constraints; (void)p; }
};
template <class T> struct Can_compare_and_print {
    static void constraints(T a, T b) { bool r = a < b; (void)r; std::cout << a; }
    Can_compare_and_print() { void (*p)(T, T) = constraints; (void)p; }
};
template <class T> class Sorted_vec98 {
    std::vector<T> v_;
public:
    Sorted_vec98() { Can_compare_and_print<T>(); }   // checked whenever an object is constructed
    void insert(const T& x) { v_.push_back(x); }
};

// (b) C++20: the requirements are part of the template's interface.
template <class T>
concept Element = std::copyable<T> && std::totally_ordered<T> &&
                  requires(std::ostream& os, const T& x) { { os << x } -> std::same_as<std::ostream&>; };

template <Element T> class Sorted_vec {
    std::vector<T> v_;
public:
    void insert(const T& x) { v_.push_back(x); }
    std::size_t size() const { return v_.size(); }
};

struct Shape { virtual ~Shape() = default; };
struct Circle : Shape {};
struct No_less { int x; };

static_assert(Element<int>);
static_assert(!Element<No_less>);
template <class T> concept makes_sorted_vec = requires { typename Sorted_vec<T>; };
static_assert(makes_sorted_vec<int>);
static_assert(!makes_sorted_vec<No_less>);   // Sorted_vec<No_less> is rejected at the point of use

int main() {
    Sorted_vec98<int> a; a.insert(3);
    Derived_from<Circle, Shape> ok; (void)ok;
    // Derived_from<int, Shape> bad;      // error: cannot convert 'int*' to 'Shape*'
    // Sorted_vec98<No_less> b;           // error inside constraints(): no match for 'operator<'
    Sorted_vec<int> s; s.insert(1); s.insert(2);
    // Sorted_vec<No_less> t;             // error: template constraint failure ... 'Element<No_less>' evaluated to false
    std::printf("Sorted_vec<int> size = %zu\n", s.size());
}
