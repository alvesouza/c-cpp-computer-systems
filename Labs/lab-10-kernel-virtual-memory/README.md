# Lab 10 - Kernel and virtual memory (WeensyOS)

**Unit:** [rules/10_kernel-virtual-memory.md](../../rules/10_kernel-virtual-memory.md) · **Deck:** `Aula/class-10/class-10-kernel-virtual-memory.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 3a WeensyOS** (process isolation, virtual memory, page tables, syscalls; phases 1–5): https://cs61.seas.harvard.edu/site/2026/WeensyOS/
- Harvard CS 61 **Pset 3b Fork** (`fork` and `exit` in WeensyOS): https://cs61.seas.harvard.edu/site/2026/Fork/
- Same codebase with a public schedule: Brown CSCI 0300 **Project 4 WeensyOS** and **Lab 4 (Intro to WeensyOS)**: https://cs.brown.edu/courses/csci0300/s26/schedule/

## Setup

The CS 61 Docker image (QEMU + cross toolchain) under Docker Desktop's WSL2 backend, or a Linux VM. Not runnable natively on Windows.

## Tasks

1. Phase by phase as the handout defines them: kernel isolation, isolated address spaces, virtual page allocation, overlapping address spaces, fork, then `exit` (Pset 3b).
2. For every page-table change, state which PTE bits you set and why (P, W, U).
3. Add a check that counts free physical pages; run fork/exit cycles and compare the count before and after.
4. Explain in `RESULTS.md` how copy-on-write would change your `fork` (you may implement it as an extension).

## Measurable target

- **Each phase meets the acceptance behaviour stated in the handout** (memory-map display and test programs as described there), with no kernel panic.
- **0 physical pages leaked**: free-page count identical before and after $N$ fork/exit cycles (choose $N \ge 100$, record it).

## Deliverable

Your WeensyOS tree (private), `RESULTS.md` with per-phase notes, PTE-bit table and the leak check.

## Readings

CS:APP3e §1.7, §8.1–8.3, §9.1–9.8; Tanenbaum & Bos *MOS* 4e ch. 3; Love *LKD* 3e ch. 5, 12, 15; Zhirkov ch. 4, 6; *OSTEP* virtualization chapters (free).
