---
quiz: "Class 03 — Objects in memory, pointers and undefined behaviour: concepts"
tags:
  layout: "Alignment, padding and arrays"
  pointers: "Pointers, aliasing and lifetime"
  ub-tools: "Undefined behaviour and sanitizers"
---

## layout

Q: Why does the compiler pad the end of a struct so that its `sizeof` is a multiple of the struct's alignment?
- So that the last member can grow later without breaking binary compatibility
- So that the debugger can locate each member at a fixed, predictable offset
- So that `memcpy` can copy the struct in whole 8-byte words on x86-64
- So that every element of an array of that struct also starts aligned
<!-- YW5zOjM= -->
> Arrays place elements back to back, `sizeof` apart; if `sizeof` were not a multiple of the alignment, the second element would start misaligned. Member offsets are already fixed by the interior padding, so the debugger option explains interior padding, not the trailing bytes.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Alignment and padding"

Q: A struct has members `char c`, `double d` and `char e`, in that order. Which reordering gives the smallest `sizeof` on x86-64?
- `char c`, `char e`, then `double d`, so that the two small members share the first word
- `double d`, then `char c` and `char e`, so that the padding gathers into a single tail
- `char c`, `double d`, `char e`, since the compiler already reorders members to remove padding
- `char e`, `double d`, `char c`, so that each `char` sits next to the boundary it needs
<!-- YW5zOjE= -->
> Ordering members from largest to smallest alignment minimises padding: `double` first, then the two `char`s, then a single tail pad (16 bytes instead of 24). Putting both `char`s first also helps, but leaves padding before `d`. C compilers may not reorder members, so the third option is false.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment), Code patterns; CS:APP3e §3.9 *Heterogeneous Data Structures*

Q: Inside `void f(int a[10])`, `sizeof a` gives 8 on x86-64 rather than the size of ten `int`s. Why?
- A parameter declared as an array is a pointer, so the length is lost in the call
- The array decays to a pointer only under `sizeof`, and stays an array elsewhere
- The declared length is ignored because `f` might be called before `a` is filled
- The compiler rounds `sizeof` of a parameter down to the size of a machine word
<!-- YW5zOjA= -->
> An array parameter `int a[10]` is adjusted to `int *a`, so `sizeof a` is the size of a pointer and the length must be passed explicitly. The second option inverts the decay rule: `sizeof` is one of the contexts where an array does *not* decay.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Decay), Common pitfalls; CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Arrays are not pointers"

## pointers

Q: Given `int a[10];`, what is the status of `int *p = a + 10;` and of `*p`?
- Both are UB, because `a + 10` already points outside the array object
- Both are fine, because the memory after `a` belongs to the same stack frame
- Forming `p` is valid as one-past-the-end, but dereferencing it is UB
- Forming `p` is UB, but reading `*p` is defined once `p` has been formed
<!-- YW5zOjI= -->
> Pointer arithmetic is defined within one array object and one past its end, so `a + 10` is a valid pointer value; reading or writing through it is UB. `a + 11` would already be UB to form. "Same stack frame" is a hardware argument, and the abstract machine reasons about objects, not frames.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Pointer validity); CS:APP3e §3.8 *Array Allocation and Access*

Q: How should a C program read the bits of a `float f` as a `uint32_t` without breaking strict aliasing?
- Read `*(uint32_t *)&f`, which is legal because both types are four bytes wide
- Copy the bytes with `memcpy` into a `uint32_t`, which compiles to a register move
- Cast `f` itself to `uint32_t`, which keeps the bit pattern just like an integer cast
- Read the value through a `volatile uint32_t *`, which turns off aliasing analysis
<!-- YW5zOjE= -->
> An object may be accessed only through its effective type or a character type, so `*(uint32_t *)&f` is UB however equal the sizes are. `memcpy` copies bytes legally and the optimiser turns it into a single move; C++ uses `std::bit_cast`. A value cast `(uint32_t)f` converts the number, it does not keep the bits.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Type punning done right"

Q: A function returns the address of one of its automatic local variables. What happens when the caller uses it?
- It works until the next call, because the frame is only reclaimed when it is overwritten
- It is fine if the local was initialised, since the value is copied out on return
- It is fine as long as the caller only reads through the pointer and never writes
- The pointer dangles: the object's lifetime ended at block exit, so any use is UB
<!-- YW5zOjM= -->
> Automatic objects live until their block exits; afterwards the pointer refers to no object and using it is UB (ASan calls it use-after-return). "It works until the next call" describes what the hardware often happens to do, which is exactly why the bug hides at `-O0`.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Storage durations); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*

Q: Given `char s1[] = "hi";` and `char *s2 = "hi";`, what happens on `s1[0] = 'H'` and `s2[0] = 'H'`?
- Both are fine, because both names refer to three writable bytes holding the same text
- Both are UB, because every string literal in a C program is stored in read-only memory
- The first writes into a writable array; the second modifies a string literal, which is UB
- The first is UB because arrays are const, while the second writes through a pointer
<!-- YW5zOjI= -->
> `s1` is an array initialised with a copy of the literal and can be modified; `s2` points at the literal itself (in `.rodata`), and modifying a string literal is UB, usually a segfault. The "both are UB" option misses that `s1` is its own array, not the literal.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Decay); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Arrays are not pointers"

## ub-tools

Q: In `int v = *p; if (!p) return -1; return v;`, gcc at `-O2` may delete the null check. Why?
- The check comes after the read, and the compiler always removes code it considers too late
- Dereferencing null is UB, so after `*p` the compiler may assume `p` is not null
- The null check is redundant because the hardware traps on a null read before it runs
- At `-O2` gcc ignores every comparison against null unless the pointer is `volatile`
<!-- YW5zOjE= -->
> UB is a promise that it never happens; once `*p` executes, the optimiser may assume `p != NULL` and treat the branch as dead. Relying on the hardware trap is the tempting answer, but the compiler reasons from the abstract machine, and the deleted check can then let a null pointer flow further.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families), Code patterns; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How optimisers exploit UB"

Q: Which tool is built specifically to report reads of uninitialised memory, and is available in clang only?
- ASan, which places redzones around each object and checks them in shadow memory
- UBSan, which instruments overflow, shift, alignment and null-pointer operations
- Valgrind memcheck, which instruments the binary at run time without recompiling
- MSan, the memory sanitizer, which tracks whether each byte has been initialised
<!-- YW5zOjM= -->
> MSan (`-fsanitize=memory`, clang only) tracks the initialisation state of memory. ASan finds spatial and temporal errors but not uninitialised reads; Valgrind can also flag some uninitialised uses, but it is not a clang-only sanitizer.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "UBSan, MSan and Valgrind"

Q: How do ASan and Valgrind memcheck differ in the way they find a heap buffer overflow?
- ASan is added at compile time with shadow memory and redzones; Valgrind instruments the unchanged binary and runs slower
- ASan checks the program statically without running it; Valgrind runs it and reports only the overflows it reaches
- ASan proves that no overflow exists on any input; Valgrind reports only the overflows that one particular run reaches
- ASan works only on stack arrays and globals; Valgrind is the tool to use for any overflow on the heap
<!-- YW5zOjA= -->
> ASan instruments the code at compile time (`-fsanitize=address`) and checks shadow memory around redzones; Valgrind uses dynamic binary instrumentation, needs no recompile, and costs much more time. Neither proves absence of bugs: both report only what a run reaches, so the "proves" option is false.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How AddressSanitizer works"
