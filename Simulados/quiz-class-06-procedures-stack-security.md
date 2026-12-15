---
quiz: "Class 06 — Procedures, the stack and security: concepts"
tags:
  foundations: "Foundations: recursion under the protocol, measuring calls"
  calls-frames: "Calls, frames and objects"
  security: "Overflows and defences"
---

## foundations

Q: A loop runs `x = add1(x)` $10^8$ times, with `add1` (one `add`) in its own translation unit, in three builds: the add inlined, a direct `call add1`, and a call through a `volatile` function pointer. Three runs give about 0.4–0.6, 1.6–1.9 and 2.0–2.5 ns per iteration. Which reading of this benchmark is sound?
- A direct call costs about 1.4 ns on any x86-64 machine, so a function with ten calls per iteration is always about 14 ns slower than its inlined version and should be rewritten by hand
- The indirect build is slower because a function pointer forces the callee onto the stack; a site whose target changes on every call would cost the same, since the pointer load is the whole cost
- Calls cost about 1.1–1.4 ns more here, and the constant indirect target is perfectly predicted, so a polymorphic site costs more; what a call prevents, such as inlining, is not measured at all
- The inline build measures nothing, since gcc folds the loop to `x = N`; the difference between the direct and indirect builds is therefore the only call cost this benchmark can identify
<!-- YW5zOjI= -->
> Method: a dependency chain times latency of call + body + return, the empty `asm` keeps the inline loop a loop (so the inline cell is a real baseline), and the asm of each build is read to confirm one `call` per iteration. Sound reading: a direct call to a one-instruction function cost about 1.1–1.4 ns more per iteration in these runs, an indirect call 0.4–0.6 ns more again. Threats: the indirect target never changes, so the branch predictor gets it right every time and a polymorphic call site would cost more; frequency scaling spreads runs by up to 40%; one CPU, one compiler, Windows ABI. The biggest cost of a call, what it prevents (inlining, constant folding, vectorisation), is invisible to a micro-benchmark, so the "always 14 ns slower" extrapolation is unsupported.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Virtual dispatch); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Empirical (6): measuring call overhead — the method" and "Empirical (7): call overhead — results and threats"

Q: gcc `-O1` compiles `rfact(n)`, which returns `n <= 1 ? 1 : n * rfact(n - 1)`, to code that, past the base case, pushes `%rbx`, copies `n` into `%rbx`, calls `rfact(n - 1)`, multiplies `%rax` by `%rbx`, pops `%rbx` and returns. Why is this recursion correct?
- Each activation follows the ordinary protocol: the inner `rfact` is a callee that must return `%rbx` unchanged, so `n` is still there after the call; its push saves the outer `n`
- Each activation gets a fresh copy of the register file from the processor, which `call` saves and `ret` restores, so `n` in `%rbx` cannot be disturbed by the inner `rfact`
- `n` would survive in `%rdi` just as well, because a recursive call runs the same code, so it restores every argument register it changes; `%rbx` is used only to keep the stack aligned
- Recursion needs a frame pointer chain: `%rbx` holds the address of the caller's frame, and the inner call finds the outer `n` through it, which is also how gdb's `bt` walks the frames
<!-- YW5zOjA= -->
> Condition: recursion needs nothing new; every activation obeys the same register-saving rule. `n` must survive the inner call, so it is parked in callee-saved `%rbx`; the inner activation, being a callee, saves the outer `%rbx` (that is its `push`) and restores it before `ret`. Each non-base activation therefore adds 16 bytes (return address and one saved register), private state per call, in LIFO order. Without the rule the caller would have to spill `n` itself. The `%rdi` distractor is the classic pitfall: `%rdi` is caller-saved, and the inner call overwrites it with `n - 1`. The processor saves no register file on `call`, and gdb's `bt` walks frames with unwind tables, not `%rbp`. That `-O2` turns this into a loop is an optimisation, not a guarantee.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Recursion, System V AMD64); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Recursive procedures (CS:APP 3.7.6, Figure 3.35)" and "rfact(3): the stack at each depth (real addresses)"

## calls-frames

Q: What do the x86-64 `call f` and `ret` instructions do?
- `call` saves every callee-saved register and jumps; `ret` restores them and returns
- `call` stores the return address in a link register; `ret` jumps to that register
- `call` pushes the return address and jumps to `f`; `ret` pops it into `%rip`
- `call` reserves a new stack frame for `f`; `ret` frees the frame and the locals
<!-- YW5zOjI= -->
> On x86-64 the return address, the address of the instruction after the `call`, goes on the stack: `call` pushes it and jumps, `ret` pops it into the instruction pointer. Saving registers and reserving locals are done by ordinary instructions in the prologue. The link-register option describes AArch64, where `bl` puts the return address in `x30`.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return, AArch64 contrast); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Control transfer: call and ret (CS:APP 3.7.2)"

Q: What can go wrong if `%rsp` is not 16-byte aligned at a `call` instruction?
- A callee that uses aligned SSE instructions such as `movaps` can fault
- The `call` instruction itself faults, since it can only push to aligned slots
- The return address is truncated to its low bits and `ret` jumps to the wrong place
- Nothing on x86-64, since the hardware fixes the alignment during the call
<!-- YW5zOjA= -->
> The ABI requires 16-byte alignment at a call, so callees may store `%xmm` registers or 16-byte locals with instructions that need aligned memory; `movaps` on a misaligned address faults (for example inside `printf` with `double`s, called from hand-written asm). `call` itself has no alignment requirement and pushes a full 8-byte address, which is why the bug shows up later, inside the callee.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Call/return), Common pitfalls; CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Stack alignment: 16 bytes at every call" and "Pitfalls (2): offsets and alignment"

Q: Under System V, a leaf function keeps a small array at negative offsets from `%rsp` without ever moving `%rsp`. Why is that allowed, and only in a leaf?
- The 128 bytes below `%rsp` are scratch space that the kernel copies back after any interrupt, so every function may use them, leaf or not, as long as it stays below 128 bytes
- Memory below `%rsp` is never touched by anyone, so any function may use it freely; leaf functions use it only because they have no frame pointer to address their locals from
- Leaf functions run with interrupts disabled, so nothing can write below `%rsp` while they run; a non-leaf function re-enables interrupts at its first `call` and loses the area
- The 128-byte red zone below `%rsp` is not clobbered by signal handlers or the kernel, but a `call` pushes its return address right there, so only code that calls nothing may use it
<!-- YW5zOjM= -->
> Definition: the System V red zone is the 128 bytes below `%rsp`, which asynchronous events (signal handlers, the kernel) promise not to overwrite, so a leaf may use it without a `subq`/`addq`. A `call` would push its return address onto those bytes, so a non-leaf function must allocate its frame properly. Kernels compile with `-mno-red-zone`, because interrupts there arrive on the same stack; Windows x64 has no red zone at all. Nothing is copied back, and interrupts are not disabled in leaf code.
> Ref: rules/06_procedures-stack-security.md, Key concepts (System V AMD64); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "The red zone: leaf functions skip the subq" and "Stack frames: precise definitions"

Q: Where does an AArch64 call keep the return address, compared with x86-64?
- On the stack, as on x86-64, but the stack grows upward, so the address sits above the frame
- In the link register `x30`, set by `bl`; a non-leaf function saves `x30` on the stack itself
- In the frame pointer `x29`, which `bl` loads with the caller's address before jumping
- In a hardware shadow stack, so the address is never in memory a program can write to
<!-- YW5zOjE= -->
> AArch64's `bl` writes the return address into `x30` and `ret` jumps to it, so a leaf function never stores it. A non-leaf function must save `x30` itself, typically `stp x29, x30, [sp, #-16]!` in the prologue, and that saved copy is as exposed to an overflow as on x86-64, where `call` always pushes it. `x29` is the frame pointer, not the return address; a shadow stack is an add-on (Intel CET; pointer authentication on recent ARM cores signs the saved address instead).
> Ref: rules/06_procedures-stack-security.md, Key concepts (AArch64 contrast); CS:APP3e §3.7 *Procedures*; Aula/class-06 deck, "Contrast: AArch64 procedure linkage"

Q: In `struct C : A, B`, where `A` and `B` each have a virtual function and one 8-byte member, g++ compiles the conversion of a `C*` to `B*` as `leaq 16(%rdi)` plus a null test, and the B-in-C vtable slot for `C`'s override of `B::fb` points to a thunk. Why?
- The `B` part starts at offset 16, so the pointer moves by 16 and a null `C*` must stay null; a call through `B*` passes the B-part address, and the thunk subtracts 16 before entering `C::fb`
- The extra 16 bytes skip `C`'s own vptr and its type information, which sit in front of every object; the thunk checks the dynamic type of the object before it lets the call reach `C::fb`
- The `B` part starts at offset 16, so the pointer moves by 16; the null test protects the thunk, which would otherwise dereference a null `this` while loading the vptr of the `A` part
- Converting to a second base always copies it into a temporary 16 bytes away; the thunk copies the temporary back into the full `C` object after `C::fb` returns, so that the changes persist
<!-- YW5zOjM= -->
> Under multiple inheritance `C` contains a whole `A` at offset 0 and a whole `B` at 16, each with its own vptr, so a `B*` to a `C` object is the address plus 16, and the conversion must keep a null pointer null (a reference cannot be null, so `to_b_ref` is a plain `leaq`). A call through a `B*` passes `this` = address of the B part, but `C::fb` expects the start of the `C`, so the B-in-C vtable points to a thunk (`_ZThn16_...`) that adjusts `this` by $-16$ and jumps; for a tiny override gcc copies the body instead. Nothing is copied into temporaries, and no type check happens on the call path.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Virtual dispatch); CS:APP3e §3.7 *Procedures* to §3.11 *Floating-Point Code*; Aula/class-06 deck, "Multiple inheritance: the second base is not at offset 0" and "Thunks: fixing this on the way into an override"

## security

Q: With `-O2 -D_FORTIFY_SOURCE=2`, what happens to `strcpy(buf, s)` when `buf` is a local `char buf[8]`?
- gcc replaces it by an inline loop that stops after 8 bytes, silently truncating any longer string
- It becomes a call to `__strcpy_chk` with size 8, which refuses a copy that does not fit before writing
- A canary is placed after `buf`, and the copy is checked when the function executes its `ret`
- It is rejected at compile time with an error, because `strcpy` is removed from fortified code
<!-- YW5zOjE= -->
> With optimisation on, the fortified headers replace `strcpy`, `memcpy`, `sprintf` and friends by `__*_chk` variants that also receive the destination's size from `__builtin_object_size`. The check runs before the copy, so a 9-byte copy into `buf[8]` aborts with `buffer overflow detected` and no byte past `buf` changes. It works only where the compiler knows the size, never through an arbitrary pointer, and not in hand-written loops. The canary option describes the stack protector, which checks only at `ret`; nothing truncates silently.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Code patterns; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "Defence 4: _FORTIFY_SOURCE — checks at the call" and "The defences side by side"

Q: In CS:APP's `intlen`, with locals `long v` and `char buf[12]`, the unprotected build gives `v` a higher address than `buf`, while the `-fstack-protector` build gives `v` a lower one and places the canary at a higher address than `buf`. What does this reordering buy?
- An overrun writes upward from `buf`, so `v` below it is out of its path, and the canary between `buf` and the saved state detects a write that reaches them
- The reordering only aligns `v` to 8 bytes, which the protector needs in order to compare the canary with one load; it has no effect on what an overrun can reach
- An overrun writes downward from `buf`, so `v` placed below it is now checked by the canary on every store, and an overwrite of `v` aborts the program at once
- Placing `v` below `buf` makes `v` unreachable by any write through `buf`, including indexed writes, so the canary is needed only for the return address and saved registers
<!-- YW5zOjA= -->
> The stack protector does two things: it inserts a canary and it sorts locals, putting character buffers next to the canary and scalars below them. Since overruns run toward higher addresses, an unprotected `v` above `buf` is corrupted before anything notices; a protected `v` below `buf` is out of a linear overrun's path, and the canary guards the saved state. The "unreachable by any write" option overstates it: an attacker-chosen negative index still reaches `v`. Canaries are checked at `ret`, never on each store.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Defences), Common pitfalls; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "Worked example 7: answer, and the same rule on this compiler" and "Worked example 7: where the protector puts things — problem"

Q: CS:APP's `echo` (`char buf[8]` filled by `gets`) is built without a stack protector, and `buf` sits directly below the saved `%rbx`. Lines of 8 to 15 characters are echoed and the program returns normally. What does that show?
- Nothing was overwritten: `gets` stops at the size of `buf` unless the line is longer than 15 characters
- The extra bytes landed in unused padding, which is why compilers add padding above every array
- The caller's saved `%rbx` was silently overwritten; no crash does not mean no overflow
- The return address absorbed the extra bytes, but `ret` ignores its low bytes, so control was safe
<!-- YW5zOjI= -->
> `gets` writes until the newline, whatever the size of `buf`; here the bytes past `buf[7]` overwrite the saved `%rbx` that `echo` restores for `main`. `main` did not need that register afterwards, so the run "works", although the caller's state is corrupted; at 16 characters the `'\0'` reaches the return address and the program crashes. Absence of a crash is not absence of the bug, which is why testing is paired with AddressSanitizer and fuzzing. In CS:APP's own build the bytes do land in unused space first, but that layout is one compiler's choice, not a rule.
> Ref: rules/06_procedures-stack-security.md, Key concepts (Buffer overflow), Common pitfalls; CS:APP3e §3.10 *Combining Control and Data in Machine-Level Programs*; Aula/class-06 deck, "The same echo on this compiler, and what it does" and "Pitfalls (4): security myths"
