---
tags: [map, study-guide]
date: 2026-12-11
---
# Study Guide

How to work through the 16 units with this project's commands. Order and cadence: [[Aula/COURSE]]; per-unit readings and labs: [[Map/class-plan]]; book → unit index: [[Map/books-index]]. Code is C17/C++20 built with CMake in `Labs/` (see `Labs/README.md`); the `/lab*` commands build Python/Jupyter notebooks and are **not** used for this course's labs.

## The loop for every unit

### Before the deck
1. Read the rule file `rules/NN_<slug>.md` (learning goals, key concepts, pitfalls). Skim the self-check questions so you know what to look for.
2. Read the **primary** chapters listed in its header (CS:APP sections for most units, *A Tour of C++* for 04 and 13, Williams for 15).
3. Optional: `/summarize` a long chapter, or `/speechify rules/NN_<slug>.md` for a narrated pass.

### The deck
4. Work through `Aula/class-NN/class-NN-<slug>.pdf`. Type and run every code fragment; put the assembly in Compiler Explorer at `-O2`.

### The lab
5. Do `Labs/lab-NN-<slug>/` (real public lab; Linux for most). Write `RESULTS.md` with the measurable target, machine, compiler and flags.
6. Stuck on a handout bug? Reproduce it with the smallest program, run it under the sanitizer or gdb named in the rule file's code patterns.

### After the lab
7. Answer the self-check questions in writing, without notes.
8. `/exercise-plan <unit topics>` — real book exercises (CS:APP practice problems have answers at the end of each chapter; homework problems do not).
9. `/exam-gen <unit topics>` — an exam-style list with answer key and rubric (style: `rules/00_estilo_avaliacao.md`); `/exam-grade` your attempt.
10. `/quiz-gen` on the rule file and deck, then `/quiz-analyze` your results; repeat weak topics.
11. At the checkpoints in [[Aula/COURSE]], take the matching CS 61 test (Tests 1–5, 2025 Final; public solutions) under exam conditions.

## Command examples for this course

| Goal | Command |
|---|---|
| Turn a handout or paper into Markdown | `/convert Leituras/regehr-ub-guide.pdf` |
| New material arrived (a handout, a test) | `/intake Listas/cs61-test1.pdf` |
| Summary of a chapter | `/summarize Livros/<CS:APP file>.pdf` (pages for ch. 6) |
| Exercise list with key and rubric | `/exam-gen strict aliasing, struct padding, ASan` |
| Grade an attempt | `/exam-grade Listas/lista-L03.tex Resolucao/my-answers.pdf` |
| Book-exercise practice plan | `/exercise-plan caches: address split, blocking, miss classes` |
| Step-by-step solution | `/solution Listas/lista-L08.md` |
| Quiz | `/quiz-gen rules/15_memory-model-atomics.md` then `quiz.html` |
| Study notes for a unit | `/notes 10` (from the deck, or from the syllabus if the deck is missing) |
| NotebookLM prompts | `/notebooklm Aula/class-06/` |
| Narration for TTS | `/speechify rules/11_processes-signals-shell.md` |
| Explainer video | `/explainer x86-64 page-table walk` |
| Interactive page for one model | `/companion cache simulator (S, E, B)` — only on request |
| Cross-reference maps | `/study-map .` |

## Unit connections

| Unit | Depends on | Feeds |
|---|---|---|
| 01 toolchain | — | everything |
| 02 bits | 01 | 03, 05, 16 (bit hacks) |
| 03 memory/UB | 01–02 | 04, 06, 09, 14 (data races are UB) |
| 04 C++ object model | 03 | 06 (vtables), 09 (`operator new`), 13 |
| 05 x86-64 | 02–03 | 06, 16 |
| 06 procedures/security | 05, 04 | 07, 10 |
| 07 linking | 01, 06 | 09 (`LD_PRELOAD` malloc), 13 (templates and the ODR) |
| 08 caches | 03 | 09, 12, 13 (container cost), 15 (coherence), 16 |
| 09 malloc | 03, 08 | 10 (`sbrk`/`mmap`), 16 (re-profile) |
| 10 kernel/VM | 06, 09 | 11 (fork), 12 (page cache, mmap) |
| 11 processes/shell | 10 | 12, 14 |
| 12 I/O | 08, 10, 11 | 14 (Flockchain builds on io61), 16 |
| 13 templates/STL | 04, 07, 08 | 14 (`std::thread`, RAII locks) |
| 14 concurrency I | 11–13 | 15 |
| 15 memory model | 08, 14 | 16 |
| 16 performance | all | — |

## Platform reminder

Units 02, 03, 05–12 and 14 need Linux (WSL2, VM or the CS 61 Docker image); 01, 04, 13 and the plain kernels of 15–16 also run natively with MSYS2 MinGW gcc. MinGW has no sanitizer runtimes.
