# Self-study syllabus: C and C++ through computer architecture

Research date: 2026-12-11. All course pages below were fetched during this session unless marked otherwise.

**How to read the confidence markers**

- **[V]** I fetched it this session (course page, publisher or author TOC, or a course reading list that cites the book's section numbers).
- **[M]** The book's standard table of contents as I know it, not re-fetched this session. Check it against your copy on disk before relying on a chapter number.
- **"Not public"** means the page exists but returned 401, 403 or 404, so its contents are unverifiable.

---

## 1. Primary course: Harvard CS 61, *Systems Programming and Machine Organization* (Fall 2026)

| Field | Verified fact |
|---|---|
| URL | https://cs61.seas.harvard.edu/site/2026/ |
| Instructor | Eddie Kohler, with Kitty Ascrizzi as preceptor (https://cs61.seas.harvard.edu/site/2026/Staff/) |
| Term | Fall 2026, lectures Mon/Wed 9:45–11:00, SEC 1.321. The pset handout repo is `cs61/cs61-f26-psets` (https://github.com/cs61/cs61-f26-psets) |
| Language | **C++** is the implementation language, written in C style at the low level. Students read and explain C, C++ and x86-64 assembly (https://cs61.seas.harvard.edu/site/2026/CourseDescription/) |
| Textbook | CS:APP3e. A per-unit section map is published at https://cs61.seas.harvard.edu/site/2026/Textbook/ |
| Grading | 60% tests and final, 25% participation, 15% assignment turn-ins. "At least 3 tests and a final", and AI use downweights pset grades |
| Public material | Lecture notes, pset handouts, exercise sets with solutions, past tests with solutions (Test 1–5, 2025 Final), lecture code (https://github.com/cs61/cs61-lectures) |

### Units and textbook sections (copied from the CS 61 Textbook page) [V]

| CS 61 unit | CS:APP3e sections given by the course |
|---|---|
| 1 Data representation | §1.1–1.4; integers §2.1–2.3; arrays, structs and unions §3.8–3.9; dynamic allocation §9.9; memory bugs §9.11; floating point §2.4; GC §9.10. **Undefined behaviour** is not covered by the book ("the textbook contains misstatements about integer overflow"), so the course assigns John Regehr's "A Guide to Undefined Behavior in C and C++" and Chris Lattner's "What Every C Programmer Should Know About Undefined Behavior" |
| 2 Assembly & machine programming | §1.4, §3.0–3.7; compiler optimizations §5–5.6, §5.14 |
| 3 Kernel | §1.7, §8.1–8.3, §9–9.3, §9.5–9.8 (fork implementation §9.8.2) |
| 4 Process control | §8.4–8.5, §10.8–10.9, §12.1–12.2 |
| 5 Storage | §1.5–1.6, ch. 6, §5.12, §10.1–10.5, §10.10, §9.3 |
| 6 Synchronization | ch. 12 (threads §12.3, thread safety §12.7). The course says the book is "not as strong" here |

The site also lists lecture pages for Networking and an EthiCS module on UTF-8.

### Problem sets (Fall 2026) [V]

| Pset | Content | Dates stated on the pset page or in announcements |
|---|---|---|
| 0 Warmup | C++ refresher, ungraded, solutions provided | — |
| 1 Malloc | A debugging allocator (`m61_malloc`/`m61_free`/statistics). It reuses freed memory, avoids fragmentation, and catches double frees, wild frees and boundary writes | 1A posted 9/3, tests due Tue 9/8; 1B due Fri 9/18; 1C final due Sun 9/27 |
| 2 BinaryBomb | A per-student x86-64 bomb defused with gdb | Posted 9/27, due Sun 10/4 |
| 3a WeensyOS | A tiny x86-64 OS: process isolation, virtual memory, page tables, syscalls (CS:APP §9.7, Fig. 9.23) | Posted 10/6, phases 1–5 due Tue 10/13 |
| 3b Fork | `fork` and `exit` in WeensyOS | Posted 10/12, due Sun 10/18 |
| 4 Shell | `sh61`: commands, `;`, `&&`/`\|\|`, pipes, background jobs, redirections, `cd` | 4a due Mon 10/26, 4b due Mon 11/2 |
| 5 Stdio | `io61`: a buffered I/O library, single-slot caches, optional mmap/prefetch, performance leaderboard | 5a due Tue 11/10, 5b due Mon 11/16 |
| 6 Flockchain | Thread-safe `io61` with byte-range locks ("flocks") | Posted 11/18, due Thu 12/3 (extension to 12/9) |
| Project (optional) | Extra-credit individual systems project with a one-on-one interview | Intent by 11/10, project day Wed 12/9 |

Sections: 1 Allocation metadata · 2 Internal metadata · 3 Allocator debugging · 5 Kernel questions · 6 WeensyOS fork · 7 Process control exercises · 8 Single-slot cache · 9 Threads & bathrooms · 10 Synchronization.
Exercise sets (with solutions): Datarep, Asm, Kernel, Process, Storage, Synch.

**Week-by-week schedule: not public.** `/site/2026/Schedule` returns 404 and `/site/2025/Schedule` returns 401 (Harvard login). The pset dates above give the real pacing:

| Weeks (2026) | Unit | Work |
|---|---|---|
| 1–4 (9/2–9/27) | Data representation | Pset 0, Pset 1 (A/B/C); Test 1 tentatively Thu 9/17 |
| 5 (9/28–10/4) | Assembly | Pset 2 |
| 6–7 (10/5–10/18) | Kernel | Pset 3a, 3b |
| 8–9 (10/19–11/2) | Process control | Pset 4a/4b |
| 10–11 (11/3–11/16) | Storage | Pset 5a/5b |
| 12–14 (11/17–12/9) | Synchronization (+ networking) | Pset 6, project day 12/9, final (date TBA on site) |

### Why CS 61 over the other candidates

1. **It is the only Ivy course that teaches C and C++ together at the machine level.** The psets are C++, but they make you build what C++ normally hides: an allocator, a kernel's page tables, a stdio layer. This matches your goal more closely than any C-only course.
2. **Its textbook is CS:APP3e, mapped section by section.** That is your main on-disk book, so the readings plug straight in.
3. **It treats undefined behaviour explicitly** (Regehr and Lattner readings), which CS:APP gets wrong. Unit 6 uses `std::thread`, `std::mutex`, `std::atomic` and `std::condition_variable` (the Test 5 questions use them), which gets you into C++ concurrency.
4. **The labs are complete and public**: handout repo on GitHub, Docker setup, and past tests with full solutions.
5. **Weakness:** the lecture-by-lecture schedule is not public, and the course does not cover linking, SIMD or the C++ object model. Brown, MIT and Columbia fill those gaps.

### The other courses compared

| Course | Verified status | Verdict |
|---|---|---|
| **Brown CSCI 0300** *Fundamentals of Computer Systems* | Spring 2026, Deepti Raghavan & Malte Schwarzkopf; schedule https://cs.brown.edu/courses/csci0300/s26/schedule/; syllabus …/s26/syllabus. **Textbook: none.** Projects: 1 Snake, 2 DMalloc, 3 Caching I/O, 4 WeensyOS, 5A Concurrent Store, 5B Distributed Store. Labs 0–6: Setup, C & Build Tools, Debugging, Assembly, Intro to WeensyOS, Processes, Threads. Sections include Sanitizers. Grading: projects 48%, labs 10%, midterm 13%, final 16%, PLQs 10%, SRC 3%. The page says "not the current iteration", but no f26 site was found (404) | **Runner-up, and your schedule backbone.** It descends from CS 61 (it reuses WeensyOS) and has a **fully public week-by-week schedule** (27 lectures, Jan 22–May 5, 2026, in four blocks: Systems Basics, OS, Concurrency, Distributed). It has no textbook mapping and ends in distributed systems, which is out of your scope |
| **Princeton COS 217** *Introduction to Programming Systems* | Fall 2026, J.P. Singh (lead), Christopher Moretti, Brian Kernighan (preceptor). https://www.cs.princeton.edu/courses/archive/fall26/cos217/. Assignments: 0 Survey, 1 De-Comment, 2 String Module, 3 Symbol Table, 4 Directory/File Trees, 5 ARM Assembly Programming (BigInt), 6 Buffer Overrun Attack. Books: King *C Programming: A Modern Approach*, Kernighan & Pike *Practice of Programming*, Pyeatt & Ughetta *ARM 64-bit Assembly Language* | Strong on **C modularity, ADTs and AArch64**. Use it for your ARM material. No caches, VM, concurrency or C++ |
| **Cornell CS 3410** *Computer System Organization and Programming* | Fall 2026, Prof. Sampson. https://www.cs.cornell.edu/courses/cs3410/2026fa/. A1 Printf, A2 Minifloat, A3 Huffman, A4 CPU Simulator, A5–A6 RISC-V Assembly, A7 Buffer Overflow, A8 Cache Simulator, A9 Subprocess, A10 Concurrent Hash Table; ends with Rust. CS 4410 (OS) Spring 2026 exists | Good, but it uses **RISC-V** and ends with Rust, not C++ |
| **Penn CIS 2400** / **CIS 4480/5480** | CIS 2400 Fall 2026, Kyrie Dowling & Travis McGaha, https://www.cis.upenn.edu/~cis2400/current/: HW0 C, UTF-8, CMOS & gates, sequential logic, RISC-V, decoder, C strings, deque/RPN, RISC-V disassembler, J compiler. CIS 5480 Fall 2026, https://www.seas.upenn.edu/~cis5480/26fa/: penn-vec, penn-shell, PennFAT, PennOS. CIS 3800 was renumbered to CIS 4480 | 2400 is gate-level plus RISC-V; 5480 is a large C OS project. Neither covers C++ or x86 |
| **Columbia COMS W3157** *Advanced Programming* | The newest public page at https://www.cs.columbia.edu/~jae/3157/ is **Spring 2022** (Jae Woo Lee): C, pointers, file I/O, fork/exec, sockets, HTTP | Out of date and web-oriented. No later public page verified |
| **Columbia COMS W4118** (OS) | Not fetched | Unverified this session |

**Canonical non-Ivy references:**

| Course | Verified status | Role |
|---|---|---|
| **CMU 15-213/15-513** *Introduction to Computer Systems* | Spring 2026, Dave Andersen, Nathan Beckmann, Brian Railing; https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/ (schedule.html, labs.html). The Fall 2026 site is 403 (not public). Texts: CS:APP3e plus K&R 2nd. Labs (weight): **L0 C Programming 2%, L1 Data 7%, L2 Bomb 6%, L3 Attack 4%, L4 Cache 5%, L5a/b Malloc 4%+7%, L6 Shell (tsh) 7%, L7 Proxy 4%, L8 SFS 4%.** Every lecture lists its CS:APP chapters (e.g., Linking ch. 7; Memory Hierarchy 6.1–6.3; Cache Memories 6.4–6.7; VM 9.1–9.8; Malloc 9.9–9.12; Code Optimization ch. 5; ECF 8.1–8.8; I/O ch. 10; Network 11; Concurrency/Sync 12) | **Your lab bank.** Self-study handouts for Data, Bomb, Attack, Architecture, Cache, Performance, Shell, Malloc and Proxy labs are at http://csapp.cs.cmu.edu/3e/labs.html. A bomb and attack targets you can run without a grading server are posted there too. Solutions are for instructors only |
| **MIT 6.172** | See §2 | Supplement |
| **Stanford CS107** *Computer Organization & Systems* | Autumn 2026, Jerry Cain; https://web.stanford.edu/class/cs107/. 27 lectures over 10 weeks: integers/bits → C strings & buffer overflows → pointers, stack/heap → generics with `void*` and function pointers → x86-64 (ALU, control flow, call/return) → heap management → optimization → caching. Assign0–6 (assign6 = Heap Allocator); Labs 1–7 | A C-only, very clear alternative. A good second pass on generics and on the heap allocator |

---

## 2. Supplementary courses

### 2a. MIT 6.172 *Performance Engineering of Software Systems* (Fall 2018, OCW) [V]

- URL: https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/ (calendar, assignments and projects pages verified)
- Instructors: Charles Leiserson and Julian Shun. Language: C (with Cilk for parallelism). Prereqs: 6.004, 6.006, 6.031.
- Lectures: L1 Intro & Matrix Multiplication · L2 Bentley's Rules · L3 Bit Hacks · L4 Architecture & Vectorization · L5 C to Assembly · L6 Multicore Programming · L7 Races & Parallelism · L8 Analysis of Multithreaded Algorithms · L9 What Compilers Can and Cannot Do · L10 Measurement & Timing · L11 Storage Allocation · L12 Parallel Storage Allocation · L13 Cilk Runtime · L14 Caching & Cache-Efficient Algorithms · L15 Cache-Oblivious Algorithms · L16 Nondeterministic Programming · L17 Synchronization without Locks · L18 DSLs & Autotuning · L19 Leiserchess · L20 Speculative Parallelism · L22 Graph Optimization.
- Homework: HW1 Basic Tools/C Primer, HW2 Profiling, HW3 Vectorization, HW4 Cilk & Reducers, HW5 Theory of Performance Engineering, HW6 Simple Storage Allocation, HW7 Dynamic Analysis Tools, HW8 Caching & Cachegrind, HW9 Deterministic Execution, HW10 Data Synchronization.
- Projects: 1 Bit Hacks, 2 Collision Detection, 3 Serial Dynamic Memory Allocation, 4 Leiserchess.
- **What it adds:** measurement discipline, vectorization and SIMD, what compilers can and cannot optimize, cache-oblivious algorithms, lock-free synchronization, and work/span analysis. CS 61 has almost none of this.
- **Caveat:** the course is from 2018, and its tooling (the Cilk toolchain, AWS-based grading) has aged. Run the handouts with OpenCilk or plain `std::thread`/OpenMP, and Linux `perf`.

### 2b. Columbia COMS W4995 *C++ Deep Dive for C Programmers* (Spring 2026 and Fall 2026) [V]

- Spring 2026: Jae Woo Lee, https://c2cxx.github.io/www/2026-1/. Fall 2026: Hans J. Montero, https://c2cxx.github.io/www/2026-9/.
- Lecture sequence (Spring 2026): C to C++, compiling and linking C++ · **Basic-4** (constructors and destructors, stack vs. heap allocation, copy construction, copy elision, copy assignment) · MyString class (operator overloading, exceptions) · function templates and the template compilation model · growable array (strong exception guarantee) · **move semantics** (rvalue references, `std::move`) · **Vec<T>** (value semantics, placement `new`, stack/heap diagrams) · **inheritance: memory layout of derived classes, vtables, multiple and virtual inheritance** · I/O streams · STL sequence containers · iterators · associative containers · **template metaprogramming** (tag dispatch, SFINAE, `if constexpr`, concepts) · functors, lambdas, ranges · RNG · value categories, perfect forwarding, variadic templates, fold expressions · **smart pointers** (SmartPtr<T> from scratch, `make_shared` single allocation, `weak_ptr`, `unique_ptr`) · bonus: threads, pthreads vs. `std::thread`, **false sharing**, `jthread`/`scoped_lock`, condition variables, atomics, release/acquire.
- Labs 1–5 are listed with dates, but their handouts are not publicly linked (unverifiable). Lecture code and outlines are public.
- **What it adds:** modern C++ taught **from memory layout up**: where objects live, what copies and moves cost, how vtables work. That is your "C++ seen from the machine" goal, and no systems course covers it.
- (Also verified: Bjarne Stroustrup teaches a Columbia W4995 *Design Using C++* section in Fall 2026, https://www.cs.columbia.edu/education/courses/course/COMSW4995-002/39713/. It is a graduate design seminar, not a programming course, so it is not recommended as a self-study model.)

---

## 3. Merged self-study syllabus (16 units)

**Course spine:** CS 61's unit order. Units 4 and 13 add the Columbia C++ material, and Unit 16 adds MIT 6.172. Labs come from CS 61 and CMU first, then MIT, Brown, Princeton and Cornell. **Pacing:** about 1–2 weeks per unit, roughly 24 weeks in total. **Environment:** Linux x86-64 (a Docker container or VM on Windows; CS 61 provides `cs61-run-docker`), gcc and clang, gdb, valgrind, `perf`, Compiler Explorer.

Abbreviations: CS:APP = Bryant & O'Hallaron 3e; SM = CS:APP instructor's solution manual (2nd ed); H&P = Hennessy & Patterson 6e; COA = Stallings 8e; MOS = Tanenbaum & Bos 4e; K&R = Kernighan & Ritchie 2e; T&G = Tondo & Gimpel; MC = Gustedt *Modern C* (2020); EC = Seacord *Effective C*; SCC = Seacord *Secure Coding in C and C++* (assumed 2nd ed., 2013); ECP = van der Linden; Tour = Stroustrup *A Tour of C++* 2e; TC++PL3 = *The C++ Programming Language* 3e; EC++ / MEC++ / EMC++ = Meyers; MXC++ = Sutter; MCD = Alexandrescu; CCiA = Williams 1e; OC++ = Guntheroth; CHP = Andrist & Sehr 2e; ACC = Stevanovic; TLPI = Kerrisk; APUE = Stevens & Rago 3e; LKD = Love 3e; LLP = Zhirkov; MXA = Kusswurm 2019; Fog = Agner Fog manuals 1–5; Sedg = Sedgewick *Algorithms in C++* 1–4; Lakos; PCM = Scott *Professional CMake*.

---

### Unit 1: The C toolchain and the C abstract machine
- **Goals:** compile, assemble and link by hand (`-E`, `-S`, `-c`); `make`; gdb basics; how C's abstract machine differs from the hardware; the warning flags (`-Wall -Wextra -O2 -g`).
- **Readings:** CS:APP ch. 1 (§1.1–1.4) [V]; K&R ch. 1–4 [M] with T&G exercise solutions; MC Levels 0–1 (ch. 1–8) [M]; EC ch. 1–2 [V]; PCM introductory chapters on targets and builds [M, check your edition].
- **Lab:** CS 61 **Pset 0** (https://cs61.seas.harvard.edu/site/2026/Pset0/), then CMU **L0 C Programming Lab** (a queue in C; its writeup and tar file are linked from the Jan 13 "Overview" row of the 15-213 Spring 2026 schedule page, not from the csapp labs page). Work selected K&R exercises against T&G.

### Unit 2: Bits, integers and floating point
- **Goals:** two's complement, unsigned/signed conversions, overflow, shifts, masks; IEEE 754, rounding, denormals; why `int` overflow is UB while `unsigned` wraps.
- **Readings:** CS:APP §2.1–2.4 [V]; SM ch. 2; EC ch. 3–4 [V]; COA ch. 9 *Computer Arithmetic* [M]; MC ch. 5 [M]; *Hacker's Delight* ch. 2 (gap book).
- **Lab:** CMU **Data Lab** (self-study handout, http://csapp.cs.cmu.edu/3e/labs.html) and the CS 61 **Data representation exercises** (https://cs61.seas.harvard.edu/site/2026/DatarepEx/). Optional: Cornell **A2 Minifloat** or Penn **HW01 UTF-8 & saturated addition**.

### Unit 3: Objects in memory, pointers and undefined behaviour
- **Goals:** sizes, alignment, padding, structs/unions/arrays; pointer arithmetic; arrays vs. pointers; effective type and strict aliasing; lifetime and storage duration; UB taxonomy; **AddressSanitizer, UBSan, MSan, Valgrind**.
- **Readings:** CS:APP §3.8–3.9, §9.11 [V]; Regehr and Lattner UB series (links in §5); MC ch. 11 *Pointers*, ch. 12 *The C memory model*, ch. 13 *Storage* [M]; EC ch. 2, 6, 11 [V]; ECP ch. 3 (declarations), 4 and 9–10 (arrays vs. pointers) [M]; SCC ch. 2 *Strings*, ch. 5 *Integer Security* [M]; K&R ch. 5–6.
- **Lab:** Brown **Lab 2 (Debugging)** and Section 3 **Working with Sanitizers**, from https://cs.brown.edu/courses/csci0300/s26/schedule/; Stanford CS107 **assign2 C Strings**; CS 61 Test 1 (solutions public).

### Unit 4: C++ for C programmers I — the object model, RAII and move semantics
- **Goals:** constructors and destructors as code the compiler inserts; the rule of 0/3/5; copy elision; rvalue references and move; the strong exception guarantee; class layout; how to read C++ in Compiler Explorer.
- **Readings:** Columbia W4995 lectures 01–07 (https://c2cxx.github.io/www/2026-1/); Tour ch. 1–5 [V]; EC++ items 5–17 [M]; EMC++ ch. 5, items 23–30 (move and forwarding) [M]; MXC++, exception-safety section [M]; TC++PL3 ch. 10–11 for mechanics only (it predates C++11) [M].
- **Lab:** follow Columbia's lectures and build **MyString**, then **Vec<T>** (growable, strong guarantee, placement `new`, move constructor). Columbia's actual lab handouts are not public, so these are its lecture-code exercises. Optional: CS 61's C++ "Patterns" and "Containers" notes.

### Unit 5: Machine-level programming I — x86-64 basics
- **Goals:** registers, operand forms, `mov`/`lea`/arithmetic, condition codes, jumps, loops and switch tables; read `-O0` vs. `-O2` code; AT&T vs. Intel syntax.
- **Readings:** CS:APP §3.1–3.6 [V]; SM ch. 3 (**its ch. 3 solutions target IA32/x86-64 2e numbering, so use with care**); LLP ch. 1–2 [V]; MXA ch. 1–3 [V] (note: Windows/MASM and Intel syntax); COA ch. 10–11 *Instruction Sets* [M].
- **Lab:** CS 61 **Pset 2 BinaryBomb**, or CMU **Bomb Lab** (the self-study bomb on the csapp labs page needs no grading server). Also the CS 61 **Assembly exercises**.

### Unit 6: Machine-level programming II — procedures, stack, objects in assembly, security, ARM64 contrast
- **Goals:** the System V calling convention, stack frames, callee- and caller-saved registers; arrays and structs in assembly; **virtual dispatch through vtables at the instruction level**; buffer overflows, stack canaries, NX, ASLR, ROP; AArch64 for contrast.
- **Readings:** CS:APP §3.7–3.11 [V]; Fog manual 5 *Calling conventions* [V]; SCC ch. 2–3 *Strings*, *Pointer Subterfuge* [M]; MEC++ item 24 (cost of virtual functions, MI, RTTI) [M]; Columbia lecture 08 (inheritance, vtables); LLP ch. 14 *Translation Details* [V]. ARM: Princeton COS 217 slides on ARM architecture, control flow and functions (https://www.cs.princeton.edu/courses/archive/fall26/cos217/classes.php).
- **Lab:** CMU **Attack Lab** (code injection and ROP; self-study targets with `-q`). ARM variant: Princeton COS 217 **Assignment 5 (BigInt in AArch64)** and **Assignment 6 (Buffer Overrun Attack)**. Cornell **A7 Buffer Overflow** is the RISC-V counterpart.

### Unit 7: Compilation, linking and loading
- **Goals:** symbols and relocation, ELF sections, static vs. dynamic libraries, PIC/GOT/PLT, symbol interposition (`LD_PRELOAD`), C++ name mangling, the ODR, inline/template instantiation and the linker, physical design, CMake targets.
- **Readings:** CS:APP ch. 7 [V]; ACC ch. 2–11 [V]; LLP ch. 5 *Compilation Pipeline*, ch. 15 *Shared Objects and Code Models* [V]; ECP ch. 5 *Thinking of Linking* [M]; TLPI ch. 41–42 *Shared Libraries* [V]; Lakos Part I–II (components, physical hierarchy, levelization, insulation) [M]; PCM chapters on libraries, linking and install [M].
- **Lab:** CS:APP ch. 7 homework problems (real exercises in the book; solutions in the SM, but chapter numbering may differ). **No course among those verified has a dedicated linking lab.** The library-interpositioning build in CS:APP §7.13 (wrap `malloc` at compile, link and run time) is a worked example, not a lab. Ask before turning it into an original lab.

### Unit 8: Memory hierarchy and caches
- **Goals:** locality; cache organization (sets, ways, blocks), hits and misses, write policies; the cost model of the hierarchy; loop blocking and transposition; TLBs; hardware prefetching; measuring with `perf stat` and cachegrind.
- **Readings:** CS:APP ch. 6 [V]; H&P ch. 2 *Memory Hierarchy Design* and App. B *Review of Memory Hierarchy* [V via third-party listing / M]; COA ch. 4 *Cache Memory*, ch. 5 *Internal Memory* [M]; Drepper §§2–6 (gap book); OC++ ch. 2 *Computer Behavior Affecting Optimization* [M].
- **Lab:** CMU **Cache Lab** (cache simulator plus blocked transpose). Optional: MIT 6.172 **HW8 Caching and Cachegrind**, Cornell **A8 Cache Simulator**.

### Unit 9: Dynamic memory allocation — writing a malloc
- **Goals:** heap layout, `sbrk`/`mmap`, headers and footers, implicit and explicit free lists, segregated fits, coalescing, fragmentation, alignment; debugging allocators (canaries, double-free and wild-free detection); `operator new`, allocators, small-object pools.
- **Readings:** CS:APP §9.9–9.11 [V]; K&R §8.7 (storage allocator) [M]; TLPI ch. 7 *Memory Allocation* [V]; MCD ch. 4 *Small-Object Allocation* [M]; EC++ items 49–52 *Customizing new and delete* [M]; MEC++ item 8 [M]; OC++ ch. 6 and 13 [M]; CHP ch. 7 *Memory Management* [M]; MIT 6.172 L11–L12.
- **Lab:** CS 61 **Pset 1 Malloc** (debugging allocator, phases A/B/C, https://cs61.seas.harvard.edu/site/2026/Malloc/), then CMU **Malloc Lab** (a performance allocator scored on utilization and throughput). Optional: MIT 6.172 **Project 3 Serial Dynamic Memory Allocation**, Stanford **assign6 Heap Allocator**.

### Unit 10: Exceptions, the kernel and virtual memory
- **Goals:** interrupts, traps and faults; user vs. kernel mode; the syscall path; address spaces, x86-64 4-level page tables, PTE bits, TLB; copy-on-write `fork`; `mmap`.
- **Readings:** CS:APP §8.1–8.3, §9.1–9.8 [V]; MOS ch. 3 *Memory Management* [M]; LKD ch. 5 *System Calls*, ch. 12 *Memory Management*, ch. 15 *The Process Address Space* [M]; LLP ch. 4 *Virtual Memory*, ch. 6 *Interrupts and System Calls* [V]; TLPI ch. 49–50 [V]; COA ch. 8 *Operating System Support* [M].
- **Lab:** CS 61 **Pset 3a WeensyOS** and **3b Fork** (https://cs61.seas.harvard.edu/site/2026/WeensyOS/). Brown **Project 4 WeensyOS** and **Lab 4** are the same codebase with a public schedule.

### Unit 11: Processes, signals and the shell
- **Goals:** `fork`/`exec`/`waitpid`, zombies; pipes, `dup2`, redirection; process groups, job control; signals, async-signal safety, races between signals and the main flow.
- **Readings:** CS:APP §8.4–8.8, §10.8–10.9, §12.1–12.2 [V]; TLPI ch. 20–28, 34, 44 [V]; APUE ch. 7–10 [M]; MOS ch. 2.1 [M].
- **Lab:** CS 61 **Pset 4 Shell** (`sh61`: pipes, conditionals, background jobs, redirection), then CMU **Shell Lab** (`tsh`: job control and signal handling). Cornell **A9 Subprocess** is a short alternative.

### Unit 12: System I/O and caching I/O
- **Goals:** file descriptors, the open-file table, short counts; why stdio buffers; designing a single-slot cache; `mmap` vs. `read`; readahead and `posix_fadvise`; the kernel page cache.
- **Readings:** CS:APP ch. 10 and §9.3 [V]; TLPI ch. 4–5 *File I/O*, ch. 13 *File I/O Buffering*, ch. 14 *File Systems* [V]; APUE ch. 3, 5, 14 [M]; MOS ch. 4–5 [M]; LKD ch. 16 *The Page Cache* [M]; OC++ ch. 11 *Optimize I/O* [M].
- **Lab:** CS 61 **Pset 5 Stdio** (`io61` with a performance leaderboard). Brown **Project 3 Caching I/O** is the equivalent. Optional, if you want networking: CS:APP ch. 11 plus CMU **Proxy Lab**, which also prepares Unit 14.

### Unit 13: C++ for C programmers II — templates, the STL and the cost model
- **Goals:** template instantiation and code bloat; iterators; SFINAE, `if constexpr`, concepts; the memory behaviour of `vector`/`deque`/`list`/`map`/`unordered_map`; smart-pointer internals (control blocks, `make_shared`); policy-based design; lambdas as closure objects.
- **Readings:** Columbia W4995 lectures 10–17; Tour ch. 6–13 [V]; EMC++ ch. 1–4, 6 (type deduction, auto, smart pointers, lambdas) [M]; MEC++ items 28–29 (smart pointers, reference counting) [M]; MCD ch. 1–3, 7 [M]; MXC++, generic-programming/STL section [M]; CHP ch. 4–6, 8, 10 [M]; TC++PL3 ch. 13, 16–19 (C++98) [M]; Sedg Parts 2–4 (implement and benchmark structures) [M].
- **Lab:** build **SmartPtr<T>** and a templated container following the Columbia lecture code; benchmark `std::vector` vs. `std::list` traversal and relate the result to Unit 8. **No public graded lab** — Columbia labs 4–5 exist but their handouts are not public. Ask before using an original lab here.

### Unit 14: Concurrency I — threads and synchronization (C and C++)
- **Goals:** pthreads vs. `std::thread`/`jthread`; data races (they are UB); mutexes, lock granularity, lock ordering, deadlock; condition variables and bounded buffers; reader/writer locks; ThreadSanitizer.
- **Readings:** CS:APP ch. 12 [V]; CS 61 lecture notes *Synchronization 1–3*; TLPI ch. 29–33 [V]; APUE ch. 11–12 [M]; CCiA ch. 1–4, 6 [M]; Tour ch. 15 *Concurrency* [V]; EMC++ ch. 7, items 35–39 [M]; MOS ch. 2.3–2.5 and ch. 6 *Deadlocks* [M]; OC++ ch. 12 [M].
- **Lab:** CS 61 **Pset 6 Flockchain** (byte-range locks over `io61`). Brown **Project 5A Concurrent Store** (fine-grained locking) or Cornell **A10 Concurrent Hash Table**. Capstone option: CMU **Proxy Lab** (a concurrent caching proxy).

### Unit 15: Concurrency II — the memory model, atomics and parallel hardware
- **Goals:** sequential consistency vs. TSO (x86) vs. weak ordering (ARM); `std::atomic` and `memory_order` (relaxed, acquire/release, seq_cst); fences; cache coherence (MESI) and false sharing; lock-free structures and ABA; work/span.
- **Readings:** CCiA ch. 5 *The C++ memory model and operations on atomic types*, ch. 7 *Lock-free data structures*, ch. 8 *Designing concurrent code* [M]; MC ch. 18 *Threads*, ch. 19 *Atomic access and memory consistency* [M]; EMC++ item 40 (`atomic` vs. `volatile`) [M]; H&P ch. 5 *Thread-Level Parallelism* (coherence, consistency) [V via third-party listing / M]; Drepper §6; CHP ch. 11 [M]; LLP ch. 17 [M]; LKD ch. 9–10 [M]; MIT 6.172 L6–L8, L16–L17.
- **Lab:** MIT 6.172 **HW10 Data Synchronization** and **HW4 Cilk/Reducers** (run with OpenCilk). Also run Columbia's bonus `rel-acq.cpp` and `atomic.cpp` lecture code under TSan on x86 and, if you can, on ARM.

### Unit 16 (capstone): Performance engineering and SIMD
- **Goals:** measurement methodology; `perf` and the top-down method; what compilers can and cannot do (aliasing, `restrict`, inlining); ILP and the out-of-order core; branch prediction; auto-vectorization vs. intrinsics (SSE, AVX2, AVX-512, NEON); Bentley's rules; bit hacks.
- **Readings:** CS:APP ch. 5 [V]; H&P ch. 3 *ILP*, ch. 4 *Data-Level Parallelism (Vector, SIMD, GPU)* [V via third-party listing / M]; COA ch. 14 *ILP and Superscalar Processors*, ch. 17–18 [M]; Fog manuals 1 *Optimizing software in C++*, 2 *Optimizing subroutines in assembly*, 3 *Microarchitecture*, 4 *Instruction tables* (https://www.agner.org/optimize/, manual 1 updated 2026-09-10) [V]; MXA ch. 4–16 (AVX, AVX2, AVX-512, optimization) [V]; OC++ ch. 1, 3, 7 [M]; CHP ch. 3 *Analyzing and Measuring Performance*, ch. 14 *Parallel Algorithms* [M]; LLP ch. 16 *Performance* [V]; Bakhvalov and *Hacker's Delight* (gap books).
- **Lab:** MIT 6.172 **HW2 Profiling**, **HW3 Vectorization**, **Project 1 Bit Hacks**, and the L1 matrix-multiply progression. Optional: CS:APP **Performance Lab** / **Architecture Lab** (Y86-64) from the csapp labs page. Re-profile your Unit 9 allocator and Unit 12 `io61`.

### Exam-style self-checks
CS 61 Tests 1–5 and the 2025 Final have public solutions (https://cs61.seas.harvard.edu/site/2026/Test1/ … /Test5/, /2025Final/). Use them after Units 3/9, 5–6, 10, 11–12 and 14–15 respectively.

### Edition and portability caveats for the books on disk
- **SM (2nd ed)** vs. CS:APP 3e: same chapter titles, but 2e ch. 3 is IA32-based and homework numbers differ. The 3e text has its own practice-problem solutions at the end of each chapter.
- **TC++PL 3e** is C++98. Use it for mechanics only, and Tour 2e (C++17) for idioms. **CCiA 1e** is C++11 (the 2nd ed. adds C++17). **Sedgewick** and **Lakos** (1996–98) predate modern C++.
- **MXA (2019)** uses MASM and the Windows x64 ABI; CS:APP uses AT&T syntax and System V. **Kusswurm's chapter list was verified** on Springer.
- **MC 2020** targets C17. A free C23 edition is at https://hal.inria.fr/hal-02383654. **EC 2020** has the same 11 chapters as the 2024 2nd edition (C23); the 2nd-edition TOC is the one verified.
- **COA 8e (2010)** and **LKD 3e (2010, kernel 2.6.34)** are dated. Use them for concepts.

---

## 4. Books not on your list that fill gaps

| Book | Gap it fills | Free? | Link |
|---|---|---|---|
| **Ulrich Drepper, "What Every Programmer Should Know About Memory"** (2007) | DRAM, caches, TLBs, NUMA and prefetching, at a depth between CS:APP ch. 6 and H&P ch. 2. Units 8, 15, 16 | **Yes** | https://people.freebsd.org/~lstewart/articles/cpumemory.pdf ; LWN serialization https://lwn.net/Articles/250967/ |
| **Denis Bakhvalov et al., *Performance Analysis and Tuning on Modern CPUs*, 2nd ed.** (2024) | Modern `perf`/top-down methodology and the out-of-order core. MIT 6.172 predates it. Unit 16 | **Yes** (free PDF via the GitHub `2.0_release`; CC0 sources; print edition paid) | https://github.com/dendibakh/perf-book/releases/tag/2.0_release ; errata https://easyperf.net/blog/2024/11/11/Book-Updates-Errata |
| **Anthony Williams, *C++ Concurrency in Action*, 2nd ed.** (Manning, 2019) | Updates your 1st ed. to C++17: parallel algorithms, newer library facilities. Units 14–15 | No | https://www.manning.com/books/c-plus-plus-concurrency-in-action-second-edition |
| **Henry S. Warren, *Hacker's Delight*, 2nd ed.** (Addison-Wesley, 2012/2013) | Bit-level algorithms (popcount, division by constants, CRC) behind Data Lab and 6.172 Bit Hacks. Units 2, 16 | No | https://www.pearson.com/en-us/subject-catalog/p/hackers-delight/P200000000672/9780133085013 |
| **Arpaci-Dusseau, *Operating Systems: Three Easy Pieces*** | A free, modern OS text with homework simulators, to read beside MOS 4e for VM, scheduling, locks and file systems. Units 10–15 | **Yes** | https://pages.cs.wisc.edu/~remzi/OSTEP/ |

**Honourable mentions:**
- Patterson & Hennessy, *Computer Organization and Design* (RISC-V or ARM edition). This is the gentle prerequisite to H&P and the clean way to cover the ARM side. Paid. Elsevier listing: https://shop.elsevier.com/books/computer-organization-and-design/hennessy/978-0-12-820109-1.
- *Dive into Systems*, free: https://diveintosystems.org/.
- Pyeatt & Ughetta, *ARM 64-bit Assembly Language* (the COS 217 text).
- John Regehr's UB posts, free: https://blog.regehr.org/archives/213.

---

## 5. URL index

- Harvard CS 61 (2026): https://cs61.seas.harvard.edu/site/2026/ · course description …/CourseDescription/ · textbook map …/Textbook/ · staff …/Staff/ · psets …/Pset0/ …/Malloc/ …/BinaryBomb/ …/WeensyOS/ …/Fork/ …/Shell/ …/Stdio/ …/Flockchain/ …/Projects/ · tests …/Test1/–…/Test5/, …/2025Final/ · schedule (not public): …/site/2025/Schedule (401)
- CS 61 code: https://github.com/cs61/cs61-f26-psets · https://github.com/cs61/cs61-lectures
- Brown CSCI 0300 (Spring 2026): https://cs.brown.edu/courses/csci0300/s26/schedule/ · https://cs.brown.edu/courses/csci0300/s26/syllabus · lecture code https://github.com/csci0300/cs300-lectures
- Princeton COS 217 (Fall 2026): https://www.cs.princeton.edu/courses/archive/fall26/cos217/info.php · …/classes.php · …/assignments.php
- Cornell CS 3410 (Fall 2026): https://www.cs.cornell.edu/courses/cs3410/2026fa/ · CS 4410 (Spring 2026): https://www.cs.cornell.edu/courses/cs4410/2026sp/
- Penn CIS 2400 (Fall 2026): https://www.cis.upenn.edu/~cis2400/current/ · CIS 5480 (Fall 2026): https://www.seas.upenn.edu/~cis5480/26fa/
- Columbia COMS W3157 (Spring 2022): https://www.cs.columbia.edu/~jae/3157/ · W4995 C++ Deep Dive: https://c2cxx.github.io/www/2026-1/ , https://c2cxx.github.io/www/2026-9/ · Stroustrup W4995: https://www.cs.columbia.edu/education/courses/course/COMSW4995-002/39713/
- CMU 15-213 (Spring 2026): https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/ · …/schedule.html · …/labs.html · CS:APP labs: http://csapp.cs.cmu.edu/3e/labs.html · CS:APP home: https://csapp.cs.cmu.edu/3e/home.html
- MIT 6.172 (Fall 2018): https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/ (pages/calendar/, pages/assignments/, pages/projects/, pages/syllabus/)
- Stanford CS107 (Autumn 2026): https://web.stanford.edu/class/cs107/ · https://web.stanford.edu/class/cs107/syllabus
- TOCs verified: TLPI https://man7.org/tlpi/toc-short.html · Tour 2e https://www.stroustrup.com/tour2toc.pdf · Kusswurm https://link.springer.com/book/10.1007/978-1-4842-4063-2 · Zhirkov https://link.springer.com/book/10.1007/978-1-4842-2403-8 · Stevanovic https://link.springer.com/book/10.1007/978-1-4302-6668-6 · Effective C https://nostarch.com/Effective_C · H&P 6e https://shop.elsevier.com/books/computer-architecture/hennessy/978-0-12-811905-1 · Agner Fog https://www.agner.org/optimize/ · Modern C https://gustedt.gitlabpages.inria.fr/modern-c/
