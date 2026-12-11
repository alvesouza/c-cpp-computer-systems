# Lab 15 - Concurrency II: memory model, atomics, parallel hardware

**Unit:** [rules/15_memory-model-atomics.md](../../rules/15_memory-model-atomics.md) · **Deck:** `Aula/class-15/class-15-memory-model-atomics.pdf`

## Mirrors (real public labs)

- MIT 6.172 **HW10 Data Synchronization** and **HW4 Cilk & Reducers** (Fall 2018, OCW): https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/pages/assignments/ — the original Cilk toolchain is dated; use OpenCilk, or port to `std::thread`/OpenMP.
- Columbia W4995 bonus lecture code `rel-acq.cpp` and `atomic.cpp` (https://c2cxx.github.io/www/2026-1/), run under TSan.

## Setup

Linux (WSL2/VM) for TSan and OpenCilk. The litmus and false-sharing programs also build on Windows with MinGW g++ (`std::thread` works; TSan does not). Optional: an ARM machine (Apple Silicon, Raspberry Pi, cloud AArch64) for the weak-ordering run.

## Tasks

1. MIT HW10 and HW4 as their handouts specify.
2. Store-buffering litmus test (see the rule file): run $10^6$ iterations with `relaxed`, `acquire`/`release`, and `seq_cst`; count outcomes $(r_1,r_2)$.
3. Message passing with `relaxed` vs `release`/`acquire`: run under TSan and, if available, on ARM.
4. False sharing: $T$ threads incrementing adjacent counters vs `alignas(64)` padded counters.
5. Read the x86-64 and AArch64 code for each memory order in Compiler Explorer and tabulate the instructions.

## Measurable target

- Litmus: count of $(0,0)$ outcomes per memory order; **$(0,0)$ must be 0 under `seq_cst`** (any non-zero count is a bug in your test).
- False sharing: time ratio unpadded / padded at $T = 2, 4, 8$ (median of 5 runs).
- HW10: handout tests pass with **0 TSan reports**.
- Depends on: CPU (x86 TSO vs ARM), core count.

## Deliverable

Code, `RESULTS.md` with outcome counts, ratio table and the instruction table.

## Readings

Williams *CCiA* 1e ch. 5, 7, 8; Gustedt *Modern C* ch. 19; Meyers *EMC++* Item 40; H&P 6e ch. 5; Drepper §6 (free); MIT 6.172 L6–L8, L16–L17.
