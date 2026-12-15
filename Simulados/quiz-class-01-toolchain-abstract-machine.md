---
quiz: "Class 01 — The C toolchain and the C abstract machine: concepts"
tags:
  foundations: "Foundations: sequencing, storage duration and linkage"
  pipeline: "Translation phases and tools"
  hardware: "The machine under the program"
  abstract-machine: "The abstract machine and kinds of behaviour"
  build: "Build flags, CMake and testing the compiler"
---

## foundations

Q: In C17, `g()` and `h()` each print a line, `f(a, b)` returns `a - b`, and `i` is an `int`. How do the statements `i = i++ + 1;` and `printf("%d\n", f(g(), h()));` differ under the sequencing rules of the abstract machine?
- Both are undefined, because the operands of `=` and the arguments of a call are unsequenced, so any two side effects inside one full expression leave the whole execution without meaning
- The first is unspecified, since `i` ends as the old value plus one or plus two depending on which store runs last; the second is undefined, since both calls write one stream with no sequence point between them
- The first is undefined, since the store of `i++` and the assignment are unsequenced side effects on one object; the second is only unspecified, since the calls run in some order and the printed value is defined
- Both are defined, because the assignment operator and the function-call operator each act as a sequence point between their operands, so the abstract machine fixes the order of every side effect in both lines
<!-- YW5zOjI= -->
> The condition at work is the sequencing rule: two side effects on the same object that are *unsequenced* relative to each other make the behaviour undefined. In `i = i++ + 1`, the increment's store and the assignment's store to `i` are unsequenced (gcc's `-Wsequence-point` flags it). The calls `g()` and `h()` are different: a call does not sequence its argument expressions, but each call runs as a whole, one before the other, so only the order of the two printed lines is unspecified, while the value $1 - 2 = -1$ is defined (gcc happened to call `h` first). The tempting distractor calls both undefined: unspecified order is not UB, and it only becomes UB when unsequenced side effects hit the same object. Neither `=` nor a call is a sequence point between its operands.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Sequencing: the order the abstract machine guarantees" and "What this implementation chose"

Q: In C17, a function `increment` declares `static unsigned int counter = 0;` inside its body, and a new function `retrieve` must return the counter's current value. Which description of `counter` and of the fix is correct?
- Its storage duration is automatic but its value is kept between calls; moving the declaration to file scope extends its lifetime to the whole run, and `static` there gives the variable external linkage
- Its storage duration is static and its linkage is internal; `retrieve` can already name it from any other function of the file, because internal linkage makes it visible to the whole translation unit
- Its storage duration is static and its scope is the body of `increment`; moving `static unsigned int counter = 0;` to file scope widens the scope, keeps the lifetime and gives it internal linkage
- Its scope is the whole program because it is declared `static`, but its lifetime ends when `increment` returns; moving it to file scope fixes the lifetime, and `static` there then has no effect at all
<!-- YW5zOjI= -->
> Scope, storage duration and linkage are three separate properties: scope belongs to the identifier (where the name can be used), storage duration to the object (how long it lives), linkage to the name across translation units. Block-scope `static` gives static storage duration with block scope and no linkage, so the object lives for the whole run but only `increment` can name it; `retrieve` needs a wider scope, not a longer life. At file scope `static` gives static storage duration *and* internal linkage, so no other file can reach it (`nm` shows `b counter`). The tempting distractor says the block-scope variable already has internal linkage: block-scope names have no linkage and cannot be named outside their block.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Object, lifetime, storage duration; Header vs. source); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Worked example 4: solution and check" and "Definitions (4): storage duration, lifetime, scope"

## pipeline

Q: Which file does `gcc -S hello.c` produce?
- A preprocessed translation unit, `hello.i`, with headers spliced in and macros expanded
- An assembly-language text file, `hello.s`, written by the compiler proper from the C code
- A relocatable object, `hello.o`, holding machine code whose external symbols are unresolved
- A linked executable whose calls into libc have been resolved against the C runtime objects
<!-- YW5zOjE= -->
> `-S` stops after the compiler proper, so the output is assembly text (`hello.s`). The tempting confusion is with `-c`, which goes one step further and runs the assembler to produce the relocatable object `hello.o`; `-E` stops even earlier, at `hello.i`.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Running each stage by hand"

Q: A build stops with `fatal error: foo.h: No such file or directory`. Which stage of the toolchain reported it?
- The preprocessor, while splicing `#include` files, before any C has been parsed
- The compiler proper, while type-checking the declarations that the header should provide
- The assembler, while turning the generated assembly into a relocatable object file
- The linker, while looking for the object file that defines the symbols the header declares
<!-- YW5zOjA= -->
> `#include` is handled by the preprocessor, which works on text; a missing header stops the build before the compiler proper sees any C. The linker is the tempting wrong answer, but it complains about undefined references to symbols, never about missing headers.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Worked example 1: the diagnostics, stage by stage" and "Exercise 1: which stage failed?"

Q: With `#define SQUARE(x) x * x`, the expression `SQUARE(1 + 2)` does not compute the square of `1 + 2`. Why?
- Macro arguments are evaluated lazily, so the compiler reads `x` once and reuses a stale value
- Integer promotion converts the argument before the multiplication and changes its value
- The as-if rule lets the optimiser reorder the additions because no observable output depends on them
- The preprocessor substitutes tokens textually, so precedence applies to `1 + 2 * 1 + 2`
<!-- YW5zOjM= -->
> The preprocessor knows tokens, not values or types: it pastes `1 + 2` in place of each `x`, and `*` binds tighter than `+`, giving 5. The fix is to parenthesise every parameter and the whole body, or use a `static inline` function. The as-if rule is a distractor: it never changes the value of a well-defined expression.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Translation phases); K&R 2e Ch. 1–4; Aula/class-01 deck, "Macros are textual"

## hardware

Q: CS:APP draws the memory hierarchy from registers through L1–L3 caches and main memory down to local disks and remote storage. What is its main idea?
- Each lower level is faster than the level above it, so programs gain speed by moving their data downward
- Every level keeps a full copy of the program, so a fault at one level is repaired from the level below it
- Storage at each level serves as a cache for the next lower level, which is larger, slower and cheaper
- Each level is chosen by the compiler, which places every variable on a level by its storage duration
<!-- YW5zOjI= -->
> In CS:APP's words, "storage at one level serves as a cache for storage at the next lower level": small, fast, costly SRAM caches hold copies of the data in larger, slower, cheaper DRAM, which in turn caches the disk. It works because of locality. The first option inverts the order: the levels get *slower* going down. The compiler does not map storage durations to cache levels; caching is done by the hardware.
> Ref: rules/01_toolchain-abstract-machine.md, header (Main book); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "The memory hierarchy" and "Caches matter: the processor–memory gap"

## abstract-machine

Q: How does the C standard classify the order in which the arguments of a function call are evaluated?
- Implementation-defined: each compiler picks an order and must document it
- Unspecified: the order may vary and the implementation need not document it
- Undefined: any program whose result depends on the order has no meaning at all
- Defined: the arguments are evaluated from left to right, like the comma operator
<!-- YW5zOjE= -->
> Argument evaluation order is the class's example of unspecified behaviour: one of several allowed orders happens, with no duty to document which or to stay consistent. Implementation-defined is the near miss; it also allows choice, but the choice must be documented, as with `sizeof(int)`.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Kinds of behaviour); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Three kinds of ``the standard does not say exactly''" and "What this implementation chose"

## build

Q: Why does the class read and measure `-O2` output rather than `-O0` output?
- `-O0` keeps every variable in memory, so it misrepresents what the code really costs
- `-O0` leaves out the debug information that tools need to map instructions to lines
- `-O2` is the only level at which gcc emits assembly in the AT&T syntax that gdb uses
- `-O2` disables the warnings that `-Wall -Wextra` would otherwise print for the code
<!-- YW5zOjA= -->
> At `-O0` every variable is spilled to the stack, which helps a debugger but shows loads and stores that the real program does not do. Debug info is controlled by `-g`, independently of the optimisation level, so the second option confuses two separate flags.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (Optimisation levels); CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Pitfalls (1): reasoning" and "-O0 versus -O2, and turning the builtin off"

Q: `int gt(int x) { return x + 1 > x; }` is built with `-O2 -fsanitize=undefined -fsanitize-trap=undefined`, and the call `gt(INT_MAX)` returns 1 without a trap. What does this run show?
- The sanitizer checks only the code it instruments; gcc folded `x + 1 > x` to 1 first, so no addition was left to check, and a clean run does not prove the absence of UB
- The overflow is not undefined after all, because trap mode fires on every undefined operation and gcc evidently treats this addition as a wrapping one on the input `INT_MAX`
- Trap mode checks overflow only in unoptimised code, so the same flags at `-O0` would trap on the input `INT_MAX` and would expose the undefined addition in `gt` at run time
- The input `INT_MAX` lies outside the values the sanitizer tests, since UBSan samples random inputs and only reports an overflow when a sampled value happens to reach the edge
<!-- YW5zOjA= -->
> A sanitizer instruments the operations that survive to the code it emits, and only on the inputs actually run. gcc simplifies `x + 1 > x` to 1 while building the expression, even at `-O0`, so there is no addition left to check; written as `int y = x + 1; return y > x;` the addition survives and the trap fires. Sanitizers therefore have false negatives, and no single build is the oracle. The tempting distractor blames `-O2`: the folding happens before any optimisation level matters. A missing report never shows that the operation is defined, and UBSan checks the inputs you run, it does not sample.
> Ref: rules/01_toolchain-abstract-machine.md, Common pitfalls; CS:APP3e Ch. 1 (§1.1–1.4); Aula/class-01 deck, "Threat: the check can be folded away before it runs" and "Sanitizers on this toolchain: trap mode and -ftrapv"

Q: In CMake, what is the difference between `target_link_libraries(core PUBLIC dep)` and `target_link_libraries(core PRIVATE dep)`?
- `PUBLIC` links `dep` statically and `PRIVATE` links it as a shared library at run time
- `PUBLIC` exposes `dep` to every target in the project, even those that do not use `core`
- `PRIVATE` hides the symbols of `dep` from `core`, which can then only see its headers
- `PUBLIC` passes `dep` on to the targets that link `core`, while `PRIVATE` keeps it to `core`
<!-- YW5zOjM= -->
> Scope says where a usage requirement flows: `PRIVATE` applies to `core` only, `PUBLIC` applies to `core` and to every target that links `core`, `INTERFACE` only to the consumers. It says nothing about static versus shared linking, which is decided by how `dep` itself was built.
> Ref: rules/01_toolchain-abstract-machine.md, Key concepts (CMake model); Scott *Professional CMake* Ch. 1–4; Aula/class-01 deck, "CMake: PRIVATE, PUBLIC, INTERFACE"
