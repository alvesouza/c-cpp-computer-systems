# Lab 09 - Dynamic memory allocation (malloc)

**Unit:** [rules/09_malloc.md](../../rules/09_malloc.md) · **Deck:** `Aula/class-09/class-09-malloc.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 1 Malloc**, a debugging allocator (`m61_malloc`/`m61_free`/statistics; reuses freed memory, avoids fragmentation, catches double frees, wild frees and boundary writes), phases 1A/1B/1C: https://cs61.seas.harvard.edu/site/2026/Malloc/ · repo https://github.com/cs61/cs61-f26-psets
- CMU / CS:APP **Malloc Lab**, a performance allocator scored on utilisation and throughput: http://csapp.cs.cmu.edu/3e/labs.html
- Optional: MIT 6.172 **Project 3 Serial Dynamic Memory Allocation** (https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/pages/projects/); Stanford CS107 **assign6 Heap Allocator** (https://web.stanford.edu/class/cs107/).

## Setup

Linux (WSL2/VM) or the CS 61 Docker image. Both handouts build with their own Makefiles.

## Tasks

1. CS 61 Pset 1: statistics, then reuse of freed memory, then detection of invalid/double frees, boundary writes and leaks, as phases A → B → C specify.
2. CMU Malloc Lab: start from the CS:APP §9.9.12 implicit-list allocator as the **baseline**, then an explicit free list, then segregated lists; keep a heap checker (`mm_checkheap`) running in debug builds.
3. For each version, record utilisation and throughput from `mdriver` on all traces.
4. Explain one trace where your allocator's utilisation is worst (which fragmentation, why).

## Measurable target

- Pset 1: **every provided test passes** (record the test command and count from the handout).
- Malloc Lab: all traces **correct**; report the `mdriver` performance index of each version as a ratio to the implicit-list baseline on the same machine and traces.
- Depends on: CPU (throughput part of the index), libc version (the driver compares against libc `malloc`).

## Deliverable

Code for each version, `RESULTS.md` with the per-trace table (util %, Kops/s) and the worst-trace analysis.

## Readings

CS:APP3e §9.9–9.11; K&R §8.7; Kerrisk *TLPI* ch. 7; Alexandrescu *Modern C++ Design* ch. 4; Meyers *Effective C++* Items 49–52; Guntheroth ch. 6, 13; Seacord *Secure Coding* ch. 4; MIT 6.172 L11–L12.
