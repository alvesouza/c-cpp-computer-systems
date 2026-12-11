---
quiz: "Class 06 — Procedures, the stack and security: concepts"
tags:
  calls-abi: "Calls and the System V ABI"
  frames-objects: "Frames, objects and virtual dispatch"
  security: "Buffer overflow and defences"
---

## calls-abi

Q: What do the x86-64 `call f` and `ret` instructions do?
- `call` saves every callee-saved register and jumps; `ret` restores them and returns
- `call` stores the return address in a link register; `ret` jumps to that register
- `call` pushes the return address and jumps to `f`; `ret` pops it into `%rip`
- `call` reserves a new stack frame for `f`; `ret` frees the frame and the locals
<!-- YW5zOjI= -->
> On x86-64 the return address goes on the stack: `call` pushes it and jumps, `ret` pops it into the instruction pointer. Saving registers and reserving locals are done by ordinary instructions in the prologue. The link-register option describes AArch64, where `bl` puts the return address in `x30`.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return, AArch64 contrast); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "call and ret"

Q: Under the System V AMD64 convention, which register carries the third integer or pointer argument?
- `%rdx`
- `%rcx`
- `%rsi`
- `%r8`
<!-- YW5zOjA= -->
> The integer argument registers are, in order, `%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`; arguments beyond the sixth go on the stack. `%rcx` is the fourth argument, and `%rsi` the second.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "The System V AMD64 calling convention"

Q: What does it mean that `%rbx` is callee-saved under the System V ABI?
- The caller must save `%rbx` before every call, because the callee may overwrite it
- The callee may use `%rbx` freely, and the hardware restores it when `ret` executes
- `%rbx` is reserved for the callee's return value, so the caller must not rely on it
- A function that uses `%rbx` must restore its old value before returning to its caller
<!-- YW5zOjM= -->
> Callee-saved means the callee is responsible: if it writes `%rbx`, it saves the old value first (usually with a push in the prologue) and restores it before `ret`. Reading it as "the caller saves it" is the listed pitfall; that describes the caller-saved registers.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64), Common pitfalls; CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Callee-saved registers in action"

Q: A function takes seven `long` arguments. Where is the seventh one when the callee starts executing?
- In `%r10`, the next free register after the six argument registers
- On the stack, just above the return address that `call` pushed
- On the stack, just below the return address, in the red zone
- In the caller's frame pointer, which the callee reads through `%rbp`
<!-- YW5zOjE= -->
> Only six integer arguments travel in registers; the caller writes the rest to its own frame before `call`, so on entry the seventh sits at `8(%rsp)`, right above the return address. The red zone lies below `%rsp`, and it is scratch space for leaf functions, not an argument area.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64), Code patterns; CS:APP3e §3.7 *Procedures*

## frames-objects

Q: At `-O2`, when does a local variable get a slot in the stack frame instead of living only in a register?
- Whenever the function is recursive, because each call needs its own copy
- Whenever the function calls another one, since every register is clobbered
- Whenever it is declared at the top of the function body rather than in a block
- When its address is taken, it cannot fit in registers, or it is an aggregate
<!-- YW5zOjM= -->
> Locals stay in registers unless they need an address, do not fit, or are aggregates. Recursion alone does not force memory: each activation has its own frame for whatever it does spill, and callee-saved registers survive calls, so the "every register is clobbered" option is also false.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Frames, Recursion); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Locals that must live in memory"

Q: What can go wrong if `%rsp` is not 16-byte aligned at a `call` instruction?
- A callee that uses aligned SSE instructions such as `movaps` can fault
- The `call` instruction itself faults, since it can only push to aligned slots
- The return address is truncated to its low bits and `ret` jumps to the wrong place
- Nothing on x86-64, since the hardware fixes the alignment during the call
<!-- YW5zOjA= -->
> The ABI requires 16-byte alignment at a call, so callees may use instructions that need aligned stack slots; `movaps` on a misaligned address faults. `call` itself has no alignment requirement and pushes a full 8-byte address, which is why the bug shows up later, inside the callee.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return), Common pitfalls; CS:APP3e §3.7 *Procedures*

Q: How does `p->f()` on a pointer to a class with virtual functions compile under the Itanium C++ ABI used by gcc and clang?
- A direct call to the base-class `f`, which checks the dynamic type and forwards
- A lookup of `f` by name in a table that the loader builds when the program starts
- Load the vptr from the object, load `f`'s slot from the vtable, call indirectly
- A direct call to the derived-class `f`, chosen by the linker from the static type
<!-- YW5zOjI= -->
> The object's first 8 bytes hold the vptr; the call loads it, loads the slot for `f` from the vtable, and does an indirect `call *off(%rax)` with `this` in `%rdi`. Nothing is looked up by name at run time. The cost is the extra loads and an indirect branch, and the call is not inlined unless the compiler can devirtualise it.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Virtual dispatch); CS:APP3e §3.7 *Procedures* to §3.11 *Floating-Point Code*; Aula/class-06 deck, "Objects and virtual calls in assembly"

## security

Q: A stack canary is checked before `ret`. Which overflow can it miss?
- An overflow that runs past the canary and overwrites the saved return address
- An overflow that overwrites a function pointer or other data before the canary
- An overflow caused by `gets`, because that function bypasses the canary check
- An overflow in a function compiled with `-fstack-protector-strong` turned on
<!-- YW5zOjE= -->
> The canary sits between the locals and the return address, so it catches overwrites that reach the return address, and only at `ret`. Data stored below the canary, such as a local function pointer, can be corrupted and used before the check runs. The `gets` option is false: the check does not care which function wrote the bytes.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Common pitfalls; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "Defence 1: stack canaries"

Q: Why does return-oriented programming defeat a non-executable stack?
- It chains existing code fragments that end in `ret`, so no injected code needs to run
- It turns the stack executable again through a system call made by the injected code
- It writes the injected code into the heap, which NX leaves executable for speed
- It overwrites the canary with its correct value, which also disables the NX bit
<!-- YW5zOjA= -->
> NX stops injected bytes from executing, but ROP injects only addresses: each points at a gadget already in the program's executable code ending in `ret` (`c3`), and the chain of returns does the work. The "injected code makes a system call" option is circular, since that code could not run under NX in the first place.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences); CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "From overflow to control: code injection and ROP"

Q: What does address-space layout randomisation add against a ROP attack?
- It encrypts each return address, so a value written by the attacker decodes to garbage
- It marks the stack and heap as non-executable, so that gadgets placed there cannot run
- It checks every indirect call against a list of valid targets before it is allowed to jump
- It moves the stack, heap, libraries and PIE text, so gadget addresses are hard to predict
<!-- YW5zOjM= -->
> A ROP chain is a list of absolute addresses; ASLR randomises where the stack, heap, shared libraries and position-independent text are loaded, so the attacker no longer knows those addresses in advance. Non-executable memory is NX, and checking indirect-call targets is CFI or CET; each defence blocks a different step.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences); CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "Defences 2--4: NX, ASLR, and more"
