---
tags: [map, plan]
date: 2026-12-11
status: self-study
---
# Class Plan — 16 units

Built from the syllabus research (`.agent/notes/syllabus-research.md`) and loaded into [[Aula/COURSE]]. Spine: Harvard CS 61 (Fall 2026); C++ units from Columbia W4995; linking from CMU 15-213; performance from MIT 6.172. Unit rules: `rules/01_`–`16_`; programme and book map: [[rules/99_course_program]]; books: [[Livros/BOOKS]]. Abbreviations as in `rules/99_course_program.md`. Decks are compiled PDFs in `Aula/class-NN/`.

## Overview

| Unit | Title | Rules | Deck | Lab | Model course |
|---|---|---|---|---|---|
| 01 | The C toolchain and the C abstract machine | [[rules/01_toolchain-abstract-machine\|01]] | [[Aula/class-01/class-01-toolchain-abstract-machine.pdf\|deck]] | [[Labs/lab-01-toolchain-abstract-machine/README\|lab 01]] | CS 61 Unit 1, Pset 0; CMU L0 C Programming Lab |
| 02 | Bits, integers and floating point | [[rules/02_bits-integers-floats\|02]] | [[Aula/class-02/class-02-bits-integers-floats.pdf\|deck]] | [[Labs/lab-02-bits-integers-floats/README\|lab 02]] | CS 61 Unit 1; CMU Data Lab |
| 03 | Objects in memory, pointers and undefined behaviour | [[rules/03_memory-pointers-ub\|03]] | [[Aula/class-03/class-03-memory-pointers-ub.pdf\|deck]] | [[Labs/lab-03-memory-pointers-ub/README\|lab 03]] | CS 61 Unit 1; Brown Lab 2 + Sanitizers |
| 04 | C++ I: the object model, RAII and move semantics | [[rules/04_cpp-object-model-raii\|04]] | [[Aula/class-04/class-04-cpp-object-model-raii.pdf\|deck]] | [[Labs/lab-04-cpp-object-model-raii/README\|lab 04]] | Columbia W4995 lectures 01–07 |
| 05 | Machine-level programming I: x86-64 basics | [[rules/05_x86-64-basics\|05]] | [[Aula/class-05/class-05-x86-64-basics.pdf\|deck]] | [[Labs/lab-05-x86-64-basics/README\|lab 05]] | CS 61 Unit 2, Pset 2 |
| 06 | Machine-level programming II: procedures, stack, security | [[rules/06_procedures-stack-security\|06]] | [[Aula/class-06/class-06-procedures-stack-security.pdf\|deck]] | [[Labs/lab-06-procedures-stack-security/README\|lab 06]] | CS 61 Unit 2; Columbia lecture 08; CMU Attack Lab |
| 07 | Compilation, linking and loading | [[rules/07_linking-loading\|07]] | [[Aula/class-07/class-07-linking-loading.pdf\|deck]] | [[Labs/lab-07-linking-loading/README\|lab 07]] | CMU 15-213 Linking lecture |
| 08 | Memory hierarchy and caches | [[rules/08_caches\|08]] | [[Aula/class-08/class-08-caches.pdf\|deck]] | [[Labs/lab-08-caches/README\|lab 08]] | CS 61 Unit 5; CMU Cache Lab |
| 09 | Dynamic memory allocation: writing a malloc | [[rules/09_malloc\|09]] | [[Aula/class-09/class-09-malloc.pdf\|deck]] | [[Labs/lab-09-malloc/README\|lab 09]] | CS 61 Unit 1, Pset 1; CMU Malloc Lab; MIT L11–L12 |
| 10 | Exceptions, the kernel and virtual memory | [[rules/10_kernel-virtual-memory\|10]] | [[Aula/class-10/class-10-kernel-virtual-memory.pdf\|deck]] | [[Labs/lab-10-kernel-virtual-memory/README\|lab 10]] | CS 61 Unit 3, Pset 3a/3b |
| 11 | Processes, signals and the shell | [[rules/11_processes-signals-shell\|11]] | [[Aula/class-11/class-11-processes-signals-shell.pdf\|deck]] | [[Labs/lab-11-processes-signals-shell/README\|lab 11]] | CS 61 Unit 4, Pset 4; CMU Shell Lab |
| 12 | System I/O and caching I/O | [[rules/12_system-io\|12]] | [[Aula/class-12/class-12-system-io.pdf\|deck]] | [[Labs/lab-12-system-io/README\|lab 12]] | CS 61 Unit 5, Pset 5 |
| 13 | C++ II: templates, the STL and the cost model | [[rules/13_cpp-templates-stl\|13]] | [[Aula/class-13/class-13-cpp-templates-stl.pdf\|deck]] | [[Labs/lab-13-cpp-templates-stl/README\|lab 13]] | Columbia W4995 lectures 10–17 |
| 14 | Concurrency I: threads and synchronization | [[rules/14_concurrency\|14]] | [[Aula/class-14/class-14-concurrency.pdf\|deck]] | [[Labs/lab-14-concurrency/README\|lab 14]] | CS 61 Unit 6, Pset 6 |
| 15 | Concurrency II: the memory model, atomics and parallel hardware | [[rules/15_memory-model-atomics\|15]] | [[Aula/class-15/class-15-memory-model-atomics.pdf\|deck]] | [[Labs/lab-15-memory-model-atomics/README\|lab 15]] | MIT 6.172 L6–L8, L16–L17; Columbia bonus |
| 16 | Capstone: performance engineering and SIMD | [[rules/16_performance-simd-capstone\|16]] | [[Aula/class-16/class-16-performance-simd-capstone.pdf\|deck]] | [[Labs/lab-16-performance-simd-capstone/README\|lab 16]] | MIT 6.172 L1–L4, L9–L10 |

Weighting: about 1–2 weeks per unit, 24 weeks in total (cadence in [[Aula/COURSE]]). Units 09–12 and 14 carry the heaviest labs (CS 61 psets); units 07 and 13 have no public graded lab.

---

## Unit 01: The C toolchain and the C abstract machine
- **Rules:** [[rules/01_toolchain-abstract-machine]] · **Deck:** [[Aula/class-01/class-01-toolchain-abstract-machine.pdf]] · **Lab:** [[Labs/lab-01-toolchain-abstract-machine/README|CS 61 Pset 0 + CMU C Programming Lab]]
- **Model course:** CS 61 Unit 1, Pset 0; CMU L0 C Programming Lab
- **Read:** CS:APP §1.1–1.4; K&R ch. 1–4; MC ch. 1–8; EC ch. 1–2; PCM ch. 1–4, 14
- **Practice:** K&R ch. 1–4 exercises (answers: T&G); CS:APP ch. 1 practice problems

## Unit 02: Bits, integers and floating point
- **Rules:** [[rules/02_bits-integers-floats]] · **Deck:** [[Aula/class-02/class-02-bits-integers-floats.pdf]] · **Lab:** [[Labs/lab-02-bits-integers-floats/README|CMU Data Lab + CS 61 Datarep exercises]]
- **Model course:** CS 61 Unit 1; CMU Data Lab
- **Read:** CS:APP §2.1–2.4; EC ch. 3–4; COA ch. 9; MC ch. 5; SCC ch. 5
- **Practice:** CS:APP §2.1–2.4 practice problems (answers at the end of ch. 2)

## Unit 03: Objects in memory, pointers and undefined behaviour
- **Rules:** [[rules/03_memory-pointers-ub]] · **Deck:** [[Aula/class-03/class-03-memory-pointers-ub.pdf]] · **Lab:** [[Labs/lab-03-memory-pointers-ub/README|Brown Lab 2, CS107 assign2, CS 61 Test 1]]
- **Model course:** CS 61 Unit 1; Brown Lab 2 + Sanitizers
- **Read:** CS:APP §3.8–3.9, §9.11; MC ch. 11–13; EC ch. 2, 6, 11; ECP ch. 3–4, 9–10; Regehr; Lattner
- **Practice:** CS:APP §3.8–3.9 practice problems; K&R ch. 5–6 exercises

## Unit 04: C++ I: the object model, RAII and move semantics
- **Rules:** [[rules/04_cpp-object-model-raii]] · **Deck:** [[Aula/class-04/class-04-cpp-object-model-raii.pdf]] · **Lab:** [[Labs/lab-04-cpp-object-model-raii/README|MyString + Vec<T> (Columbia lecture code)]]
- **Model course:** Columbia W4995 lectures 01–07
- **Read:** Tour ch. 1–5; EC++ Items 5–17; EMC++ Items 23–30; MXC++ Items 17–23
- **Practice:** MXC++ Items 17–23 (posed as puzzles with solutions)

## Unit 05: Machine-level programming I: x86-64 basics
- **Rules:** [[rules/05_x86-64-basics]] · **Deck:** [[Aula/class-05/class-05-x86-64-basics.pdf]] · **Lab:** [[Labs/lab-05-x86-64-basics/README|CS 61 BinaryBomb or CMU Bomb Lab]]
- **Model course:** CS 61 Unit 2, Pset 2
- **Read:** CS:APP §3.1–3.6; LLP ch. 1–2; MXA ch. 1–3; COA ch. 10–11
- **Practice:** CS:APP §3.4–3.6 practice problems; CS 61 Assembly exercises

## Unit 06: Machine-level programming II: procedures, stack, security
- **Rules:** [[rules/06_procedures-stack-security]] · **Deck:** [[Aula/class-06/class-06-procedures-stack-security.pdf]] · **Lab:** [[Labs/lab-06-procedures-stack-security/README|CMU Attack Lab (self-study)]]
- **Model course:** CS 61 Unit 2; Columbia lecture 08; CMU Attack Lab
- **Read:** CS:APP §3.7–3.11; Fog manual 5 (online); SCC ch. 2–3; MEC++ Item 24; LLP ch. 14
- **Practice:** CS:APP §3.7–3.10 practice problems; CS 61 Test 2

## Unit 07: Compilation, linking and loading
- **Rules:** [[rules/07_linking-loading]] · **Deck:** [[Aula/class-07/class-07-linking-loading.pdf]] · **Lab:** [[Labs/lab-07-linking-loading/README|none public (pending decision)]]
- **Model course:** CMU 15-213 Linking lecture
- **Read:** CS:APP ch. 7; ACC ch. 2–11; LLP ch. 5, 15; ECP ch. 5; TLPI ch. 41–42; Lakos ch. 3–6
- **Practice:** CS:APP ch. 7 practice and homework problems

## Unit 08: Memory hierarchy and caches
- **Rules:** [[rules/08_caches]] · **Deck:** [[Aula/class-08/class-08-caches.pdf]] · **Lab:** [[Labs/lab-08-caches/README|CMU Cache Lab]]
- **Model course:** CS 61 Unit 5; CMU Cache Lab
- **Read:** CS:APP ch. 6; H&P ch. 2, App. B; COA ch. 4–5; OC++ ch. 2; Drepper
- **Practice:** CS:APP §6.4–6.5 practice problems

## Unit 09: Dynamic memory allocation: writing a malloc
- **Rules:** [[rules/09_malloc]] · **Deck:** [[Aula/class-09/class-09-malloc.pdf]] · **Lab:** [[Labs/lab-09-malloc/README|CS 61 Pset 1 + CMU Malloc Lab]]
- **Model course:** CS 61 Unit 1, Pset 1; CMU Malloc Lab; MIT L11–L12
- **Read:** CS:APP §9.9–9.11; K&R §8.7; TLPI ch. 7; MCD ch. 4; EC++ Items 49–52
- **Practice:** CS:APP §9.9 practice problems; CS 61 Test 1 allocator questions

## Unit 10: Exceptions, the kernel and virtual memory
- **Rules:** [[rules/10_kernel-virtual-memory]] · **Deck:** [[Aula/class-10/class-10-kernel-virtual-memory.pdf]] · **Lab:** [[Labs/lab-10-kernel-virtual-memory/README|CS 61 WeensyOS + Fork]]
- **Model course:** CS 61 Unit 3, Pset 3a/3b
- **Read:** CS:APP §1.7, §8.1–8.3, §9.1–9.8; MOS ch. 3; LKD ch. 5, 12, 15; LLP ch. 4, 6
- **Practice:** CS:APP §9.6 practice problems (address translation); CS 61 Kernel exercises; Test 3

## Unit 11: Processes, signals and the shell
- **Rules:** [[rules/11_processes-signals-shell]] · **Deck:** [[Aula/class-11/class-11-processes-signals-shell.pdf]] · **Lab:** [[Labs/lab-11-processes-signals-shell/README|CS 61 sh61 + CMU Shell Lab]]
- **Model course:** CS 61 Unit 4, Pset 4; CMU Shell Lab
- **Read:** CS:APP §8.4–8.8, §10.8–10.9, §12.1–12.2; TLPI ch. 20–28, 34, 44; APUE ch. 7–10
- **Practice:** CS:APP §8.4–8.5 practice problems; CS 61 Process exercises

## Unit 12: System I/O and caching I/O
- **Rules:** [[rules/12_system-io]] · **Deck:** [[Aula/class-12/class-12-system-io.pdf]] · **Lab:** [[Labs/lab-12-system-io/README|CS 61 io61]]
- **Model course:** CS 61 Unit 5, Pset 5
- **Read:** CS:APP ch. 10, §9.3; TLPI ch. 4–5, 13–14; APUE ch. 3, 5, 14; LKD ch. 16
- **Practice:** CS:APP ch. 10 practice problems; CS 61 Storage exercises; Test 4

## Unit 13: C++ II: templates, the STL and the cost model
- **Rules:** [[rules/13_cpp-templates-stl]] · **Deck:** [[Aula/class-13/class-13-cpp-templates-stl.pdf]] · **Lab:** [[Labs/lab-13-cpp-templates-stl/README|original lab: small_vector<T, N>]]
- **Model course:** Columbia W4995 lectures 10–17
- **Read:** Tour ch. 6–13; EMC++ ch. 1–4, 6; MEC++ Items 28–29; MCD ch. 1–3, 7; CHP ch. 4–6, 8, 10
- **Practice:** MXC++ Items 1–11; Sedgewick Parts 1–4 exercises

## Unit 14: Concurrency I: threads and synchronization
- **Rules:** [[rules/14_concurrency]] · **Deck:** [[Aula/class-14/class-14-concurrency.pdf]] · **Lab:** [[Labs/lab-14-concurrency/README|CS 61 Flockchain]]
- **Model course:** CS 61 Unit 6, Pset 6
- **Read:** CS:APP ch. 12; CCiA ch. 1–4, 6; Tour ch. 15; EMC++ Items 35–39; TLPI ch. 29–33, 55
- **Practice:** CS:APP ch. 12 practice problems; CS 61 Synch exercises; Test 5

## Unit 15: Concurrency II: the memory model, atomics and parallel hardware
- **Rules:** [[rules/15_memory-model-atomics]] · **Deck:** [[Aula/class-15/class-15-memory-model-atomics.pdf]] · **Lab:** [[Labs/lab-15-memory-model-atomics/README|MIT 6.172 HW10 + HW4]]
- **Model course:** MIT 6.172 L6–L8, L16–L17; Columbia bonus
- **Read:** CCiA ch. 5, 7, 8; MC ch. 19; EMC++ Item 40; H&P ch. 5; Drepper §6
- **Practice:** H&P ch. 5 exercises (solutions manual on disk)

## Unit 16: Capstone: performance engineering and SIMD
- **Rules:** [[rules/16_performance-simd-capstone]] · **Deck:** [[Aula/class-16/class-16-performance-simd-capstone.pdf]] · **Lab:** [[Labs/lab-16-performance-simd-capstone/README|MIT 6.172 HW2, HW3, Project 1]]
- **Model course:** MIT 6.172 L1–L4, L9–L10
- **Read:** CS:APP ch. 5; Fog manuals 1–4; H&P ch. 3–4; MXA ch. 4–16; OC++ ch. 1, 3, 7; CHP ch. 3, 14
- **Practice:** CS:APP ch. 5 practice problems; CS 61 2025 Final
