# Unit 05 - Machine-level programming I: x86-64 basics

> **Class** - 05 (deck: Aula/class-05/class-05-x86-64-basics.pdf; lab: Labs/lab-05-x86-64-basics/)
> **Main book** - CS:APP3e §3.1–3.6 (*A Historical Perspective* … *Control*)
> **Other refs** - CS:APP instructor's solution manual (2e) Ch. 3 (IA32-based, homework numbers differ: use with care); Zhirkov *Low-Level Programming* Ch. 1 *Basic Computer Architecture*, Ch. 2 *Assembly Language*; Kusswurm *Modern X86 Assembly Language Programming* Ch. 1–3 (MASM, Intel syntax, Windows x64 ABI); Stallings COA 8e Ch. 10–11 *Instruction Sets*; Van Hoey *Beginning x64 Assembly Programming* Ch. 1–10 (NASM, on disk, not in the syllabus); Compiler Explorer (https://godbolt.org)
> **Model course** - Harvard CS 61 Unit 2 (Assembly & machine programming), Pset 2 BinaryBomb (https://cs61.seas.harvard.edu/site/2026/BinaryBomb/); CMU 15-213 Bomb Lab

---
## Learning goals

- Name the 16 general-purpose registers and their 32/16/8-bit views, and the zero-extension rule for 32-bit writes.
- Decode AT&T operand forms (`$imm`, `%reg`, `D(Rb,Ri,S)`) and translate them to Intel syntax.
- Read `mov`, `lea`, arithmetic, `cmp`/`test`, `set`, `j`, `cmov` and map them back to C.
- Recognise compiled `if`, `while`/`for` loops and switch jump tables at `-O1`/`-O2`.
- Use `objdump -d`, `gdb` (`disas`, `stepi`, `x`) and Compiler Explorer to go from binary to C.

## Key concepts

- **Registers.** `%rax %rbx %rcx %rdx %rsi %rdi %rbp %rsp %r8–%r15`; views `%eax %ax %al`. Writing a 32-bit register zeroes the upper 32 bits; writing 8/16-bit views does not.
- **Operands.** Memory operand `D(Rb,Ri,S)` addresses $D + R[R_b] + S\cdot R[R_i]$, $S\in\{1,2,4,8\}$. At most one memory operand per instruction.
- **Size suffixes (AT&T).** `b w l q` = 1, 2, 4, 8 bytes; source first, destination last. Intel syntax reverses the order and drops `%`/`$`.
- **`lea`.** Computes an address without touching memory; compilers use it for `x + 4*y + 7` arithmetic.
- **Condition codes.** CF (unsigned carry), ZF, SF, OF (signed overflow), set by arithmetic and by `cmp b,a` (computes $a-b$) and `test b,a` (computes $a\,\&\,b$). `setl`/`jl` read SF^OF (signed); `setb`/`jb` read CF (unsigned). Signedness lives in the instruction chosen, not in the data.
- **Control.** `if` → `cmp` + conditional jump; `cmov` when both arms are cheap and side-effect free (no branch to mispredict). Loops at `-O2` are usually "guarded do-while": test once, then a bottom-tested loop.
- **Switch.** Dense case labels → jump table `jmp *.L4(,%rax,8)` after a bounds check with an unsigned compare (`ja` to default) that also rejects negatives.
- **Data movement.** `movz`/`movs` extend (zero/sign); `cltq` sign-extends `%eax` into `%rax`. `push`/`pop` move `%rsp` by 8.
- **AT&T vs. Intel / ABI.** CS:APP and gdb default to AT&T and the System V ABI; Kusswurm uses MASM/Intel and the Windows x64 ABI (different argument registers). Pick one dialect per file and say which.

## Common pitfalls

- Reading operand order backwards when switching between AT&T and Intel listings.
- Assuming `-O0` code shape (every variable on the stack) reflects `-O2`.
- Forgetting that `cmp %rsi,%rdi; jl` compares `%rdi < %rsi` (second operand first).
- Treating `lea` as a memory access, or `mov (%rax),%rbx` as copying the pointer.
- Missing the `ja` bounds check in a jump-table switch and misreading the default case.
- In the bomb: running past `explode_bomb` instead of setting a breakpoint on it first.

## Code patterns

```c
/* Compile with gcc -O2 -S -fno-asynchronous-unwind-tables and compare. */
long scale(long x, long y, long z) { return x + 4 * y + 12 * z; }
/*  leaq (%rdi,%rsi,4), %rax      # x + 4y
    leaq (%rdx,%rdx,2), %rdx      # 3z
    leaq (%rax,%rdx,4), %rax      # + 12z
    ret                                              */

long absdiff(long x, long y) { return x < y ? y - x : x - y; }   /* usually cmov, no branch */

long sw(long x, long n) {
    switch (n) {                  /* dense labels: jump table */
    case 100: return x * 13;
    case 102: x += 10;            /* fall through */
    case 103: return x + 11;
    case 104: case 106: return x * x;
    default:  return 0;
    }
}
```

```text
gdb ./bomb
(gdb) break explode_bomb          # always first
(gdb) run
(gdb) disas phase_1
(gdb) x/s 0x402400                # string compared against your input
(gdb) stepi / info registers / x/6dw $rsp
```

## Self-check questions

1. What does `movl $-1, %eax` leave in `%rax`? And `movb $-1, %al`?
2. Translate `movq 8(%rdi,%rsi,8), %rax` into C, assuming `%rdi` holds `long *a`.
3. Which flags decide `jl`, `jb`, `je`? Why does C signedness pick the instruction?
4. When will gcc use `cmov` instead of a branch, and when is it not allowed to?
5. How do you recognise a jump table in `objdump` output, and how do you dump it in gdb?
6. Rewrite a `for` loop in the guarded-do-while form gcc emits at `-O2`.
7. Name two differences between the System V and Windows x64 calling conventions.
