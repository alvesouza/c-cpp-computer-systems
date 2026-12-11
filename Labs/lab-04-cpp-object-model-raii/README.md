# Lab 04 - C++ object model, RAII and move semantics

**Unit:** [rules/04_cpp-object-model-raii.md](../../rules/04_cpp-object-model-raii.md) · **Deck:** `Aula/class-04/class-04-cpp-object-model-raii.pdf`

## Mirrors (real public material)

- Columbia COMS W4995 *C++ Deep Dive for C Programmers*, lectures 01–07 and their lecture code: **MyString** (Basic-4, operator overloading, exceptions) and **Vec<T>** (value semantics, placement `new`, move): https://c2cxx.github.io/www/2026-1/
- Columbia's graded lab handouts are **not public**; this lab follows the lecture-code exercises, as the syllabus research notes.
- Optional: CS 61 C++ "Patterns" and "Containers" notes (https://cs61.seas.harvard.edu/site/2026/).

## Setup

Windows (MinGW g++ 15, C++20) or Linux. Use Linux for the ASan/UBSan run.

## Tasks

1. `MyString`: constructor from `const char*`, the five special members (copy-and-swap assignment), `operator+`, `operator<<`.
2. `Vec<T>`: `push_back(const T&)`, `push_back(T&&)`, `emplace_back`, `reserve`, geometric growth with raw storage + placement `new`, explicit destructor calls, strong exception guarantee for `push_back`.
3. An instrumented element type `Probe` that counts default/copy/move constructions and destructions, and can be told to throw on the $k$-th copy.
4. Experiments: (a) insert $N$ rvalues into a reserved `Vec<Probe>`; (b) grow without `reserve` with `Probe`'s move ctor `noexcept` and then not `noexcept`; (c) throw during growth and check the vector is unchanged.
5. Inspect `Vec<int>::push_back` at `-O2` in Compiler Explorer (https://godbolt.org) and annotate the growth path.

## Measurable target

- (a) **0 copy constructions** for $N$ rvalue inserts after `reserve`; constructions = destructions at exit.
- (b) copies during growth = 0 with a `noexcept` move, and > 0 without it (matching `std::vector`'s behaviour on the same test).
- (c) the strong guarantee holds for every throw position $k$ tested.
- ASan/UBSan (Linux) report **0 errors**.

## Deliverable

Code + `RESULTS.md` with the counter table for (a)–(c) next to `std::vector`'s numbers.

## Readings

Stroustrup *A Tour of C++* 2e ch. 1–5; Meyers *Effective C++* Items 5–17; *Effective Modern C++* Items 23–30; Sutter *More Exceptional C++* Items 17–23.
