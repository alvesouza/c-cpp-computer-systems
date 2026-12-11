# Lab 05 - x86-64 basics (binary bomb)

**Unit:** [rules/05_x86-64-basics.md](../../rules/05_x86-64-basics.md) · **Deck:** `Aula/class-05/class-05-x86-64-basics.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 2 BinaryBomb**: https://cs61.seas.harvard.edu/site/2026/BinaryBomb/ (per-student bombs are generated for enrolled students), **or**
- CMU / CS:APP **Bomb Lab**, self-study bomb that needs no grading server: http://csapp.cs.cmu.edu/3e/labs.html
- CS 61 **Assembly exercises** (exercise set with solutions, linked from https://cs61.seas.harvard.edu/site/2026/).

## Setup

Linux x86-64 (WSL2 or VM): the bomb is a Linux ELF executable. Tools: `gdb`, `objdump -d`, `strings`.

## Tasks

1. Before running anything: `objdump -d bomb > bomb.s`, set `break explode_bomb` in a `.gdbinit`.
2. Defuse each phase; for each one write the C you believe it was compiled from.
3. Identify in your notes at least one jump table, one loop, one recursive function and one linked structure walk.
4. Optional: find and defuse the secret phase.
5. Do the CS 61 Assembly exercises and self-grade.

## Measurable target

- **6/6 phases defused with 0 explosions** (self-study bomb: count explosions yourself; record every `explode_bomb` breakpoint hit).
- A reconstructed C function per phase that, compiled with `-O1`, produces assembly with the same control-flow shape.

## Deliverable

`solution.txt`, `RESULTS.md` with the per-phase C reconstruction and the explosion count.

## Readings

CS:APP3e §3.1–3.6; Zhirkov ch. 1–2; Kusswurm ch. 1–3 (Intel syntax, Windows ABI: note the differences).
