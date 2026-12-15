---
quiz: "Class 16 — Capstone: performance engineering and SIMD: concepts"
tags:
  foundations: "Foundations: CPE as a measured slope and the critical path"
  measure: "Measurement and profiling"
  compiler: "What compilers can and cannot do"
  machine: "Branches, SIMD, caches and portability"
---

## foundations

Q: CS:APP measures a loop's cost in cycles per element (CPE), and the course's programs read the x86 time-stamp counter (`__rdtsc`) to get it. Which statement of the definition, and of what the measurement must account for, is correct?
- CPE is total cycles divided by $n$ at any size, fixed overhead included; the TSC ticks once per core cycle, so ticks per element give the CPE directly, with no calibration
- CPE is the time in nanoseconds per element; the TSC is used only because it is cheaper to read than `steady_clock`, and turbo is absorbed by taking the median of many runs
- CPE is the slope $c_1$ of a run time $T(n) = c_0 + c_1 n$ in cycles; the TSC ticks at a fixed reference rate, not the core clock, so ticks are converted with a calibrated ratio
- CPE is the slope $c_1$ of a run time $T(n) = c_0 + c_1 n$ in cycles; the TSC counts retired instructions, so ticks per element must be divided by the instructions per cycle
<!-- YW5zOjI= -->
> Definition: CPE is the per-element slope $c_1$, which separates the work done per element from the fixed setup $c_0$, so loop variants compare independently of $n$. It is counted in core cycles because the clock frequency varies with turbo and temperature. Measurement assumption: the TSC ticks at a fixed reference rate that is not the core clock, so the programs calibrate it against a loop of known cost (a dependent chain of integer adds, 1 cycle each) and convert ticks to core cycles; the calibration printed 1.089 and 1.003 ticks per core cycle in two programs of one session.
> The tempting first answer breaks twice: dividing total time by $n$ keeps $c_0$ in the figure for small $n$, and reading TSC ticks as core cycles is a listed measuring pitfall.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (CPE, Measurement); CS:APP3e Ch. 5 *Optimizing Program Performance*; Aula/class-16 deck, "Cycles per element (CS:APP 5.2)" and "Measuring CPE with the time-stamp counter"

Q: CS:APP's `poly` evaluates a degree-$n$ polynomial with $2n$ multiplications and $n$ additions, updating `xpwr = x * xpwr` and `result += a[i] * xpwr`; Horner's `polyh` uses $n$ of each, with `result = a[i] + x * result`. With multiply latency $L_\times$ and add latency $L_+$, which statement of their latency bounds on CPE is correct?
- `poly` has two separate loop-carried chains, so its CPE bound is $\max(L_\times, L_+)$; `polyh` puts a multiply and an add on one chain, so its bound is $L_\times + L_+$
- `poly` does twice as many multiplications, so its CPE bound is $2L_\times + L_+$; `polyh` does one of each per element, so its bound is $L_\times + L_+$, below `poly`'s
- `poly` has two separate loop-carried chains, so its CPE bound is $L_\times + L_+$; `polyh` has a single chain, so its bound is $\max(L_\times, L_+)$, making it the faster
- Both have the bound $\max(L_\times, L_+)$, since the out-of-order core overlaps any multiply with any add; `poly` is slower only because it issues more instructions
<!-- YW5zOjA= -->
> Result from the data-flow graph: in `poly`, `xpwr` forms one chain of multiplies and `result` one chain of adds; the product `a[i] * xpwr` hangs off the first chain but feeds no later `xpwr`, so it overlaps on the pipelined units and the slower chain sets the bound, $\max(L_\times, L_+)$. In `polyh` the multiply needs the previous `result` and the add needs the product, so both sit on one chain: $L_\times + L_+$. CS:APP measures 5.00 and 8.00 on its reference machine, and the deck's machine showed the same 2:1 ratio.
> The operation-count answer is the tempting one: `poly` does more work, yet runs faster, because the critical path, not the number of operations, sets the time.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (CPE); CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.7 *Understanding Modern Processors*); Aula/class-16 deck, "Worked example 2: the two data-flow graphs" and "Worked example 2: answer and interpretation"

## measure

Q: Two versions of a kernel are each timed 31 times on the same machine. Version B's median is 3% below version A's, and each version's min–max spread is about 6% of its median. What does the course's measurement standard let you report?
- B is 3% faster, since the median already removes the noise, so any gap between two medians is a real effect worth reporting
- B is about 6% faster, since the spread adds to the gap between the medians and shows the size of the effect at its best runs
- B is faster only if its minimum is lower too, since the minimum is the least-disturbed run and decides every comparison
- No difference is established, since the gap lies inside the spread; report both medians, the spreads and the conditions
<!-- YW5zOjM= -->
> Two versions differ only if the difference exceeds the spread, and single-digit-percent differences are suspect anyway, since code and data alignment alone can move them. A result is reported with its location (median), its spread and its conditions: CPU, compiler and flags, input size, cache state.
> The median resists outliers, but it does not make a 3% gap significant when runs vary by 6%; the minimum is the right location only for very short kernels, and it does not settle a comparison either.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Measurement), Common pitfalls; Andrist & Sehr *C++ High Performance* 2e Ch. 3 *Analyzing and Measuring Performance*; Aula/class-16 deck, "Measurement: definitions you will report" and "Threats, and how to control each"

Q: The top-down method (Yasin, Intel), reported by `perf stat --topdown` on supported CPUs, splits a program's pipeline issue slots into four level-1 classes. Which four?
- Compute bound, memory bound, I/O bound and synchronization bound
- Retiring, bad speculation, front-end bound and back-end bound
- User time, kernel time, idle time and interrupt-handling time
- L1 hits, L2 hits, last-level-cache hits and DRAM accesses
<!-- YW5zOjE= -->
> Each issue slot either retires useful work, is wasted on bad speculation (work thrown away after a mispredicted branch), or stalls because the front end delivers no micro-ops or the back end cannot accept them; back-end bound then splits into memory and core at the next level.
> Compute versus memory is the roofline's question, and in top-down it appears only as a level-2 split of back-end bound.
> Ref: rules/16_performance-simd-capstone.md, Learning goals, Code patterns; Bakhvalov *Performance Analysis and Tuning on Modern CPUs* 2e Ch. 5 *Performance Analysis Approaches*; Aula/class-16 deck, "Profile: perf and the top-down method (Linux; described)"

## compiler

Q: In `for (size_t i = 0; i < strlen(s); i++)` whose body may lower-case `s[i]`, g++ -O2 still calls `strlen` on every iteration. Why does the compiler not hoist the call out of the loop?
- `strlen` is a library call, and the compiler never moves a call to a standard function across a loop boundary
- Hoisting would change the result for strings longer than the cache, so the compiler waits for a run-time profile
- The loop writes to `s`, and the compiler cannot prove that those stores leave the terminating zero in place
- The loop index is unsigned, so the comparison could wrap around and the length must be rechecked each time
<!-- YW5zOjI= -->
> `strlen(s)` reads `s`, and the body stores to `s[i]`; to hoist the call the compiler would have to prove that no store creates or removes the terminating zero, which it cannot. Hoisting by hand (`size_t len = strlen(s);` before the loop, CS:APP's `lower2`) turns $O(n^2)$ into $O(n)$, a slowdown invisible on short test strings.
> Compilers do treat `strlen` as a known function; the obstacle is the stores in the loop, not the call itself.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Memory aliasing); CS:APP3e Ch. 5 *Optimizing Program Performance*; Aula/class-16 deck, "The compiler is the first optimizer — with limits (real g++ 15.2 -O2)" and "Loop-invariant code motion, by hand"

Q: The same `saxpy` loop `y[i] = a * x[i] + y[i]`, compiled by gcc 15.2 at -O3 -mavx2 -mfma, uses separate `vmulps` and `vaddps` under -std=c17 but one `vfmadd213ps` under -std=gnu17. What explains the difference, and what follows for benchmarks?
- ISO mode keeps `a*x + y` as two rounded operations, while GNU mode contracts it into an FMA that rounds once (`-ffp-contract`); results may differ in the last bits, so record the mode
- ISO mode forbids the FMA instructions that -mfma enables, while GNU mode allows them (`-mfma` itself); results are bit-identical either way, so the mode need not be recorded
- ISO mode vectorizes with 16-byte vectors only, while GNU mode allows 32-byte ones (`-mavx2`); the FMA is a by-product, so results and speed differ only through vector width
- ISO mode requires `restrict` before contracting, while GNU mode assumes no aliasing (`-fstrict-aliasing`); results stay identical, but GNU builds may break overlapping pointers
<!-- YW5zOjA= -->
> Fusing `a*x + y` into one FMA rounds once instead of twice, which can change results, so ISO C mode does not contract by default (`-ffp-contract=off`) and GNU mode does (`fast`). Same source, same -O3, different instructions and possibly different last bits: the language mode belongs in the recorded build conditions next to `-march` and `-ffast-math`.
> The -mfma answer is tempting, but both builds had FMA enabled; the language mode decided whether the compiler was allowed to use it here. An explicit `_mm256_fmadd_ps` intrinsic does not depend on this setting.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (SIMD, Intrinsics); Hennessy & Patterson 6e Ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*; Aula/class-16 deck, "FMA contraction depends on the language mode (real gcc 15.2)" and "Pitfalls: compiling"

## machine

Q: When does replacing a branch with a `cmov` or an arithmetic mask tend to help?
- When the branch is almost always taken and predicts very well
- When both sides of the branch call expensive, opaque functions
- When the branch depends on random data and mispredicts often
- When the loop body is small enough to fit in the micro-op cache
<!-- YW5zOjI= -->
> A mispredict flushes the work issued after it, many cycles on a deep pipeline; branch-free code does both sides' work every time but never mispredicts, which wins when the branch is unpredictable, as in a merge step on random input. On sorted data the branch predicts well and the branchy version can win.
> A well-predicted branch is nearly free, so branch-free code there only adds work; with expensive sides, computing both hurts. Check what the compiler already emits before hand-writing masks.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Branch prediction); CS:APP3e Ch. 5 *Optimizing Program Performance*; Aula/class-16 deck, "Branches: predict or avoid"

Q: Which pairing of SIMD extension and register width is correct?
- SSE 64-bit `xmm`, AVX2 128-bit `ymm`, AVX-512 256-bit `zmm`, NEON 64-bit
- SSE 128-bit `xmm`, AVX2 256-bit `ymm`, AVX-512 512-bit `zmm`, NEON 128-bit
- SSE 128-bit `xmm`, AVX2 512-bit `ymm`, AVX-512 1024-bit `zmm`, NEON 256-bit
- SSE 256-bit `xmm`, AVX2 256-bit `ymm`, AVX-512 512-bit `zmm`, NEON 128-bit
<!-- YW5zOjE= -->
> `xmm` registers are 128 bits (4 floats), `ymm` 256 (8 floats or 4 doubles), `zmm` 512 with mask registers; AArch64 NEON is 128 bits.
> AVX already had 256-bit `ymm` registers; AVX2 added 256-bit integer operations and gathers, and 512 bits is AVX-512's step.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (SIMD); Hennessy & Patterson 6e Ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*; Aula/class-16 deck, "SIMD: one instruction, many lanes"

Q: A program built with `-march=native` on a new AVX-512 machine crashes when run on an older CPU. Why?
- It links against a newer libc, which the loader rejects before main even starts
- It assumes a 64-byte stack alignment that the older calling convention lacks
- It uses more vector registers than the old CPU has, which overflows the stack
- It uses instructions the old CPU lacks, which fault as illegal instructions
<!-- YW5zOjM= -->
> `-march=native` lets the compiler use every extension of the build machine; on a CPU without them the first such instruction faults. Ship a portable baseline and dispatch at run time, with `__builtin_cpu_supports("avx2")` or functions compiled with `__attribute__((target("avx2,fma")))`.
> The ABI and libc do not change with `-march`; only the instruction set does.
> Ref: rules/16_performance-simd-capstone.md, Key concepts (Intrinsics), Common pitfalls; Kusswurm *Modern X86 Assembly Language Programming* Ch. 4–16; Aula/class-16 deck, "Using intrinsics safely" and "Pitfalls: compiling"

Q: MIT 6.172's matrix multiply on row-major $n \times n$ arrays goes from loop order `i, j, k` to `i, k, j`; the flop count stays $2n^3$, yet the run gets much faster. Why?
- The `i, k, j` order performs fewer multiplications per output element, since each `A[i][k]` is reused across a whole row, which removes one of the three loops
- In `i, j, k` the inner loop walks `B` down a column, a full row apart, touching a new cache line per step; in `i, k, j` every inner access is stride 1
- In `i, j, k` each inner step writes `C[i][j]` back to memory, while `i, k, j` keeps the whole row of `C` in registers, so its inner loop performs no stores
- The `i, k, j` order lets the compiler prove that `A`, `B` and `C` never alias, so it can skip reloads; the cache behaviour of both loop orders is the same
<!-- YW5zOjE= -->
> With `i, k, j` the inner loop runs `C[i][j] += A[i][k] * B[k][j]` over `j`: `B` and `C` are read along rows, stride 1, and `A[i][k]` is invariant, so each cache line fetched is used fully. In `i, j, k` the inner loop reads `B[k][j]` down a column, one new line per element. The algorithm and its $2n^3$ flops are unchanged; only the access order, and so the cache behaviour, differs.
> The flop-count answer is wrong: interchange reorders the same multiply-adds, it does not remove any. The later steps of the progression (flags, threads, tiling, vectorization) likewise change only how the machine is used.
> Ref: rules/16_performance-simd-capstone.md, Model course (MIT 6.172 L1 matrix multiplication); U. Drepper, "What Every Programmer Should Know About Memory" §6 *What Programmers Can Do*; Aula/class-16 deck, "Matrix multiply: the MIT 6.172 L1 progression" and "One algorithm, many speeds"
