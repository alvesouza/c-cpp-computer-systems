# Unit 03 - Objects in memory, pointers and undefined behaviour

> **Class** - 03 (deck: Aula/class-03/class-03-memory-pointers-ub.pdf; lab: Labs/lab-03-memory-pointers-ub/)
> **Main book** - CS:APP3e §3.8 *Array Allocation and Access*, §3.9 *Heterogeneous Data Structures*, §9.11 *Common Memory-Related Bugs in C Programs*
> **Other refs** - Gustedt *Modern C* Ch. 11 *Pointers*, Ch. 12 *The C memory model*, Ch. 13 *Storage*; Seacord *Effective C* Ch. 2, Ch. 6 *Dynamically Allocated Memory*, Ch. 11 *Debugging, Testing, and Analysis*; van der Linden *Expert C Programming* Ch. 3 *Unscrambling Declarations in C*, Ch. 4 *The Shocking Truth: C Arrays and Pointers Are NOT the Same!*, Ch. 9–10; Seacord *Secure Coding in C and C++* 2e Ch. 2 *Strings*, Ch. 5 *Integer Security*; K&R Ch. 5–6; J. Regehr, "A Guide to Undefined Behavior in C and C++" (https://blog.regehr.org/archives/213); C. Lattner, "What Every C Programmer Should Know About Undefined Behavior" (https://blog.llvm.org/2011/05/what-every-c-programmer-should-know.html); GCC instrumentation options (https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html); Arpaci-Dusseau *Operating Systems: Three Easy Pieces* Ch. 14 *Interlude: Memory API* (common memory errors, homework with gdb and valgrind)
> **Model course** - Harvard CS 61 Unit 1 (arrays, structs, memory bugs, UB readings); Brown CSCI 0300 Lab 2 (Debugging) and Section 3 (Working with Sanitizers)

---
## Learning goals

- Predict `sizeof`, alignment and padding of any struct/union/array, and reorder fields to shrink it.
- Do pointer arithmetic in units of the pointed-to type; know when a pointer is valid, one-past-the-end, or invalid.
- Distinguish arrays from pointers (decay, `sizeof`, `extern` declarations).
- Explain effective type and strict aliasing, object lifetime and storage duration.
- Classify the common UB families and catch them with ASan, UBSan, MSan and Valgrind.

## Key concepts

- **Alignment.** A type of alignment $a$ must start at an address divisible by $a$ (`_Alignof`). A struct's alignment is the max of its members'; the compiler inserts padding so every member is aligned and `sizeof` is a multiple of the struct alignment (so arrays of it stay aligned). Order fields large-to-small to minimise padding.
- **Array access.** For `T A[N]`, `&A[i]` is $x_A + i\cdot\text{sizeof}(T)$; for `T A[R][C]`, `&A[i][j]` is $x_A + (iC+j)\cdot\text{sizeof}(T)$ (row-major). In assembly: `leaq (%rdi,%rsi,4)`.
- **Decay.** In most expressions an array converts to a pointer to its first element; not under `sizeof`, `&` or string-literal initialisation. An array parameter `int a[]` *is* `int *a`.
- **Pointer validity.** Arithmetic is defined only within one array object and one-past-the-end; dereferencing one-past is UB; comparing pointers into different objects with `<` is UB. A pointer to freed memory is indeterminate (using its value at all is UB).
- **Effective type / strict aliasing.** An object may be accessed only through an lvalue of its effective type (or a compatible/qualified/signed-unsigned variant), or through a character type. `*(uint32_t*)&f` for a `float f` is UB; the compiler assumes `int*` and `float*` do not alias. Use `memcpy` (compiles to a register move). Unions allow type punning in C (not in C++; use `std::bit_cast`).
- **Storage durations.** Static (whole run), thread, automatic (block), allocated (`malloc`/`free`). Returning the address of an automatic object dangles.
- **UB families.** Spatial (out-of-bounds read/write), temporal (use-after-free, double free, use-after-return), uninitialised reads, signed overflow, invalid shifts, misaligned access, data races (Unit 14), strict-aliasing violations, null dereference. UB is a property of the *execution*, and the optimiser may assume it never happens: it can delete null checks after a dereference and remove "impossible" branches.
- **Tools.** ASan (`-fsanitize=address`): shadow memory + redzones, catches spatial/temporal heap/stack/global errors. UBSan (`-fsanitize=undefined`): overflow, shifts, alignment, null. MSan (clang only): uninitialised reads. Valgrind memcheck: dynamic binary instrumentation, no recompile, slower. None of them proves absence of bugs; they report the bugs a run reaches.

## Common pitfalls

- `sizeof(arr)` inside a function that received `arr` as a parameter gives the pointer size.
- `strncpy` does not always NUL-terminate; `gets` is gone (C11); `scanf("%s")` is unbounded.
- `malloc(n * sizeof *p)` with unchecked `n` overflows the multiplication; use `calloc(n, sizeof *p)` or check.
- Off-by-one: `char buf[N]` holds $N-1$ characters plus `'\0'`.
- `free(p); if (p) ...` reads an indeterminate pointer; set `p = NULL` if it lives on.
- Running sanitizers only at `-O0`: some bugs appear only after optimisation.
- ASan and Valgrind together: do not combine; choose one per run.

## Code patterns

```c
#include <stddef.h>
#include <stdio.h>

struct bad  { char c; double d; char e; };   /* 24 bytes on x86-64: 7 + 7 bytes padding */
struct good { double d; char c; char e; };   /* 16 bytes */
_Static_assert(offsetof(struct good, c) == 8, "layout");

/* Array parameter = pointer: pass the length explicitly. */
long sum(const long *a, size_t n) {
    long s = 0;
    for (size_t i = 0; i < n; ++i) s += a[i];
    return s;
}

/* Use-after-free that ASan reports as heap-use-after-free: */
/*   int *p = malloc(sizeof *p); free(p); *p = 1;                */
```

```bash
gcc -std=c17 -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined bug.c -o bug && ./bug
valgrind --leak-check=full ./bug_plain          # build without ASan for Valgrind
```

```c
/* UB the optimiser exploits: the null check after the dereference may be deleted. */
int first(int *p) {
    int v = *p;          /* compiler now assumes p != NULL */
    if (!p) return -1;   /* dead code at -O2 */
    return v;
}
```

## Self-check questions

1. What are `sizeof` and alignment of `struct { char a; int b; short c; }` on x86-64? Reorder it to the minimum size.
2. Why is `int a[10]; int *p = a + 10;` valid but `*p` not? What about `a + 11`?
3. What does the strict aliasing rule let the compiler assume, and how does `memcpy` side-step it?
4. Name the class of bug, and the tool that finds it, for: reading `buf[n]`, returning `&local`, `free` twice, `int x; if (x) …`.
5. Why can UB "travel backwards in time" and change code that runs before the faulty statement?
6. What is the difference between ASan's and Valgrind's way of finding a heap overflow, and their costs?
7. In C, when is `extern int a[];` in one file and `int *a;` in another a bug? (van der Linden Ch. 4)
