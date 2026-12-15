# Unit 16 - Capstone: performance engineering and SIMD

> **Class** - 16 (deck: Aula/class-16/class-16-performance-simd-capstone.pdf; lab: Labs/lab-16-performance-simd-capstone/)
> **Main book** - CS:APP3e Ch. 5 *Optimizing Program Performance* (§5.1–5.15; §5.7 *Understanding Modern Processors*, §5.8 *Loop Unrolling*, §5.9 *Enhancing Parallelism*, §5.14 *Identifying and Eliminating Performance Bottlenecks*)
> **Other refs** - Agner Fog manuals 1 *Optimizing software in C++*, 2 *Optimizing subroutines in assembly language*, 3 *The microarchitecture of Intel, AMD, and VIA CPUs*, 4 *Instruction tables* (all on disk, 2025–2026 versions; https://www.agner.org/optimize/); Hennessy & Patterson 6e Ch. 3 *Instruction-Level Parallelism and Its Exploitation*, Ch. 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*; Stallings COA 8e Ch. 14 *Instruction-Level Parallelism and Superscalar Processors*, Ch. 17–18; Kusswurm *Modern X86 Assembly Language Programming* Ch. 4–16 (AVX, AVX2, AVX-512; Ch. 15 *Optimization Strategies and Techniques*); Guntheroth *Optimized C++* Ch. 1, 3 *Measure Performance*, 7 *Optimize Hot Statements*; Andrist & Sehr *C++ High Performance* 2e Ch. 3 *Analyzing and Measuring Performance*, Ch. 14 *Parallel Algorithms*; Zhirkov *Low-Level Programming* Ch. 16 *Performance*; Bakhvalov *Performance Analysis and Tuning on Modern CPUs* 2e (on disk; free: https://github.com/dendibakh/perf-book/releases/tag/2.0_release) Ch. 2 *Measuring Performance*, Ch. 4 *Terminology and Metrics in Performance Analysis*, Ch. 5 *Performance Analysis Approaches*, Ch. 6 *CPU Features for Performance Analysis*, Ch. 9 *Optimizing Computations*, Ch. 10 *Optimizing Branch Prediction*, Ch. 11 *Machine Code Layout Optimizations*, Ch. 13 *Optimizing Multithreaded Applications*; Gregg *Systems Performance* 2e Ch. 2 *Methodologies*, Ch. 6 *CPUs*, Ch. 12 *Benchmarking*, Ch. 13 *perf*; Warren *Hacker's Delight* 2e Ch. 2 *Basics*, Ch. 5 *Counting Bits*; U. Drepper, "What Every Programmer Should Know About Memory" §6 *What Programmers Can Do*; Intel Intrinsics Guide (https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html)
> **Model course** - MIT 6.172 (Fall 2018, OCW, https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/): L1 matrix multiplication, L2 Bentley's rules, L3 bit hacks, L4 architecture & vectorization, L9 what compilers can and cannot do, L10 measurement & timing; HW2, HW3, Project 1; Harvard CS 61 Unit 2 (compiler optimisations, §5–5.6, §5.14)

---
## Learning goals

- Measure correctly: warm-up, repetitions, variance, `steady_clock`/`rdtsc` pitfalls, frequency scaling, and `perf stat` counters.
- Profile with `perf record`/`perf report` (or gprof/VTune) and apply the top-down method (front-end bound, bad speculation, back-end bound, retiring).
- State what compilers cannot do: assume no aliasing, reassociate floating point, inline across opaque boundaries; fix it with `restrict`, local accumulators, `-ffast-math` (knowingly), LTO.
- Reason with the out-of-order core: latency vs throughput bounds, critical paths, multiple accumulators, loop unrolling.
- Explain branch prediction and write branch-free code where the branch is unpredictable.
- Vectorise: read `-fopt-info-vec` reports, then write SSE/AVX2 intrinsics for a hot loop; contrast with NEON.

## Key concepts

- **Measurement.** Report median and spread over repeated runs on a quiet machine; pin the thread; note CPU model, compiler and flags. Compare ratios to a baseline. MIT 6.172 L10 (*Measurement & Timing*) covers noise sources such as frequency scaling, interrupts, cache state and code alignment.
- **CPE.** CS:APP's cycles per element: run time per element of a loop. Two lower bounds: the **latency bound** (a chain of dependent operations: CPE $\ge$ latency of the operation on the critical path) and the **throughput bound** (CPE $\ge$ 1 / issue capacity of the functional units). Look latencies and throughputs up in Fog manual 4 or uops.info, not from memory.
- **Breaking dependency chains.** $k$-way unrolling with $k$ accumulators (or the reassociation transformation of CS:APP §5.9) lets the core overlap $k$ independent chains, approaching the throughput bound. For floating point this changes the result (non-associativity, Unit 02).
- **Memory aliasing.** If two pointers may alias, the compiler must reload after each store. `restrict` (C) or local copies remove the barrier. Procedure calls with side effects block hoisting (`strlen` in the loop condition: CS:APP §5.4).
- **Branch prediction.** Mispredict penalty is many cycles on deep pipelines; data-dependent branches on random data mispredict often. Use `cmov`-friendly code, arithmetic masks, or sort the data.
- **SIMD.** SSE (128-bit `xmm`), AVX/AVX2 (256-bit `ymm`, AVX2 adds integer ops and gathers), AVX-512 (512-bit `zmm` + mask registers), NEON (128-bit on AArch64). Auto-vectorisation needs countable loops, no loop-carried dependencies (or a recognised reduction), and no possible aliasing; floating-point reductions vectorise only with `-ffast-math`/`-fassociative-math` or an explicit OpenMP `simd reduction`.
- **Intrinsics.** `_mm256_loadu_ps`, `_mm256_fmadd_ps`, … compile to single instructions; compile with `-mavx2 -mfma` or `__attribute__((target("avx2")))` and dispatch at run time on CPUs that may lack them.
- **Bentley's rules / bit hacks.** Data structures (packing, caching, sparsity), logic (short-circuit, precompute, constant folding), loops (hoisting, sentinels, unrolling, fusion), functions (inlining, tail recursion). Bit hacks: `x & (x-1)` clears the lowest set bit; `__builtin_popcount`, `__builtin_ctz`; branch-free min $y \oplus ((x\oplus y)\,\&\,-(x<y))$.
- **Amdahl's law.** Speedup $S = 1/((1-\alpha) + \alpha/k)$ when a fraction $\alpha$ is sped up by $k$ (CS:APP §1.9). Profile first.

## Common pitfalls

- Timing at `-O0`, or a benchmark whose result is unused so the compiler deletes it.
- One run, no variance, turbo boost on, laptop on battery.
- Micro-optimising code that is 2% of the profile.
- Assuming `-O3` vectorised a loop without reading the optimisation report.
- Unaligned or misaligned assumptions: `_mm256_load_ps` needs 32-byte alignment; use `loadu` or `alignas(32)`.
- Using `-march=native` binaries on another machine (illegal instruction).
- Profiling on Windows/MinGW without `perf`: use WSL2 (perf support varies), a Linux VM, or a vendor profiler.

## Code patterns

```c
/* Latency-bound vs throughput-bound reduction (CS:APP Ch. 5 shape). */
double sum1(const double *restrict a, long n) {
    double s = 0;
    for (long i = 0; i < n; ++i) s += a[i];                 /* one chain: CPE ~ add latency */
    return s;
}
double sum4(const double *restrict a, long n) {
    double s0 = 0, s1 = 0, s2 = 0, s3 = 0; long i = 0;
    for (; i + 3 < n; i += 4) { s0 += a[i]; s1 += a[i+1]; s2 += a[i+2]; s3 += a[i+3]; }
    for (; i < n; ++i) s0 += a[i];
    return (s0 + s1) + (s2 + s3);                           /* 4 chains: different rounding */
}
```

```c
#include <immintrin.h>
/* y = a*x + y, AVX2 + FMA. Build with -O2 -mavx2 -mfma (x86-64). */
void saxpy_avx2(float a, const float *x, float *y, long n) {
    __m256 va = _mm256_set1_ps(a);
    long i = 0;
    for (; i + 8 <= n; i += 8) {
        __m256 vy = _mm256_fmadd_ps(va, _mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i));
        _mm256_storeu_ps(y + i, vy);
    }
    for (; i < n; ++i) y[i] = a * x[i] + y[i];              /* scalar tail */
}
```

```bash
gcc -O3 -march=native -fopt-info-vec-optimized -fopt-info-vec-missed -c kernel.c
perf stat -r 10 -e cycles,instructions,branches,branch-misses ./bench        # Linux
perf record -g ./bench && perf report
```

## Self-check questions

1. Define the latency bound and the throughput bound of a loop. Which one does `sum1` hit, and which can `sum4` approach?
2. Why does gcc not vectorise `sum1` at `-O3` without `-ffast-math`?
3. What can `restrict` let the compiler do in `void f(int *a, int *b, int n)`?
4. When does replacing a branch with a `cmov` help, and when does it hurt?
5. How many `float`s fit in a `ymm` register, and what does `_mm256_fmadd_ps` compute?
6. A function is 30% of run time and you make it 10× faster. What is the overall speedup?
7. List four sources of measurement noise and how you control each.
