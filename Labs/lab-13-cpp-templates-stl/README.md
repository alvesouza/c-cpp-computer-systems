# Lab 13 - `small_vector<T, N>`: templates, the STL and the cost model

**Origin: original lab, built on** [rules/13_cpp-templates-stl.md](../../rules/13_cpp-templates-stl.md) **and the sources it cites:** Columbia COMS W4995 lectures 10–17 (STL containers, iterators, template metaprogramming, concepts, smart pointers; https://c2cxx.github.io/www/2026-1/), Stroustrup *A Tour of C++* 2e ch. 6–7 and 11–13, Meyers *Effective Modern C++* ch. 3–4, Andrist & Sehr *C++ High Performance* 2e ch. 4 *Data Structures*, 7 *Memory Management* (§ *Small object optimization*) and 8 *Compile-Time Programming*, and the cppreference container pages.

**Unit:** [rules/13_cpp-templates-stl.md](../../rules/13_cpp-templates-stl.md) · **Deck:** `Aula/class-13/class-13-cpp-templates-stl.pdf`

## Why an original lab

None of the model courses publishes a graded lab for this unit (Columbia W4995 lists Labs 4–5, but their handouts are not public). This lab was written for this course and approved by the learner. It continues Lab 04 (`Vec<T>`, strong guarantee): here the container gets a **small-buffer optimisation (SBO)**, **C++20 constraints**, a **randomized differential test** against `std::vector`, and **measurements** that tie the STL cost model to Unit 08 (caches) and Unit 09 (allocation).

## Setup

Windows (MSYS2 MinGW-w64 g++ 15, C++20) or Linux. Everything builds with the course CMake (`Labs/CMakeLists.txt` adds this folder):

```powershell
# Windows (PowerShell): MSYS2 first on PATH; cmake = the copy bundled with Visual Studio (see Labs/README.md)
$env:PATH = "D:\Programas\msys64\mingw64\bin;" + $env:PATH
cmake -S Labs -B Labs/build -G "MinGW Makefiles"
cmake --build Labs/build --target lab13_test lab13_bench
./Labs/build/lab-13-cpp-templates-stl/lab13_test.exe
./Labs/build/lab-13-cpp-templates-stl/lab13_bench.exe
```

On Linux, add `-DCMAKE_BUILD_TYPE=Debug -DSANITIZE=ON` for an ASan/UBSan run of `lab13_test` (MinGW has no sanitizer runtime). Benchmark numbers come from the default `RelWithDebInfo` build (`-O2 -g`).

## Starter files

| File | What it is |
|---|---|
| `small_vector.hpp` | Working **heap-only** `small_vector<T, N>`: value and move semantics, geometric growth, strong guarantee on growth (`std::move_if_noexcept`), aliasing-safe `push_back(v[i])`. `N` is ignored. `TODO(1)`–`TODO(4)` mark your work. |
| `alloc_count.hpp` | Counting allocator: a replaced global `operator new`/`operator delete` that counts calls and bytes, so `small_vector`, `vector`, `deque` and `list` are counted the same way. Include it from exactly one `.cpp` per program. |
| `test_small_vector.cpp` | Randomized differential test (fixed seeds, 200 000 random operations: `push_back` lvalue/rvalue, `emplace_back`, `pop_back`, self-aliasing `push_back`, `reserve`, copy/move construct and assign, `clear`) against `std::vector`, plus the target checks below. One `PASS`/`FAIL` line per check; exit status = number of failures. |
| `bench_small_vector.cpp` | `sizeof` table; `operator new` calls to push $n$ ints; `push_back` throughput (median of 9 runs, ns per element) for 8-, 64- and 256-byte elements against `std::vector`, `std::deque`, `std::list`. |
| `CMakeLists.txt` | Targets `lab13_test`, `lab13_bench`. Turns off GCC's allocation elision (`-fno-allocation-dce`) and, on GCC ≥ 15, `-fno-assume-sane-operators-new-delete`: without them GCC deletes new/delete pairs or moves the counter reads across the calls and the counts come out wrong (seen on this machine: `vector` reported 0 allocations for 10 000 `push_back`s). |

**Starter state** (checked 2026-12-11, MinGW g++ 15.2, `RelWithDebInfo`): `lab13_test` prints 6 `PASS` and 3 `FAIL` (the concept check and both SBO checks) and exits with status 3. That is by design: the three failures are your targets.

## Tasks

1. **Small-buffer optimisation (`TODO(1)`).** Store up to `N` elements inline (`alignas(T) std::byte buf_[N * sizeof(T)]`), switch to the heap only beyond `N`, and go back to inline storage when the heap buffer is released. Every operation must work in both modes and across the inline→heap transition: growth, copy, move, copy/move assignment, `swap`, `clear`, destruction.
2. **Move semantics with SBO.** Moving a heap-mode vector steals the pointer (no allocation, no element moves). Moving an inline-mode vector must move the elements one by one: state the `noexcept` specification this forces on the move constructor (`noexcept(std::is_nothrow_move_constructible_v<T>)`) and why `std::vector`'s move constructor can be unconditionally `noexcept`.
3. **Constraints with C++20 concepts (`TODO(2)`).** Require `N > 0`, `std::destructible<T>` and `std::move_constructible<T>` on the class; put `requires std::copy_constructible<T>` on the copy constructor, copy assignment and `push_back(const T&)`. The by-value `operator=` of the starter cannot carry that constraint: split it. Show the compiler error for `small_vector<int, 0>` and for copying a `small_vector<std::unique_ptr<int>, 4>` before and after the change (paste both into `RESULTS.md`).
4. **Exception safety and invalidation (`TODO(3)`, `TODO(4)`).** Keep the strong guarantee for `push_back`/`emplace_back`/`reserve` in both modes, and aliasing safety (`v.push_back(v[0])` when `v` is full, inline or heap). Fill in the iterator/reference invalidation table at the top of `small_vector.hpp` for your implementation and contrast it with `std::vector` (the difference: after `std::vector` move construction iterators into the source stay valid and point into the destination; for an inline `small_vector` they do not). Add one test to `test_small_vector.cpp` that demonstrates each row that differs from `std::vector`.
5. **Measure** with `lab13_bench`, release build, quiet machine:
   - `sizeof(small_vector<T, N>)` for the three instances printed, against `std::vector` (24 bytes on x86-64 libstdc++); explain each number from the member layout.
   - `operator new` calls to push $n \in \{1, 8, 9, 100, 10\,000\}$ ints into `small_vector<int, 8>`, `vector`, `deque`, `list`; explain the `deque` and `list` columns from their layouts (rule file, *Key concepts*).
   - `push_back` throughput (ns per element) for 8-, 64- and 256-byte elements and $n = 2^{18}$; report the ratio to `std::vector` and explain where SBO helps and where a 256-byte inline buffer only makes the object larger.
6. **Template bloat.** Compile the benchmark to an object file at `-O0` and `-O2` and count instantiated symbols and code size:
   ```bash
   g++ -std=c++20 -O0 -c bench_small_vector.cpp -o b0.o && nm -C b0.o | grep -c "small_vector<" && size b0.o
   g++ -std=c++20 -O2 -c bench_small_vector.cpp -o b2.o && nm -C b2.o | grep -c "small_vector<" && size b2.o
   ```
   Add one more element size (e.g. `Blob<32>`) to the throughput table and report how many symbols and text bytes it adds. Then move `small_vector<int, 8>` into a separate `.cpp` with `template class small_vector<int, 8>;` and use `extern template class small_vector<int, 8>;` in the benchmark: report the symbol and size change in each object file.

## Measurable target

- `lab13_test`: **all checks PASS** (exit status 0), including `SBO: 8 push_backs into small_vector<int,8> allocate 0 times`, `SBO: the 9th push_back ... allocates exactly once` and `concepts: small_vector<unique_ptr<int>,2> is not copy_constructible`; on Linux, ASan/UBSan report **0 errors**.
- The new invalidation tests (task 4) pass, one per row that differs from `std::vector`.
- Allocation table: `small_vector<int, 8>` makes **0** `operator new` calls for $n \le 8$ and, for $n > 8$, exactly the number of heap growths your growth factor predicts (state the formula and check it against the table).
- Throughput: median of 9 runs per cell, with the ratio to `std::vector`; state CPU, compiler, flags and date (numbers vary between runs and machines: report the spread too).
- Bloat: symbol count and `.text` size at `-O0`/`-O2`, with and without `extern template`.

## Deliverable

Your `small_vector.hpp`, the extended `test_small_vector.cpp`, and `RESULTS.md` with: the test output, the two compiler errors of task 3, the filled invalidation table, the `sizeof`/allocation/throughput tables next to `std::vector`/`deque`/`list`, and the bloat numbers, each with a two-line explanation.

## Readings

Stroustrup *A Tour of C++* 2e ch. 6 *Templates* (§6.4), 7 *Concepts and Generic Programming* (§7.2 *Concepts*, §7.5 *Template Compilation Model*), 11 *Containers* (§11.2 `vector`, §11.6 *Container Overview*), 12 *Algorithms* (§12.7), 13 *Utilities*; Meyers *Effective Modern C++* ch. 3 (Item 14 on `noexcept`) and ch. 5 Items 23–25, 29 (move semantics, perfect forwarding); Andrist & Sehr *C++ High Performance* 2e ch. 4 *Data Structures*, ch. 7 *Memory Management* (*Small object optimization*, custom allocators), ch. 8 *Compile-Time Programming*; Sutter *More Exceptional C++* Items 1–11; cppreference `std::vector` (iterator invalidation table): https://en.cppreference.com/w/cpp/container/vector ; Columbia W4995 lectures 10–17.
