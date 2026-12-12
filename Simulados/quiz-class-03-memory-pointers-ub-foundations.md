---
quiz: "Class 03 — Objects in memory, pointers and undefined behaviour: foundations"
tags:
  foundations: "Foundations: objects, validity, and UB as a precondition"
  formal-setup: "Formal setup: addresses and layout"
  conditions: "Pointer validity and lifetime conditions"
  assumptions: "Assumptions the optimizer relies on"
  formal-results: "Stated rules: effective type and scope of UB"
  empirics: "Sanitizers and their blind spots"
---

## foundations

Q: Given `int alias(int *i, float *f) { *i = 1; *f = 0.0f; return *i; }`, gcc at `-O2` returns 1 without reloading `*i`, so `alias(&x, (float *)&x)` on an `int x` yields 1, while the `-O0` build yields 0. Which explanation ties the object model, the condition and the optimisation together?
- The `-O2` result is a gcc bug that `-fno-strict-aliasing` works around: both pointers hold the same 64-bit address, so the abstract machine requires the reload and the answer 0 at every level
- `x` has effective type `int`, and a store through a `float` lvalue is not among the permitted accesses, so that call is UB; in every defined call `*f` cannot modify `*i`, so returning the stored 1 is valid
- The call is defined but its result is unspecified, because the standard lets each optimisation level choose whether a store through one pointer type is visible through another, and gcc picks per level
- `x` has effective type `int`, and a `float` store to it is implementation-defined, because the bit pattern of `0.0f` depends on the floating-point format, so gcc may document either 1 or 0 as the result
<!-- YW5zOjE= -->
> Definition: the object `x` has effective type `int`. Condition: an object may be accessed only through an lvalue of a compatible type (or a qualified or signed/unsigned variant), an aggregate or union containing one, or a character type; `float` is none of these, so the call `alias(&x, (float *)&x)` has undefined behaviour. Result: since every *defined* call has `*i` and `*f` in different objects, the store to `*f` cannot change `*i`, and the as-if rule lets gcc return the 1 it just stored. The tempting distractor treats pointers as bare 64-bit addresses, which is the hardware model; the abstract machine reasons about objects and types. `-O0` happening to reload is not evidence of what the language requires.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Effective type and strict aliasing"

Q: With `int table[4];`, the function `int exists(int v) { for (int i = 0; i <= 4; i++) if (table[i] == v) return 1; return 0; }` compiles at gcc `-O2` to a constant `return 1`. Which reasoning justifies that output?
- The array has 4 elements, so `table[4]` reads the next global in `.bss`, which is zero-initialised; since that 0 equals `v` whenever `v` is 0, gcc proves the loop returns 1 on every call
- The loop runs 5 times on every call, and gcc unrolls it; because the abstract machine permits reading one element past the end, the fifth comparison is defined and gcc folds the five tests into a constant
- Reading `table[4]` is implementation-defined, and gcc documents that such reads return the value of the last element, so the fifth comparison repeats the fourth and the whole loop reduces to `return 1`
- Valid reads of `table` stop at index 3, so a run that reaches `i == 4` reads out of bounds, which is UB; the only defined executions leave through `return 1` first, and the compiler may keep just that path
<!-- YW5zOjM= -->
> Definition: `table` is an array object of 4 elements; pointer arithmetic may reach `table + 4` (one past the end) but reading through it is undefined. Condition: every access must stay within the object. Result: UB is a precondition of the read, so the compiler may assume no execution reaches `table[4]`; the only executions consistent with that leave the loop through `return 1` during the first four iterations, and returning 1 unconditionally is a valid translation of all of them. The tempting distractor confuses "one past the end may be *formed*" with "may be *read*". Nothing is implementation-defined here, and gcc does not reason about what happens to lie next in `.bss`.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Pointer validity; UB families); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How optimisers exploit UB"

## formal-setup

Q: For `T D[R][C]` stored at address $x_D$, with $L$ = `sizeof(T)`, which set of addresses is correct in C's row-major model?
- `&D[i][j]` is $x_D + L(R\,i + j)$, `&D[i] + 1` is $x_D + L(i+1)$, and `&D + 1` is $x_D + L$, because pointer arithmetic always moves by exactly one element of type `T`
- `&D[i][j]` is $x_D + C\,i + j$, `&D[i] + 1` is $x_D + C(i+1)$, and `&D + 1` is $x_D + R\,C$, because pointer arithmetic counts bytes and the scale is applied only by the load
- `&D[i][j]` is $x_D + L(C\,i + j)$, `&D[i] + 1` is $x_D + L\,C(i+1)$, and `&D + 1` is $x_D + L\,R\,C$, because arithmetic moves by whole objects of the pointed-to type
- `&D[i][j]` is $x_D + L(i + R\,j)$, `&D[i] + 1` is $x_D + L\,R(i+1)$, and `&D + 1` is $x_D + L\,R\,C$, because C stores two-dimensional arrays column by column, like Fortran
<!-- YW5zOjI= -->
> The address model has two parts. Layout: C stores arrays row-major, so element $(i, j)$ is $C\,i + j$ elements from the start, $x_D + L(C\,i + j)$ bytes, exactly what `leaq (%rsi,%rsi,4)` / `movl (%rax,%rdx,4)` compute for $C = 5$, $L = 4$. Arithmetic: `p + 1` advances by `sizeof *p`, so the step depends on the pointed-to type: `&D[i]` has type `T (*)[C]` (step $LC$) and `&D` has type `T (*)[R][C]` (step $LRC$). The tempting distractor applies the one-element step of `T` to every pointer, ignoring that `&D[i]` and `&D` point to whole arrays. Pointer arithmetic counts elements, never bytes, and Fortran's column-major order is not C's.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Array access; Decay); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Arrays and pointer arithmetic" and "Arrays are not pointers"

Q: On x86-64 under the System V ABI, which set of rules fixes the layout of a C struct?
- Members keep declaration order; each starts at an offset that is a multiple of its alignment; the struct's alignment is the largest member alignment; `sizeof` is rounded up to a multiple of it, so array elements stay aligned
- The compiler may reorder members to minimise padding; each starts at a multiple of its own size; the struct's alignment is 8 whatever its members are; `sizeof` is the sum of the member sizes rounded up to a multiple of 8
- Members keep declaration order; each starts at a multiple of its alignment; the struct's alignment is that of its first member; padding goes only between members, never at the end, as nothing follows the last one
- Members keep declaration order; each starts at an offset that is a multiple of the struct's alignment; the struct's alignment is the sum of the member alignments; `sizeof` is the sum of sizes plus one padding byte per member
<!-- YW5zOjA= -->
> Four rules generate every layout. C fixes declaration order (so the programmer, not the compiler, minimises padding by ordering members largest-first). The ABI gives each scalar an alignment equal to its size (1, 2, 4, 8), and each member is placed at the next offset that is a multiple of its own alignment. The struct's alignment is the maximum member alignment, and `sizeof` is rounded up to a multiple of it. Drop the last rule and `arr[1]` of a struct array would start misaligned, which is what the tempting "no padding at the end" distractor misses. Compilers may not reorder C struct members, and alignment is neither fixed at 8 nor additive.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Alignment and padding"

## conditions

Q: Given `int a[10], b[10];` and `int *p = malloc(sizeof *p);` followed by `free(p);`, which set of statements about pointer validity is correct?
- `a + 11` is fine as long as it is never dereferenced; `a < b` is defined and orders the two arrays by address; after `free(p)`, `if (p)` is defined and tests whether the block still exists
- `a + 11` is UB only when dereferenced; `a < b` is implementation-defined; after `free(p)`, `p` still holds the same address, so `if (p)` is defined and true, and only `*p` is UB
- `a + 11` is UB even without a dereference; `a < b` compares pointers into different objects, which is UB; after `free(p)`, the value of `p` is indeterminate, so even `if (p)` is UB
- `a + 11` is UB even without a dereference; `a < b` is defined, because both arrays live in the same section; after `free(p)`, `free` sets `p` to null, so `if (p)` is defined and false
<!-- YW5zOjI= -->
> Pointer validity has three conditions. Arithmetic is defined only within one array object and one past its end, so *computing* `a + 11` is already UB. Relational comparison (`<`) is defined only between pointers into the same object (or one past it), so `a < b` is UB even though the hardware compares two integers happily. After `free(p)`, the object's lifetime has ended and the value of `p` is indeterminate: any use of the value, not just `*p`, is UB; set `p = NULL` if the variable lives on. The tempting distractor keeps the hardware view that `p` "still holds the same address"; `free` cannot modify the caller's variable, so it does not null it either.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Pointer validity), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Arrays and pointer arithmetic"

Q: After `int *q = realloc(p, 2 * n * sizeof *p);` returns a non-null `q`, which statement about the old pointer `p` is correct?
- The old object's lifetime ended whether or not the block moved, so `p` is indeterminate and any use, even `p == q`, is UB; a failed `realloc` returns null and keeps `p`, so `p = realloc(p, …)` leaks
- If `q == p` the block grew in place, so `p` remains a valid pointer to the same object and may be used freely; only when the block moved does `p` dangle, which the program detects by testing `p != q`
- `p` stays valid until the next call to `malloc`, because `realloc` only marks the old block as free; the program may keep reading through `p` and must copy any data it needs before allocating again
- `realloc` copies the data and leaves the old block intact, so `p` and `q` point to two independent objects; the program must `free(p)` itself afterwards, or the old block leaks for the rest of the run
<!-- YW5zOjA= -->
> `realloc` deallocates the old object and returns a pointer to a new one that may or may not have the same address. Either way the old object's lifetime is over, so the value of `p` is indeterminate and using it, even in a comparison, is UB; only `q` may be used. If `realloc` fails it returns `NULL` and the old block stays allocated, so assigning the result straight back to `p` loses the only pointer to it. The tempting distractor reads `q == p` as "same object": the abstract machine tracks objects, not addresses, and clang has been shown to optimise on exactly this distinction. `realloc` frees the old block itself; freeing `p` afterwards is a double free.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Storage durations; Pointer validity); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Storage duration and lifetime" and "Pitfalls"

## assumptions

Q: The Linux kernel builds with `-fno-strict-aliasing`. In terms of what the strict-aliasing assumption buys, what does this flag give up, and what does it gain?
- It gives up nothing measurable, because modern CPUs forward a store to a later load of the same address; it gains defined behaviour for misaligned accesses, which the kernel performs on packed structures
- It gives up bounds checking on pointer arithmetic, which strict aliasing enables at run time; it gains the ability to compare pointers into different objects, which device drivers need for address ranges
- It gives up only the vectorisation of loops over `char` arrays; it gains defined behaviour for every cast between pointer types, which ISO C then guarantees for any program built with that flag
- It gives up the license to assume that lvalues of unrelated types do not overlap, so values must be reloaded after stores through other pointer types; it gains type punning by pointer casts under gcc
<!-- YW5zOjM= -->
> Strict aliasing is an assumption the optimizer draws from the effective-type rule: an `int *` and a `float *` never refer to the same object, so a value can stay in a register across a store through the other type (the `alias()` example returns 1 without a reload). With `-fno-strict-aliasing`, gcc drops the assumption: it must assume any store may change any object, reloading values and losing some reordering and vectorisation, and in return punning through pointer casts behaves as the hardware view predicts. The tempting distractor says ISO C then guarantees the casts: the flag is a gcc promise, the code is still non-portable. Aliasing has nothing to do with bounds checks, misaligned access or pointer comparison, and `char` lvalues may alias anything anyway.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Effective type and strict aliasing"

Q: gcc compiles `for (int i = 0; i <= n; i++) s += a[i];` by widening `i` to a 64-bit pointer increment and computing the trip count $n+1$ up front. What does this rely on, and what changes if `i` and `n` are `unsigned`?
- It relies on `a` having at least $n+1$ elements, which the compiler checks at compile time; with `unsigned` operands the same check applies, so the generated loop is identical in both cases
- It relies on signed overflow being UB, so `i++` never wraps and the loop runs $n+1$ times; with `unsigned`, wrap is defined, so at $n = UMax$ the loop never ends, a case the compiler must keep
- It relies on `int` and pointers having the same width, which holds on x86-64; with `unsigned` operands the compiler must use 32-bit addressing instead, which is slower but gives the same trip count
- It relies on $n$ being non-negative, which the compiler infers from `i <= n`; with `unsigned` operands it can skip that inference too, so the loop gets faster because no sign extension is needed
<!-- YW5zOjE= -->
> The assumption "signed `i` never overflows" buys two things: the loop provably runs $n+1$ times (finite, computable before entry), and `i` can be replaced by a 64-bit pointer that advances by 4 without sign-extending a 32-bit counter each iteration. For `unsigned`, wrapping is *defined*: when $n = UMax$ the condition `i <= n` is always true and the loop is infinite, a behaviour the compiler must preserve, so it cannot compute the trip count the same way. The tempting distractor claims bounds are checked at compile time; C performs no such check. `int` is 4 bytes and pointers 8 on x86-64, which is precisely why widening matters.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "How optimisers exploit UB"

## formal-results

Q: C17 states through which lvalues an object with a given effective type may be accessed, and C programs read the bits of a `float` with `memcpy` or through a union. Which statement of the rule, and of why those two idioms are legal, is correct?
- Any lvalue whose type has the same size as the effective type may access the object (as `float` and `uint32_t` do); `memcpy` is legal for that reason, and so is reading another member of a union
- Only an lvalue of exactly the effective type may access the object (not even a `const` version); `memcpy` is legal only as a library function outside the rule, and union punning is UB in C as in C++
- Any lvalue may access the object once the pointer has passed through `void *` (the universal pointer); `memcpy` is legal because it takes `void *`, and a union converts its members the same way
- Access is allowed through a compatible type (or its qualified or signed/unsigned variant), an aggregate or union holding one, or a character type; `memcpy` copies bytes, and C allows union punning
<!-- YW5zOjM= -->
> The rule lists exactly which lvalue types may access an object: a type compatible with its effective type, a qualified version, the signed or unsigned variant, an aggregate or union that contains one of these, or a character type. `memcpy` is legal because it copies the object representation byte by byte, the character-type exception, and at `-O2` it compiles to one register move. C explicitly allows reading a union member other than the one last written (the bytes are reinterpreted); C++ does not, and uses `std::bit_cast`. The tempting distractor drops the exceptions altogether. Neither equal size nor a detour through `void *` makes an access legal: `*(uint32_t *)(void *)&f` is as undefined as the direct cast.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Effective type and strict aliasing" and "Type punning done right"

Q: The function `int first(int *p) { int v = *p; if (!p) return -1; return v; }` is called with valid pointers on most runs and with `NULL` on one run. Which statement about the scope of its undefined behaviour is correct?
- UB is a property of an execution: runs with a valid `p` are fully defined, while the `NULL` run carries no requirement at all, so the check after `*p` may be deleted
- UB is a property of the program text: because `*p` can be null on some input, the whole program is undefined on every input, including the runs that pass valid pointers to `first`
- UB affects only the statement that performs it: the null run must still return $-1$ through the check, since everything sequenced after the dereference keeps its defined meaning
- UB here yields an unspecified value of type `int`: the null run reads some value into `v`, then the program continues normally and returns $-1$ through the null check
<!-- YW5zOjA= -->
> The quantifier matters: undefined behaviour is a property of a particular execution with particular inputs, not of the source text. Runs with valid pointers must behave exactly as the abstract machine says. The run that dereferences `NULL` has no requirements, and because the compiler may assume no execution dereferences null, it may conclude `p != NULL` after `*p` and delete the check (the CVE-2009-1897 pattern). The tempting distractor confines UB to one statement and keeps the check alive; that is the `-O0` behaviour, not a guarantee. UB is not an unspecified value, and code that only *might* be UB on other inputs does not poison the defined runs.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families), Code patterns; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Regehr, "A Guide to Undefined Behavior in C and C++"; Aula/class-03 deck, "Motivation: a check that disappears"

## empirics

Q: A team must check one C code base for heap overflows, signed overflow, uninitialised reads and data races, and also a vendor binary it cannot recompile. Which plan respects how the tools can be combined?
- One build with `-fsanitize=address,undefined,memory,thread`, since the sanitizers share one shadow memory and each adds only its own checks; Valgrind then runs on that same binary for the vendor code
- One ASan build covers all four bug classes, since its shadow memory also records initialisation and thread ownership; Valgrind is unneeded because ASan can instrument a binary without recompiling it
- An ASan+UBSan build, a separate MSan build with clang and every linked library instrumented, and a separate TSan build; the vendor binary runs under Valgrind memcheck, never combined with ASan
- An ASan build and a separate UBSan build, since those two cannot share a binary; uninitialised reads and races need no tool because `-Wall -Wextra` flag them at compile time, and Valgrind covers the vendor binary
<!-- YW5zOjI= -->
> Each tool targets specific UB families and has combination limits. ASan finds spatial and temporal errors on heap, stack and globals; UBSan checks signed overflow, shifts, alignment and null; ASan and UBSan can share a build. MSan (clang only) tracks uninitialised values and needs every linked library instrumented; TSan finds data races; ASan, MSan and TSan each need their own shadow layout, so they cannot be combined. Valgrind memcheck instruments the binary at run time with no recompilation, and it must not run on an ASan binary. The tempting distractor puts every sanitizer in one build, which the compilers reject. Warnings cannot find most uninitialised reads or races, which depend on run-time paths.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "A taxonomy of undefined behaviour" and "UBSan, MSan and Valgrind"

Q: ASan maps every 8 bytes of memory to one shadow byte at $(addr \gg 3) + offset$, surrounds allocations with poisoned redzones, and poisons and quarantines freed blocks. Which bug can a clean ASan run still miss, and why?
- A one-byte overflow past a 13-byte `malloc` block, because shadow granularity is 8 bytes, so the partial last group is marked fully addressable with shadow value 0
- A large index that skips the redzone into another live block, whose shadow says addressable; likewise a use after free once the quarantine has recycled the block
- A use after free right after the `free` call, because ASan poisons a freed block only when the allocator hands it out again, so the first access to it still sees shadow value 0
- Any overflow of a stack array, because ASan instruments only heap allocations made by `malloc`, so stack and global buffers get no redzones and their shadow bytes stay at 0
<!-- YW5zOjE= -->
> ASan checks the shadow byte of each address actually accessed, so its guarantee is local: an access is reported only if it lands on poisoned memory. An index large enough to skip the redzone lands in another allocation whose shadow says "addressable", and a freed block, once evicted from the quarantine and reused, is addressable again; both are false negatives. A partial group is not marked 0: a shadow value $k \in 1..7$ records that only the first $k$ bytes are addressable, so the 14th byte of a 13-byte block is caught. `free` poisons immediately. ASan does instrument stack and globals; it is Valgrind that misses stack and global overflows. The tempting distractor misreads the shadow encoding.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How AddressSanitizer works"
