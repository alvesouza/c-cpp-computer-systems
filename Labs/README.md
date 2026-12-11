# Labs

One lab per unit. Each lab mirrors a **real public lab** from a model course (Harvard CS 61, CMU 15-213 / CS:APP, MIT 6.172, Brown CSCI 0300, Columbia W4995, Princeton COS 217, Cornell CS 3410, Stanford CS107), with its URL and a measurable target. Units 07 and 13 have no public graded lab; their folders say so. Both have an original lab, approved by the learner and marked as such: unit 07 (static/shared libraries, symbols and relocations, lazy vs eager binding, `malloc` interpositioning) and unit 13 (`small_vector<T, N>`).

| Lab | Mirrors | Runs on | Measurable target (summary) |
|---|---|---|---|
| [01](lab-01-toolchain-abstract-machine/) toolchain | CS 61 Pset 0; CMU C Programming Lab | Windows (skeleton) + Linux (Pset 0, C Lab) | skeleton builds with 0 warnings; all C Lab driver traces pass |
| [02](lab-02-bits-integers-floats/) bits | CMU Data Lab; CS 61 Datarep exercises | Linux | every puzzle correct and within its operator limit |
| [03](lab-03-memory-pointers-ub/) memory/UB | Brown Lab 2 + Sanitizers section; Stanford CS107 assign2; CS 61 Test 1 | Linux | each seeded bug caught by the named tool; Test 1 self-score |
| [04](lab-04-cpp-object-model-raii/) C++ object model | Columbia W4995 MyString / Vec<T> lecture code | Windows or Linux | 0 copies on rvalue insert; strong guarantee holds under injected throws |
| [05](lab-05-x86-64-basics/) x86-64 | CS 61 Pset 2 BinaryBomb or CMU Bomb Lab | Linux | 6/6 phases defused, 0 explosions |
| [06](lab-06-procedures-stack-security/) stack/security | CMU Attack Lab (self-study `-q`) | Linux | 5/5 phases pass |
| [07](lab-07-linking-loading/) linking | **original lab** (no public graded lab exists): libraries, relocations, binding cost, interpositioning | Linux; Tasks 1–3 and 5a–b also on Windows | hand-computed relocation = linked bytes; 4/4 puzzle predictions; lazy vs eager startup ratio at $N$ = 500/5,000/20,000; every `malloc` count explained per method |
| [08](lab-08-caches/) caches | CMU Cache Lab | Linux | simulator = reference on all traces; transpose miss counts under the handout thresholds |
| [09](lab-09-malloc/) malloc | CS 61 Pset 1 Malloc; CMU Malloc Lab | Linux / Docker | all provided tests pass; performance index vs implicit-list baseline |
| [10](lab-10-kernel-virtual-memory/) kernel/VM | CS 61 Pset 3a WeensyOS + 3b Fork | Docker / Linux + QEMU | every phase's acceptance check; no page leaks after fork/exit cycles |
| [11](lab-11-processes-signals-shell/) shell | CS 61 Pset 4 sh61; CMU Shell Lab | Linux | all provided tests; `tsh` output = `tshref` on every trace |
| [12](lab-12-system-io/) I/O | CS 61 Pset 5 io61; Brown Project 3 | Linux | correctness tests pass; time ratio io61/stdio per benchmark |
| [13](lab-13-cpp-templates-stl/) templates/STL | **original lab** (no public graded lab exists): `small_vector<T, N>` | Windows or Linux | all `lab13_test` checks pass; 0 allocations for $n \le N$; throughput and bloat tables vs `std::vector` |
| [14](lab-14-concurrency/) concurrency | CS 61 Pset 6 Flockchain; Brown Project 5A | Linux | tests pass; 0 TSan reports; throughput at 1/2/4/8 threads |
| [15](lab-15-memory-model-atomics/) memory model | MIT 6.172 HW10, HW4; Columbia `rel-acq.cpp` | Linux (TSan, OpenCilk); litmus also on Windows | litmus outcome counts per memory order; 0 TSan reports |
| [16](lab-16-performance-simd-capstone/) performance | MIT 6.172 HW2, HW3, Project 1, L1 matmul | Linux for `perf`; kernels also on Windows | speedup ratio of each version over the naive baseline |

## Environment

- **Linux x86-64 is the reference platform** (the model courses grade there). On this Windows machine use **WSL2** (Ubuntu) or a Linux VM; CS 61 also ships a Docker image (`cs61-run-docker` in https://github.com/cs61/cs61-f26-psets) that runs under Docker Desktop's WSL2 backend.
- **Linux-only labs:** 02, 03, 05, 06, 07 (Tasks 4 and 5c; the rest also runs under MSYS2), 08, 09, 10, 11, 12, 14 (ELF binaries, POSIX processes/signals, `LD_PRELOAD`, QEMU, sanitizers, valgrind), plus CS 61 Pset 0 and the CMU C Programming Lab in 01, the TSan/OpenCilk parts of 15 and the `perf` parts of 16.
- **Windows-native (MSYS2 MinGW-w64 gcc 15):** the lab 01 skeleton, lab 04, lab 13, and the plain-C++ kernels of labs 15–16. MinGW gcc has **no ASan/UBSan/TSan runtime**; the build below detects that and warns. Note also that Windows is LLP64 (`sizeof(long) == 4`), Linux x86-64 is LP64 (`sizeof(long) == 8`).

## Build (CMake)

`Labs/CMakeLists.txt` sets C17 and C++20, turns on `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`, and has an option `-DSANITIZE=ON` that adds `-fsanitize=address,undefined` only if a test program links with it.

```bash
# Linux / WSL2
cmake -S Labs -B Labs/build -DCMAKE_BUILD_TYPE=Debug -DSANITIZE=ON
cmake --build Labs/build
./Labs/build/hello_c && ./Labs/build/hello_cpp
```

```powershell
# Windows (PowerShell): put MSYS2 first on PATH. In Git Bash, Git's own /mingw64/bin DLLs
# shadow MSYS2's and gcc fails inside CMake's compiler check.
$env:PATH = "D:\Programas\msys64\mingw64\bin;" + $env:PATH
cmake -S Labs -B Labs/build -G "MinGW Makefiles"
cmake --build Labs/build
```

On this machine `cmake` is not on PATH; the copy bundled with Visual Studio works (`D:\Programas\Visual Studio\IDE\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`, CMake 3.26). Checked 2026-12-11: configure + build of `hello_c`/`hello_cpp` with 0 warnings; `-DSANITIZE=ON` prints the fallback warning under MinGW.

Add your own code for a lab as new `add_executable(...)` lines in `Labs/CMakeLists.txt`. The handout labs (Data Lab, Bomb, Malloc Lab, CS 61 psets) come with their own Makefiles: build those in their own directory, inside Linux, as their handouts say.

## Conventions

- Each lab folder: `README.md` (statement) + your code + `RESULTS.md` (numbers, machine, compiler, flags, date).
- Report a measurement as median and spread over repeated runs, with the baseline it is compared to.
- Do not commit handout binaries or solutions that the course asks you not to publish.
