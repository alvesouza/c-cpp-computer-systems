---
quiz: "Class 16 — Capstone: performance engineering and SIMD: concepts"
tags:
  measure: "Measurement and Amdahl's law"
  ooo-compiler: "Latency, throughput and what compilers cannot do"
  simd-branch: "Branches and SIMD"
---

## measure

Q: How should a benchmark result be reported according to the course?
- The fastest of all runs, since every slower run only reflects noise from outside
- Median and spread of repeated runs on a quiet machine, with the setup noted
- The mean of one long run built at `-O0`, so the compiler cannot distort the code
- A single run with turbo boost on, since that is how real users run the program
<!-- YW5zOjE= -->
> Measurements are noisy (frequency scaling, interrupts, cache state, code alignment), so report the median and spread of repeated runs, pin the thread, note the setup and compare ratios to a baseline.
> Timing at `-O0` is a listed pitfall: it measures code nobody ships.
> Ref: rules/16_performance-simd-capstone.md, Key concepts and Common pitfalls; CS:APP3e ch. 5 *Optimizing Program Performance*

Q: A benchmark computes a result in a timed loop but never uses it. What can go wrong?
- The result stays in a register, so the timer also measures a spill
- The cache keeps the result, so every later run is slower than the first
- The CPU predicts the result, so the timer leaves out the arithmetic
- The compiler may delete the computation, so the timer measures nothing
<!-- YW5zOjM= -->
> Code whose result is unused is dead to the optimiser; the loop can vanish and the benchmark reports an impossibly fast time. Consume the result (for example store it to a `volatile`).
> Caching makes repeated runs faster, not slower, and CPUs do not predict arithmetic results.
> Ref: rules/16_performance-simd-capstone.md, Common pitfalls; CS:APP3e ch. 5 *Optimizing Program Performance*

Q: Amdahl's law gives the overall speedup $S = 1/((1-\alpha) + \alpha/k)$ when a fraction $\alpha$ of run time is sped up by a factor $k$. What happens to $S$ as $k$ grows without bound?
- $S$ approaches $1/(1-\alpha)$: the untouched part caps the gain
- $S$ grows without bound, since $k$ divides the whole run time
- $S$ approaches $k\alpha$: the improved fraction alone sets the cap
- $S$ approaches $1/\alpha$: the improved part caps the overall gain
<!-- YW5zOjA= -->
> As $k \to \infty$ the term $\alpha/k$ vanishes and the untouched fraction $1-\alpha$ remains, so it bounds the speedup. Hence: profile first and speed up what dominates.
> $k$ divides only the improved fraction $\alpha$, not the whole run time.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; CS:APP3e §1.9

## ooo-compiler

Q: In CS:APP's cycles-per-element (CPE) model, what is the latency bound of a loop?
- CPE cannot drop below one over the functional units' issue capacity
- CPE cannot drop below the time to load one element from main memory
- CPE cannot drop below the latency of the operation on its critical path
- CPE cannot drop below the number of instructions in the loop body
<!-- YW5zOjI= -->
> When each iteration depends on the previous result, as in `s += a[i]`, the loop runs no faster than one operation latency per element.
> One over issue capacity is the throughput bound, the other limit, reachable only when independent chains overlap.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; CS:APP3e §5.7 *Understanding Modern Processors*

Q: A sum over a `double` array runs faster with four accumulators `s0`..`s3` than with a single `s`. Why, and what is the catch?
- Four independent chains overlap in the core; the floating-point result may round differently
- Four chains run on four cores at once; the floating-point result stays bit-for-bit the same
- Four chains need fewer loads per element; the floating-point code then needs `-ffast-math`
- Four chains let the prefetcher run further ahead; the floating-point result is unaffected
<!-- YW5zOjA= -->
> One accumulator is a single dependency chain bounded by add latency; $k$ accumulators give $k$ independent chains that the out-of-order core overlaps, approaching the throughput bound. Floating-point addition is not associative, so the result can change.
> Unrolling with multiple accumulators is instruction-level parallelism inside one core, not threads.
> Ref: rules/16_performance-simd-capstone.md, Key concepts and Code patterns; CS:APP3e §5.8 *Loop Unrolling*, §5.9 *Enhancing Parallelism*

Q: For `void f(int *a, int *b, int n)`, what can marking the pointers `restrict` let the compiler do?
- Assume `a` and `b` are 32-byte aligned, so it can use aligned vector loads
- Assume `a` and `b` never alias, so it need not reload after each store
- Assume `n` is positive, so it can drop the check before the first iteration
- Assume `a` and `b` are read-only, so it can hoist every load out of the loop
<!-- YW5zOjE= -->
> If two pointers may alias, a store through one may change what the other reads, so the compiler must reload; `restrict` promises no aliasing and removes that barrier (and helps vectorisation).
> Alignment is a separate promise, made with `alignas` or aligned loads, not with `restrict`.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; CS:APP3e ch. 5 *Optimizing Program Performance*

Q: Why does gcc at `-O3` not vectorise a plain sum over a `double` array unless `-ffast-math` or a similar flag is given?
- Doubles are too wide for SIMD registers, which hold only integers and floats
- The trip count is unknown at compile time, which always blocks vectorisation
- A sum carries a store from one iteration to the next, which SIMD cannot express
- Vectorising reorders the sums, and floating-point addition is not associative
<!-- YW5zOjM= -->
> A vector reduction adds elements in a different order; since that can change the rounded result, the compiler needs permission (`-ffast-math`, `-fassociative-math`, or an OpenMP `simd reduction`).
> SIMD registers hold doubles (four in a `ymm`), and loops with a runtime count vectorise with a scalar tail.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; CS:APP3e ch. 5 *Optimizing Program Performance*

## simd-branch

Q: When does replacing a branch with a `cmov` or an arithmetic mask tend to help?
- When the branch is almost always taken and predicts very well
- When both sides of the branch call expensive, opaque functions
- When the branch depends on random data and mispredicts often
- When the loop body is small enough to fit in the micro-op cache
<!-- YW5zOjI= -->
> A mispredict costs many cycles on a deep pipeline; branch-free code pays both sides' work every time but never mispredicts, which wins when the branch is unpredictable.
> A well-predicted branch is nearly free, so branch-free code there only adds work; with expensive sides, computing both hurts.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; CS:APP3e ch. 5 *Optimizing Program Performance*

Q: Which pairing of SIMD extension and register width is correct?
- SSE 64-bit `xmm`, AVX2 128-bit `ymm`, AVX-512 256-bit `zmm`, NEON 64-bit
- SSE 128-bit `xmm`, AVX2 256-bit `ymm`, AVX-512 512-bit `zmm`, NEON 128-bit
- SSE 128-bit `xmm`, AVX2 512-bit `ymm`, AVX-512 1024-bit `zmm`, NEON 256-bit
- SSE 256-bit `xmm`, AVX2 256-bit `ymm`, AVX-512 512-bit `zmm`, NEON 128-bit
<!-- YW5zOjE= -->
> `xmm` registers are 128 bits, `ymm` 256 (eight `float`s), `zmm` 512 with mask registers; AArch64 NEON is 128 bits.
> AVX2 widened integer operations to 256 bits and added gathers; it did not go to 512, which is AVX-512's step.
> Ref: rules/16_performance-simd-capstone.md, Key concepts; Hennessy & Patterson 6e ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*

Q: A program built with `-march=native` on a new AVX-512 machine crashes when run on an older CPU. Why?
- It links against a newer libc, which the loader rejects before main even starts
- It assumes a 64-byte stack alignment that the older calling convention lacks
- It uses more vector registers than the old CPU has, which overflows the stack
- It uses instructions the old CPU lacks, which fault as illegal instructions
<!-- YW5zOjM= -->
> `-march=native` lets the compiler use every extension of the build machine; on a CPU without them the first such instruction faults. Ship a portable baseline and dispatch at run time, for example with `__attribute__((target("avx2")))` variants.
> The ABI and libc do not change with `-march`; only the instruction set does.
> Ref: rules/16_performance-simd-capstone.md, Key concepts and Common pitfalls; Kusswurm *Modern X86 Assembly Language Programming* ch. 4–16
