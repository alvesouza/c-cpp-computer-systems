---
quiz: "Class 03 — Objects in memory, pointers and undefined behaviour: foundations"
tags:
  foundations: "Foundations: objects, validity, and UB as a precondition"
  formal-setup: "Formal setup: addresses and layout"
  conditions: "Validity, lifetime and non-overlap conditions"
  assumptions: "Assumptions the optimizer relies on"
  formal-results: "Stated results: minimum layout and scope of UB"
  empirics: "Sanitizers and their blind spots"
---

## foundations

Q: Given `int alias(int *i, float *f) { *i = 1; *f = 0.0f; return *i; }`, gcc at `-O2` returns 1 without reloading `*i`, so `alias(&x, (float *)&x)` on an `int x` yields 1, while the `-O0` build yields 0. Which explanation ties the object model, the condition and the optimisation together?
- The `-O2` result is a gcc bug that `-fno-strict-aliasing` works around: both pointers hold the same 64-bit address, so the abstract machine requires the reload and the answer 0 at every level
- `x` has effective type `int`, and a store through a `float` lvalue is not among the permitted accesses, so that call is UB; in every defined call `*f` cannot modify `*i`, so returning the stored 1 is valid
- The call is defined but its result is unspecified, because the standard lets each optimisation level choose whether a store through one pointer type is visible through another, and gcc picks per level
- `x` has effective type `int`, and a `float` store to it is implementation-defined, because the bit pattern of `0.0f` depends on the floating-point format, so gcc may document either 1 or 0 as the result
<!-- YW5zOjE= -->
> Definition: the object `x` has a declared type, so its effective type is `int`. Condition: an object may be accessed only through an lvalue of a compatible type (possibly qualified), its signed or unsigned variant, an aggregate or union containing one, or a character type; `float` is none of these, so the call `alias(&x, (float *)&x)` has undefined behaviour. Result: since every *defined* call has `*i` and `*f` in different objects, the store to `*f` cannot change `*i`, and gcc may return the 1 it just stored. The tempting distractor treats pointers as bare 64-bit addresses, which is the hardware model; the abstract machine reasons about objects and types. `-O0` happening to reload is not evidence of what the language requires.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Definition (7): effective type" and "Strict aliasing in the optimizer"

Q: With `int table[4];`, the function `int exists(int v) { for (int i = 0; i <= 4; i++) if (table[i] == v) return 1; return 0; }` compiles at gcc `-O2` to a constant `return 1`. Which reasoning justifies that output?
- The array has 4 elements, so `table[4]` reads the next global in `.bss`, which is zero-initialised; since that 0 equals `v` whenever `v` is 0, gcc proves the loop returns 1 on every call
- The loop runs 5 times on every call, and gcc unrolls it; because the abstract machine permits reading one element past the end, the fifth comparison is defined and gcc folds the five tests into a constant
- Reading `table[4]` is implementation-defined, and gcc documents that such reads return the value of the last element, so the fifth comparison repeats the fourth and the whole loop reduces to `return 1`
- Valid reads of `table` stop at index 3, so a run that reaches `i == 4` reads out of bounds, which is UB; the only defined executions leave through `return 1` first, and the compiler may keep just that path
<!-- YW5zOjM= -->
> Definition: `table` is an array object of 4 elements; pointer arithmetic may reach `table + 4` (one past the end) but reading through it is undefined. Condition (the precondition of every access): it lies inside one object. Result: the compiler may assume no execution reaches `table[4]`; the only executions consistent with that leave the loop through `return 1` during the first four iterations, and returning 1 unconditionally is a valid translation of all of them. The tempting distractor confuses "one past the end may be *formed*" with "may be *read*". Nothing is implementation-defined here, and gcc does not reason about what happens to lie next in `.bss`.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Pointer validity; UB families); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Catalogue (1): out-of-bounds access" and "How an optimizer exploits UB"

## formal-setup

Q: For `T D[R][C]` stored at address $x_D$, with $L$ = `sizeof(T)`, which set of addresses is correct in C's row-major model?
- `&D[i][j]` is $x_D + L(R\,i + j)$, `&D[i] + 1` is $x_D + L(i+1)$, and `&D + 1` is $x_D + L$, because pointer arithmetic always moves by exactly one element of type `T`
- `&D[i][j]` is $x_D + C\,i + j$, `&D[i] + 1` is $x_D + C(i+1)$, and `&D + 1` is $x_D + R\,C$, because pointer arithmetic counts bytes and the scale is applied only by the load
- `&D[i][j]` is $x_D + L(C\,i + j)$, `&D[i] + 1` is $x_D + L\,C(i+1)$, and `&D + 1` is $x_D + L\,R\,C$, because arithmetic moves by whole objects of the pointed-to type
- `&D[i][j]` is $x_D + L(i + R\,j)$, `&D[i] + 1` is $x_D + L\,R(i+1)$, and `&D + 1` is $x_D + L\,R\,C$, because C stores two-dimensional arrays column by column, like Fortran
<!-- YW5zOjI= -->
> The address model has two parts. Layout: C stores arrays row-major (Equation 3.1), so element $(i, j)$ is $C\,i + j$ elements from the start, $x_D + L(C\,i + j)$ bytes, exactly what the two `leaq`s and the scaled `movl` compute for `int A[][5]`. Arithmetic: `p + 1` advances by `sizeof *p`, so the step depends on the pointed-to type: `&D[i]` has type `T (*)[C]` (step $LC$) and `&D` has type `T (*)[R][C]` (step $LRC$), as `&a + 1` moving 20 bytes for `int a[5]` shows. The tempting distractor applies the one-element step of `T` to every pointer, ignoring that `&D[i]` and `&D` point to whole arrays. Pointer arithmetic counts elements, never bytes, and Fortran's column-major order is not C's.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Array access; Decay); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Multi-dimensional arrays: row-major layout" and "Pointer arithmetic, measured"

Q: On x86-64 (System V or Windows ABI), which set of rules fixes the layout of a C struct?
- Members keep declaration order; each starts at an offset that is a multiple of its alignment; the struct's alignment is the largest member alignment; `sizeof` is rounded up to a multiple of it, so array elements stay aligned
- The compiler may reorder members to minimise padding; each starts at a multiple of its own size; the struct's alignment is 8 whatever its members are; `sizeof` is the sum of the member sizes rounded up to a multiple of 8
- Members keep declaration order; each starts at a multiple of its alignment; the struct's alignment is that of its first member; padding goes only between members, never at the end, as nothing follows the last one
- Members keep declaration order; each starts at an offset that is a multiple of the struct's alignment; the struct's alignment is the sum of the member alignments; `sizeof` is the sum of sizes plus one padding byte per member
<!-- YW5zOjA= -->
> Four rules generate every layout (Theorem 2): $o_1 = 0$, $o_k = \lceil o_{k-1} + s_{k-1} \rceil_{a_k}$, $A = \max_k a_k$, `sizeof` $= \lceil o_n + s_n \rceil_A$. C fixes declaration order (so the programmer, not the compiler, minimises padding). Each member goes at the first offset after the previous one that is a multiple of its own alignment; if the struct starts at a multiple of $A$, every member is then aligned, so the struct's alignment is $A$. Drop the last rule and `arr[1]` of a struct array would start misaligned, which is what the tempting "no padding at the end" distractor misses. Compilers may not reorder C struct members, and alignment is neither fixed at 8 nor additive.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Theorem 2: the structure layout algorithm" and "Tail padding: why sizeof is a multiple of the alignment"

## conditions

Q: Given `int a[10], b[10];` and `int *p = malloc(sizeof *p);` followed by `free(p);`, which set of statements about pointer validity is correct?
- `a + 11` is fine as long as it is never dereferenced; `a < b` is defined and orders the two arrays by address; after `free(p)`, `if (p)` is defined and tests whether the block still exists
- `a + 11` is UB only when dereferenced; `a < b` is implementation-defined; after `free(p)`, `p` still holds the same address, so `if (p)` is defined and true, and only `*p` is UB
- `a + 11` is UB even without a dereference; `a < b` compares pointers into different objects, which is UB; after `free(p)`, the value of `p` is indeterminate, so even `if (p)` is UB
- `a + 11` is UB even without a dereference; `a < b` is defined, because both arrays live in the same section; after `free(p)`, `free` sets `p` to null, so `if (p)` is defined and false
<!-- YW5zOjI= -->
> Pointer validity has three conditions. Arithmetic is defined only within one array object and one past its end, so *computing* `a + 11` is already UB (C17 §6.5.6). Relational comparison is defined only between pointers into the same object (or one past it), so `a < b` is UB even though the hardware compares two integers happily. After `free(p)`, the object's lifetime has ended and the value of `p` is indeterminate: any use of the value, not just `*p`, is UB (C17 §6.2.4p2); set `p = NULL` if the variable lives on. The tempting distractor keeps the hardware view that `p` "still holds the same address"; `free` cannot modify the caller's variable, so it does not null it either.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Pointer validity), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Definition (6): which pointer values are valid?" and "Heap lifetime: the timeline of a block"

Q: gcc compiles `void add2r(int *restrict a, int *restrict b, const int *restrict x) { *a += *x; *b += *x; }` with a single load of `*x`, while the same function without `restrict` reloads `*x` after the store to `*a`. Which statement of the `restrict` condition, and of who must ensure it, is correct?
- During the block, a modified object reached through a restrict pointer is accessed only through it; the caller must ensure this, so `add2r(&v, &w, &v)` is UB, and so is an overlapping call to `memcpy`
- `restrict` asks the compiler to check at each call that the pointed-to objects do not overlap and to fall back to the reloading code when they do, so `add2r(&v, &w, &v)` runs slower but still gives the expected sum
- `restrict` forbids two pointers of one type from ever holding the same address anywhere in the program, so `add2r(&v, &w, &v)` is rejected at compile time, and `memcpy` rejects overlapping arguments the same way
- `restrict` promises only that the pointers are non-null and suitably aligned; overlap stays allowed, so `add2r(&v, &w, &v)` is defined, and `memcpy` and `memmove` differ only in speed, not in what overlap they accept
<!-- YW5zOjA= -->
> Condition (C17 §6.7.3.1): during the execution of the block, an object that is accessed through a restrict-qualified pointer and modified is accessed *only* through that pointer. Strict aliasing already says an `int *` and a `float *` do not overlap; for two pointers of the *same* type the compiler's answer is "maybe", and `restrict` is the programmer's promise that fills that gap, so the reload disappears. The compiler does not check the promise: in `add2r(&v, &w, &v)` the store to `*a` changes `*x`, the call is UB, and the result depends on the code generated. `memcpy` declares its parameters `restrict`, which is why overlapping ranges are UB there while `memmove` (no `restrict`) handles them. The tempting distractor imagines a run-time overlap check that would cancel the very saving `restrict` exists to buy.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); Gustedt *Modern C* Ch. 12 *The C memory model*; Aula/class-03 deck, "restrict: a promise about same-type pointers" and "restrict: the contract and its violation"

## assumptions

Q: The Linux kernel builds with `-fno-strict-aliasing`. In terms of what the strict-aliasing assumption buys, what does this flag give up, and what does it gain?
- It gives up nothing measurable, because modern CPUs forward a store to a later load of the same address; it gains defined behaviour for misaligned accesses, which the kernel performs on packed structures
- It gives up bounds checking on pointer arithmetic, which strict aliasing enables at run time; it gains the ability to compare pointers into different objects, which device drivers need for address ranges
- It gives up only the vectorisation of loops over `char` arrays; it gains defined behaviour for every cast between pointer types, which ISO C then guarantees for any program built with that flag
- It gives up the license to assume that lvalues of unrelated types do not overlap, so values must be reloaded after stores through other pointer types; it gains type punning by pointer casts under gcc
<!-- YW5zOjM= -->
> Strict aliasing is an assumption the optimizer draws from the effective-type rule (type-based alias analysis): an `int *` and a `float *` never refer to the same object, so a value can stay in a register across a store through the other type (`alias()` returns 1 without a reload). With `-fno-strict-aliasing`, gcc drops the assumption: it must treat a store through any pointer as possibly changing any object, reloading values and losing some reordering and vectorisation; in return punning through pointer casts behaves as the hardware view predicts (the measured `-O2 -fno-strict-aliasing` run prints the bits of `2.0f` again). The tempting distractor says ISO C then guarantees the casts: the flag is a gcc promise, and the program is still not valid C. Aliasing has nothing to do with bounds checks, misaligned access or pointer comparison, and `char` lvalues may alias anything anyway.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Effective type / strict aliasing); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Why aliasing matters: the compiler's question at every store" and "Worked example 4: answer and interpretation"

Q: gcc compiles `long long sum_le(const int *a, int n) { long long s = 0; for (int i = 0; i <= n; i++) s += a[i]; return s; }` by computing the end pointer `a + n + 1` once and replacing `i` by a pointer that advances 4 bytes per iteration. What does this rely on, and what changes if `i` and `n` are `unsigned`?
- It relies on `a` having at least $n+1$ elements, which the compiler checks at compile time; with `unsigned` operands the same check applies, so the generated loop is identical in both cases
- It relies on signed overflow being UB, so `i++` never wraps and the loop runs $n+1$ times; with `unsigned`, wrap is defined, so at $n = UMax$ the loop never ends, a case the compiler must keep
- It relies on `int` and pointers having the same width, which holds on x86-64; with `unsigned` operands the compiler must use 32-bit addressing instead, which is slower but gives the same trip count
- It relies on $n$ being non-negative, which the compiler infers from `i <= n`; with `unsigned` operands it can skip that inference too, so the loop gets faster because no sign extension is needed
<!-- YW5zOjE= -->
> The assumption "signed `i` never overflows" buys two things: with `n == INT_MAX` the condition `i <= n` could only fail if `i` wrapped, which is UB, so the loop provably runs $n+1$ times and its end pointer can be computed before entry; and `i` can be replaced by a 64-bit pointer increment without sign-extending a 32-bit counter each iteration (Lattner's example of what UB buys). For `unsigned`, wrapping is *defined*: when $n = UMax$ the condition `i <= n` is always true and the loop is infinite, a behaviour the compiler must preserve; the same contrast shows in `x + 100 < x`, folded to 0 for `int` but kept as a compare for `unsigned`. The tempting distractor claims bounds are checked at compile time; C performs no such check. `int` is 4 bytes and pointers 8 on x86-64, which is precisely why widening matters.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families); CS:APP3e §3.8 *Array Allocation and Access*; Aula/class-03 deck, "Catalogue (5): aliasing violations and signed loop counters" and "How an optimizer exploits UB"

## formal-results

Q: Struct members $m_1, \dots, m_n$ have sizes $s_k$ and alignments $a_k$, every $a_k$ a power of two dividing $s_k$, and $A = \max_k a_k$; $\lceil x \rceil_A$ rounds $x$ up to a multiple of $A$. Which statement of the reordering result, with what its hypotheses are for, is correct?
- Ordering by non-increasing alignment gives size exactly $\sum_k s_k$, with neither internal nor tail padding; it needs only that alignments are powers of two, as every partial sum is then aligned
- Ordering by non-increasing size gives size $\lceil \sum_k s_k \rceil_8$ on x86-64; it needs every member to be a scalar, because array members and nested structs break the induction on the offsets
- Ordering by increasing alignment leaves no internal padding and gives size $\lceil \sum_k s_k \rceil_A$, as the small members fill the holes first; it needs only $a_k \mid s_k$, not that alignments are powers of two
- Ordering by non-increasing alignment leaves no internal padding and gives size $\lceil \sum_k s_k \rceil_A$, the minimum over all orders; the hypotheses make each prefix sum a multiple of the next member's alignment
<!-- YW5zOjM= -->
> Theorem 3. Lower bound: every order stores all members, so its size is at least $\sum_k s_k$, and every size is a multiple of $A$ (Theorem 2); hence every order has size $\ge \lceil \sum_k s_k \rceil_A$. Attainment: when sorted, the end of the first $k-1$ members is $\sum_{j<k} s_j$, and since $a_j \ge a_k$ with both powers of two, $a_k \mid a_j \mid s_j$, so each prefix sum is already a multiple of $a_k$ and no gap appears. Drop "powers of two" or $a_k \mid s_k$ and that divisibility chain breaks. The tempting distractor forgets tail padding: sorting removes internal holes only, which is why the CS:APP `rec` example keeps 43 bytes of fields in 48. Increasing order leaves internal holes at once (a `char` at 0 pushes an `int` to offset 4), and sorting by size misplaces arrays such as `char[3]`.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Alignment); CS:APP3e §3.9 *Heterogeneous Data Structures*; Aula/class-03 deck, "Theorem 3: sorting by decreasing alignment minimises the size" and "Worked example 3: answer and interpretation"

Q: The function `int first(int *p) { int v = *p; if (!p) return -1; return v; }` is called with valid pointers on most runs and with `NULL` on one run. Which statement about the scope of its undefined behaviour is correct?
- UB is a property of an execution: runs with a valid `p` are fully defined, while the `NULL` run carries no requirement at all, so the check after `*p` may be deleted
- UB is a property of the program text: because `*p` can be null on some input, the whole program is undefined on every input, including the runs that pass valid pointers to `first`
- UB affects only the statement that performs it: the null run must still return $-1$ through the check, since everything sequenced after the dereference keeps its defined meaning
- UB here yields an unspecified value of type `int`: the null run reads some value into `v`, then the program continues normally and returns $-1$ through the null check
<!-- YW5zOjA= -->
> The quantifier matters: undefined behaviour is a property of a particular execution with particular inputs, not of the source text. Runs with valid pointers must behave exactly as the abstract machine says. On the run that dereferences `NULL` the standard "imposes no requirements" on the whole run, including what came before the faulty statement; and because the compiler may assume no execution dereferences null, it may conclude `p != NULL` after `*p` and delete the check (gcc 15.2 compiles it to a single load, the CVE-2009-1897 pattern). The tempting distractor confines UB to one statement and keeps the check alive; that is the `-O0` behaviour, not a guarantee. UB is not an unspecified value, and code that only *might* be UB on other inputs does not poison the defined runs.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (UB families), Code patterns; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "Definition (8): undefined behaviour and its relatives" and "Motivation (1): a check that disappears"

## empirics

Q: A team must check one C code base for heap overflows, signed overflow, uninitialised reads and data races, and also a vendor binary it cannot recompile. Which plan respects how the tools can be combined?
- One build with `-fsanitize=address,undefined,memory,thread`, since the sanitizers share one shadow memory and each adds only its own checks; Valgrind then runs on that same binary for the vendor code
- One ASan build covers all four bug classes, since its shadow memory also records initialisation and thread ownership; Valgrind is unneeded because ASan can instrument a binary without recompiling it
- An ASan+UBSan build, a separate MSan build with clang and every linked library instrumented, and a separate TSan build; the vendor binary runs under Valgrind memcheck, never combined with ASan
- An ASan build and a separate UBSan build, since those two cannot share a binary; uninitialised reads and races need no tool because `-Wall -Wextra` flag them at compile time, and Valgrind covers the vendor binary
<!-- YW5zOjI= -->
> Each tool targets specific UB families and has combination limits. ASan finds spatial and temporal errors on heap, stack and globals; UBSan checks signed overflow, shifts, alignment and null; ASan and UBSan can share a build. MSan (clang only) tracks uninitialised values and needs every linked library instrumented; TSan finds data races; ASan, MSan and TSan cannot be combined in one build. Valgrind memcheck instruments the binary at run time with no recompilation, and an ASan binary must not be run under it. The tempting distractor puts every sanitizer in one build, which the compilers reject. Warnings cannot find most uninitialised reads or races, which depend on run-time paths.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools), Common pitfalls; CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "A taxonomy of undefined behaviour" and "UBSan, MSan and Valgrind"

Q: ASan maps every 8 bytes of memory to one shadow byte at $(addr \gg 3) + offset$, surrounds allocations with poisoned redzones, and poisons and quarantines freed blocks. Which bug can a clean ASan run still miss, and why?
- A one-byte overflow past a 13-byte `malloc` block, because shadow granularity is 8 bytes, so the partial last group is marked fully addressable with shadow value 0
- A large index that skips the redzone into another live block, whose shadow says addressable; likewise a use after free once the quarantine has recycled the block
- A use after free right after the `free` call, because ASan poisons a freed block only when the allocator hands it out again, so the first access to it still sees shadow value 0
- Any overflow of a stack array, because ASan instruments only heap allocations made by `malloc`, so stack and global buffers get no redzones and their shadow bytes stay at 0
<!-- YW5zOjE= -->
> ASan checks the shadow byte of each address actually accessed, so its guarantee is local: an access is reported only if it lands on poisoned memory. An index large enough to skip the redzone lands in another allocation whose shadow says "addressable", and a freed block, once evicted from the quarantine and reused, is addressable again; both are false negatives of the mechanism. A partial group is not marked 0: a shadow value $k \in 1..7$ records that only the first $k$ bytes are addressable, so the 14th byte of a 13-byte block is caught. `free` poisons immediately. ASan does instrument stack and globals; it is Valgrind that misses stack and global overflows. The tempting distractor misreads the shadow encoding. As the deck's lesson puts it, a sanitizer's silence is evidence about the checks it inserted, not about the program.
> Ref: rules/03_memory-pointers-ub.md, Key concepts (Tools); CS:APP3e §9.11 *Common Memory-Related Bugs in C Programs*; Aula/class-03 deck, "How AddressSanitizer works" and "What each tool catches — and misses"
