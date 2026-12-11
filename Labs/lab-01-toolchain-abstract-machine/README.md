# Lab 01 - The C toolchain and the C abstract machine

**Unit:** [rules/01_toolchain-abstract-machine.md](../../rules/01_toolchain-abstract-machine.md) · **Deck:** `Aula/class-01/class-01-toolchain-abstract-machine.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 0** (C++ refresher, ungraded, solutions provided): https://cs61.seas.harvard.edu/site/2026/Pset0/ · handout repo https://github.com/cs61/cs61-f26-psets
- CMU 15-213 **L0 C Programming Lab** (a queue in C). Writeup and tarball are linked from the Jan 13 "Overview" row of https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/schedule.html (not from the CS:APP labs page).
- Selected K&R 2e exercises from ch. 1–4, checked against Tondo & Gimpel *The C Answer Book* (on disk, scanned).

## Setup

- Skeleton (this folder): `hello.c`, `hello.cpp`, built by `Labs/CMakeLists.txt` on Windows (MinGW) or Linux. See [Labs/README.md](../README.md).
- Pset 0 and the C Programming Lab: Linux (WSL2, VM, or the CS 61 Docker image).

## Tasks

1. Build the skeleton with CMake. Then, by hand, run `gcc -E`, `-S`, `-c` and the link step on `hello.c`; keep the `.i`, `.s`, `.o` and note what each contains (`nm hello.o`, `objdump -d hello.o`).
2. Compile `hello.c` at `-O0` and `-O2` and diff the assembly; find the `printf` → `puts` rewrite (or explain why it does not happen for the format string used).
3. Run `hello_c` on Windows and on Linux and explain the `sizeof(long)` difference (LLP64 vs LP64) in terms of the abstract machine (implementation-defined).
4. Do CS 61 Pset 0.
5. Do the CMU C Programming Lab: queue with $O(1)$ `insert_tail` and `size`, no leaks.
6. Step through one of your programs in `gdb`: `break`, `run`, `next`, `step`, `p`, `x/4gx $rsp`, `bt`.

## Measurable target

- Skeleton: configure + build with **0 compiler warnings** under `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`.
- C Programming Lab: **all traces of the handout's driver pass** (record the driver's score) and Valgrind reports **0 bytes definitely lost**.
- Depends on: gcc version (record `gcc --version`), OS data model.

## Deliverable

`RESULTS.md` with: the commands and outputs of task 1, the `-O0`/`-O2` diff explained in 5 lines, the C Lab driver score, and the Valgrind summary.

## Readings

CS:APP3e §1.1–1.4; K&R ch. 1–4; Gustedt *Modern C* Levels 0–1 (ch. 1–8); Seacord *Effective C* ch. 1–2; Scott *Professional CMake* ch. 1–4, ch. 14.
