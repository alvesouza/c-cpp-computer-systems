# Lab 06 - Procedures, the stack and security (attack lab)

**Unit:** [rules/06_procedures-stack-security.md](../../rules/06_procedures-stack-security.md) · **Deck:** `Aula/class-06/class-06-procedures-stack-security.pdf`

## Mirrors (real public labs)

- CMU / CS:APP **Attack Lab** (code injection and return-oriented programming), self-study targets run with `-q` (no grading server): http://csapp.cs.cmu.edu/3e/labs.html
- ARM variant: Princeton COS 217 **Assignment 5 (BigInt in AArch64)** and **Assignment 6 (Buffer Overrun Attack)**: https://www.cs.princeton.edu/courses/archive/fall26/cos217/assignments.php
- RISC-V counterpart: Cornell CS 3410 **A7 Buffer Overflow**: https://www.cs.cornell.edu/courses/cs3410/2026fa/

## Setup

Linux x86-64 (WSL2 or VM). The targets `ctarget` and `rtarget` are Linux ELF executables; run them with `-q`.

## Tasks

1. Draw the stack frame of `getbuf` from the disassembly (buffer size, return-address offset).
2. Code injection on `ctarget`: phases 1–3 (redirect to a function; pass a cookie in `%rdi`; pass a string).
3. ROP on `rtarget` (stack randomisation + NX): phases 4–5 using gadgets from the gadget farm.
4. For each phase, write which defence (canary, NX, ASLR) would stop it and why.
5. Write a C++ class hierarchy with two virtual functions, compile at `-O2`, and annotate the vptr load and indirect call.

## Measurable target

- **5/5 phases pass** (each target prints its success message for your input with `-q`).
- Annotated vtable dispatch listing for task 5.

## Deliverable

`phase1.txt` … `phase5.txt` (hex2raw input), frame drawing, `RESULTS.md` with the defence analysis.

## Readings

CS:APP3e §3.7–3.11 (§3.10 buffer overflow); Agner Fog manual 5 *Calling conventions* (https://www.agner.org/optimize/, not on disk); Seacord *Secure Coding in C and C++* 2e ch. 2–3; Meyers *More Effective C++* Item 24; Zhirkov ch. 14.
