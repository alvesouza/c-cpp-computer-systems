# Unit 06 - Machine-level programming II: procedures, the stack, objects in assembly and security

> **Class** - 06 (deck: Aula/class-06/class-06-procedures-stack-security.pdf; lab: Labs/lab-06-procedures-stack-security/)
> **Main book** - CS:APP3e §3.7 *Procedures* to §3.11 *Floating-Point Code* (§3.10 *Combining Control and Data in Machine-Level Programs* covers buffer overflow and its countermeasures)
> **Other refs** - Agner Fog manual 5 *Calling conventions for different C++ compilers and operating systems* (on disk, version 2023-02-01; free: https://www.agner.org/optimize/); System V x86-64 psABI (https://gitlab.com/x86-psABIs/x86-64-ABI); Seacord *Secure Coding in C and C++* 2e Ch. 2 *Strings*, Ch. 3 *Pointer Subterfuge*; Meyers *More Effective C++* Item 24 (costs of virtual functions, multiple inheritance, virtual base classes, RTTI); Zhirkov *Low-Level Programming* Ch. 14 *Translation Details*; Van Hoey Ch. 13 *Stack Alignment and Stack Frame*, Ch. 15 *Calling Conventions* (on disk, not in the syllabus); Princeton COS 217 ARM slides (https://www.cs.princeton.edu/courses/archive/fall26/cos217/classes.php)
> **Model course** - Harvard CS 61 Unit 2; Columbia W4995 lecture 08 (inheritance, vtables); CMU 15-213 Attack Lab

---
## Learning goals

- Trace `call`/`ret` and draw a stack frame: return address, saved registers, locals, outgoing arguments, 16-byte alignment.
- Apply the System V convention: argument registers, return registers, caller- vs callee-saved.
- Follow struct and array accesses and **virtual dispatch through a vtable** at the instruction level.
- Explain a stack buffer overflow, and how canaries, NX (W^X), ASLR and CFI-style defences each stop part of it; build a ROP chain conceptually.
- Contrast with AArch64: `bl`/`ret` with the link register `x30`, arguments in `x0`–`x7`.

## Key concepts

- **Call/return.** `call f` pushes the return address and jumps; `ret` pops it into `%rip`. At the call instruction `%rsp` is 16-byte aligned, so on entry `%rsp+8` is aligned.
- **System V AMD64.** Integer/pointer args: `%rdi %rsi %rdx %rcx %r8 %r9`, then the stack; FP args `%xmm0–%xmm7`. Return in `%rax` (and `%rdx`), `%xmm0`. Callee-saved: `%rbx %rbp %r12–%r15` (and `%rsp`); everything else is caller-saved. A 128-byte **red zone** below `%rsp` is usable by leaf functions.
- **Frames.** Locals live on the stack only if they need an address, do not fit in registers, or are arrays/structs. `-fomit-frame-pointer` (default at `-O2`) frees `%rbp`; `-fno-omit-frame-pointer` helps profilers.
- **Recursion** works because each activation gets its own frame; the stack discipline is LIFO.
- **Structs in asm.** Field access = base + constant offset; small structs are returned in registers, large ones through a hidden pointer in `%rdi`.
- **Virtual dispatch.** An object with virtual functions holds a vptr (first 8 bytes in the Itanium C++ ABI used by gcc/clang) to its class's vtable. `p->f()` compiles to: load vptr, load slot, indirect `call *off(%rax)` with `this` in `%rdi`. Costs: one extra indirection, no inlining unless devirtualised (`final`, LTO), and an indirect-branch prediction (MEC++ Item 24).
- **Buffer overflow.** Writing past a stack array overwrites saved registers and the return address; `ret` then jumps where the attacker chose.
- **Defences.** Stack canary (`-fstack-protector-strong`): a random value checked before `ret`. NX/W^X: stack not executable, so injected code fails. ASLR: randomised stack/heap/library (and PIE text) addresses. **ROP** defeats NX by chaining existing "gadgets" ending in `ret` (`c3`). CET shadow stacks / IBT and CFI restrict returns and indirect calls.
- **AArch64 contrast.** Fixed 32-bit instructions, load/store architecture, 31 GPRs, `stp x29, x30, [sp, -16]!` prologue, link register instead of a pushed return address.

## Common pitfalls

- Forgetting that the 7th integer argument goes on the stack *above* the return address.
- Assuming callee-saved means "the caller saves it".
- Misaligned `%rsp` before calling a function that uses SSE (`movaps` faults).
- Believing a canary stops all overflows (it does not stop overwriting a function pointer or data before the canary).
- In the Attack Lab: little-endian byte order of injected addresses; `hex2raw` input format.

## Code patterns

```cpp
long callee(long a, long b, long c, long d, long e, long f, long g) { return a + g; }
/* g (7th) is at 8(%rsp) on entry: above the return address. */

struct Shape { virtual double area() const = 0; virtual ~Shape() = default; };
/* double total(const Shape& s) { return s.area(); } compiles to roughly:
     movq (%rdi), %rax          # vptr
     jmp  *(%rax)               # tail call through slot 0                      */
```

```c
/* Vulnerable on purpose (Attack Lab shape). Build: gcc -O1 -fno-stack-protector -z execstack */
#include <stdio.h>
void getbuf(void) {
    char buf[32];
    gets(buf);            /* removed from C11; here only to show the attack surface */
}
```

```bash
gcc -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2 -fPIE -pie prog.c   # hardened build (Linux)
objdump -d rtarget | grep -B1 'c3' | less                                 # look for gadgets ending in ret
```

## Self-check questions

1. Draw the frame of a function with 8 `long` arguments that calls another function; where is each argument?
2. Why must `%rsp` be 16-byte aligned at a call? What breaks if it is not?
3. Which registers can a function clobber freely, and which must it restore?
4. Write the instruction sequence for `p->g()` where `g` is the third virtual function.
5. How does a stack canary detect an overflow, and what overflow does it miss?
6. Why does ROP defeat NX, and what does ASLR add against it?
7. How do AArch64 calls differ from x86-64 in where the return address lives?
