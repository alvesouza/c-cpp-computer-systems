---
quiz: "Class 05 — Machine-level programming I: x86-64 basics: foundations"
tags:
  foundations: "Foundations: machine state, operands, conditions"
  formal-setup: "Formal setup: machine state and operand forms"
  conditions: "Conditions: flags and conditional moves"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: lea arithmetic and loop shapes"
  empirics: "Reading and testing machine code"
---

## foundations

Q: At the instruction-set level, a compiled C program runs on 16 general-purpose 64-bit registers, `%rip`, the condition codes, the `%xmm` registers and a byte-addressed memory. Which statement correctly connects this state with the C source it came from?
- Each memory word carries a hidden type tag written by the compiler, so the processor knows whether a value is signed; that is why one `cmp` instruction can serve both signed and unsigned comparisons
- The condition codes record the C type of the operands of the last comparison, so one conditional jump such as `jl` acts as a signed or an unsigned test depending on how the values were declared
- Memory holds only bytes at addresses, so C types, arrays and structs survive only as sizes and offsets; whether a comparison was signed is read from the instruction chosen, such as `jl` versus `jb`
- The visible state also includes the caches and the pipeline, so a reader must track out-of-order execution to know which statement an instruction belongs to; C types survive as register widths
<!-- YW5zOjI= -->
> Definition: the programmer-visible state is registers, `%rip`, flags, `%xmm` and a flat byte array; the ISA hides caches, pipelines and out-of-order execution behind a sequential machine. Consequence: types do not exist at this level, only sizes (the `b w l q` suffixes) and addresses. Condition: signedness lives in the instruction the compiler picked, `jl`/`setl` reading SF and OF versus `jb`/`setb` reading CF, or `sar` versus `shr`; the flags themselves are set the same way whatever the C type. Without this, a reverse-engineer has no way to recover `long` versus `unsigned long`. The tempting distractor puts the type in the flags; the flags hold four bits describing the last result, and the jump decides how to read them. Memory has no type tags.
> Ref: rules/05_x86-64-basics.md, Key concepts (Registers, Condition codes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "The ISA: the programmer-visible state" and "Motivation (2): the type lives in the instruction"

Q: `%rdi` holds `int *a` (4-byte `int`) and `%rsi` holds a `long` index `i`. A memory operand `D(Rb,Ri,S)` denotes the address $D + R[R_b] + S\cdot R[R_i]$. Which statement about expressing `a[i]` and `&a[i+2]` is correct?
- `movl (%rdi,%rsi,4), %eax` loads `a[i]` and `leaq 8(%rdi,%rsi,4), %rax` yields `&a[i+2]`: the displacement is in bytes, and `lea` forms the address without reading memory or changing the flags
- `movl (%rdi,%rsi,4), %eax` loads `a[i]` and `leaq 2(%rdi,%rsi,4), %rax` yields `&a[i+2]`: as in C pointer arithmetic, the displacement counts elements of the size named by the scale factor
- `leaq (%rdi,%rsi,4), %rax` loads `a[i]` into `%rax`, since `lea` reads its memory operand like `mov` does; `&a[i+2]` then needs a separate `addq` of 8, which also sets the flags
- `movl (%rdi,%rsi,4), %eax` loads `a[i]`, and the same form serves any element size, for instance a scale of 12 for 12-byte structs, since the scale may be any constant the compiler picks
<!-- YW5zOjA= -->
> Definition: the operand form computes $D + R[R_b] + S\cdot R[R_i]$ in bytes; with $S = 4$ for `int`, `(%rdi,%rsi,4)` is the address of `a[i]` and `movl` reads it. Condition: $S \in \{1, 2, 4, 8\}$, exactly the sizes of C scalars, which is what lets `a[i]` be a single operand; a 12-byte element needs an extra multiply (often an `lea` by 3 and a scale of 4). Result: `lea` evaluates the same expression without accessing memory and without touching the flags, so `&a[i+2]` is `leaq 8(%rdi,%rsi,4)`. The tempting distractor imports C's element-scaled pointer arithmetic into the displacement; at the machine level `D` is a raw byte count, so 2 would point into the middle of `a[i]`.
> Ref: rules/05_x86-64-basics.md, Key concepts (Operands, lea); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Address arithmetic: the general form D(r_b, r_i, s)" and "Load effective address: leaq (CS:APP 3.5.1)"

## formal-setup

Q: With `i64` a 64-bit `long long`, gcc `-O2` compiles `i64 absdiff(i64 x, i64 y) { return x < y ? y - x : x - y; }` as two `movq`/`subq` pairs computing `y - x` and `x - y`, then `cmpq %rsi, %rdi` and `cmovl`. Why must the `cmpq` come after both subtractions?
- `cmpq` stores `x - y` into `%rdi`, destroying `x`; the subtractions need the original operands, so they run first and only then may the comparison overwrite its destination register
- The order is arbitrary: `cmovl` recomputes the condition codes from its own two operands, so any instruction order gives the same result as long as both subtractions finish first
- `cmovl` reads the flags of the most recent `cmp` or `test` only and ignores those set by arithmetic, so the order is chosen for pipeline scheduling, not for the correctness of the result
- `subq` rewrites CF, ZF, SF and OF, so `cmpq` must be the last flag-setting instruction before `cmovl`; `movq` and `lea` leave the flags alone and could sit between the two safely
<!-- YW5zOjM= -->
> Definition: the condition codes are one shared piece of machine state, overwritten by every arithmetic or logic instruction (`add`, `sub`, `and`, `cmp`, `test`) and left untouched by `mov` and `lea`. Condition: a `set`, `j` or `cmov` reads whatever the most recent flag-setting instruction left, so the compare that decides `x < y` must be the last such instruction before `cmovl`. Had `subq` followed `cmpq`, `cmovl` would test the sign and overflow of a subtraction instead of the comparison. The tempting distractor says `cmp` writes its destination; `cmp` and `test` compute $a-b$ and $a \,\&\, b$ only to set flags and store nothing. `cmovl` never recomputes flags.
> Ref: rules/05_x86-64-basics.md, Key concepts (Condition codes, Control); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Conditional moves: compute both, then select (CS:APP 3.6.6)" and "Condition codes: definitions (CS:APP 3.6.1)"

Q: Write R[r] for the contents of register r and M[x] for the memory at address x. Which description of AT&T operand forms is correct?
- A bare number such as `0x601040` is the constant itself, `(%rdi)` reads M[R[%rdi]], `8(%rsp)` reads M[8 + R[%rsp]], and `g(%rip)` reads M at g's offset from the start of the current instruction
- A bare number such as `0x601040` reads M[0x601040], `(%rdi)` reads M[R[%rdi]], `8(%rsp)` reads M[8 + R[%rsp]], and `g(%rip)` reads M at a displacement plus the address of the next instruction
- A bare number such as `0x601040` reads M[0x601040], `(%rdi)` is the register value R[%rdi] itself, `8(%rsp)` reads M[8 + R[%rsp]], and `g(%rip)` reads M at a displacement plus the next instruction's address
- A bare number such as `0x601040` reads M[0x601040], `(%rdi)` reads M[R[%rdi]], `8(%rsp)` reads M[R[%rsp] + 8·8] as the displacement is scaled, and `g(%rip)` reads M at an absolute address stored in g
<!-- YW5zOjE= -->
> Definition: in AT&T syntax an immediate needs the dollar prefix, so a bare number is an absolute memory address; parentheses always mean a memory read at the computed address; a displacement is added unscaled; and RIP-relative operands add the displacement to the address of the *next* instruction, which is how position-independent code reaches globals. Each distractor breaks one primitive: reading a bare number as a constant confuses absolute with immediate addressing, treating `(%rdi)` as the register value confuses `mov (%rax), %rbx` with `mov %rax, %rbx`, and scaling the displacement confuses `D` with the index. The "current instruction" variant is off by the instruction's length.
> Ref: rules/05_x86-64-basics.md, Key concepts (Operands, Size suffixes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Operand forms (CS:APP 3.4.1, Figure 3.3)" and "Worked exercise: evaluate operands"

## conditions

Q: gcc compiles `absdiff`, which returns `x < y ? y - x : x - y`, to a `cmovl`, but compiles a variant that also increments a global counter `lt_cnt` or `ge_cnt` in each arm to a branch. Which conditions must both arms meet for a conditional move to be a valid translation?
- Since `cmov` evaluates both arms before selecting one, each arm must be free of side effects and unable to fault; cost decides only whether it pays, and the counter updates are side effects
- The condition must test equality or sign only, since `cmov` reads ZF and SF but never OF; a `<` on `long` needs OF, so gcc falls back to a branch in general, as the counter variant shows
- Both arms must be cheap, since `cmov` is slower than any branch once an arm takes more than one instruction; the counter updates add a memory access, so the cost rule alone forces the branch
- The arms must not read memory, since `cmov` accepts only register sources; the counter updates load `lt_cnt` and `ge_cnt` first, and that load is what rules out the conditional move
<!-- YW5zOjA= -->
> Condition: a conditional move is a data-flow translation of `?:` that computes both values and then selects one, so it is correct only if computing the unselected arm changes nothing observable (no stores, no calls with effects) and cannot fault (hence `p ? *p : 0` must branch). Cheapness is a profitability test on top of that: `cmov` avoids a misprediction but pays for both arms. The counter increments are stores that would happen on the wrong path, so only a branch is correct. The OF distractor is contradicted by `absdiff` itself, which uses `cmovl` (SF XOR OF); and `cmov` does accept a memory source operand, so loading is not the obstacle.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "cmov question 1 — legality: may both sides be evaluated?" and "Conditional branches: the goto form (CS:APP 3.6.5)"

Q: `cmpq %rsi, %rdi` sets the flags from the subtraction `%rdi - %rsi` without storing it. Which flag condition makes `jl` taken exactly when `%rdi < %rsi` as signed `long` values, and why?
- SF alone, since the difference is negative exactly when the first value is smaller; OF matters only for the stored arithmetic result, which `cmp` discards anyway
- CF, since the borrow out of the top bit records the smaller value for any reading of the bits; `jl` and `jb` read the same flag and differ only in their names
- SF XOR OF, since the sign of the computed difference is the true sign only when no signed overflow occurred; when OF is set the sign is inverted, and XOR undoes it
- SF XOR CF, since the borrow corrects the sign bit when the subtraction wraps past zero, which is the unsigned overflow that turns a negative difference positive
<!-- YW5zOjI= -->
> Condition: the 64-bit result of $a - b$ wraps modulo $2^{64}$. For signed operands the computed sign bit equals the sign of the true difference only when the subtraction does not overflow; when OF is set the true difference lies outside the signed range and the sign bit is flipped. So $a < b$ (signed) iff SF $\oplus$ OF, which is what `l` means in `setl`, `jl` and `cmovl`. For unsigned operands the test is CF alone (`jb`), the borrow out of the top bit. "SF alone" is right only when overflow cannot happen, which fails for values near $TMin$ and $TMax$ (e.g. a large positive minus a large negative). Mixing SF with CF combines a signed and an unsigned reading of the same bits.
> Ref: rules/05_x86-64-basics.md, Key concepts (Condition codes), Common pitfalls; CS:APP3e §3.1–3.6; Aula/class-05 deck, "cmp and test: flags without a result" and "Reading the condition codes: set, j, cmov suffixes"

## assumptions

Q: A student reads the `-O0` output of `long scale(long x, long y) { return x + 4 * y; }`, in which `x` and `y` are stored to and reloaded from slots below `%rbp`, and concludes how the shipped `-O2` program treats its locals. Which assumption about `-O0` versus `-O2` code is correct?
- `-O0` code is the `-O2` code with debugging stores inserted; deleting the loads and stores of the stack slots yields the shipped code, so the statement-to-instruction mapping still carries over
- `-O0` translates each statement alone and gives every variable a stack slot for the debugger, while `-O2` keeps values in registers and merges statements, so `scale` becomes a single `leaq`
- The only difference is instruction choice, `lea` at `-O2` where `-O0` uses `add`; the variables stay in the same stack slots at both levels, since the ABI fixes where locals must go
- `-O0` code follows the C abstract machine more faithfully, so it shows what `-O2` must keep; any merging or reordering seen at `-O2` is a compiler bug unless the variables are `volatile`
<!-- YW5zOjE= -->
> Assumption: reading assembly to learn what a program costs presumes you read the code that ships, which is `-O2`. At `-O0` gcc maps each statement to its own block and spills every variable for the debugger; that buys debuggability, not a model of the real program. At `-O2` the optimizer may keep everything in registers, merge statements and reorder independent instructions, all allowed by the as-if rule since only observable behaviour must match. Drop the assumption and you overestimate memory traffic and misattribute cost. The tempting distractor treats `-O2` as `-O0` minus spills; the optimizer changes the algorithm's shape (one `leaq (%rdi,%rsi,4)` here), and the ABI fixes argument and saved registers, not where locals live.
> Ref: rules/05_x86-64-basics.md, Common pitfalls; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Motivation (1): one C function, two programs" and "-O0 versus -O2: what you are actually reading"

Q: When reading x86-64 assembly one assumes the model the ISA presents: a machine that executes one instruction at a time, in program order. Which statement about what this assumption buys, and where it stops, is correct?
- It buys a cost model as well: each instruction takes one cycle in the sequential machine, so fewer instructions always mean a faster function, whatever data the instructions touch
- It holds only for `-O0` code: at `-O2` gcc emits instructions that the processor reorders with visible effects, so single-threaded code needs fences to see its own earlier stores
- It fails even for correctness: since the core executes out of order, a single-threaded program may observe a load completing before an earlier store to the same address in program order
- It buys correctness reasoning, since the hardware preserves the results of sequential execution; it says nothing about speed, where latency, dependences and cache misses dominate
<!-- YW5zOjM= -->
> Assumption: the ISA hides caches, pipelines, register renaming and out-of-order execution, and guarantees that a single thread sees the results of in-order, one-at-a-time execution. What it buys: you can trace an instruction sequence step by step and know what it computes, which is all reverse-engineering needs. Where it stops: it is not a performance model; instruction count does not predict speed because latency, dependence chains and cache misses dominate (Classes 08 and 16). The tempting cost-model distractor is exactly the pitfall the deck warns about. Out-of-order effects become visible only to *other* threads (a later class), never to the thread's own loads and stores.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control); CS:APP3e §3.1–3.6; Aula/class-05 deck, "The ISA: the programmer-visible state" and "Pitfalls (5): methodology"

## formal-results

Q: With `i64` a 64-bit `long long`, gcc `-O2` compiles `i64 scale3(i64 x, i64 y, i64 z) { return x + 4 * y + 12 * z; }` into three `leaq` instructions: `(%rdi,%rsi,4)`, then `(%rdx,%rdx,2)`, then `(%rax,%rdx,4)`. Which statement explains why this is a correct translation?
- `lea` forms the sum without touching memory, but only while the result is a mapped address, since the processor checks it against the page tables; gcc relies on the arguments being small enough to stay in user space
- `lea` forms the sum without touching memory but saturates at the largest 64-bit value instead of wrapping, which matches C's rule for signed overflow; gcc may therefore use it for `long` but not for `unsigned long`
- `lea` forms D + R[Rb] + S·R[Ri] modulo 2^64 without touching memory or flags; signed and unsigned sums and products by constants share their low 64 bits, so the code gives the C result whenever it is defined
- `lea` forms D + R[Rb] + S·R[Ri] without touching memory, but reads its registers as unsigned addresses, so the code is correct only for non-negative arguments; gcc adds no check because negative values are rare
<!-- YW5zOjI= -->
> Result: `lea` is plain 64-bit integer arithmetic on the operand expression, with no memory access, no page-table check and no flag update, so it can compute $x + 4y$ and $3z$ and then $(x+4y) + 4\cdot(3z) = x + 4y + 12z$. Hypothesis: on two's complement, addition and multiplication by a constant produce the same low 64 bits whether the operands are read as signed or unsigned (the Class 02 wheel). For an unsigned type this is the defined modular result; for a signed one, any overflow is UB in C, so whatever the wrapped bits are is acceptable. The tempting "mapped address" distractor confuses `lea` with `mov`: no address is ever dereferenced. Nothing saturates, and negative values are handled by the same bits.
> Ref: rules/05_x86-64-basics.md, Key concepts (lea), Code patterns; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Load effective address: leaq (CS:APP 3.5.1)" and "Unary and binary operations (CS:APP 3.5.2, Figure 3.10)"

Q: gcc at `-O2` turns `for (init; test; update) body` into a guarded do-while. Which rewriting is correct, and when may the guard be dropped?
- `init; if (!test) goto done; loop: body; update; if (test) goto loop; done:` — the guard is needed because a bottom-tested loop runs the body once before testing; it may go only if `test` provably holds on entry
- `init; loop: body; update; if (test) goto loop;` with no guard — a C `for` loop always runs its body at least once, so the bottom test alone is equivalent, and the guard appears only at `-O0` for the debugger
- `init; if (!test) goto done; loop: update; body; if (test) goto loop; done:` — the update moves before the body so the bottom test sees the new value, and the guard may go whenever the counter is signed
- `init; goto test; loop: body; update; test: if (test) goto loop;` — this jump-to-middle form is the only one gcc emits at `-O2`, and it needs no guard since the first jump goes straight to the test
<!-- YW5zOjA= -->
> Result: a `for` loop may run zero times, while a do-while runs its body at least once. The guarded form is equivalent to the `for` loop because the initial `if (!test)` handles the zero-trip case and the bottom test handles the rest, so each iteration costs one taken branch. Hypothesis for dropping the guard: the compiler must prove `test` true on entry (e.g. a constant trip count). In `sumarr` the guard is `testq %rsi, %rsi; jle`, for `n <= 0`. The no-guard version runs the body once for `n <= 0`; moving `update` before `body` changes the values the body sees. Jump-to-middle is also equivalent, but it is the `-Og` translation (CS:APP's readable choice); `-O1` and `-O2` emit the guarded do-while, as `fact_for` and `sumarr` show.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "For loops: rewrite as {init; while (test) { body; update; }}" and "Loops over arrays at -O2: the index disappears"

## empirics

Q: You want to know how gcc compiles a function in a program you ship, and then confirm it in the shipped binary. Which workflow is sound?
- Read `-O0` output in Compiler Explorer, since it maps one statement to one block and computes the same results as the shipped `-O2` code; the shapes differ only by stack traffic you can mentally delete
- Use any compiler on Compiler Explorer, since all gcc and clang versions emit the same code for the same flags; then confirm with `objdump -d` run on the C source file, which it disassembles directly
- Read `gcc -S` output with its `.cfi` directives as instructions, since they run to keep the stack aligned; `objdump -d` then adds nothing, because a binary holds exactly the text of the `.s` file
- Match the build's compiler and flags in `gcc -O2 -S` or Compiler Explorer, then disassemble the real binary with `objdump -d` or gdb `disas`, since the version and the `-O` level both change the code
<!-- YW5zOjM= -->
> Method: the claim "this is the code that runs" is tested against the artefact itself. `gcc -O2 -S -fno-asynchronous-unwind-tables` (or Compiler Explorer with the same compiler and flags) shows the intended code without `.cfi` noise, and `objdump -d` or gdb `disas` on the binary confirms it, since compiler version and optimisation level both change the output. Threats: reading `-O0` code (a debugging aid, not what ships), assuming all compilers agree, and treating `.cfi` directives, which are unwind metadata for debuggers and exceptions, as executed instructions. `objdump` disassembles object files and executables, never C source; the binary also contains linked code and relocated addresses absent from the `.s` file.
> Ref: rules/05_x86-64-basics.md, Learning goals, Code patterns; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Tools for reading machine code" and "-O0 versus -O2: what you are actually reading"

Q: You reverse-engineer an `-O2` function `long mystery(long x, long y, long z)` whose body is `xorq %rsi, %rdi`, `leaq (%rsi,%rsi,4), %rax`, an arithmetic shift `sarq` of `%rdi` by 3, `andq %rdx, %rdi` and `addq %rdi, %rax`. Which reading of this evidence is sound?
- The `sarq` by 3 is the C expression `t / 8` for a signed `t`, since an arithmetic shift divides by 8; the source order is then `x ^ y`, the division, the mask, and finally `5 * y`, as the instructions appear
- `sarq` rather than `shrq` shows the shifted value is signed, so the source has `t >> 3` on a signed `t`; the `lea` for `5 * y` sits inside the `xor` chain, so instruction order is not source order
- `sarq` and `shrq` carry no type information, since gcc picks either one for speed; without `-g` debug information the signedness of `x`, `y` and `z` cannot be recovered from the code
- `sarq` shows the value is signed, so the source has `t >> 3`; and the `xor` must come from a statement written before `5 * y`, since gcc keeps statement order at `-O2` to respect sequence points
<!-- YW5zOjE= -->
> Evidence and threats: the registers give the parameters (`%rdi` = `x`, `%rsi` = `y`, `%rdx` = `z`) and the instruction choice gives the types, since `sar` (sign fill) is emitted for `>>` on a signed value and `shr` for an unsigned one. The reconstruction is `((x ^ y) >> 3 & z) + y * 5`. Threat 1: `t / 8` for signed `t` truncates toward zero and needs a bias (`cmovns`/`lea 7`), so a bare `sarq` is `>>`, not `/`. Threat 2: the optimizer interleaves independent instructions, so emitted order is not statement order; sequence points constrain only observable behaviour. Without `-g` the types are not lost: they are encoded in which instruction was selected.
> Ref: rules/05_x86-64-basics.md, Learning goals, Key concepts (Condition codes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Worked example 7: reverse-engineer -O2 output" and "Division by a power of two: no idiv at all"
