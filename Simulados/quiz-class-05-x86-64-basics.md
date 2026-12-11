---
quiz: "Class 05 — Machine-level programming I: x86-64 basics: concepts"
tags:
  registers-operands: "Registers, operands and syntax"
  data-arith: "Data movement and lea"
  control: "Condition codes and control flow"
---

## registers-operands

Q: On x86-64, what happens to the upper 32 bits of `%rax` when an instruction writes `%eax`, and when it writes `%al`?
- Both writes leave the upper 32 bits of `%rax` exactly as they were before
- Writing `%eax` zeroes them; writing `%al` leaves the other bits unchanged
- Writing `%eax` sign-extends into them; writing `%al` zero-extends into them
- Both writes zero every bit of `%rax` that lies above the register they name
<!-- YW5zOjE= -->
> A write to a 32-bit register zero-extends into the full 64-bit register; writes to the 8- and 16-bit views leave the remaining bits alone. The sign-extension option is the trap: sign extension needs an explicit instruction such as `movs` or `cltq`.
> Ref: rules/05_x86-64-basics.md, Key concepts (Registers); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Integer registers"

Q: `%rdi` holds `long *a` and `%rsi` holds an index `i`. Which C expression does `movq 8(%rdi,%rsi,8), %rax` load into `%rax`?
- `&a[i + 1]`, the address of the element that follows `a[i]`
- `a[i] + 8`, the element at index `i` with the displacement added
- `*(a + 8*i + 8)`, using the scale and displacement as C offsets
- `a[i + 1]`, the element right after `a[i]` in the array
<!-- YW5zOjM= -->
> `D(Rb,Ri,S)` addresses $D + R[R_b] + S \cdot R[R_i]$, here $a + 8i + 8$ bytes, which is `&a[i + 1]`; `movq` reads memory at that address, so the value is `a[i + 1]`. The C-offset option double-scales, because C pointer arithmetic already multiplies by `sizeof(long)`; the address option is what `lea` would compute.
> Ref: rules/05_x86-64-basics.md, Key concepts (Operands), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Operand forms"

Q: How does the operand order of AT&T syntax compare with Intel syntax?
- AT&T writes the source first and the destination last; Intel reverses the order
- AT&T writes the destination first and the source last; Intel reverses the order
- Both write the destination first, and differ only in the `%` and `$` prefixes
- Both write the source first, and differ only in the size suffix on the mnemonic
<!-- YW5zOjA= -->
> AT&T, used by CS:APP, gcc and gdb by default, puts the source first and the destination last, with `%` on registers, `$` on immediates and a size suffix. Intel syntax reverses the order and drops the prefixes, so reading one as the other flips every move.
> Ref: rules/05_x86-64-basics.md, Key concepts (Size suffixes, AT&T vs. Intel); CS:APP3e §3.1–3.6; Aula/class-05 deck, "AT&T versus Intel syntax"

## data-arith

Q: What does `lea` do with its memory-form source operand?
- It loads the value stored at that address, like `mov` with an extra offset
- It checks that the address is mapped, and faults if the page is missing
- It computes the address and stores that number, without accessing memory
- It loads the address into the TLB so that the next access to it is faster
<!-- YW5zOjI= -->
> `lea` evaluates the addressing-mode expression and writes the resulting number to the destination; memory is never touched. That is why compilers use it for arithmetic like `x + 4*y + 7`. Treating `lea` as a load is the listed pitfall.
> Ref: rules/05_x86-64-basics.md, Key concepts (lea); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Arithmetic, logic and lea"

Q: `%rax` holds a pointer. What is the difference between `movq (%rax), %rbx` and `movq %rax, %rbx`?
- The first reads the 8 bytes `%rax` points to; the second copies the pointer itself
- The first copies the pointer into `%rbx`; the second loads the 8 bytes it points to
- Both copy the pointer; the parentheses only mark `%rax` as holding an address
- Both load memory; the version without parentheses uses an offset of zero
<!-- YW5zOjA= -->
> Parentheses mean a memory operand: `(%rax)` dereferences the pointer, so the first instruction is `rbx = *rax`. Without them the register itself is the operand, so the second is `rbx = rax`. Reading `(%rax)` as "copy the pointer" is the common slip.
> Ref: rules/05_x86-64-basics.md, Key concepts (Operands), Common pitfalls; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Data movement"

## control

Q: What do `cmp b,a` and `test b,a` do?
- Both write their result into `a` and set the flags from that result
- `cmp` computes `a & b`, `test` computes `a - b`, and both discard the result
- `cmp` sets only ZF, while `test` sets CF, ZF, SF and OF from `a - b`
- `cmp` computes `a - b`, `test` computes `a & b`; both only set the flags
<!-- YW5zOjM= -->
> `cmp` behaves like `sub` and `test` like `and`, but neither writes the destination: they exist only to set the condition codes. The swapped option is the near miss; remembering that `test %rax,%rax` checks for zero via `and` keeps them apart.
> Ref: rules/05_x86-64-basics.md, Key concepts (Condition codes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Condition codes, cmp and test"

Q: Two C functions differ only in comparing two `long`s versus two `unsigned long`s with `<`. What differs in the compiled code?
- The comparison instruction: `cmp` for signed values and `sub` for unsigned ones
- The conditional: `jl`/`setl` read SF^OF, while `jb`/`setb` read the carry flag
- The registers: signed values go in `%rdi`/`%rsi`, unsigned ones in `%rdx`/`%rcx`
- Nothing: the register stores the type of the value, so one `jl` serves both cases
<!-- YW5zOjE= -->
> The same `cmp` sets all flags; signedness is chosen by the instruction that reads them: `l`/`g` conditions use SF and OF for signed, `b`/`a` conditions use CF for unsigned. Registers carry bits, not types, which is why the last option is wrong.
> Ref: rules/05_x86-64-basics.md, Key concepts (Condition codes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Condition codes, cmp and test"

Q: Why must `return p ? *p : 0;` compile to a branch rather than a `cmov`?
- A `cmov` cannot select between a value loaded from memory and a constant
- A branch is always cheaper when one of the two arms is a constant zero
- A `cmov` evaluates both arms, and reading `*p` with `p` null would fault
- A pointer test sets only ZF, and a `cmov` needs the sign flag to decide
<!-- YW5zOjI= -->
> `cmov` computes both sides and selects one, so it is legal only when both are cheap, side-effect free and cannot fault. Here the "then" arm dereferences `p`, which would fault exactly when the condition says not to evaluate it. Branches are not always cheaper: a `cmov` avoids misprediction.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Branches versus conditional moves"

Q: What shape does gcc usually give a `while` or `for` loop at `-O2`?
- A top-tested loop that jumps back to the condition at the start of every iteration
- A fully unrolled body, with one copy of the statements for each possible iteration
- A jump table indexed by the loop counter, with one entry for each iteration
- A guarded do-while: test the condition once, then run a loop tested at the bottom
<!-- YW5zOjM= -->
> gcc checks the condition once before entering, then runs a do-while whose test sits at the bottom, saving one jump per iteration. The top-tested form is what the C source suggests, and what `-O0` output often looks like, so it is the trap.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Loops"

Q: A dense `switch` compiles to a jump table. What does the `ja` to the default case, placed before the indirect jump, do?
- It checks the sign of the selector and jumps when the value is negative
- It bounds-checks the selector with an unsigned compare, which also catches negatives
- It jumps to the default case whenever the selector matches no case label
- It skips the table when the selector is zero, which gcc handles as a special case
<!-- YW5zOjE= -->
> After subtracting the smallest case label, gcc compares the index with the table size using an unsigned condition (`ja`); a negative index reads as a huge unsigned value, so one test rejects both ends. Gaps inside the range are handled by table entries that point at the default, not by this test.
> Ref: rules/05_x86-64-basics.md, Key concepts (Switch); CS:APP3e §3.1–3.6; Aula/class-05 deck, "switch"
