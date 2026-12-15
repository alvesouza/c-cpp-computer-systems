---
quiz: "Class 05 — Machine-level programming I: x86-64 basics: concepts"
tags:
  foundations: "Foundations: checking readings and measuring code"
  registers-operands: "Registers, operands and syntax"
  control: "Condition codes and conditional moves"
  tables-abi: "Jump tables and calling conventions"
---

## foundations

Q: To check a C reconstruction of CS:APP's `decode2`, its assembly listing is assembled unchanged, declared in C with `__attribute__((sysv_abi))`, and run against the C on edge values and 100,000 seeded random triples with no mismatch. What does this test establish, and what does it need to be valid?
- It proves the two are equivalent for every input, since 100,000 random triples cover all paths; the `sysv_abi` attribute is optional because the ISA is the same on Windows
- It finds no disagreement on the inputs tried, which is evidence, not proof; the attribute is needed as the listing reads System V registers, and edge values are picked on purpose
- It proves equivalence only if the C copies the instructions literally, as in `(t << 63) >> 63`; any C that expresses the effect instead can differ on inputs that were not sampled
- It finds no disagreement, but only because both versions were compiled at the same `-O` level; at another level the assembled listing would compute something different from the C
<!-- YW5zOjE= -->
> Method: the claim "this C has the same effect as the listing" is tested by running both on the same inputs and stopping at the first mismatch. What it establishes: no disagreement on the inputs tried; a test finds disagreements and never proves equivalence, which is why edge values (0, $-1$, sign boundaries) are picked deliberately on top of the random ones. What it needs: the listing expects arguments in `%rdi`, `%rsi`, `%rdx`, so on a Windows toolchain it must be declared `sysv_abi`, or it reads the wrong registers. The literal-copy distractor is backwards: `(t << 63) >> 63` is UB in C for odd `t`, so the C must express the effect, `-(t & 1)`. The assembled listing is fixed bytes and is not recompiled, so the `-O` level cannot change it.
> Ref: rules/05_x86-64-basics.md, Learning goals; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Checking a reading: run the assembly against your C" and "Worked example 3: decode2 — steps and answer"

Q: A loop that adds `a[i]` when `a[i] >= 128`, over 2^20 `int`s in 0..255, is built once with a branch (`jle`) and once with `cmovge`. On random data the branch build takes 5.0–7.4 ns per element over three runs while the others stay near 1 ns; sorted data brings the branch build to about 1 ns. Which reading and which control are sound?
- The `cmov` build executes fewer instructions per element, which explains the gap; one run per cell suffices because the median of 11 trials already removes all run-to-run noise
- `cmov` is faster on any data, since sorting the input only hides the cost of the branch; the check that matters is that plain `-O2` and `-O3` both emit the `jle` being measured
- The gap comes from cache misses on random data, which sorted data avoids; the control that matters is pinning the array in memory, since the asm of each build is fixed by the source
- The random-data branch is mispredicted about half the time, while sorted data predicts well; read each build's asm, since plain `-O2` already picks `cmov` and `-O3` vectorises
<!-- YW5zOjM= -->
> Reading: same values, same instruction counts; only the order of the data differs, so the cost is the misprediction penalty of an unpredictable branch, and the predictable (sorted) branch matches `cmov`. Control: the claim "this build has a branch" must be checked in the asm of the measured build, because plain `-O2` already emits `cmovge` here (the branch build needs `-fno-if-conversion`) and `-O3` vectorises the loop and removes both. Other threats: run-to-run spread up to 2× from frequency scaling (report the spread across runs), timer resolution, one CPU. The "fewer instructions" distractor is the instruction-count myth; both loops are about four instructions. `perf stat` counting `branch-misses` would test the misprediction reading directly.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Measuring branch versus cmov: the method" and "Measuring branch versus cmov: results and threats"

## registers-operands

Q: On x86-64, what happens to the upper 32 bits of `%rax` when an instruction writes `%eax`, and when it writes `%al`?
- Writing `%eax` zeroes them; writing `%al` leaves the other bits unchanged
- Both writes leave the upper 32 bits of `%rax` exactly as they were before
- Writing `%eax` sign-extends into them; writing `%al` zero-extends into them
- Both writes zero every bit of `%rax` that lies above the register they name
<!-- YW5zOjA= -->
> A write to a 32-bit register zero-extends into the full 64-bit register; writes to the 8- and 16-bit views leave the remaining bits alone (from `movq $-1, %rax`, `movb $5, %al` gives `0xffffffffffffff05`, `movl $5, %eax` gives 5). The sign-extension option is the trap: sign extension needs an explicit instruction such as `movslq` or `cltq`, which is also why `movl $-1, %eax` leaves `0x00000000ffffffff`.
> Ref: rules/05_x86-64-basics.md, Key concepts (Registers); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Writing part of a register: the zero-extension rule"

Q: `%rax` holds a pointer. What is the difference between `movq (%rax), %rbx` and `movq %rax, %rbx`?
- The first copies the pointer into `%rbx`; the second loads the 8 bytes it points to
- Both copy the pointer; the parentheses only mark `%rax` as holding an address
- The first reads the 8 bytes `%rax` points to; the second copies the pointer itself
- Both load memory; the version without parentheses uses an offset of zero
<!-- YW5zOjI= -->
> Parentheses mean a memory operand: `(%rax)` dereferences the pointer, so the first instruction is `rbx = *rax`. Without them the register itself is the operand, so the second is `rbx = rax`. Reading `(%rax)` as "copy the pointer" is the listed pitfall; a C pointer is just an address in a register, and dereferencing it is a memory operand.
> Ref: rules/05_x86-64-basics.md, Key concepts (Operands), Common pitfalls; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Data movement example: pointers are addresses in registers" and "Pitfalls (2): registers, addresses and values"

Q: How does the operand order of AT&T syntax compare with Intel syntax?
- AT&T writes the source first and the destination last; Intel reverses the order
- AT&T writes the destination first and the source last; Intel reverses the order
- Both write the destination first, and differ only in the `%` and `$` prefixes
- Both write the source first, and differ only in the size suffix on the mnemonic
<!-- YW5zOjA= -->
> AT&T, used by CS:APP, gcc, `objdump` and gdb by default, puts the source first and the destination last, with `%` on registers, `$` on immediates and a size suffix. Intel syntax reverses the order, drops the prefixes and writes memory as `[base+index*scale+D]`, so reading one as the other flips every move and every `sub`.
> Ref: rules/05_x86-64-basics.md, Key concepts (Size suffixes, AT&T vs. Intel); CS:APP3e §3.1–3.6; Aula/class-05 deck, "AT&T versus Intel syntax"

## control

Q: What do `cmp b,a` and `test b,a` do?
- Both write their result into `a` and set the flags from that result
- `cmp` computes `a & b`, `test` computes `a - b`, and both discard the result
- `cmp` sets only ZF, while `test` sets CF, ZF, SF and OF from `a - b`
- `cmp` computes `a - b`, `test` computes `a & b`; both only set the flags
<!-- YW5zOjM= -->
> `cmp` behaves like `sub` and `test` like `and`, but neither writes the destination: they exist only to set the condition codes. The swapped option is the near miss; remembering that `testq %rax, %rax` is the idiomatic "compare with 0" (ZF from `rax & rax`) keeps them apart.
> Ref: rules/05_x86-64-basics.md, Key concepts (Condition codes); CS:APP3e §3.1–3.6; Aula/class-05 deck, "cmp and test: flags without a result"

Q: gcc `-O2` compiles `cheap`, which returns `x > 0 ? x + y : y`, to `cmovle`, but compiles `heavy`, whose then-arm is a long chain of multiplications with no loads, stores or divisions, to a `jle` branch. Which statement explains the difference?
- `heavy` is illegal to convert: a long arm may overflow, and signed overflow is a fault that a conditional move would trigger on the path the C program never takes
- Both are legal, since neither arm has side effects or can fault; gcc judges `cmov` unprofitable for `heavy`, because the wasted arm is costly whichever way the data falls
- `heavy` is illegal to convert: `cmov` can select only a value made by one instruction, so any arm longer than one instruction must be compiled as a branch over that code
- Both are legal, and gcc would choose `cmov` for both; it branched in `heavy` because a `jle` is always faster than `cmovle` when the condition depends on a sign test
<!-- YW5zOjE= -->
> Legality asks whether both arms may be evaluated unconditionally (no side effects, no possible fault); profitability asks whether that is worth it (both arms cheap, branch hard to predict). `heavy` passes legality but fails profitability: a `cmov` would compute the costly arm on every call, so gcc branches. The overflow distractor is wrong because `imul` wraps and never traps; the trapping case is division, as in `safediv`. Expensive arms never make `cmov` illegal, and nothing limits the selected value to one instruction.
> Ref: rules/05_x86-64-basics.md, Key concepts (Control), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "cmov question 2 — profitability: is it worth it?" and "Pitfalls (4): conditional-move myths"

## tables-abi

Q: A dense `switch` compiles to a jump table. What does the `ja` to the default case, placed before the indirect jump, do?
- It checks the sign of the selector and jumps when the value is negative
- It jumps to the default case whenever the selector matches no case label
- It bounds-checks the selector with an unsigned compare, which also catches negatives
- It skips the table when the selector is zero, which gcc handles as a special case
<!-- YW5zOjI= -->
> After subtracting the smallest case label, gcc compares the index with the table size using an unsigned condition (`ja`); a value below the smallest label wraps to a huge unsigned index, so one test rejects both ends. Gaps inside the range are handled by table entries that point at the default, not by this test, which is why "whenever the selector matches no label" is wrong.
> Ref: rules/05_x86-64-basics.md, Key concepts (Switch); CS:APP3e §3.1–3.6; Aula/class-05 deck, "Reading a jump table: the checklist" and "switch_eg: the real listing"

Q: A dense `switch` compiles to a bounds check and `jmp *.L4(,%rdi,8)` through a table of code labels. One entry equals the default's target, two entries point to the same block, and one block ends without `ret` or `jmp`. How do these map back to the C source?
- The default-valued entry is a hole with no case label, the shared target is one case with several labels, and the open-ended block falls through into the next case
- The default-valued entry is the `default:` label itself, the shared target is a duplicate case gcc merged, and the open-ended block is the code that follows the switch
- The default-valued entry is a case whose body is empty, the shared target is two cases with equal bodies by chance, and the open-ended block is a `continue` in a loop
- The default-valued entry is a value outside the range, the shared target is a hash collision between labels, and the open-ended block is a `break` the optimiser removed
<!-- YW5zOjA= -->
> Entry $k$ serves the label (smallest label $+ k$); an entry equal to the default's target is a value in range with no label of its own (a hole), several entries on one block are several labels on one case, and a block that does not end in `ret` or `jmp` runs into the next one, a C fall-through. In `switch2` this reads labels $-2, -1, 0, 1, 3, 4, 6$, with holes at 2 and 5 and shared blocks for $\{-1, 6\}$ and $\{1, 3\}$. The `default:` label is not in the table: out-of-range values never reach it, they leave through the `ja`.
> Ref: rules/05_x86-64-basics.md, Key concepts (Switch), Common pitfalls; CS:APP3e §3.1–3.6; Aula/class-05 deck, "Worked example 5: switch2 — steps and answer" and "Reading a jump table: the checklist"

Q: The same `scale3(x, y, z)` source, with 64-bit arguments, is compiled by gcc for the System V ABI and for the native Windows x64 ABI. What changes between the two listings?
- The instructions: Windows uses Intel-syntax opcodes and System V uses AT&T ones, so the two binaries encode different instructions for the same work
- Nothing visible: both ABIs pass the first arguments in `%rdi`, `%rsi`, `%rdx`, and differ only in how the stack is aligned at a call
- The return register: System V returns the result in `%rax`, while Windows x64 returns it in `%rcx`, the register of the first argument
- Only the registers: System V passes `x, y, z` in `%rdi, %rsi, %rdx`, while Windows x64 uses `%rcx, %rdx, %r8`; the instructions stay the same
<!-- YW5zOjM= -->
> The ISA is the same; the ABI is a convention about which register means what. System V passes integer arguments in `rdi, rsi, rdx, rcx, r8, r9`; Windows x64 in `rcx, rdx, r8, r9`, then the stack, so the three `leaq` instructions are identical with different registers. Both return in `%rax`. Syntax (AT&T or Intel) is only how a listing is printed, not what the binary encodes. Other differences the function does not show: Windows' 32-byte shadow space and no red zone, `%rdi`/`%rsi` callee-saved on Windows, LP64 versus LLP64.
> Ref: rules/05_x86-64-basics.md, Key concepts (AT&T vs. Intel / ABI), Self-check questions; CS:APP3e §3.1–3.6; Aula/class-05 deck, "System V versus Windows x64: same ISA, different conventions" and "Register roles in the System V ABI"
