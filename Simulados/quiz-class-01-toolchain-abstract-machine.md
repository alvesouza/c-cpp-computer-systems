---
quiz: "Class 01 — The C toolchain and the C abstract machine: concepts"
tags:
  pipeline: "Translation phases and tools"
  abstract-machine: "The abstract machine and kinds of behaviour"
  build: "Build flags and CMake"
---

## pipeline

Q: Which file does `gcc -S hello.c` produce?
- A preprocessed translation unit, `hello.i`, with headers spliced in and macros expanded
- An assembly-language text file, `hello.s`, written by the compiler proper from the C code
- A relocatable object, `hello.o`, holding machine code whose external symbols are unresolved
- A linked executable whose calls into libc have been resolved against the C runtime objects
<!-- YW5zOjE= -->
> `-S` stops after the compiler proper, so the output is assembly text (`hello.s`). The tempting confusion is with `-c`, which goes one step further and runs the assembler to produce the relocatable object `hello.o`; `-E` stops even earlier, at `hello.i`.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "Running each stage by hand"

Q: A build stops with `fatal error: foo.h: No such file or directory`. Which stage of the toolchain reported it?
- The preprocessor, while splicing `#include` files, before any C has been parsed
- The compiler proper, while type-checking the declarations that the header should provide
- The assembler, while turning the generated assembly into a relocatable object file
- The linker, while looking for the object file that defines the symbols the header declares
<!-- YW5zOjA= -->
> `#include` is handled by the preprocessor, which works on text; a missing header stops the build before the compiler proper sees any C. The linker is the tempting wrong answer, but it complains about undefined references to symbols, never about missing headers.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "The preprocessor is textual"

Q: With `#define SQUARE(x) x * x`, the expression `SQUARE(1 + 2)` does not compute the square of `1 + 2`. Why?
- Macro arguments are evaluated lazily, so the compiler reads `x` once and reuses a stale value
- Integer promotion converts the argument before the multiplication and changes its value
- The as-if rule lets the optimiser reorder the additions because no observable output depends on them
- The preprocessor substitutes tokens textually, so precedence applies to `1 + 2 * 1 + 2`
<!-- YW5zOjM= -->
> The preprocessor knows tokens, not values or types: it pastes `1 + 2` in place of each `x`, and `*` binds tighter than `+`. The fix is to parenthesise every parameter and the whole body, or use a `static inline` function. The as-if rule is a distractor: it never changes the value of a well-defined expression.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "The preprocessor is textual"

## abstract-machine

Q: Under the as-if rule, what must an optimising C compiler preserve?
- The order of every statement exactly as written in the source code
- A memory location for every variable, so that a debugger can always read it
- The observable behaviour: volatile accesses, I/O and program termination
- The instruction sequence that the same program produces at `-O0`
<!-- YW5zOjI= -->
> The standard defines behaviour on an abstract machine and requires only that observable behaviour match it. Register allocation, reordering and deleting dead stores are all free. Keeping every variable in memory is what `-O0` happens to do, not something the standard requires.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Abstract machine); CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "The C abstract machine"

Q: How does the C standard classify the order in which the arguments of a function call are evaluated?
- Implementation-defined: each compiler picks an order and must document it
- Unspecified: the order may vary and the implementation need not document it
- Undefined: any program whose result depends on the order has no meaning at all
- Defined: the arguments are evaluated from left to right, like the comma operator
<!-- YW5zOjE= -->
> Argument evaluation order is the class's example of unspecified behaviour: one of several allowed orders happens, with no duty to document which. Implementation-defined is the near miss; it also allows choice, but the choice must be documented, as with `sizeof(int)`.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Kinds of behaviour); CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "Three kinds of the standard does not say exactly"

Q: At `-O2`, gcc often compiles `printf("hello, world\n")` into a call to `puts`. Why is that allowed?
- The header `stdio.h` defines `printf` as a macro that expands to `puts` for constant strings
- At `-O2` gcc enables non-conforming optimisations that the C standard does not permit
- The linker replaces `printf` with `puts` because the smaller function wins symbol resolution
- The output written to stdout is identical, so the as-if rule lets the compiler pick either call
<!-- YW5zOjM= -->
> Both calls produce the same observable output, so the substitution preserves observable behaviour and is permitted by the as-if rule. It is a compiler decision, not a linker one: the linker resolves names, it never chooses a different function for you.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Abstract machine), Code patterns; CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "The as-if rule in action"

Q: A program prints the right answer when built at `-O0` and a wrong one at `-O2`. What is the most likely explanation?
- The program contains undefined behaviour, and the optimiser assumes it never happens
- The `-O2` build lacks `-g`, and debug information is what keeps the values correct
- Optimisation is allowed to change the result of code whose behaviour is fully defined
- The `-O0` build keeps variables in memory, which the standard requires for correctness
<!-- YW5zOjA= -->
> UB removes every requirement, so code with UB can look correct at one optimisation level and break at another; "it printed the right answer" is no proof. The `-g` distractor fails because debug info does not change the generated code, and the optimiser may not change the meaning of defined code.
> Ref: rules/01_toolchain-abstract-machine.md, Common pitfalls; CS:APP3e ch. 1 (§1.1–1.4); Aula/class-01 deck, "Hardware view versus abstract-machine view"

Q: Where is "the stack" in the C abstract machine?
- It is the region that every conforming implementation reserves for local variables
- It is defined by the standard as a last-in, first-out area used by function calls
- It is not there: the abstract machine has objects with automatic storage duration
- It is the part of static storage that the compiler sets aside for recursive calls
<!-- YW5zOjI= -->
> The abstract machine speaks of objects, lifetimes and storage durations (automatic, static, allocated, thread). A stack is how the hardware and ABI implement automatic storage, not a concept of the standard. The LIFO option describes the implementation, not anything the standard defines.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Object, lifetime, storage duration); CS:APP3e ch. 1 (§1.1–1.4)

## build

Q: Why does the class read and measure `-O2` output rather than `-O0` output?
- `-O0` keeps every variable in memory, so it misrepresents what the code really costs
- `-O0` leaves out the debug information that tools need to map instructions to lines
- `-O2` is the only level at which gcc emits assembly in the AT&T syntax that gdb uses
- `-O2` disables the warnings that `-Wall -Wextra` would otherwise print for the code
<!-- YW5zOjA= -->
> At `-O0` every variable lives in memory, which helps a debugger but shows loads and stores that the real program does not do. Debug info is controlled by `-g`, independently of the optimisation level, so the second option confuses two separate flags.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Optimisation levels); CS:APP3e ch. 1 (§1.1–1.4)

Q: In CMake, what is the difference between `target_link_libraries(core PUBLIC dep)` and `target_link_libraries(core PRIVATE dep)`?
- `PUBLIC` links `dep` statically and `PRIVATE` links it as a shared library at run time
- `PUBLIC` exposes `dep` to every target in the project, even those that do not use `core`
- `PRIVATE` hides the symbols of `dep` from `core`, which can then only see its headers
- `PUBLIC` passes `dep` on to the targets that link `core`, while `PRIVATE` keeps it to `core`
<!-- YW5zOjM= -->
> Scope says where a usage requirement flows: `PRIVATE` applies to `core` only, `PUBLIC` applies to `core` and to every target that links `core`, `INTERFACE` only to the consumers. It says nothing about static versus shared linking, which is decided by how `dep` itself was built.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (CMake model); Scott *Professional CMake* ch. 1–4, as cited in the rule file; CS:APP3e ch. 1 (§1.1–1.4)
