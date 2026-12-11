# Unit 01 - The C toolchain and the C abstract machine

> **Class** - 01 (deck: Aula/class-01/class-01-toolchain-abstract-machine.pdf; lab: Labs/lab-01-toolchain-abstract-machine/)
> **Main book** - CS:APP3e Ch. 1 (§1.1–1.4)
> **Other refs** - K&R 2e Ch. 1–4 (exercise solutions in Tondo & Gimpel); Gustedt *Modern C* Levels 0–1 (Ch. 1–8); Seacord *Effective C* Ch. 1 *Getting Started with C*, Ch. 2 *Objects, Functions, and Types*; Scott *Professional CMake* Ch. 1–4 (*Introduction*, *Setting Up A Project*, *Building Simple Targets*), Ch. 14 *Compiler And Linker Essentials*; GCC manual, *Options Controlling the Kind of Output* (https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html)
> **Model course** - Harvard CS 61 Unit 1 (Data representation), Pset 0; CMU 15-213 L0 C Programming Lab (Jan 13 "Overview" row of https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/schedule.html)

---
## Learning goals

- Run each translation phase by hand: preprocess (`-E`), compile to assembly (`-S`), assemble (`-c`), link; name the file each phase produces.
- Explain the difference between the **C abstract machine** (what the standard promises) and the **hardware** (what the compiler happens to emit).
- Build with warnings and debug info on by default (`-std=c17 -Wall -Wextra -Wpedantic -g -O2`), and read a warning as a probable bug.
- Write a small `CMakeLists.txt` with targets, and step through a program in `gdb` (break, step, `p`, `x`, `bt`).

## Key concepts

- **Translation phases.** `hello.c` → preprocessor (macro expansion, `#include` splicing) → `hello.i` → compiler proper → `hello.s` (assembly) → assembler → `hello.o` (relocatable object) → linker (+ `crt*.o`, libc) → executable. CS:APP §1.2 draws this pipeline; Ch. 7 (Unit 07) opens the linker box.
- **Abstract machine.** The C standard defines behaviour by an abstract machine. The compiler may emit any code whose **observable behaviour** (volatile accesses, I/O, program termination) matches it (the *as-if* rule). Everything else — register allocation, reordering, removing dead stores — is free.
- **Kinds of behaviour.** *Defined*; *implementation-defined* (documented by the implementation: `sizeof(int)`, right shift of a negative number before C23); *unspecified* (order of evaluation of function arguments); *undefined* (no requirement at all: signed overflow, out-of-bounds access). Unit 03 treats UB in depth.
- **Object, lifetime, storage duration.** Automatic (stack), static (`.data`/`.bss`), allocated (`malloc`), thread. The abstract machine has objects, not "stack" or "heap"; those are the hardware's implementation.
- **Optimisation levels.** `-O0` keeps every variable in memory (good for gdb, misleading about real cost). `-O2` is the level to read and measure. `-g` adds DWARF debug info and does not change the code.
- **Warnings as a static check.** `-Wall -Wextra` catch implicit conversions, unused results, format mismatches (`-Wformat`), missing prototypes. `-Werror` in CI, not while exploring.
- **Header vs. source.** Declarations (`extern int f(int);`) in headers, one definition per program in a `.c`. `static` at file scope gives internal linkage.
- **CMake model.** A project defines **targets** (`add_executable`, `add_library`); properties flow through `target_compile_options`, `target_compile_features` and `target_link_libraries` with `PRIVATE`/`PUBLIC`/`INTERFACE` scope. Out-of-source builds: `cmake -S . -B build && cmake --build build`.

## Common pitfalls

- Reasoning about `-O0` assembly and assuming `-O2` does the same.
- Treating "it printed the right answer" as proof the code is correct (UB can look correct at one optimisation level and break at another).
- Calling a function with no prototype in scope (C17 still accepts old-style declarations; C23 removes them).
- `printf("%d", some_size_t)` — wrong format for the type is UB; use `%zu`.
- Setting flags with global `CMAKE_C_FLAGS` strings instead of per-target properties.
- Forgetting that `main` returning without `return` returns 0 only for `main`.

## Code patterns

```c
/* hello.c - inspect each phase:
   gcc -std=c17 -E hello.c -o hello.i      (preprocessed)
   gcc -std=c17 -O2 -S hello.c             (hello.s, AT&T syntax)
   gcc -std=c17 -O2 -c hello.c             (hello.o; nm hello.o, objdump -d hello.o)
   gcc hello.o -o hello                    (link)                                 */
#include <stdio.h>

int main(void) {
    printf("hello, world\n");   /* at -O2 gcc usually emits puts() here: as-if rule */
    return 0;
}
```

```c
/* The compiler may delete this loop: no observable behaviour depends on it. */
static int spin(int n) {
    int acc = 0;
    for (int i = 0; i < n; ++i) acc += i;
    return 0;            /* acc unused: the whole loop is dead code at -O2 */
}
```

```cmake
cmake_minimum_required(VERSION 3.20)
project(demo C CXX)
add_executable(hello hello.c)
target_compile_features(hello PRIVATE c_std_17)
target_compile_options(hello PRIVATE -Wall -Wextra -Wpedantic)
```

```text
gdb ./hello            # break main / run / next / step / info registers / x/8gx $rsp / bt
```

## Self-check questions

1. Which file does each of `-E`, `-S` and `-c` produce, and which tool runs in each phase?
2. State the as-if rule. Name two things the compiler may not change.
3. Give one example each of implementation-defined, unspecified and undefined behaviour.
4. Why can a `printf` call compile to a `puts` call? Under which flag would it not?
5. What does `-O0` hide about the cost of a loop that `-O2` reveals?
6. What is the difference between `PRIVATE` and `PUBLIC` in `target_link_libraries`?
7. Where in the abstract machine is "the stack"? Where is it in the hardware?
