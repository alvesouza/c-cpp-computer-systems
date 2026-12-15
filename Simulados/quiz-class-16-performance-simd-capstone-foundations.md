---
quiz: "Class 16 — Capstone: performance engineering and SIMD: foundations"
tags:
  foundations: "Foundations: CPE bounds and the roofline"
  formal-setup: "Formal setup: the out-of-order core and optimization blockers"
  conditions: "Conditions: vectorization and correct intrinsics"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: Amdahl's law and bit hacks"
  empirics: "Measuring and reading performance evidence"
---

## foundations

Q: A loop sums a `double` array with $k$ independent accumulators. Floating-point add has latency $L$ cycles, and the adders can start $C$ independent adds per cycle; loads always hit in L1. Which lower bound on cycles per element (CPE), and which legality condition, are correct?
- CPE $\ge \max(L/k,\ 1/C)$: $k$ chains each advance once per $L$ cycles and overlap until the adders saturate; for `double` the compiler may not do it unasked, as it changes rounding
- CPE $\ge L/k$ for every $k$: $k$ chains each advance once per $L$ cycles and overlap without any limit; the compiler would do the same at -O2, since `double` addition is associative
- CPE $\ge \max(L,\ k/C)$: each add still waits $L$ cycles for its predecessor, and more chains only add pressure on the adders; the rounding is unchanged, since each chain sums in order
- CPE $\ge \min(L/k,\ 1/C)$: $k$ chains each advance once per $L$ cycles, and the looser of the two limits wins; for `double` the compiler may not do it unasked, as it changes rounding
<!-- YW5zOjA= -->
> Definition: the latency bound comes from the critical path. With one accumulator every add depends on the previous one, so CPE $\ge L$; with $k$ independent chains each still advances once per $L$ cycles, but $k$ of them overlap in the pipelined adder, giving $L/k$. The throughput bound comes from the units: at most $C$ adds start per cycle, so CPE $\ge 1/C$. Both hold at once, hence the max; more accumulators help only until $L/k$ falls to $1/C$. Condition: splitting the sum reassociates it, and floating-point addition is not associative, so the compiler will not do it for `double` without permission (it may for integers); the programmer's rewrite changes the last bits of the result.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (CPE, Breaking dependency chains), Code patterns; CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.7 *Understanding Modern Processors*, §5.9 *Enhancing Parallelism*); Aula/class-16 deck, "Proposition: the two lower bounds on CPE" and "Proposition: how many accumulators?"

Q: The roofline model uses the peak compute rate $\pi$, the memory bandwidth $\beta$ and a kernel's arithmetic intensity $I$ (flops per byte moved to or from memory). Which statement correctly connects the bound, the ridge point and the outcome for a large `float` saxpy, where $I = 1/6$?
- $P = \max(\pi, \beta I)$, with the ridge at $I^* = \beta/\pi$; saxpy sits right of the ridge on current machines, so AVX2 and FMA raise its speed by up to $8\times$ on large arrays
- $P = \min(\pi, \beta I)$, with the ridge at $I^* = \beta/\pi$; saxpy sits right of the ridge on current machines, so it is compute-bound and FMA halves its run time on large arrays
- $P = \min(\pi, \beta I)$, with the ridge at $I^* = \pi/\beta$; saxpy sits left of the ridge, so once its arrays exceed the caches no vector code lifts it above $\beta/6$
- $P = \min(\pi, \beta I)$, with the ridge at $I^* = \pi/\beta$; saxpy sits left of the ridge, so it is memory-bound, and AVX2 lifts it to $\pi$ by moving 8 floats per load
<!-- YW5zOjI= -->
> Definition: attainable performance is capped both by the arithmetic units, $\pi$, and by how fast operands arrive, $\beta I$; the cap is the smaller, $P = \min(\pi, \beta I)$. Condition: the two caps meet where $\beta I = \pi$, so the ridge is $I^* = \pi/\beta$; a kernel with $I < I^*$ is memory-bound. Result for saxpy: 2 flops per element against 12 bytes (read $x_i$, read and write $y_i$), $I = 1/6$, far left of any current ridge, so $P \le \beta/6$. SIMD and FMA raise $\pi$, which is not the binding cap; wider loads move the same bytes per flop. Only reducing bytes moved (reuse, blocking, smaller types) moves a memory-bound kernel up.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (SIMD); Hennessy & Patterson 6e Ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*; Aula/class-16 deck, "The roofline model: definitions (H&P 6e 4.3)" and "Roofline arithmetic: where kernels sit"

## formal-setup

Q: CS:APP models a modern core and characterises each operation by a latency and an issue time. Which description of the execution model and of the two quantities is correct?
- Instructions issue, execute and retire in program order; latency is the minimum cycles between independent operations on one unit, and issue time the cycles from start to result
- Instructions issue in order, execute once their operands are ready, and retire in order; latency is the cycles from start to result, and issue time the minimum gap between independent operations
- Instructions issue in any order, execute once their operands are ready, and retire in any order; latency is the cycles from start to result, and issue time the minimum gap between independent operations
- Instructions issue in order, execute once their operands are ready, and retire in order; latency is the minimum gap between independent operations, and issue time the cycles from start to result
<!-- YW5zOjE= -->
> Definition: the front end issues instructions in program order, the out-of-order engine executes each as soon as its operands and a unit are ready, and retirement commits results in program order, which keeps exceptions and mispredictions precise. Latency is the time from an operation's start to its result, which is what a dependent operation waits for; issue time is the minimum number of cycles between two independent operations on the same pipelined unit (1 for a fully pipelined unit). That split is what produces two bounds: dependent chains pay latency, independent work pays issue time divided by the number of units. In-order retirement is required, and swapping the two definitions inverts which bound each one sets.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (CPE); CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.7 *Understanding Modern Processors*); Aula/class-16 deck, "Inside the out-of-order core (CS:APP 5.7)" and "Latency, issue time, capacity"

Q: `twiddle1(xp, yp)` runs `*xp += *yp; *xp += *yp;` and `twiddle2(xp, yp)` runs `*xp += 2 * *yp;` on `long` pointers. When may the compiler not turn twiddle1 into twiddle2, and what removes the obstacle?
- Never: the two agree on every input, and the compiler declines only because it cannot see the caller; inlining both into one translation unit lets it merge them
- When the add of `*yp` could overflow: doubling first moves the overflow, so the compiler keeps two adds; compiling with -fwrapv removes the obstacle entirely
- When `xp` and `yp` may be equal: then twiddle1 quadruples `*xp` and twiddle2 doubles it; declaring both pointers `restrict` promises that they differ
- When `xp` and `yp` may be equal: then twiddle1 quadruples `*xp` and twiddle2 triples it; declaring both pointers `restrict` promises that they never overlap
<!-- YW5zOjM= -->
> Definition: memory aliasing means two pointers may name the same object, so a store through one may change what a load through the other returns. A compiler may only apply a transformation that is correct for every input it cannot rule out. With $\texttt{xp} = \texttt{yp}$ and value $v$, twiddle1 gives $2v$ then $4v$, while twiddle2 gives $v + 2v = 3v$, so the merge is illegal. `restrict` (C99; `__restrict` in GCC and Clang C++) promises no overlap, and breaking that promise is undefined behaviour. Signed overflow is already undefined, so the compiler may assume it does not happen; it is not the blocker. Seeing the caller helps only if it proves the pointers differ.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Memory aliasing); CS:APP3e Ch. 5 *Optimizing Program Performance*; Aula/class-16 deck, "Memory aliasing and side effects (CS:APP 5.1)"

## conditions

Q: gcc 15.2 at -O3 -mavx2 -mfma, with no floating-point flags, reports "loop vectorized using 32 byte vectors" for a `restrict` saxpy loop and for a `double` sum `s += a[i]`, and "couldn't vectorize loop" for the prefix sum `a[i] += a[i-1]`. Which reading of the three reports, against the vectorizer's conditions, is correct?
- All three match the conditions: saxpy and the sum run 4 to 8 lanes in parallel, and the prefix sum fails only because `a` lacks `restrict`, which would let it vectorize
- saxpy meets the conditions; the prefix sum carries a dependency between iterations; the sum keeps source order, scalar adds on one chain, as reassociating needs -ffast-math
- saxpy meets the conditions; the prefix sum carries a dependency between iterations; the sum runs as four lane-wise partial sums, legal here as the rounding stays exactly the same
- saxpy vectorized only because its arrays happen to be 32-byte aligned; the prefix sum carries a dependency between iterations; the sum runs as four lane-wise partial sums
<!-- YW5zOjE= -->
> Conditions: the vectorizer needs a countable loop, no aliasing it cannot rule out (or a run-time overlap check), and no dependency between iterations except a reduction it is allowed to reorder. saxpy meets them, and alignment is not required, since unaligned vector loads exist. The prefix sum reads the value the previous iteration wrote, so iterations cannot run side by side; `restrict` cannot help with a single array. The `double` sum is the trap: the report says vectorized, but the assembly shows four scalar `vaddsd` into one register, an in-order (fold-left) reduction with the loads batched and the critical path unchanged. Lane-wise partial sums (`vaddpd`) reassociate the additions and change the rounding, so gcc emits them only with `-ffast-math`, `-fassociative-math` or an OpenMP `simd reduction`. Read the assembly, not only the report.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (SIMD), Common pitfalls; Hennessy & Patterson 6e Ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*; Aula/class-16 deck, "What the vectorizer reports (real gcc 15.2, -O3 -mavx2 -mfma)" and "Pitfalls: compiling"

Q: An AVX2 and FMA saxpy processes 8 floats per iteration with `_mm256_loadu_ps`, `_mm256_fmadd_ps` and `_mm256_storeu_ps`, built with -mavx2 -mfma. Which list of conditions it needs in order to be correct is right?
- A scalar tail for the last n mod 8 elements, a run-time check that the CPU has AVX2 and FMA before calling it, and a test against scalar code with a tolerance
- A scalar tail for the last n mod 8 elements, 32-byte alignment of both arrays for the loadu loads, and a test that demands results bit-identical with scalar code
- No tail, since the loop bound rounds n up to a multiple of 8; a run-time check that the CPU has AVX2 and FMA; and a test against scalar code with a tolerance
- A scalar tail for the last n mod 8 elements, nothing at run time, as -mavx2 -mfma binaries fall back by themselves on older CPUs, and a tolerance-based test
<!-- YW5zOjA= -->
> Conditions: the vector loop covers only whole groups of 8, so the remaining n mod 8 elements need a scalar tail, and forgetting it is the classic SIMD bug; rounding the bound up instead reads and writes past the arrays. The binary contains AVX2 and FMA instructions, which raise an illegal-instruction fault on a CPU without them, so the caller dispatches at run time (`__builtin_cpu_supports`) to a scalar version. FMA rounds once where scalar `a*x + y` may round twice, so results can differ in the last bit and the test must use a tolerance. The `loadu` and `storeu` forms accept any alignment; only `_mm256_load_ps` needs 32 bytes.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Intrinsics), Code patterns, Common pitfalls; Kusswurm *Modern X86 Assembly Language Programming* Ch. 4–16; Aula/class-16 deck, "Intrinsics: AVX2 + FMA saxpy" and "Using intrinsics safely"

## assumptions

Q: A team considers enabling -ffast-math so that gcc vectorizes a `float` sum. What does the flag let the compiler assume, what does that buy, and what can break?
- It assumes only that rounding differences are acceptable; it buys vectorized reductions, and nothing else can break, since NaN and infinity handling stays IEEE-exact
- It assumes the hardware has FMA units; it buys fused multiply-adds, and nothing else changes, since float reductions vectorize at -O3 without any flag anyway
- It assumes the data are aligned to the vector width; it buys aligned loads in place of unaligned ones, and it breaks only on misaligned inputs, which crash
- It assumes reassociation is acceptable and no NaNs or infinities occur; it buys vectorized reductions, and can break code that tests for NaN or relies on IEEE rounding
<!-- YW5zOjM= -->
> Assumptions: -ffast-math bundles several, including that floating-point operations may be reassociated and that NaNs and infinities never occur. What it buys: the compiler may split a reduction into lane-wise partial sums and keep multiple accumulators, which is how the float sum vectorizes. What breaks: the result changes in its rounding, and code that checks `isnan` or relies on infinities can be compiled away or misbehave, which is why the course says to use it knowingly, not everywhere. The narrower `-fassociative-math` or an OpenMP `simd reduction` buy the reduction without the NaN assumption. Alignment and FMA availability come from other flags and code, not from this one.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (SIMD), Common pitfalls; CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.9 *Enhancing Parallelism*); Aula/class-16 deck, "Floating point: the compiler may not reassociate" and "Pitfalls: compiling"

Q: A CPE analysis predicts that `sum4`, which keeps four accumulators, sums a `double` array up to four times faster than `sum1`, which keeps one, and it treats every load as an L1 hit. What does that assumption buy, and what happens when the array is far larger than the caches?
- It buys nothing, since loads are never on the critical path; for a large array both versions keep the same ratio, as the add chain still alone decides the speed
- It lets the adders' latency and throughput set the bounds; for a large array memory bandwidth caps `sum4` first, so the gain from extra accumulators shrinks
- It lets the adders' latency and throughput set the bounds; for a large array the gap grows, since four accumulators issue four times as many loads per cycle
- It lets the adders' latency and throughput set the bounds; for a large array `sum1` beats `sum4`, since a single chain uses fewer registers and so fewer cache lines
<!-- YW5zOjE= -->
> Assumption: with every load an L1 hit, loads cost little and the arithmetic units alone set the latency and throughput bounds, which is what makes the four-chain prediction possible. What breaks: once the array streams from DRAM, each element costs 8 bytes of bandwidth, and that cap, $\beta I$ in roofline terms, binds before the adders do. `sum4` approaches it first and loses most of its advantage, while `sum1`, still held back by its add chain, loses less. Both versions read the same bytes, so extra accumulators do not create bandwidth; the load addresses never depend on the sum, so out-of-order execution already overlaps them in either version. Register count does not change the cache lines read.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (CPE, Breaking dependency chains); CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.7 *Understanding Modern Processors*); Aula/class-16 deck, "The hardware sets the floor" and "Breaking the dependency chain"

## formal-results

Q: A fraction $\alpha$ of a program's run time is sped up by a factor $k$. Which statement of Amdahl's law, with its hypotheses, is correct and complete?
- $S = 1/((1-\alpha) + \alpha/k)$, with $\alpha$ the fraction of the optimized program's run time; so a part taking 2% of the new profile caps any further gain at 2%
- $S = 1/((1-\alpha) + \alpha/k)$, with $\alpha$ the fraction of the original run time and the rest unchanged; so $S < 1/(1-\alpha)$ for every finite $k$, if $\alpha > 0$
- $S = (1-\alpha) + \alpha k$, with $\alpha$ the fraction of the original run time and the rest unchanged; so $S$ grows without bound as $k$ grows, whatever $\alpha$ is
- $S = 1/(\alpha + (1-\alpha)/k)$, with $\alpha$ the fraction of the original run time and the rest unchanged; so $S < 1/\alpha$ for every finite $k$, if $\alpha > 0$
<!-- YW5zOjE= -->
> Result: with the original time normalised to 1, the new time is $(1-\alpha) + \alpha/k$, so $S = 1/((1-\alpha) + \alpha/k)$, which stays below $1/(1-\alpha)$ for every finite $k$ and tends to it as $k \to \infty$. Hypotheses: $\alpha$ is measured on the original program, and the change leaves the other $1-\alpha$ untouched; a change that also slows the rest (cache pollution, a larger binary) voids the formula. The consequence the course draws: profile first, since code taking 2% of the run can give at most about 2%. Swapping $\alpha$ and $1-\alpha$ applies the speedup to the wrong part, and the linear form ignores the part left unchanged.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Amdahl's law), Common pitfalls; CS:APP3e §1.9; Aula/class-16 deck, "Speedup and Amdahl's law (CS:APP 1.9.1)" and "Pitfalls: measuring"

Q: Which statement of two bit hacks, the power-of-two test built on `x & (x - 1)` for an unsigned `x` and the branchless `min(x, y)` computed as `y ^ ((x ^ y) & -(x < y))` for `int`, is correct and complete?
- `x & (x - 1)` clears the highest set bit, so `!(x & (x - 1))` alone tests for a power of two, 0 included; the min trick works since `-(x < y)` is all ones or all zeros
- `x & (x - 1)` clears the lowest set bit, so `!(x & (x - 1))` alone tests for a power of two, 0 included; the min trick works since `-(x < y)` is 1 or 0, a plain multiplier
- `x & (x - 1)` clears the lowest set bit, so `x && !(x & (x - 1))` tests for a power of two; the min trick works only for non-negative ints, since `-(x < y)` overflows
- `x & (x - 1)` clears the lowest set bit, so `x && !(x & (x - 1))` tests for a power of two; the min trick works for all ints, since `-(x < y)` is all ones or all zeros
<!-- YW5zOjM= -->
> Result and hypotheses: subtracting 1 flips the lowest set bit and every 0 below it, so `x & (x - 1)` clears exactly the lowest set bit; it is 0 iff `x` has at most one set bit, which includes `x == 0`, so the hypothesis $x \neq 0$ is needed and supplied by the `x &&` guard. For the min, `x < y` is 0 or 1 and its negation is 0 or $-1$, i.e. all zeros or all ones; masking `x ^ y` with it gives `x ^ y` or 0, and XOR with `y` yields `x` or `y`. No arithmetic on the values themselves takes place, so it holds for every `int`, negatives included. The course adds a check: compare with what the compiler already emits, often a `cmov` or one instruction.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Bentley's rules / bit hacks); Warren *Hacker's Delight* 2e Ch. 2 *Basics*; Aula/class-16 deck, "Bentley's rules and bit hacks (MIT 6.172 L2–L3)"

## empirics

Q: A harness calls a kernel once untimed, then times 31 calls with `std::chrono::steady_clock` and returns the median, and each result passes through an empty `asm volatile` with a memory clobber. What does each element guard against?
- The untimed call warms caches and takes first-touch page faults; the median resists outliers from interrupts and other processes; the asm sink keeps the compiler from deleting the kernel
- The untimed call measures the clock's own overhead, later subtracted; the median removes frequency scaling, which then needs no other control; the asm sink fences the stores for other cores
- The untimed call warms caches and takes first-touch page faults; the median equals the mean on a quiet machine, so it only saves a division; the asm sink stops the CPU reordering loads
- The untimed call trains the branch predictor so that no branch mispredicts later; the median resists outliers from interrupts and other processes; the asm sink forces the kernel to -O0
<!-- YW5zOjA= -->
> Method: the first call pays one-time costs (cold caches, page faults on first touch, lazy binding) that the steady state does not, so it is excluded. Repeated timings have a skewed distribution with occasional large outliers from interrupts, other processes or migrations; the median resists them, and the spread is reported beside it. The empty `asm volatile` that takes the result as an input makes the value observable, so the compiler cannot delete the computation as dead code; it emits no instruction and no fence and does not change the optimization level. Frequency scaling and turbo still need control: pin the thread, state the CPU, compiler and flags, and compare ratios on one machine.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Measurement), Common pitfalls; Andrist & Sehr *C++ High Performance* 2e Ch. 3 *Analyzing and Measuring Performance*; Aula/class-16 deck, "Measure first: methodology" and "A minimal timing harness"

Q: A student wants evidence for three claims about a hot loop: gcc vectorized it, its time goes to mispredicted branches, and it is the top function in the profile. Which choice of tools gives that evidence?
- `perf record` output for vectorization, the `-fopt-info-vec` report for branch misses, `perf stat` for the hot function; all three also run under MinGW on Windows
- The `-fopt-info-vec` report for vectorization, `perf stat -e branch-misses` for branches, `strace -c` for the hot function; on Windows use WSL2 or a Linux VM
- The `-fopt-info-vec` report or the assembly for vectorization, `perf stat -e branch-misses` for branches, `perf record` for the hot function; on Windows use WSL2 or a VM
- The -O3 flag itself for vectorization, `perf stat -e cycles` for branches, `perf record` for the hot function; on Windows use WSL2 or a Linux VM, as perf needs Linux
<!-- YW5zOjI= -->
> Method: vectorization is a compile-time fact, so the evidence is the compiler's report (`-fopt-info-vec-optimized` and `-missed` in gcc, `-Rpass=loop-vectorize` in clang) or the assembly read in Compiler Explorer, never the flag alone: -O3 tries and may fail. Branch cost is a run-time fact read from hardware counters, `branches` and `branch-misses` in `perf stat`; cycles alone cannot say where they went. Where time goes is a sampling profile, `perf record` then `perf report`. `strace -c` counts system calls, not hot functions. perf is a Linux tool, so on Windows the course uses WSL2 (support varies), a Linux VM or a vendor profiler.
> Ref: rules/16_performance-simd-capstone.md, Learning goals, Code patterns, Common pitfalls; Bakhvalov *Performance Analysis and Tuning on Modern CPUs* 2e Ch. 5 *Performance Analysis Approaches*; Aula/class-16 deck, "Profile: perf and the top-down method (Linux; described)" and "What the vectorizer reports (real gcc 15.2, -O3 -mavx2 -mfma)"
