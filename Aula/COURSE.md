# C and C++ through Computer Systems — course page

Self-study course: C (C17) and modern C++ (C++20) learned from the machine up — data representation, assembly, the C++ object model, linking, caches, allocators, the kernel and virtual memory, processes and I/O, concurrency and the memory model, and performance engineering. Built from the syllabus research of 2026-12-11 (`.agent/notes/syllabus-research.md`). Programme and unit × book map: `rules/99_course_program.md`; per-unit plan: `Map/class-plan.md`.

## Model courses

### Primary: Harvard CS 61, *Systems Programming and Machine Organization* (Fall 2026)

- Site: https://cs61.seas.harvard.edu/site/2026/ · instructor **Eddie Kohler**, preceptor Kitty Ascrizzi (https://cs61.seas.harvard.edu/site/2026/Staff/) · lectures Mon/Wed 9:45–11:00, SEC 1.321.
- Language: C++ written in C style at the low level; students read and explain C, C++ and x86-64 assembly (https://cs61.seas.harvard.edu/site/2026/CourseDescription/).
- Textbook: CS:APP3e with a per-unit section map (https://cs61.seas.harvard.edu/site/2026/Textbook/). Undefined behaviour is taught from Regehr and Lattner because the book "contains misstatements about integer overflow".
- Grading: 60% tests and final, 25% participation, 15% assignment turn-ins.
- Public material: lecture notes, pset handouts (https://github.com/cs61/cs61-f26-psets), exercise sets with solutions (Datarep, Asm, Kernel, Process, Storage, Synch), Tests 1–5 and the 2025 Final with solutions, lecture code (https://github.com/cs61/cs61-lectures).
- The week-by-week schedule is **not public** (`/site/2026/Schedule` 404, `/site/2025/Schedule` 401). Pset dates give the real pacing:

| Weeks (2026) | CS 61 unit | Work |
|---|---|---|
| 1–4 (9/2–9/27) | Data representation | Pset 0, Pset 1 Malloc (1A tests due 9/8, 1B 9/18, 1C 9/27); Test 1 tentatively 9/17 |
| 5 (9/28–10/4) | Assembly | Pset 2 BinaryBomb (due 10/4) |
| 6–7 (10/5–10/18) | Kernel | Pset 3a WeensyOS (phases 1–5 due 10/13), 3b Fork (due 10/18) |
| 8–9 (10/19–11/2) | Process control | Pset 4 Shell (4a 10/26, 4b 11/2) |
| 10–11 (11/3–11/16) | Storage | Pset 5 Stdio (5a 11/10, 5b 11/16) |
| 12–14 (11/17–12/9) | Synchronization (+ networking) | Pset 6 Flockchain (due 12/3, extension 12/9); project day 12/9 |

### Runner-up and schedule backbone: Brown CSCI 0300, *Fundamentals of Computer Systems* (Spring 2026)

- Schedule https://cs.brown.edu/courses/csci0300/s26/schedule/ · syllabus https://cs.brown.edu/courses/csci0300/s26/syllabus · instructors **Deepti Raghavan** and **Malte Schwarzkopf** · lecture code https://github.com/csci0300/cs300-lectures.
- No textbook. 27 public lectures (Jan 22–May 5, 2026) in four blocks: Systems Basics, OS, Concurrency, Distributed. Projects: Snake, DMalloc, Caching I/O, WeensyOS, Concurrent Store, Distributed Store; Labs 0–6 (Setup, C & Build Tools, Debugging, Assembly, Intro to WeensyOS, Processes, Threads); a Sanitizers section.

### Supplements

- **MIT 6.172** *Performance Engineering of Software Systems*, Fall 2018 (OCW), **Charles Leiserson** and **Julian Shun**: https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/ — measurement, bit hacks, vectorisation, what compilers can and cannot do, storage allocation, caches, lock-free synchronization, work/span. Tooling (Cilk, AWS grading) is dated: use OpenCilk or `std::thread`/OpenMP and Linux `perf`.
- **Columbia COMS W4995** *C++ Deep Dive for C Programmers*: Spring 2026 **Jae Woo Lee** (https://c2cxx.github.io/www/2026-1/), Fall 2026 **Hans J. Montero** (https://c2cxx.github.io/www/2026-9/) — C++ from memory layout up: Basic-4, MyString, templates, move semantics, Vec<T>, vtables and inheritance layout, STL, template metaprogramming, smart pointers, threads and atomics. Lab handouts not public; lecture code is.
- **Lab bank: CMU 15-213/15-513** *Introduction to Computer Systems*, Spring 2026, Dave Andersen, Nathan Beckmann, Brian Railing: https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/ (CS:APP3e + K&R). Self-study lab handouts (Data, Bomb, Attack, Architecture, Cache, Performance, Shell, Malloc, Proxy): http://csapp.cs.cmu.edu/3e/labs.html.
- Single labs from Princeton COS 217 (Fall 2026; ARM assembly, buffer overrun), Cornell CS 3410 (Fall 2026; RISC-V counterparts), Stanford CS107 (Autumn 2026; C strings, heap allocator).

## Units

| Unit | Title | CS 61 / other source | Lab |
|---|---|---|---|
| 01 | The C toolchain and the C abstract machine | CS 61 Unit 1, Pset 0; CMU L0 | [lab 01](../Labs/lab-01-toolchain-abstract-machine/) |
| 02 | Bits, integers and floating point | CS 61 Unit 1; CMU Data Lab | [lab 02](../Labs/lab-02-bits-integers-floats/) |
| 03 | Objects in memory, pointers and undefined behaviour | CS 61 Unit 1; Brown Lab 2 | [lab 03](../Labs/lab-03-memory-pointers-ub/) |
| 04 | C++ I: the object model, RAII and move semantics | Columbia lectures 01–07 | [lab 04](../Labs/lab-04-cpp-object-model-raii/) |
| 05 | Machine-level programming I: x86-64 basics | CS 61 Unit 2, Pset 2 | [lab 05](../Labs/lab-05-x86-64-basics/) |
| 06 | Machine-level programming II: procedures, stack, security | CS 61 Unit 2; Columbia lecture 08; CMU Attack Lab | [lab 06](../Labs/lab-06-procedures-stack-security/) |
| 07 | Compilation, linking and loading | CMU *Linking* lecture | [lab 07](../Labs/lab-07-linking-loading/) (no public lab) |
| 08 | Memory hierarchy and caches | CS 61 Unit 5; CMU Cache Lab | [lab 08](../Labs/lab-08-caches/) |
| 09 | Dynamic memory allocation: writing a malloc | CS 61 Unit 1, Pset 1; CMU Malloc Lab | [lab 09](../Labs/lab-09-malloc/) |
| 10 | Exceptions, the kernel and virtual memory | CS 61 Unit 3, Pset 3a/3b | [lab 10](../Labs/lab-10-kernel-virtual-memory/) |
| 11 | Processes, signals and the shell | CS 61 Unit 4, Pset 4; CMU Shell Lab | [lab 11](../Labs/lab-11-processes-signals-shell/) |
| 12 | System I/O and caching I/O | CS 61 Unit 5, Pset 5 | [lab 12](../Labs/lab-12-system-io/) |
| 13 | C++ II: templates, the STL and the cost model | Columbia lectures 10–17 | [lab 13](../Labs/lab-13-cpp-templates-stl/) (original lab: `small_vector`) |
| 14 | Concurrency I: threads and synchronization | CS 61 Unit 6, Pset 6 | [lab 14](../Labs/lab-14-concurrency/) |
| 15 | Concurrency II: the memory model, atomics and parallel hardware | MIT 6.172 L6–L8, L16–L17; Columbia bonus | [lab 15](../Labs/lab-15-memory-model-atomics/) |
| 16 | Capstone: performance engineering and SIMD | MIT 6.172 L1–L4, L9–L10 | [lab 16](../Labs/lab-16-performance-simd-capstone/) |

The unit order follows CS 61 with two departures: the C++ units (04, 13) come from Columbia, and linking (07) and performance (16) from CMU and MIT, which CS 61 does not cover. Malloc moves from CS 61's first month to unit 09 so that it follows caches; do it earlier if you follow CS 61's calendar.

## Self-study cadence

About 1–2 weeks per unit, roughly **24 weeks**:

| Weeks | Units | Checkpoint |
|---|---|---|
| 1–4 | 01, 02, 03 | CS 61 Test 1 after unit 03 (https://cs61.seas.harvard.edu/site/2026/Test1/) |
| 5–6 | 04 | MyString + Vec<T> done |
| 7–9 | 05, 06 | CS 61 Test 2 after unit 06 |
| 10 | 07 | — |
| 11–13 | 08, 09 | Cache Lab + Malloc; revisit Test 1 allocator questions |
| 14–15 | 10 | CS 61 Test 3 |
| 16–18 | 11, 12 | CS 61 Test 4 |
| 19 | 13 | — |
| 20–22 | 14, 15 | CS 61 Test 5 |
| 23–24 | 16 | CS 61 2025 Final (https://cs61.seas.harvard.edu/site/2026/2025Final/) |

Each unit: read the rule file and the primary chapters → go through the deck → do the lab → answer the rule file's self-check questions → (optionally) a list or quiz with the project's commands (`Map/study-guide.md`).

## Environment

Linux x86-64 for most labs (WSL2, a VM, or the CS 61 Docker image); gcc and clang, gdb, valgrind, `perf`, Compiler Explorer. Windows-native MinGW gcc covers units 01, 04, 13 and the plain kernels of 15–16. Details: `Labs/README.md`.
