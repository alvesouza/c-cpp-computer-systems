# Lab 03 - Objects in memory, pointers and undefined behaviour

**Unit:** [rules/03_memory-pointers-ub.md](../../rules/03_memory-pointers-ub.md) · **Deck:** `Aula/class-03/class-03-memory-pointers-ub.pdf`

## Mirrors (real public labs)

- Brown CSCI 0300 **Lab 2 (Debugging)** and **Section 3: Working with Sanitizers**, linked from https://cs.brown.edu/courses/csci0300/s26/schedule/
- Stanford CS107 **assign2 (C Strings)**, linked from https://web.stanford.edu/class/cs107/
- Harvard CS 61 **Test 1** with solutions: https://cs61.seas.harvard.edu/site/2026/Test1/

## Setup

Linux (WSL2 or VM). ASan/UBSan need the Linux gcc or clang runtime; MinGW gcc does not ship it. Valgrind is Linux-only.

## Tasks

1. Do Brown Lab 2 and the sanitizer section.
2. Write `bugs/`: one tiny program per UB family — heap overflow, stack overflow (array), use-after-free, double free, use-after-return, uninitialised read, signed overflow, misaligned/strict-aliasing access. Predict which tool reports each (ASan, UBSan, MSan with clang, Valgrind), then run all four builds.
3. Print `sizeof`/`offsetof` for five structs of your choice, then reorder fields to minimise padding.
4. Do CS107 assign2 (string functions) with ASan on.
5. Take CS 61 Test 1 under exam conditions, then self-grade.

## Measurable target

- A table bug × tool with **predicted vs observed** detection; every bug caught by at least one tool, and every prediction miss explained.
- assign2: the handout's tests pass with **0 sanitizer reports**.
- Test 1: self-graded score against the public solutions.
- Depends on: compiler (gcc vs clang), optimisation level (run each bug at `-O0` and `-O2`).

## Deliverable

`bugs/` + `RESULTS.md` with the detection table and Test 1 score.

## Readings

CS:APP3e §3.8–3.9, §9.11; Regehr, "A Guide to Undefined Behavior in C and C++" (https://blog.regehr.org/archives/213); Lattner, "What Every C Programmer Should Know About Undefined Behavior" (https://blog.llvm.org/2011/05/what-every-c-programmer-should-know.html); Gustedt *Modern C* ch. 11–13; Seacord *Effective C* ch. 2, 6, 11; van der Linden ch. 3–4, 9–10.
