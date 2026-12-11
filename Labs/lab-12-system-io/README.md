# Lab 12 - System I/O and caching I/O

**Unit:** [rules/12_system-io.md](../../rules/12_system-io.md) · **Deck:** `Aula/class-12/class-12-system-io.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 5 Stdio** (`io61`: a buffered I/O library, single-slot caches, optional mmap/prefetch, performance leaderboard; parts 5a/5b): https://cs61.seas.harvard.edu/site/2026/Stdio/
- Equivalent: Brown CSCI 0300 **Project 3 Caching I/O**: https://cs.brown.edu/courses/csci0300/s26/schedule/
- Optional networking path: CS:APP ch. 11 + CMU **Proxy Lab** (http://csapp.cs.cmu.edu/3e/labs.html), which also prepares Unit 14.

## Setup

Linux (WSL2/VM) or the CS 61 Docker image. Use a file system inside Linux (not `/mnt/c`), which adds Windows file-system overhead in WSL2.

## Tasks

1. Single-slot read cache; then write cache; then seeks (forward, reverse, strided), as the handout's phases specify.
2. Optional: `mmap` fast path for regular files and a prefetch/readahead hint.
3. For each benchmark program in the handout, time `io61` against the stdio build of the same program.
4. Count system calls of both builds with `strace -c`.

## Measurable target

- **All correctness tests pass** (record the handout's test command and count).
- For each benchmark: **time ratio io61 / stdio** (median of 5 runs, warm page cache for both) and syscall-count ratio. Your target: ratio $\le 1$ on the sequential benchmarks; report the others as measured.
- Depends on: storage device, page-cache state, WSL2 vs native Linux.

## Deliverable

`io61.cc`, `RESULTS.md` with the ratio table and syscall counts.

## Readings

CS:APP3e ch. 10, §9.3; Kerrisk *TLPI* ch. 4–5, 13–14; Stevens & Rago *APUE* 3e ch. 3, 5, 14; Love *LKD* 3e ch. 16; Guntheroth ch. 11.
