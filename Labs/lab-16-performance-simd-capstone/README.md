# Lab 16 - Capstone: performance engineering and SIMD

**Unit:** [rules/16_performance-simd-capstone.md](../../rules/16_performance-simd-capstone.md) · **Deck:** `Aula/class-16/class-16-performance-simd-capstone.pdf`

## Mirrors (real public labs)

- MIT 6.172 (Fall 2018, OCW) **HW2 Profiling**, **HW3 Vectorization** (https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/pages/assignments/), **Project 1 Bit Hacks** (…/pages/projects/), and the L1 *Intro & Matrix Multiplication* progression.
- Optional: CS:APP **Performance Lab** / **Architecture Lab** (Y86-64): http://csapp.cs.cmu.edu/3e/labs.html
- Re-profile your Lab 09 allocator and Lab 12 `io61`.

## Setup

Linux (WSL2/VM) for `perf` and the MIT handouts. The kernels themselves (matmul, SAXPY, reductions) build on Windows with MinGW gcc (`-mavx2 -mfma` if your CPU has AVX2; check `lscpu` or CPU-Z).

## Tasks

1. Matrix multiply progression on $n \times n$ doubles: naive $ijk$ → loop order $ikj$ → `-O3` → blocking → vectorised inner loop (auto or intrinsics) → threads (OpenMP or `std::thread`).
2. HW2: profile with `perf record`/`perf report`; HW3: read `-fopt-info-vec` reports and make the missed loops vectorise.
3. Project 1 Bit Hacks: optimise against the handout's reference and tests.
4. Reductions: `sum1` vs `sum4` (rule file) and an AVX2 version; compute CPE and compare with the latency/throughput bounds from Fog manual 4 or uops.info.

## Measurable target

- Matmul: **speedup ratio of every version over the naive baseline** at a fixed $n$ (state it), median of 10 runs, plus GFLOP/s computed as $2n^3/t$.
- HW3: every loop the handout targets reported as vectorised.
- Project 1: handout tests pass; speedup over the reference implementation.
- Reductions: measured CPE vs the bound, and the relative difference between `sum1` and `sum4` results (floating-point reassociation).
- Depends on: CPU model and ISA extensions, compiler version, frequency scaling (record all).

## Deliverable

Code, `perf` outputs, `RESULTS.md` with the speedup table and CPE analysis.

## Readings

CS:APP3e ch. 5; Fog manuals 1–3 (on disk), 4 (online); H&P 6e ch. 3–4; Kusswurm ch. 4–16; Guntheroth ch. 1, 3, 7; Andrist & Sehr ch. 3, 14; Bakhvalov 2e (free); MIT 6.172 L1–L4, L9–L10.
