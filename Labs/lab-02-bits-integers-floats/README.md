# Lab 02 - Bits, integers and floating point

**Unit:** [rules/02_bits-integers-floats.md](../../rules/02_bits-integers-floats.md) · **Deck:** `Aula/class-02/class-02-bits-integers-floats.pdf`

## Mirrors (real public labs)

- CMU / CS:APP **Data Lab** (self-study handout): http://csapp.cs.cmu.edu/3e/labs.html
- Harvard CS 61 **Data representation exercises** (with solutions): https://cs61.seas.harvard.edu/site/2026/DatarepEx/
- Optional: Cornell CS 3410 **A2 Minifloat** (https://www.cs.cornell.edu/courses/cs3410/2026fa/); Penn CIS 2400 **HW01 UTF-8 & saturated addition** (https://www.cis.upenn.edu/~cis2400/current/).

## Setup

Linux x86-64 (WSL2 or VM): the Data Lab's `dlc` checker is a Linux executable and the handout's Makefile targets Linux gcc.

## Tasks

1. Solve every Data Lab puzzle in `bits.c` using only the allowed operators, constants and no control flow where the handout forbids it.
2. Check each puzzle with `dlc` (legality, operator count) and `btest` (correctness), then run the handout's driver.
3. Floating-point puzzles: decode sign/exponent/fraction by hand for three test values (one normal, one denormal, one NaN) in `RESULTS.md`.
4. Work the CS 61 Datarep exercises; grade yourself against the posted solutions.
5. Write a small C program that triggers signed overflow and compile it with `-O2` and with `-fsanitize=undefined`; record what each build does.

## Measurable target

- **Every puzzle correct** in `btest` and **within its operator limit** in `dlc` (record the driver's correctness and performance points).
- Datarep exercises: self-graded score against the solutions.
- Depends on: Linux, gcc version.

## Deliverable

`bits.c`, the driver output, `RESULTS.md` with the three decoded floats, the UB experiment, and your Datarep score.

## Readings

CS:APP3e §2.1–2.4; Seacord *Effective C* ch. 3–4; Stallings COA 8e ch. 9; Gustedt *Modern C* ch. 5; *Hacker's Delight* ch. 2 (not on disk).
