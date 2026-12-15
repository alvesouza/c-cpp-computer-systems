---
quiz: "Class 01 — The C toolchain and the C abstract machine: foundations"
tags:
  foundations: "Foundations: abstract machine, defined behaviour, as-if"
  formal-setup: "Formal setup: objects and the compilation system"
  conditions: "Well-definedness conditions"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules and their hypotheses"
  empirics: "Warnings, sanitizers, benchmarks and their threats"
---

## foundations

Q: The C standard defines a program's meaning on an abstract machine, names a set of observable behaviours (accesses to `volatile` objects, data written to files by program end, interactive input and output), and grants the as-if rule. Which statement links these three correctly for a conforming implementation?
- It must reproduce every load and store that the abstract machine performs, in program order, but it may cache values in registers between those accesses and choose the instructions freely
- If the execution has no undefined behaviour, its observable behaviour must match some allowed execution of the abstract machine; registers, store order and loops are free, and UB carries no requirement
- Its observable behaviour must match the abstract machine on every execution, and when an execution reaches undefined behaviour it must at least do what the target instruction does, such as wrap on overflow
- It must match the abstract machine step by step when built at `-O0` and only in observable behaviour when built at `-O2`, because the optimisation level is part of how the standard defines conformance
<!-- YW5zOjE= -->
> Three pieces work together: the *definition* (the abstract machine and its list of observable behaviours), the *condition* (the execution has defined behaviour) and the *result* (the as-if rule: any code whose observable behaviour matches some allowed abstract-machine execution is conforming). Drop the condition and nothing is promised: UB imposes no requirement, which is why `x + 1 > x` may fold to 1. The tempting wrong answer is the "hardware fallback": UB is not "whatever the instruction does", the optimizer reasons as if it never happens. Reproducing every load and store is far too strong (dead stores and whole loops may vanish), and optimisation flags are not part of the standard's notion of conformance.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Abstract machine; Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Proposition: the as-if rule, stated with its hypotheses" and "Definitions (5): observable behaviour"

Q: Two functions differ only in the parameter type: `int gt_s(int x) { return x + 1 > x; }` and `int gt_u(unsigned x) { return x + 1 > x; }`. At `-O2`, gcc compiles `gt_s` to a constant `return 1` but keeps a real test on `x` in `gt_u`. Which reasoning justifies both outputs?
- Signed and unsigned additions compile to the same `addl`, but gcc tracks the C type and knows that the signed overflow flag cannot be set at `-O2`, while the carry flag of the unsigned add can still be set at run time
- Both are undefined when `x` is the largest value of its type, $2^{N-1}-1$ or $2^N-1$, but the standard lets compilers exploit signed UB only, so `gt_u` must be compiled as the hardware would execute it
- Unsigned overflow is implementation-defined and documented by gcc as wrapping modulo $2^N$, while signed overflow is unspecified, so gcc is free to choose the result 1 for every input of `gt_s`
- Unsigned arithmetic wraps modulo $2^N$ by definition, so `x = UINT_MAX` is a defined execution returning 0 that must be kept; for `int` the only failing input overflows, which is UB, so defined runs return 1
<!-- YW5zOjM= -->
> The as-if rule only has to preserve executions with defined behaviour. Unsigned arithmetic is *defined* to wrap modulo $2^N$, so the input `UINT_MAX` is a legitimate execution whose result (0) must survive: the compiler keeps a test. For `int`, the one input where the comparison fails is `INT_MAX`, and `INT_MAX + 1` is undefined; every remaining execution returns 1, so the constant is a correct translation. The tempting distractor says both are UB: unsigned overflow is never UB in C. It is not implementation-defined either, and signed overflow is undefined, not unspecified; flags of the hardware play no role in the argument.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Abstract machine; Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Derivation: why gt may return 1" and "The same argument fails for unsigned"

## formal-setup

Q: On x86-64, memory is a flat array of bytes and a pointer is a 64-bit integer. Which formulation of memory in the C abstract machine is correct?
- Memory is a set of distinct objects, each with a type, a size and a lifetime; a valid pointer refers into one object or one past its end, and stepping into another object is not defined
- Memory is a flat array of bytes like the hardware's, but each byte carries a type tag, so any address may be formed and dereferenced as long as the tag matches the type of the pointer
- Memory is split into a stack region and a heap region; a pointer is valid while it points inside the region where its object was created, and neighbouring objects may be reached from it
- Memory is a set of named variables only; unnamed storage from `malloc` lies outside the abstract machine, so pointers into it are governed by the hardware rules instead of the standard
<!-- YW5zOjA= -->
> The abstract machine's primitive is the *object*: a region of storage with a type, a size and a lifetime (storage duration: automatic, static, allocated, thread). A pointer value is tied to one object; it may point into it or one past its end, and arithmetic that leaves that range is undefined even if the hardware address would be fine. The stack-and-heap formulation is the tempting one, but those are how the hardware implements automatic and allocated storage; the standard never mentions them. Allocated objects from `malloc` are fully inside the model, and there are no per-byte type tags that make arbitrary addresses valid.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Object, lifetime, storage duration); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Hardware view versus abstract-machine view" and "Definitions (3): objects, values, types"

Q: A source file calls `printf("hello, world\n")`, yet `nm hello.o` lists `U puts` and no `printf`, and the call instruction only receives its target when the executable is built. Which account of the compilation system explains both facts?
- The preprocessor expanded `printf` into `puts` through a macro in `stdio.h`; the assembler then resolved the address of `puts` inside the object, and the linker only copied the code of libc into the executable
- The assembler chose `puts` because it is the shorter instruction sequence; the object file already holds final run-time addresses for every call, and the linker only checks that each symbol is defined once
- The compiler proper replaced the call under the as-if rule, since the output is identical; the assembler left `puts` undefined with a relocation entry, and the linker picked its definition and patched the call
- The linker rewrote `printf` into `puts` while merging sections with libc; until then the object kept `printf` as a defined text symbol, and the loader later chose the final target when mapping the file
<!-- YW5zOjI= -->
> The compilation system is a pipeline with a fixed contract per stage: the preprocessor works on text, the compiler proper turns C into assembly (and is where the as-if rule licenses `printf` → `puts`, visible in `hello.s`), the assembler produces a *relocatable* object in which external symbols stay undefined (`U`) with relocation entries, and the linker chooses one definition per symbol, assigns addresses and patches every relocation. The tempting answer blames the preprocessor, but `stdio.h` defines no such macro and the substitution needs knowledge of the constant string that only the compiler has. An object file never holds final run-time addresses.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "What hello.s really looks like" and "Symbols and relocations in hello.o"

## conditions

Q: On Linux x86-64, the statements `size_t n = 3; printf("%d\n", n);` print `3`. Which statement about this call is correct?
- It is well defined, because both arguments travel in registers and `%d` reads the low 32 bits of the 64-bit register, which hold the value exactly whenever it fits in an `int`
- It is undefined, because a conversion specification must match the type of its argument; printing `3` is one possible outcome, `-Wall` flags it via `-Wformat`, and `%zu` is the right specifier
- It is implementation-defined behaviour, because the width of `size_t` is chosen by the implementation, so the result is correct on every platform where `size_t` and `int` share one width
- It is unspecified behaviour, because the standard allows several conversions of a 64-bit value to a 32-bit one, so the output may differ between builds but always shows the low-order digits
<!-- YW5zOjE= -->
> A call to `printf` is well defined only if each conversion specification matches the (promoted) type of its argument; `%d` expects `int`, `n` is `size_t`, so the condition fails and the behaviour is undefined. That the program prints `3` is one permitted outcome of UB, not evidence of correctness. The tempting distractor argues from the register-passing convention: that is the hardware model predicting what *usually* happens, not a guarantee from the abstract machine. The width of `size_t` is implementation-defined, but that does not turn a mismatched format into implementation-defined behaviour. `-Wformat` (in `-Wall`) catches this statically.
> Ref: rules/01_toolchain-abstract-machine.md, Common pitfalls; Key concepts (Warnings as a static check); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Warnings in practice: what -Wall -Wextra finds" and "Pitfalls (3): portability and formats"

Q: A header `count.h` contains `int count = 0;` and is included by `main.c` and `queue.c`; each file compiles on its own, but the link fails with `multiple definition of 'count'`. Which fix restores the one-definition condition while keeping a single shared counter?
- Mark the header line `static int count = 0;`, which gives the variable internal linkage, so the linker sees one symbol called `count` that both translation units then share
- Wrap the header in an include guard, which makes the preprocessor paste the definition only once into the whole program, so the two object files no longer both define `count`
- Drop the initializer and keep `int count;` in the header, because a declaration without an initializer is never a definition and the linker then has nothing duplicated to reject
- Put `extern int count;` in the header and `int count = 0;` in exactly one `.c` file; the `static` alternative would link but give each translation unit its own silent copy
<!-- YW5zOjM= -->
> The condition is one external definition per program, with declarations elsewhere: a header carries `extern int count;` and exactly one `.c` file defines it. `static` is the tempting fix because the link error disappears, but internal linkage creates one *separate* `count` per translation unit, so increments in `queue.c` are invisible in `main.c`. An include guard only prevents double inclusion within one translation unit; each `.c` is preprocessed separately and still gets its own copy. `int count;` at file scope is a tentative definition, which still becomes a definition, and gcc 10+ (`-fno-common` by default) rejects it as well.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Header vs. source); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Linker errors: every file compiled fine" and "Exercise 1: which stage failed?"

## assumptions

Q: A program stores a file offset that can exceed $2^{31}-1$ in a `long`, and it is tested only on Linux x86-64. Which assumption does it rest on, and what breaks if that assumption is dropped?
- It assumes a two's complement layout for `long` (C17 leaves the layout open); on a platform with another signed layout the offset is still stored, but negative offsets compare in the wrong order
- It assumes `long` is at least 64 bits (a guarantee C17 makes for hosted implementations), so nothing breaks; the only risk is a slower program on machines whose registers are 32 bits wide
- It assumes `long` is 8 bytes, an implementation-defined width (LP64 on Linux); on 64-bit Windows (LLP64) `long` has 4 bytes and large offsets do not fit, while `int64_t` states the real need
- It assumes `long` and pointers have equal width (a rule for 64-bit targets); on Windows the compiler then widens `long` to match the pointer size, so the offset still fits and nothing breaks
<!-- YW5zOjI= -->
> `sizeof(long)` is implementation-defined. Linux x86-64 uses the LP64 data model (`long` and pointers are 8 bytes), so the code works there; the assumption buys a simple type choice. 64-bit Windows uses LLP64, where `long` stays 4 bytes, so offsets above $2^{31}-1$ overflow. Width requirements belong in `<stdint.h>` types such as `int64_t`. The tempting distractor claims a 64-bit minimum: C17 only guarantees `long` at least 32 bits (`LONG_MAX` at least $2^{31}-1$), and no rule ties `long` to pointer width. Signed layout is a separate question and is not what this code relies on.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Compile-time checks of implementation-defined assumptions" and "Pitfalls (3): portability and formats"

Q: At `-O2`, gcc compiles `int gt2(int x) { int y = x + 1; return y > x; }` to a constant `return 1`, yet the build with `-O2 -fwrapv` makes `gt2(INT_MAX)` return 0. Which assumption does the constant translation rest on, and what does `-fwrapv` change?
- It assumes signed overflow is undefined, so the input `INT_MAX` carries no requirement; `-fwrapv` defines `int` addition to wrap around, which makes that input a defined execution whose result 0 must be kept
- It assumes the hardware `addl` never sets its overflow flag in optimised code; `-fwrapv` turns that flag back on in the emitted instructions, so the processor notices the wrap and the comparison then yields 0
- It assumes that callers never pass `INT_MAX`, a precondition gcc reads from the declaration of `gt2`; `-fwrapv` withdraws that precondition from every function, so the argument is tested again at run time
- It assumes `-O2` may change the result of defined code whenever that makes it faster; `-fwrapv` withdraws that licence for additions, so the optimiser falls back to the `-O0` instruction sequence for `gt2`
<!-- YW5zOjA= -->
> The derivation behind `return 1` splits the inputs: for $x < $ `INT_MAX` the abstract machine computes the true $x+1$ and the result must be 1; for $x =$ `INT_MAX` the addition is signed overflow, which is undefined, so that execution carries no requirement and the constant 1 satisfies every requirement left. The assumption doing the work is "signed overflow is UB". `-fwrapv` drops it: gcc then defines `int` arithmetic to wrap, `INT_MAX + 1` becomes `INT_MIN`, the comparison is false, and that input now requires 0, exactly the situation of `unsigned`, so the constant is no longer a correct translation. The tempting distractor talks about hardware flags: the compiler reasons about the abstract machine, not about `addl`. Optimisation never licenses a different result for defined code, and a declaration carries no value preconditions.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Abstract machine; Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Motivation: one source file, two answers" and "Derivation: why gt may return 1"

## formal-results

Q: The C standard distinguishes implementation-defined, unspecified and undefined behaviour. Which set of statements is correct and complete?
- Implementation-defined: the implementation may pick any behaviour without documenting it; unspecified: the implementation picks one behaviour and must keep it on every run; undefined: the program is rejected at compile time
- Implementation-defined: the standard lists the behaviour but the hardware may override it; unspecified: the standard is silent on the construct; undefined: the hardware's own behaviour applies, such as a trap or a wrap
- Implementation-defined: chosen and documented by the implementation; unspecified: two or more allowed behaviours, chosen consistently within a build; undefined: no requirement on the faulty operation, while the rest of the execution keeps its meaning
- Implementation-defined: a choice among allowed behaviours that each implementation documents; unspecified: allowed behaviours with no duty to document or to choose consistently; undefined: no requirement at all on the execution
<!-- YW5zOjM= -->
> The three definitions differ in two quantifiers: whether the choice must be *documented* and whether it is constrained at all. Implementation-defined behaviour is unspecified behaviour whose choice each implementation documents (`sizeof(int)`, right shift of a negative `int`). Unspecified behaviour offers two or more possibilities with no further requirement "in any instance", so the choice need not be documented or consistent (order of evaluation of `f(g(), h())`). Undefined behaviour imposes no requirements, and that covers the whole execution, not just the faulty line: the optimizer's assumption that UB never happens can move its effects far away. The tempting distractor adds "consistently within a build" and confines UB locally; both quantifiers are wrong.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Definitions (6): the kinds of behaviour" and "Three kinds of ``the standard does not say exactly''"

Q: Two functions reach their closing brace without a `return` statement: `int main(void)` and `int f(void)`, whose caller uses the returned value. Which statement about the two cases is correct and complete?
- Reaching the brace of `main` returns 0, a rule special to `main`; reaching the brace of `f` is undefined because the caller uses the value, and would be fine if the value were ignored
- Every function with return type `int` returns 0 when it reaches its closing brace, so `main` and `f` both behave as if they ended with `return 0;` in every conforming implementation of the language
- Both return an indeterminate value, because only an explicit `return` sets the result register; `main` happens to give 0 on Linux only because the startup code clears `%eax` before it calls `main`
- Reaching the brace is undefined in both functions as soon as the caller reads the value, and for `main` the caller is the startup code, which always reads that value to compute the exit status
<!-- YW5zOjA= -->
> The rule has two parts with different hypotheses. For `main` (return type compatible with `int`), reaching the closing `}` is defined to return 0. For any other function, falling off the end is not by itself an error; the behaviour is undefined only *if the caller uses the value*. The tempting distractor treats `main` like any other function and calls it UB; the special rule for `main` exists exactly so the startup code reads a defined status. Generalising "returns 0" to every `int` function is wrong, and the register story is the hardware model, not what the standard guarantees.
> Ref: rules/01_toolchain-abstract-machine.md, Common pitfalls; CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Pitfalls (3): portability and formats"

## empirics

Q: A project's CI compiles only at `-O0 -Wall -Wextra` and runs the test suite on that build. Which statement about what this setup can miss is correct?
- It misses nothing that matters, since `-Wall -Wextra` analyse every execution path at any level, and UB that stays silent at `-O0` is by definition silent at `-O2` as well
- It misses only performance problems, since the `-O0` and `-O2` builds of a program with defined behaviour can differ in speed but never in the warnings the compiler emits
- Warnings that need data-flow analysis, such as `-Wmaybe-uninitialized`, may not fire, and UB can pass tests at `-O0` yet break at `-O2`; build at both levels and add sanitizers
- It misses link errors only, since `-O0` keeps every symbol, so `undefined reference` errors stay hidden until the release build at `-O2` strips the functions nobody calls
<!-- YW5zOjI= -->
> Two threats to this test design. First, some warnings depend on the optimizer's data-flow analysis and only appear with optimisation on, so the deck recommends compiling at `-O0` *and* `-O2`. Second, a passing test is an observation of one build, not a proof: UB may happen to give the expected output at `-O0` and break at `-O2`, because the optimizer assumes it never occurs. ASan and UBSan (`-fsanitize=address,undefined`) check at run time for the UB the tests exercise. The tempting answer, "only speed differs", is true only for programs with defined behaviour, which is exactly what the CI cannot assume; link errors do not depend on the optimisation level.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Optimisation levels; Warnings as a static check); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Some warnings need the optimiser" and "Pitfalls (4): tools"

Q: A benchmark times a call to `static int spin(int n)`, which loops `n` times adding `i` into a local `acc` and then returns 0 without using `acc`. At `-O2` the measured time is near zero for every `n`. Which reading is correct, and how is it checked?
- The loop really is that fast at `-O2`, because the core retires several additions per cycle; the near-zero time is genuine, and `-O0` timings are higher only because `-g` adds debugger overhead
- No observable behaviour depends on the loop, so under the as-if rule the compiler deleted it; `objdump -d` shows no loop, and the benchmark must make the result observable to measure anything
- The timer resolution is too coarse for one call; repeating the call a million times in an outer loop at `-O2` will reveal the true cost of the loop without any change to `spin` itself
- The compiler moved the loop to a background thread, as the as-if rule allows for code without side effects; `gdb` shows a second thread, and joining it before stopping the timer fixes the timing
<!-- YW5zOjE= -->
> The as-if rule preserves only observable behaviour; `acc` never reaches output, a `volatile` object or the return value, so the loop is dead code and the compiler removes it. The benchmark then measures an empty call. The check is to read the generated code (`objdump -d` or `-S`), and the fix is to make the result observable (return or print `acc`, or store it to a `volatile` sink). The tempting distractor repeats the call more times: a million calls to an empty function still measure nothing. `-g` adds debug info and does not change the code, and compilers do not invent threads.
> Ref: rules/01_toolchain-abstract-machine.md, Code patterns; Key concepts (Optimisation levels); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Exercise 4: what does -O2 make of spin?" and "Proposition: the as-if rule, stated with its hypotheses"
