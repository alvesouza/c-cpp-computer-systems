// L13 Q6 (Sutter, More Exceptional C++, Item 6): pointers into containers; vector<bool>.
#include <concepts>
#include <cstdio>
#include <deque>
#include <string>
#include <type_traits>
#include <vector>

// Item 6, question 2, made checkable: does &t[0] and &*t.begin() yield value_type* ?
template <class T>
concept pointer_into_ok = requires(T& t) {
    { &t[0] } -> std::same_as<typename T::value_type*>;
    { &*t.begin() } -> std::same_as<typename T::value_type*>;
};

static_assert(pointer_into_ok<std::vector<char>>);
static_assert(pointer_into_ok<std::deque<int>>);
static_assert(pointer_into_ok<std::string>);
static_assert(!pointer_into_ok<std::vector<bool>>);
static_assert(!std::is_same_v<std::vector<bool>::reference, bool&>);

int main() {
    std::vector<char> v{'a', 'b', 'c'};
    char* p = v.data();                        // same as &v[0] but also fine when v is empty
    std::printf("*p=%c, v.data()==&v[0]: %d\n", *p, v.data() == &v[0]);
    std::vector<char> e;
    std::printf("empty vector: data()==nullptr? %d (no UB, unlike &e[0])\n", e.data() == nullptr);
    std::printf("sizeof(std::vector<bool>::reference) = %zu\n", sizeof(std::vector<bool>::reference));
    std::vector<bool> vb(1000);
    std::printf("vector<bool>(1000).capacity() = %zu bits\n", vb.capacity());
}
