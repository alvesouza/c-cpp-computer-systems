# Lab 08 - Memory hierarchy and caches (cache lab)

**Unit:** [rules/08_caches.md](../../rules/08_caches.md) · **Deck:** `Aula/class-08/class-08-caches.pdf`

## Mirrors (real public labs)

- CMU / CS:APP **Cache Lab** (Part A cache simulator, Part B cache-friendly matrix transpose), self-study handout: http://csapp.cs.cmu.edu/3e/labs.html
- Optional: MIT 6.172 **HW8 Caching and Cachegrind** (https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/pages/assignments/); Cornell CS 3410 **A8 Cache Simulator** (https://www.cs.cornell.edu/courses/cs3410/2026fa/).

## Setup

Linux x86-64 (WSL2 or VM): the reference simulator `csim-ref`, the traces (generated with Valgrind) and the transpose test driver are Linux tools.

## Tasks

1. Part A: `csim.c`, an LRU cache simulator taking `-s -E -b -t`, counting hits, misses and evictions on the provided Valgrind traces.
2. Part B: `transpose_submit` for the three matrix sizes in the handout, using blocking and diagonal handling, within the handout's limit on local variables.
3. Explain each miss count you get in Part B as compulsory, capacity or conflict.
4. On your own machine: run a memory-mountain style benchmark (CS:APP §6.6 code) and `perf stat` on naive vs blocked transpose and $ijk$ vs $ikj$ matmul.

## Measurable target

- Part A: **csim output identical to `csim-ref`** on every provided trace (the handout's test script gives full Part A marks).
- Part B: miss counts **below the full-credit thresholds stated in the handout** (in the CS:APP writeup: 32×32 under 300, 64×64 under 1,300, 61×67 under 2,000; check your copy).
- Own machine: ratio naive/blocked of L1-miss counts and of run time, median of 10 runs; record CPU model and cache sizes (`lscpu`).

## Deliverable

`csim.c`, `trans.c`, test-driver outputs, `RESULTS.md` with the miss analysis and the measured ratios.

## Readings

CS:APP3e ch. 6; H&P 6e ch. 2 and App. B; Stallings COA 8e ch. 4; Drepper §§2–6 (free PDF); Guntheroth *Optimized C++* ch. 2.
