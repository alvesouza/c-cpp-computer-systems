# Unit 04 - C++ for C programmers I: the object model, RAII and move semantics

> **Class** - 04 (deck: Aula/class-04/class-04-cpp-object-model-raii.pdf; lab: Labs/lab-04-cpp-object-model-raii/)
> **Main book** - Stroustrup *A Tour of C++* 2e Ch. 1–5 (*The Basics*, *User-Defined Types*, *Modularity*, *Classes*, *Essential Operations*)
> **Other refs** - Meyers *Effective C++* 3e Ch. 2 (Items 5–12), Ch. 3 *Resource Management* (Items 13–17); Meyers *Effective Modern C++* Ch. 5 *Rvalue References, Move Semantics, and Perfect Forwarding* (Items 23–30); Sutter *More Exceptional C++*, *Exception Safety Issues and Techniques* (Items 17–23); Stroustrup *The C++ Programming Language* 3e Ch. 10 *Classes*, Ch. 11 *Operator Overloading* (C++98, mechanics only); C++ Core Guidelines, C.20–C.22 rule of zero/five (https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines); Compiler Explorer (https://godbolt.org)
> **Model course** - Columbia COMS W4995 *C++ Deep Dive for C Programmers*, lectures 01–07 (https://c2cxx.github.io/www/2026-1/): C to C++, Basic-4, MyString, templates, growable array, move semantics, Vec<T>

---
## Learning goals

- Say which code the compiler inserts for construction, destruction, copy and move, and when (the "Basic-4" + move).
- Apply the rule of 0/3/5 and write RAII wrappers for C resources (`FILE*`, file descriptors, `malloc`).
- Explain copy elision (guaranteed in C++17 for prvalues) and NRVO.
- Write a move constructor and move assignment; explain `std::move` as a cast and the moved-from state.
- Give the basic, strong and no-throw exception guarantees and implement the strong one with copy-and-swap.
- Read the layout of a class (non-virtual members only; vtables come in Unit 06) in Compiler Explorer.

## Key concepts

- **Object = storage + lifetime.** Construction begins the lifetime, destruction ends it. For automatic objects the compiler emits destructor calls at every scope exit, including exception unwinding: this is what makes **RAII** work.
- **Special members.** Default ctor, copy ctor `T(const T&)`, copy assignment, move ctor `T(T&&) noexcept`, move assignment, dtor. Declaring a copy op or dtor suppresses the implicit moves; declaring a move op deletes the implicit copies.
- **Rule of zero / three / five.** If members are already RAII types (`std::string`, `std::vector`, `std::unique_ptr`), write none of the five. If the class owns a raw resource, write all five (or delete copies).
- **Value categories.** lvalue (has identity, not movable from implicitly), prvalue (temporary), xvalue (`std::move(x)`). `T&&` binds to rvalues. `std::move` is `static_cast<T&&>`; it moves nothing by itself.
- **Copy elision.** Since C++17, initialising from a prvalue of the same type constructs in place (no copy/move ctor called or required). NRVO (returning a named local) is allowed but not guaranteed.
- **Exception guarantees.** Basic: invariants hold, no leaks. Strong: commit-or-rollback. No-throw: `noexcept`. `std::vector` reallocation uses the move ctor only if it is `noexcept` (`std::move_if_noexcept`); otherwise it copies to keep the strong guarantee.
- **Layout.** A class with no virtual functions has C struct layout for its data members (standard-layout when access control is uniform); member functions are ordinary functions with a hidden `this` parameter in `%rdi`.
- **`new` vs `malloc`.** `new T(args)` = `operator new(sizeof(T))` (allocation) + constructor; `delete p` = destructor + `operator delete`. Placement new `new (buf) T(args)` constructs in existing storage (needed by `Vec<T>`).

## Common pitfalls

- A class with a raw owning pointer and the implicit copy ctor: two objects free the same buffer (double free; ASan catches it).
- Move ctor not marked `noexcept`: `std::vector<T>` growth silently copies.
- Self-assignment `a = a` in a hand-written copy assignment that frees first.
- Using a moved-from object as if it held the old value (it is "valid but unspecified").
- `return std::move(local);` defeats NRVO and is usually slower.
- Mixing `new[]` with `delete` (EC++ Item 16).

## Code patterns

```cpp
#include <cstdio>
#include <utility>

// RAII wrapper for a C resource: rule of five via move-only semantics.
class File {
    std::FILE* f_ = nullptr;
public:
    explicit File(const char* path, const char* mode) : f_(std::fopen(path, mode)) {}
    ~File() { if (f_) std::fclose(f_); }
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    File(File&& o) noexcept : f_(std::exchange(o.f_, nullptr)) {}
    File& operator=(File&& o) noexcept {
        if (this != &o) { if (f_) std::fclose(f_); f_ = std::exchange(o.f_, nullptr); }
        return *this;
    }
    std::FILE* get() const noexcept { return f_; }
};
```

```cpp
#include <cstring>
#include <utility>

// Copy-and-swap: strong guarantee for assignment.
class MyString {
    char* s_; std::size_t n_;
public:
    explicit MyString(const char* s = "") : s_(new char[std::strlen(s) + 1]), n_(std::strlen(s)) {
        std::memcpy(s_, s, n_ + 1);
    }
    MyString(const MyString& o) : s_(new char[o.n_ + 1]), n_(o.n_) { std::memcpy(s_, o.s_, n_ + 1); }
    MyString(MyString&& o) noexcept : s_(std::exchange(o.s_, nullptr)), n_(std::exchange(o.n_, 0)) {}
    MyString& operator=(MyString o) noexcept { swap(o); return *this; }   // copy or move happens in the parameter
    ~MyString() { delete[] s_; }
    void swap(MyString& o) noexcept { std::swap(s_, o.s_); std::swap(n_, o.n_); }
};
```

## Self-check questions

1. Which special members does the compiler generate for `struct S { std::string a; int* p; };`, and which of them is wrong if `S` owns `p`?
2. Why must a move constructor be `noexcept` for `std::vector` to use it during reallocation?
3. In `MyString f(); MyString s = f();`, how many constructor calls happen in C++17, and why?
4. What does `std::move` compile to? Show it in Compiler Explorer.
5. Which exception guarantee does copy-and-swap give, and at what cost?
6. What happens, step by step, during `delete p` for a class type? During `new (buf) T{}`?
7. Where is the `this` pointer passed under the System V ABI?
