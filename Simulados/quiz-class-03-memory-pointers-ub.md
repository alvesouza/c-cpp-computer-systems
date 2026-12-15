---
quiz: "Class 03 — Objects in memory, pointers and undefined behaviour: concepts"
tags:
  foundations: "Foundations: the standard's behaviour categories and effective type"
  layout: "Alignment, padding and arrays"
  pointers: "Pointers, aliasing and lifetime"
  ub-tools: "Undefined behaviour and the tools that find it"
---

## foundations

Q: C17 separates implementation-defined, unspecified and undefined behaviour. Which classification of `sizeof(long)`, of the order in which `f()` and `g()` run in `f() + g()`, and of reading `a[5]` for `int a[5]` is correct, with what each obliges the implementation to do?
- All three are implementation-defined: the compiler documents the size of `long`, the evaluation order and what `a[5]` reads, and must then behave that way at every optimisation level
- `sizeof(long)` is implementation-defined (documented: 4 on Windows x64, 8 on Linux); the order is unspecified (either, undocumented); `a[5]` is undefined (no requirement on that run)
- `sizeof(long)` is unspecified (it may change from run to run); the order is implementation-defined (documented as left to right); `a[5]` is undefined but must still yield some `int` value
- `sizeof(long)` is implementation-defined; the order is undefined (so `f() + g()` is UB whenever both have side effects); `a[5]` is unspecified and returns whatever value lies next in memory
<!-- YW5zOjE= -->
> Definitions (C17 §3.4): implementation-defined behaviour is unspecified behaviour whose choice each implementation documents (`sizeof(long)` is 4 under LLP64 Windows, 8 under LP64 Linux; `-1 >> 1`); unspecified behaviour allows several outcomes with no documentation (which of `f()` and `g()` runs first); undefined behaviour is behaviour "for which this document imposes no requirements" (`a[5]` past a 5-element array). What breaks if the categories are blurred: treating `a[5]` as "some value" assumes the run still has a meaning, but on a run with UB the compiler owes nothing, which is how `stack_oob` became `return 0` for every `n`. The tempting distractor swaps the first two categories; nothing about `sizeof` varies between runs.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families); J. Regehr, "A Guide to Undefined Behavior in C and C++"; Aula/class-03 deck, "Definition (8): undefined behaviour and its relatives"

Q: Memory from `void *m = malloc(sizeof(float));` has no declared type, and `sizeof(int) == sizeof(float)`. After `*(float *)m = 1.0f;`, which statement about later accesses is correct under C17's effective-type rule?
- Any later read is defined whatever the lvalue type, because memory from `malloc` never acquires an effective type, so the aliasing rule simply does not apply to the block at all
- The first store fixes `float` as the effective type for the block's whole lifetime, so a later store `*(int *)m = 3` is UB even though it writes before anything reads it
- Reads through `float *` and through `int *` are both defined, because a store gives the block every type of that size, and only a read through a `char *` would be the UB case
- Reading `*(int *)m` is now UB, as `float` became the effective type; an `unsigned char` read is defined, and storing `*(int *)m = 3` retypes the block as `int`
<!-- YW5zOjM= -->
> Definition (C17 §6.5p6): an object with no declared type takes as effective type the type of the lvalue used for the last store (or of the source copied in with `memcpy`). After the `float` store the block is a `float`, so an `int` read violates the aliasing rule (§6.5p7), while a character type may always read the bytes. A later store through `int` is allowed and changes the effective type for the accesses that follow. Without this rule a `malloc` block could never be typed at all and the optimiser could assume nothing about it. The tempting distractor says allocated memory never gets a type; it gets one at every non-character store, and a `char` read is the one access that is always legal.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); Gustedt *Modern C* Ch. 12 *The C memory model*; Aula/class-03 deck, "Definition (7): effective type"

## layout

Q: Why does moving `double d` to the front shrink `struct { char c; double d; char e; }` from 24 to 16 bytes on x86-64?
- With `d` at offset 0 the two `char`s sit at offsets 8 and 9, so the 7-byte hole after `c` disappears and only 6 bytes of tail padding remain
- With `d` first the compiler may lower its alignment to 4, so the two `char`s can be packed into the spare half of the 8-byte word that `d` uses
- With `d` first the tail padding is dropped, so the members fill 10 bytes and the extra 6 bytes come from `malloc` rounding each block up to 16
- With `d` first each `char` is widened to 4 bytes so that both share one aligned word, and the structure then needs no padding bytes at all
<!-- YW5zOjA= -->
> In declaration order `c` sits at 0, `d` must wait until offset 8 (7 bytes of padding), and `e` at 16 forces the size up to 24, a multiple of the alignment 8. With `d` first, `c` and `e` follow at 8 and 9, and the size rounds 10 up to 16: the internal hole is gone, the tail padding stays, because `sizeof` must remain a multiple of 8 for arrays of the struct (gcc 15.2 prints exactly these offsets). Dropping tail padding is the tempting answer, but `malloc` plays no part in `sizeof`, and the compiler never changes a member's alignment or width.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment), Code patterns; CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Alignment and padding, measured" and "Tail padding: why sizeof is a multiple of the alignment"

Q: Inside `void f(int a[10])`, `sizeof a` gives 8 on x86-64 rather than the size of ten `int`s. Why?
- The array decays to a pointer only under `sizeof`, and stays an array elsewhere
- The declared length is ignored because `f` might be called before `a` is filled
- A parameter declared as an array is a pointer, so the length is lost in the call
- The compiler rounds `sizeof` of a parameter down to the size of a machine word
<!-- YW5zOjI= -->
> An array parameter `int a[10]` is adjusted to `int *a` (C17 §6.7.6.3), so `sizeof a` is the size of a pointer and the length must be passed explicitly; gcc even warns with `-Wsizeof-array-argument`. The first option inverts the decay rule: `sizeof` is one of the three contexts where an array does *not* decay.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Decay), Common pitfalls; CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Decay: when an array becomes a pointer" and "Arrays are not pointers"

## pointers

Q: How should a C program read the bits of a `float f` as a `uint32_t` without breaking strict aliasing?
- Read `*(uint32_t *)&f`, which is legal because both types are four bytes wide
- Copy the bytes with `memcpy` into a `uint32_t`, which compiles to a register move
- Cast `f` itself to `uint32_t`, which keeps the bit pattern just like an integer cast
- Read the value through a `volatile uint32_t *`, which turns off aliasing analysis
<!-- YW5zOjE= -->
> An object may be accessed only through its effective type or a character type, so `*(uint32_t *)&f` is UB however equal the sizes are. `memcpy` copies bytes legally and the optimiser turns it into a single `movd %xmm0, %eax`; C++20 uses `std::bit_cast`, and a union also works in C. A value cast `(uint32_t)f` converts the number, it does not keep the bits.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Type punning done right"

Q: A function returns the address of one of its automatic local variables. What happens when the caller uses it?
- It works until the next call, because the frame is only reclaimed when it is overwritten
- It is fine if the local was initialised, since the value is copied out on return
- It is fine as long as the caller only reads through the pointer and never writes
- The pointer dangles: the object's lifetime ended at block exit, so any use is UB
<!-- YW5zOjM= -->
> Automatic objects live until their block exits; afterwards the pointer refers to no object and using it is UB (ASan calls it use-after-return). gcc 15.2 warns (`-Wreturn-local-addr`) and, since the value is indeterminate anyway, returns a null pointer. "It works until the next call" describes what the hardware often happens to do, which is exactly why the bug hides in simple tests.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Storage durations); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Definition (5): storage duration and lifetime" and "Dangling pointers to the stack"

Q: Given `char s1[] = "hi";` and `char *s2 = "hi";`, what happens on `s1[0] = 'H'` and `s2[0] = 'H'`?
- Both are fine, because both names refer to three writable bytes holding the same text
- Both are UB, because every string literal in a C program is stored in read-only memory
- The first writes into a writable array; the second modifies a string literal, which is UB
- The first is UB because arrays are const, while the second writes through a pointer
<!-- YW5zOjI= -->
> `s1` is an array initialised with a copy of the literal (the third exception to decay) and can be modified; `s2` points at the literal itself (in `.rodata`), and modifying a string literal is UB; on the deck's machine it crashed with a segmentation fault. The "both are UB" option misses that `s1` is its own array, not the literal.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Decay); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Strings: arrays of char with a terminator"

## ub-tools

Q: Which tool is built specifically to report reads of uninitialised memory, and is available in clang only?
- ASan, which places redzones around each object and checks them in shadow memory
- UBSan, which instruments overflow, shift, alignment and null-pointer operations
- Valgrind memcheck, which instruments the binary at run time without recompiling
- MSan, the memory sanitizer, which tracks whether each byte has been initialised
<!-- YW5zOjM= -->
> MSan (`-fsanitize=memory`, clang only) tracks initialisation bit by bit and reports where a branch or call depends on an uninitialised value; every linked library must be instrumented. ASan finds spatial and temporal errors but not uninitialised reads; Valgrind can also flag uninitialised uses, but it is not a clang-only sanitizer.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "UBSan, MSan and Valgrind"

Q: How do ASan and Valgrind memcheck differ in the way they find a heap buffer overflow?
- ASan is added at compile time with shadow memory and redzones; Valgrind instruments the unchanged binary and runs slower
- ASan checks the program statically without running it; Valgrind runs it and reports only the overflows it reaches
- ASan proves that no overflow exists on any input; Valgrind reports only the overflows that one particular run reaches
- ASan works only on stack arrays and globals; Valgrind is the tool to use for any overflow on the heap
<!-- YW5zOjA= -->
> ASan instruments the code at compile time (`-fsanitize=address`) and checks shadow memory around redzones; Valgrind runs the unmodified binary on a synthetic CPU, needs no recompile, and is much slower (and misses stack and global overflows). Neither proves absence of bugs: both report only what a run reaches, so the "proves" option is false.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How AddressSanitizer works" and "UBSan, MSan and Valgrind"

Q: A toy fuzzer feeds a million random inputs to a parser that writes `buf[len] = '\0'` with `len == 16` into `char buf[16]`. Plain `-O2` and stack-protector builds report no crash; a `-fsanitize=bounds` trap build stops at run 41. What does this show?
- Random inputs are too weak to reach the bug, so only the bounds build changed the generated inputs, steering the fuzzer towards `len == 16` by feedback
- A fuzzer only generates inputs; a sanitizer must act as the oracle, because a silent one-byte overwrite neither crashes nor always trips the canary
- The stack protector is broken in that build, since a canary checks every single write into the frame and should have stopped the first bad run
- The plain build is right and the bounds build is a false positive, because one byte past the array lands in frame padding the program owns
<!-- YW5zOjE= -->
> The fuzzer's job is to reach the bad input, which random inputs did in 41 runs; deciding that something went wrong is the oracle's job. A one-byte out-of-bounds write is UB but usually corrupts nothing visible, and the stack protector checks a canary only at return, so it did not fire here. Only the bounds check noticed. The tempting distractor credits the bounds build with steering the inputs: the toy driver is the same random generator in every build, with no coverage feedback, and only the instrumentation differed. Writing past an array is never "owned padding".
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); Seacord *Effective C* Ch. 11 *Debugging, Testing, and Analysis*; Aula/class-03 deck, "Fuzzing with sanitizers" and "A toy fuzzer, run here"
