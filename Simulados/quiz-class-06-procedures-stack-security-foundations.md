---
quiz: "Class 06 — Procedures, the stack and security: foundations"
tags:
  foundations: "Foundations: frames, the ABI and its guarantees"
  formal-setup: "Formal setup: argument and register roles"
  conditions: "Conditions: correct returns and protected frames"
  assumptions: "Assumptions behind the ABI and the defences"
  formal-results: "Stated rules: virtual calls and struct returns"
  empirics: "Inspecting frames, canaries and gadgets"
---

## foundations

Q: Under the System V AMD64 ABI, `%rsp` must be a multiple of 16 at every `call`, `call` pushes an 8-byte return address, and `%rbx` is callee-saved. gcc compiles `long f(long x) { return x + g(x); }` as `pushq %rbx; movq %rdi, %rbx; call g; addq %rbx, %rax; popq %rbx; ret`. Which statement correctly connects these rules with that code?
- On entry `%rsp` is a multiple of 16, because `call` realigns it; the `pushq %rbx` only saves `x`, and alignment at `call g` is a convenience that compiled code never depends on
- On entry `%rsp` is 8 mod 16 because of the return address; `pushq %rbx` saves the callee-saved `%rbx` for f's caller and realigns the stack for `call g`, where `x` survives in `%rbx`
- On entry `%rsp` is 8 mod 16; `pushq %rbx` saves `x` because `%rbx` is caller-saved, so f must preserve it across `call g` on behalf of g, and alignment at `call g` is restored later by `popq`
- On entry `%rsp` is 8 mod 16; `pushq %rbx` fixes alignment, but `x` would survive just as well in `%rdi`, since g must restore every argument register it uses before returning to f
<!-- YW5zOjE= -->
> Definition: `call` pushes the return address and jumps, so a function always starts with `%rsp` $\equiv 8 \pmod{16}$. Conditions: `%rsp` must be 16-aligned again at each `call` it makes, and every callee-saved register (`%rbx`, `%rbp`, `%r12`–`%r15`) must hold its entry value at `ret`. Result: `x` must survive `call g`, but `%rdi` is caller-saved and g may clobber it, so gcc parks `x` in `%rbx`; because f now writes `%rbx` it must save its caller's value, and that one 8-byte push also realigns the stack. The `%rdi` distractor is the classic pitfall: a value in a caller-saved register does not survive a call. "Callee-saved" means the function that *uses* the register saves it, not its caller.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return, System V AMD64); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Local storage in registers: callee-saved registers in action (3.7.5)" and "Stack alignment: 16 bytes at every call"

Q: For `void inc(long *p); long h(void) { long x = 1; inc(&x); return x; }`, gcc `-O2` without a stack protector subtracts 24 from `%rsp`, stores 1 at `8(%rsp)`, passes that address in `%rdi`, calls `inc`, reloads `8(%rsp)` into `%rax` and adds 24 back. Which statement explains the stack slot, the reload and the size 24?
- `x` lives in memory because every local does at `-O2`; the reload is needed because `%rax` is callee-saved and `inc` returns it unchanged; 24 bytes because the ABI reserves 16 bytes of scratch above each local
- `x` lives in memory because `&x` escapes; the reload is redundant, since C forbids `inc` from changing a local of `h`, and gcc emits it only out of caution; 24 bytes is 8 for `x` plus the 16-byte red zone
- `x` lives in memory because `&x` escapes; the reload is needed because `inc` may change `x` through the pointer; 24 bytes is 8 for `x` plus 16 for a canary slot that the ABI requires in every such frame
- `x` lives in memory because `&x` escapes to `inc`; the reload is needed because `inc` may write through the pointer; 24 bytes because 8 for the return address plus 24 is 32, so `%rsp` is 16-aligned at the call
<!-- YW5zOjM= -->
> Definition: a local gets a stack slot only when it needs an address (here `&x` is passed out), is an array or struct accessed by address, or registers run out; otherwise it stays in a register. Condition: after the call the compiler must assume `inc` wrote `*p`, so it reloads `x`; and `%rsp` must be 16-aligned at `call`, which with the 8-byte return address forces an allocation of 24 (8 + 24 = 32), not 8. Result: the frame holds exactly what the rules require. The canary distractor mixes in a different build: Ubuntu's default `-fstack-protector-strong` would add a canary here, but the ABI never requires one. The red zone is for leaf functions and is never allocated; `%rax` is caller-saved.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Frames); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Local storage on the stack (CS:APP 3.7.4)" and "Stack alignment: 16 bytes at every call"

## formal-setup

Q: Under System V, where are the arguments of `double mix(long a, double b, long c, double d, long e, long f, long g, long h, long i)` when `mix` starts executing, and where does its result go?
- `a, c, e, f, g, h` in `%rdi, %rsi, %rdx, %rcx, %r8, %r9`; `b, d` in `%xmm0, %xmm1`; `i` at `8(%rsp)`, just above the return address; the result comes back in `%xmm0`
- `a` to `f` take the six integer slots in order, with doubles counting against them; `g, h, i` are on the stack from `8(%rsp)` upward, above the return address; the result comes back in `%rax`
- `a, c, e, f, g, h` in `%rdi, %rsi, %rdx, %rcx, %r8, %r9`; `b, d` in `%xmm0, %xmm1`; `i` at `(%rsp)`, the top of the stack, below the return address; the result comes back in `%xmm0`
- `a, c, e, f, g, h` in `%rdi, %rsi, %rdx, %rcx, %r8, %r9`; `b, d` in `%xmm0, %xmm1`; `i` at `16(%rsp)`, above the return address and a saved `%rbp`; the result comes back in `%rax`
<!-- YW5zOjA= -->
> Definition: integer/pointer and floating-point arguments are assigned independently: integers to `%rdi, %rsi, %rdx, %rcx, %r8, %r9`, doubles to `%xmm0`–`%xmm7`; only the seventh integer argument, `i`, overflows to the stack. The caller stores stack arguments before `call`, and `call` then pushes the return address below them, so on entry `(%rsp)` is the return address and `i` is at `8(%rsp)`. A `double` result is returned in `%xmm0`, an integer one in `%rax`. The tempting "counting against" option applies a Windows-x64-like positional rule, where each argument consumes one slot whatever its type. No `%rbp` has been pushed at entry: any prologue runs after this point.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64), Common pitfalls; CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Data transfer: argument registers (CS:APP 3.7.3, Figure 3.28)" and "Floating-point code in procedures (CS:APP 3.11.2)"

Q: A function needs three values to survive across the calls it makes. Which plan conforms to the System V AMD64 ABI?
- Keep them in `%r10`, `%r11` and `%rcx` without saving anything, because these scratch registers are reserved for the caller and no callee is ever allowed to write to them
- Keep them in `%xmm8` to `%xmm15`, which System V makes callee-saved, so that every callee using them must restore their values before returning, at no cost to this function
- Keep them in `%rbx`, `%r12` and `%r13`, pushing their old values in the prologue and popping them in reverse before `ret`, since every callee must preserve these registers
- Keep them in `%rbx`, `%r12` and `%r13` without saving them, because callee-saved means that the caller of this function already stored their values on its own stack
<!-- YW5zOjI= -->
> Definition: System V splits registers into callee-saved (`%rbx`, `%rbp`, `%r12`–`%r15`, and `%rsp`), which a callee must return unchanged, and caller-saved (all other general registers and every `%xmm` register), which any call may destroy. Condition for the plan: values that must survive a call go in callee-saved registers (or in the frame), and because this function is itself a callee it must save and restore those registers for its own caller. The `%xmm8`–`%xmm15` distractor is wrong for System V; it echoes Windows x64, where `xmm6`–`xmm15` are callee-saved. `%r10`, `%r11` and `%rcx` are scratch precisely because any callee may overwrite them.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64), Common pitfalls; CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Who saves what: the register-saving protocol" and "No callee-saved %xmm in System V (and the Windows difference)"

## conditions

Q: Which conditions must hold when a function executes `ret` for control to return correctly to its caller under the System V AMD64 ABI on classic x86-64?
- `%rbp` must hold its value from entry, since `ret` finds the return address at `8(%rbp)`; `%rsp` may be left anywhere, and the stack slot holding the address may be reused once read
- Nothing beyond reaching `ret`: the processor compares the popped value with the one `call` pushed and faults on any mismatch, so a corrupted return slot can crash the program but never redirect it
- The return address must still be in the register where `call` left it, as with AArch64's `x30`; the stack slot is a backup copy that `ret` reads only after a nested call has overwritten the register
- `%rsp` must be back at its entry value, pointing at the slot `call` wrote, and that slot must be intact; the callee-saved registers must be restored too, and the classic ISA checks none of this
<!-- YW5zOjM= -->
> Definition: `ret` pops `M[%rsp]` into `%rip`; it uses `%rsp`, never `%rbp` (`leave` copies `%rbp` into `%rsp` first when a frame pointer is used). Conditions: the function must undo every push and allocation so that `%rsp` points at the return address `call` stored, that 8-byte slot must be unmodified, and `%rbx`, `%rbp`, `%r12`–`%r15` must be restored or the caller breaks later. Nothing in the classic ISA checks the popped value: that is exactly what a stack buffer overflow exploits. The tempting "processor compares" option describes Intel CET shadow stacks, an add-on that needs CPU, kernel and library support. The link-register model is AArch64; x86-64 `call` keeps the return address only on the stack.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return, Defences, AArch64 contrast); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "call and ret step by step (after CS:APP Figure 3.26)" and "Control transfer: call and ret (CS:APP 3.7.2)"

Q: Under gcc's `-fstack-protector-strong`, which functions receive a stack canary, and which overflows does the check before `ret` catch?
- Only functions with a `char` array of at least 8 bytes; the check catches any out-of-bounds write in those functions, linear or indexed, before `ret` uses the return address
- Functions with any local array or a local whose address is taken; the check catches a linear overflow that crosses the canary on its way up, not an indexed write that skips it
- Every function, whatever its locals; the check catches any write to the return-address slot, because the canary is re-read from `%fs:40` after each store to the frame
- Functions with any local array or address-taken local; the check catches every overflow of those arrays, because one canary is placed right after each array in the frame
<!-- YW5zOjE= -->
> Condition for instrumentation: plain `-fstack-protector` guards functions with `char` arrays of 8 or more bytes; `-strong` adds any local array or address-taken local; `-all` guards everything. Condition for detection: the canary, a random value read from `%fs:40` at entry, sits between the buffers and the return address and is compared before `ret`, so only a write that changes it is noticed. A linear overflow toward the return address must cross it; a write through an attacker-chosen index, or one that targets a function pointer or data below the canary, is missed, and so is an attack that knows a leaked canary value. The "every overflow" distractor overstates the guarantee: there is one canary per frame, checked once.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Common pitfalls; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "How the canary works — and what it misses" and "Defence 3: the stack protector (canary)"

## assumptions

Q: Each stack defence rests on an assumption about the attacker. Which pairing of defence and assumption, with what breaks it, is correct?
- NX assumes the attacker cannot find gadgets; ASLR assumes the overflow is linear; the canary assumes the attacker cannot learn any address. An information leak defeats NX alone
- NX assumes the stack holds no return addresses; ASLR assumes attackers write code onto the stack; the canary assumes an executable stack. ROP defeats ASLR by itself, with no leak needed
- NX assumes the attack must run injected bytes, which ROP sidesteps; ASLR assumes addresses stay unknown, which a leak or brute force breaks; the canary assumes a linear write and a secret
- NX assumes the attack must run injected bytes; ASLR assumes the program is not PIE, since PIE text cannot move; the canary assumes a linear write. A leaked canary value defeats NX as well
<!-- YW5zOjI= -->
> Assumptions: NX (W^X) marks stack and heap non-executable, which stops code injection only if the attack needs to execute bytes it wrote; ROP reuses existing code ending in `ret`, so that assumption fails. ASLR randomises stack, heap, libraries and, for PIE executables, the program text, which helps only while the attacker cannot learn addresses; a pointer leak or brute force on low-entropy systems breaks it. The canary assumes the overwrite is contiguous and the value stays secret. Each defence raises the cost of one step; none removes the bug. The PIE distractor inverts the fact: PIE is what lets ASLR move the text. A leaked canary bypasses the canary check, not NX.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences); CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "From overflow to control: code injection" and "The defences side by side"

Q: Separately compiled units interoperate only if they agree on one calling convention. What breaks if a hand-written routine that follows the Windows x64 convention is linked into a Linux program compiled for System V and called with two integer arguments?
- The routine reads its arguments from `%rcx` and `%rdx` while the caller put them in `%rdi` and `%rsi`, and it may write a 32-byte shadow space the caller never reserved; no tool flags it
- The linker rejects the object, because ELF symbols record the calling convention of each function in their type field, so the mismatch shows up as an error at link time rather than at run time
- Only floating-point arguments break; the integer argument registers are the same in both conventions, since both pass the first two integers in `%rdi` and `%rsi` and differ in the stack layout only
- Nothing breaks as long as the routine saves every register it uses, since a calling convention concerns only which registers are preserved, not where arguments are passed or what stack space exists
<!-- YW5zOjA= -->
> Assumption: separate compilation works because every unit assumes the same ABI, so a caller and a callee compiled at different times agree on argument registers, preserved registers and stack layout without seeing each other. Windows x64 passes the first integers in `rcx`, `rdx`, `r8`, `r9` and gives the callee a 32-byte shadow space above the return address; System V uses `%rdi, %rsi, %rdx, %rcx, %r8, %r9` and reserves no such space. The routine therefore reads garbage arguments and may overwrite the caller's frame. Drop the assumption and nothing in the toolchain helps: the linker matches names only and records no convention, which is why mixing Kusswurm's Windows listings with CS:APP's is a listed pitfall.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64), Common pitfalls; CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Contrast: the same code under the Windows x64 ABI" and "Pitfalls (3): conventions and tools"

## formal-results

Q: In single inheritance under the Itanium C++ ABI used by gcc and clang on x86-64, which statement of how a virtual call `p->f()` is laid out and compiled is correct?
- The vptr is the object's last 8 bytes, after its data members; slots follow declaration order, one per function including the destructor; the call loads the vptr, loads the slot at 8 times its index and calls it with `this` in `%rdi`
- The vptr is the object's first 8 bytes and points to its class's vtable; slots follow declaration order, a virtual destructor taking two; the call loads the vptr, loads the slot at 8 times its index and calls it with `this` in `%rdi`
- The vptr is the object's first 8 bytes; slots are sorted by function name so that the order survives edits to the class; the call loads the vptr, loads the slot of `f` and calls it with `this` in `%rsi`, after a hidden pointer in `%rdi`
- The vptr is the object's first 8 bytes; slots follow declaration order, a virtual destructor taking two; the call is a direct `call` to the static type's `f` whenever `*p` is a complete object, and goes through the vtable only for references
<!-- YW5zOjE= -->
> Result: an object with virtual functions starts with a vptr to its dynamic class's vtable; slot $k$ (8 bytes each) holds the $k$-th virtual function in declaration order, and a virtual destructor occupies two slots (complete-object and deleting destructor). `p->f()` therefore compiles to `movq (%rdi), %rax` then `call *8k(%rax)` (or `jmp` for a tail call), with `this` passed unchanged in `%rdi`, whatever the dynamic type. Hypotheses: single inheritance (multiple inheritance may adjust `this` or go through a thunk) and no devirtualisation (`final` or LTO can turn it into a direct, inlinable call). The compiler cannot know the dynamic type of `*p` in general, so the "direct call" option is wrong.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Virtual dispatch); CS:APP3e §3.7 *Procedures* to §3.11 *Floating-Point Code*; Aula/class-06 deck, "Objects and virtual calls in assembly" and "Worked example 5: answer"

Q: A function `struct big make(long a)` returns a 40-byte struct under the System V AMD64 ABI. Which statement of the return rule is correct and complete?
- The callee builds the struct in its own frame and returns its address in `%rax`; the caller must copy it out before making any other call, since the next frame reuses that memory
- The struct comes back in registers: the first 16 bytes in `%rax` and `%rdx`, the rest in `%rcx`, `%r8` and `%r9`, mirroring the argument registers so that no memory is touched
- The caller reserves the space and passes its address in `%rsi`, after `a` in `%rdi`, so that ordinary arguments keep their usual registers; the callee then returns nothing in `%rax`
- The caller reserves the space and passes its address as a hidden first argument in `%rdi`, so `a` moves to `%rsi`; the callee writes the result there and returns that address in `%rax`
<!-- YW5zOjM= -->
> Result: small structs (up to 16 bytes of suitable fields) are returned in registers (`%rax`, `%rdx`, or `%xmm0`/`%xmm1`); larger ones are returned in memory the caller owns, whose address is passed as a hidden first argument in `%rdi`, which shifts every visible integer argument one register along. The callee fills that memory and also returns its address in `%rax`. Hypothesis behind the rule: the result must outlive the callee's frame, so it cannot live there; the first distractor is the "return a pointer into the stack" bug of Class 03, since the frame is dead after `ret`. There is no five-register return convention, and the hidden pointer comes first, not after `a`.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Structs in asm, System V AMD64); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Return values: one register, two registers, or memory"

## empirics

Q: On Ubuntu you rebuild CS:APP's `echo` (`char buf[8]` filled by `gets`) and type 24 characters; instead of the segmentation fault that the textbook layout predicts, the program aborts with `*** stack smashing detected ***`. Which investigation is sound?
- `objdump -d` shows a load from `%fs:40` and a call to `__stack_chk_fail`: Ubuntu's default `-fstack-protector-strong` added a canary, so rebuild with `-fno-stack-protector` and read offsets from the code
- NX caught the write: the stack page became read-only after the prologue, and the message is the kernel's report of the blocked store; turning NX off with `-z execstack` restores the textbook crash and its offsets
- The textbook listings are `-O0` output, so rebuilding at `-O0` on any gcc reproduces the book's frame exactly; the message comes from bounds checks that gcc inserts into `gets` calls only at `-O2`
- ASLR moved the return address within the frame; rerun the program several times until the offsets match the book, since ASLR changes the distance between `buf` and the return address on each run
<!-- YW5zOjA= -->
> Method: the frame layout is a property of the compiled code, so it is read from the disassembly, not from a book. The canary prologue (`movq %fs:40, %rax` stored next to the buffer) and the epilogue compare with a call to `__stack_chk_fail` identify the protector, which Ubuntu's gcc enables by default; the abort message comes from `__stack_chk_fail`. The CS:APP listing is one compiler's output without a protector, so the comparison is valid only after `-fno-stack-protector`, reading offsets from the actual `subq`. Threats in the distractors: NX controls execution, not writes; CS:APP listings are optimised code, not `-O0`; and ASLR moves the whole stack, never the offsets inside a frame.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Code patterns; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "A canary trap, run here" and "Empirical (3): checksec-style inspection of a binary"

Q: In the Attack Lab you search the non-PIE target `rtarget` for return-oriented-programming gadgets in the output of `objdump -d`. Which statement about this method is correct?
- Only bytes that `objdump` lists as a `ret` at an instruction boundary end usable gadgets, and each gadget starts at a boundary `objdump` shows, so its listing already holds every gadget
- Gadgets must be whole functions ending in `ret`, since the processor faults when `ret` lands in the middle of a function; the function labels in `objdump` therefore list every gadget
- A gadget is any byte run ending in `c3` that decodes to useful code, even from inside a longer instruction; `objdump` decodes only from instruction starts, so decode suffixes yourself
- The `objdump` addresses are useless, since ASLR moves the text of every executable on each run; gadgets must be found at run time from a leaked pointer, whatever the build flags
<!-- YW5zOjI= -->
> Method: a gadget is defined by bytes, not by the compiler's instruction boundaries. x86-64 encodings are variable-length, so a suffix of one instruction can decode as different instructions; for example the bytes `48 89 c7 c3`, found inside a longer instruction, decode as `movq %rax, %rdi; ret`. `objdump` shows one decoding from each instruction start, so its listing under-reports gadgets, and the byte search has to be completed by hand (fixed 4-byte AArch64 encodings leave far fewer). Threat in the ASLR distractor: without PIE the text is loaded at its link-time address, so the `objdump` addresses are the run-time ones; ASLR randomises the stack, heap and libraries there. `ret` jumps anywhere without faulting.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Code patterns; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "Where gadgets come from: bytes inside other instructions" and "Return-oriented programming (in brief)"
