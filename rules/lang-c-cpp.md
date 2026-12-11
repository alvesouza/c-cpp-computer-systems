---
id: lang-c-cpp
title: C and C++
tier: 2
applyTo: "**/*.{c,h,cpp,hpp,cc,cxx,hh,ipp}"
skills: [langpack]
owner: repo-owner
---

Read `rules/memory-safety.md` first — it governs, this pack refines.

## Non-negotiable

1. Build with `-Wall -Wextra -Wpedantic -Werror` (MSVC: `/W4 /WX`). Warnings are the
   cheapest defect detector available and are worthless if ignored.

2. Every translation unit compiles clean under ASan + UBSan; concurrent code under TSan.

3. Initialize every variable at declaration. Reading an indeterminate value is
   undefined behavior, not "whatever was in memory".

4. C++: the Rule of Zero. If you write a destructor, copy ctor, copy assignment, move
   ctor, or move assignment, you write or `= delete` all of them.
   *Why:* a partially-specified set silently gets compiler-generated members with
   wrong semantics — usually a double free or a silent deep-copy-turned-shallow.

5. C++: no exception escapes a destructor, and no exception crosses a `noexcept`
   boundary or an `extern "C"` boundary.
   *Why:* `std::terminate`, with no diagnostic.

6. C: every function that can fail returns a status, and every call site handles it.
   *Check:* `__attribute__((warn_unused_result))` / `[[nodiscard]]` on fallible APIs.

## Prefer

7. C++20/23 where the toolchain allows: `std::span`, `std::string_view`, `std::optional`,
   `std::expected`, `std::format`, ranges, concepts over SFINAE.

8. `constexpr` and `consteval` to move work to compile time; `static_assert` to make
   layout and size assumptions load-bearing rather than aspirational.

9. `enum class` over plain `enum`; `nullptr` over `NULL`/`0`; `using` over `typedef`.

10. Pass by `const&` for non-trivial types, by value for trivially copyable ones, by
    `std::span`/`string_view` for borrowed ranges. Sink parameters by value + move.

11. Pimpl or interface headers to cut compile-time coupling on large targets. Include
    what you use; forward-declare where you can.

12. `std::unique_ptr` by default, `shared_ptr` only when ownership is genuinely shared,
    `weak_ptr` to break cycles. A `shared_ptr` graph with a cycle is a leak.

13. C: opaque handle types (`typedef struct foo foo_t;`) so callers cannot depend on
    layout, and a matching `foo_create`/`foo_destroy` pair.

14. `clang-tidy` with `bugprone-*`, `cppcoreguidelines-*`, `performance-*`;
    `clang-format` enforced in CI so formatting never appears in a diff.

## Avoid

15. Macros where `constexpr`, `inline`, or a template works. Macros ignore scope and
    types, and they wreck diagnostics.

16. `using namespace` at namespace scope in a header.

17. Raw `new`/`delete`, `malloc`/`free` in new C++. Owning raw pointers in interfaces.

18. C-style casts. `static_cast`, `reinterpret_cast`, `const_cast` say what you meant
    and are greppable.

19. Signed/unsigned comparison, and implicit narrowing conversions. `-Wconversion`
    exists for a reason.

20. Relying on evaluation order between unsequenced operations, on strict-aliasing
    violations, or on signed overflow. All undefined; all "work" until `-O2`.

21. `#include` of a header that includes half the standard library. Compile time is a
    developer-experience cost paid on every build by everyone.
