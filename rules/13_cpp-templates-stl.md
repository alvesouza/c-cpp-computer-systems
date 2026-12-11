# Unit 13 - C++ for C programmers II: templates, the STL and the cost model

> **Class** - 13 (deck: Aula/class-13/class-13-cpp-templates-stl.pdf; lab: Labs/lab-13-cpp-templates-stl/ — original lab `small_vector<T, N>`; no public graded lab exists)
> **Main book** - Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Templates*, *Concepts and Generic Programming*, *Library Overview*, …, *Containers*, *Algorithms*, *Utilities*)
> **Other refs** - Meyers *Effective Modern C++* Ch. 1 *Deducing Types*, 2 *auto*, 3 *Moving to Modern C++*, 4 *Smart Pointers*, 6 *Lambda Expressions*; Meyers *More Effective C++* Items 28 (smart pointers), 29 (reference counting); Alexandrescu *Modern C++ Design* Ch. 1 *Policy-Based Class Design*, 2 *Techniques*, 3 *Typelists*, 7 *Smart Pointers*; Sutter *More Exceptional C++*, *Generic Programming and the C++ Standard Library* (Items 1–11); Andrist & Sehr *C++ High Performance* 2e Ch. 4 *Data Structures*, 5 *Algorithms*, 6 *Ranges and Views*, 8 *Compile-Time Programming*, 10 *Proxy Objects and Lazy Evaluation*; Stroustrup *TC++PL* 3e Ch. 13, 16–19 (C++98); Sedgewick *Algorithms in C++* Parts 1–4 (implement and benchmark structures); cppreference container pages (https://en.cppreference.com/w/cpp/container)
> **Model course** - Columbia COMS W4995 lectures 10–17 (https://c2cxx.github.io/www/2026-1/): STL sequence containers, iterators, associative containers, template metaprogramming (tag dispatch, SFINAE, `if constexpr`, concepts), functors/lambdas/ranges, value categories and perfect forwarding, smart pointers

---
## Learning goals

- Explain template instantiation (implicit, explicit, `extern template`) and its cost in compile time and code size.
- Constrain templates with concepts (C++20); read SFINAE and `if constexpr` code written before concepts.
- Predict the memory layout and access cost of `vector`, `deque`, `list`, `map`, `unordered_map`; pick one by access pattern.
- Explain iterator categories and iterator invalidation rules for the main containers.
- Describe `unique_ptr`, `shared_ptr` (control block, `make_shared` single allocation, atomic counts) and `weak_ptr` internals.
- Explain a lambda as a compiler-generated closure class; use perfect forwarding and variadic templates.

## Key concepts

- **Instantiation.** A template is a recipe; each distinct argument set produces separate code in every TU that uses it, merged by the linker (Unit 07). Code bloat is real for large function templates over many types; `extern template` suppresses implicit instantiation in a TU.
- **Concepts.** `template <std::integral T>` or `requires` clauses state requirements and give readable errors. Before C++20: SFINAE (`std::enable_if_t`) and tag dispatch; inside one body, `if constexpr` discards the branch not taken.
- **`std::vector<T>`.** Three pointers (begin, end, capacity end): 24 bytes on x86-64. Contiguous, so prefetch-friendly. `push_back` is amortised $O(1)$ through geometric growth; growth reallocates and moves (if `noexcept`) all elements and invalidates every iterator and reference.
- **`std::deque`.** Array of fixed-size blocks; $O(1)$ push at both ends; references stay valid on end insertion, iterators do not.
- **`std::list`.** One heap node per element (two pointers + value): scattered, pointer-chasing traversal, but stable iterators and $O(1)$ splice.
- **`std::map` / `set`.** Red-black tree: one node per element, $O(\log n)$ with a cache miss per level likely. **`std::unordered_map`.** Buckets of node lists (the standard's iterator/reference-stability requirements effectively force node-based storage): $O(1)$ average with a pointer chase; open-addressing tables outside the standard trade that stability for locality.
- **Cost model.** Big-O counts operations; the hierarchy (Unit 08) prices them. For small $n$, a linear scan of a `vector` often beats a tree or hash lookup: measure, do not assume.
- **Smart pointers.** `unique_ptr<T>` with the default deleter is the size of a raw pointer and costs nothing at run time. `shared_ptr<T>` is two pointers (object, control block); the control block holds strong/weak counts updated atomically. `make_shared` puts object and control block in one allocation (but the memory lives until the last `weak_ptr` dies).
- **Lambdas.** `[x, &y](int a){…}` is an unnamed class with members `x` (copy) and `y` (reference) and an `operator()`. Captureless lambdas convert to function pointers. Passing a lambda to a template inlines; `std::function` type-erases and may allocate.
- **Forwarding.** `template<class... Args> void emplace(Args&&... a)` + `std::forward<Args>(a)...` preserves value categories (EMC++ Items 24–25, 28).
- **Policy-based design.** MCD Ch. 1: behaviour selected by template parameters at compile time (e.g. a checking or locking policy), with no virtual call.

## Common pitfalls

- Holding a reference or iterator into a `vector` across a `push_back`.
- Using `std::list` "because insertion is $O(1)$" when the list is traversed to find the insertion point.
- `std::shared_ptr` everywhere: atomic refcount traffic and unclear ownership.
- Creating two `shared_ptr`s from the same raw pointer (two control blocks, double delete).
- Capturing `[&]` in a lambda that outlives the scope (dangling references).
- Putting template definitions in a `.cpp` file and getting undefined references at link time.
- `std::vector<bool>` is a bit-packed proxy container, not a container of `bool`.

## Code patterns

```cpp
#include <concepts>
#include <cstddef>
#include <utility>

template <std::integral T>
constexpr T gcd(T a, T b) { while (b) { a %= b; std::swap(a, b); } return a; }

// Minimal unique-ownership smart pointer (Columbia SmartPtr shape, move-only).
template <class T>
class UniquePtr {
    T* p_ = nullptr;
public:
    UniquePtr() = default;
    explicit UniquePtr(T* p) noexcept : p_(p) {}
    ~UniquePtr() { delete p_; }
    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;
    UniquePtr(UniquePtr&& o) noexcept : p_(std::exchange(o.p_, nullptr)) {}
    UniquePtr& operator=(UniquePtr&& o) noexcept { if (this != &o) { delete p_; p_ = std::exchange(o.p_, nullptr); } return *this; }
    T& operator*() const noexcept { return *p_; }
    T* operator->() const noexcept { return p_; }
};

template <class T, class... Args>
UniquePtr<T> make_unique_ptr(Args&&... args) { return UniquePtr<T>(new T(std::forward<Args>(args)...)); }
```

```cpp
#include <chrono>
#include <list>
#include <numeric>
#include <vector>

// Traversal benchmark skeleton: same sum, different layout. Report the ratio, not absolute times.
template <class C>
double time_sum(const C& c) {
    auto t0 = std::chrono::steady_clock::now();
    volatile long s = std::accumulate(c.begin(), c.end(), 0L);
    (void)s;
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
```

## Self-check questions

1. Why must template definitions usually live in headers, and what does `extern template` change?
2. What is `sizeof(std::vector<int>)`, `sizeof(std::unique_ptr<int>)` and `sizeof(std::shared_ptr<int>)` on x86-64 with libstdc++, and why?
3. Which operations invalidate iterators of `vector`, `deque`, `list` and `unordered_map`?
4. Why is `std::list` traversal slow even though each step is $O(1)$?
5. What does `make_shared` save, and when does it keep memory alive longer than `shared_ptr(new T)`?
6. Write the closure class the compiler generates for `[n](int x){ return x + n; }`.
7. Rewrite an `enable_if`-constrained function template with a C++20 concept.
