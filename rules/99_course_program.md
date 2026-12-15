# Course programme — C and C++ through Computer Systems (self-study)

**Foundational classes** (deep narration, `/speechify` Step 4b): 01, 02, 03.

> Tier-2 file, loaded on demand. Source of truth: `.agent/notes/syllabus-research.md` (research of 2026-12-11; [V] = verified that session, [M] = book TOC from memory). Every [M] chapter number used below was **confirmed against the PDF in `Livros/`** on 2026-12-11 (`.agent/notes/book-toc-check.md`). Course page: `Aula/COURSE.md`; plan: `Map/class-plan.md`.

## Identity

- **Goal:** learn C (C17, with C23 notes) and modern C++ (C++20) in depth by seeing what they compile to and what the machine, the OS and the memory hierarchy do with it.
- **Code:** C17 + C++20, gcc/g++ (MSYS2 MinGW-w64 on Windows; gcc/clang on Linux), CMake; sanitizers on in debug builds (Linux).
- **Platform:** Linux x86-64 is the reference (WSL2, VM or Docker on Windows); most labs require it (see `Labs/README.md`).
- **Pacing:** 16 units, about 1–2 weeks each, roughly 24 weeks.

## Model courses

| Role | Course | Term, instructors | URL |
|---|---|---|---|
| Primary (spine) | Harvard CS 61 *Systems Programming and Machine Organization* | Fall 2026, Eddie Kohler | https://cs61.seas.harvard.edu/site/2026/ |
| Runner-up (schedule backbone) | Brown CSCI 0300 *Fundamentals of Computer Systems* | Spring 2026, Deepti Raghavan & Malte Schwarzkopf | https://cs.brown.edu/courses/csci0300/s26/schedule/ |
| Supplement (performance) | MIT 6.172 *Performance Engineering of Software Systems* | Fall 2018 (OCW), Charles Leiserson & Julian Shun | https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/ |
| Supplement (C++) | Columbia COMS W4995 *C++ Deep Dive for C Programmers* | Spring 2026 Jae Woo Lee; Fall 2026 Hans J. Montero | https://c2cxx.github.io/www/2026-1/ |
| Lab bank | CMU 15-213/15-513 *Introduction to Computer Systems* | Spring 2026, Andersen, Beckmann, Railing | https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/ · http://csapp.cs.cmu.edu/3e/labs.html |

Also used for single labs: Princeton COS 217 (Fall 2026), Cornell CS 3410 (Fall 2026), Stanford CS107 (Autumn 2026), Penn CIS 2400 (Fall 2026).

## Unit × bibliography

| Unit | Title | Primary | Supporting | Model-course lecture |
|---|---|---|---|---|
| 01 | The C toolchain and the C abstract machine | CS:APP §1.1–1.4 | K&R Ch. 1–4 (+T&G); MC Ch. 1–8; EC Ch. 1–2; PCM Ch. 1–4, 14 | CS 61 Unit 1, Pset 0; CMU L0 |
| 02 | Bits, integers and floating point | CS:APP §2.1–2.4 | SM Ch. 2; EC Ch. 3–4; COA Ch. 9; MC Ch. 5; SCC Ch. 5; HD Ch. 2, 5, 17 | CS 61 Unit 1; CMU Data Lab |
| 03 | Objects in memory, pointers and UB | CS:APP §3.8–3.9, §9.11 | MC Ch. 11–13; EC Ch. 2, 6, 11; ECP Ch. 3–4, 9–10; SCC Ch. 2, 5; K&R Ch. 5–6; OSTEP Ch. 14; Regehr, Lattner | CS 61 Unit 1; Brown Lab 2 |
| 04 | C++ I: object model, RAII, move | Tour Ch. 1–5 | EC++ Items 5–17; EMC++ Items 23–30; MXC++ Items 17–23; TC++PL3 Ch. 10–11 | Columbia lectures 01–07 |
| 05 | x86-64 basics | CS:APP §3.1–3.6 | SM Ch. 3 (2e, IA32); LLP Ch. 1–2; MXA Ch. 1–3; COA Ch. 10–11 | CS 61 Unit 2, Pset 2 |
| 06 | Procedures, stack, security | CS:APP §3.7–3.11 | Fog manual 5; SCC Ch. 2–3; MEC++ Item 24; LLP Ch. 14 | CS 61 Unit 2; Columbia lecture 08; CMU Attack Lab |
| 07 | Compilation, linking and loading | CS:APP Ch. 7 | ACC Ch. 2–11; LLP Ch. 5, 15; ECP Ch. 5; TLPI Ch. 41–42; Lakos Ch. 3–6; PCM Ch. 16, 20, 25 | CMU *Linking* lecture |
| 08 | Memory hierarchy and caches | CS:APP Ch. 6 | H&P Ch. 2, App. B; COA Ch. 4–5; OC++ Ch. 2; Drepper §§2–3, 6; Bakhvalov Ch. 3, 8; AMP App. B | CS 61 Unit 5; CMU Cache Lab |
| 09 | Dynamic memory allocation | CS:APP §9.9–9.11 | K&R §8.7; TLPI Ch. 7; MCD Ch. 4; EC++ Items 49–52; MEC++ Item 8; OC++ Ch. 6, 13; CHP Ch. 7; SCC Ch. 4; OSTEP Ch. 14, 17 | CS 61 Unit 1, Pset 1; CMU Malloc Lab; MIT L11–L12 |
| 10 | Exceptions, kernel and virtual memory | CS:APP §1.7, §8.1–8.3, §9.1–9.8 | MOS Ch. 3; LKD Ch. 5, 12, 15; LLP Ch. 4, 6; TLPI Ch. 49–50; COA Ch. 8; OSTEP Ch. 4–6, 13–23; Drepper §4; Bakhvalov Ch. 3 | CS 61 Unit 3, Pset 3a/3b |
| 11 | Processes, signals and the shell | CS:APP §8.4–8.8, §10.8–10.9, §12.1–12.2 | TLPI Ch. 20–28, 34, 44; APUE Ch. 7–10; MOS §2.1; OSTEP Ch. 4–5 | CS 61 Unit 4, Pset 4; CMU Shell Lab |
| 12 | System I/O and caching I/O | CS:APP Ch. 10, §9.3 | TLPI Ch. 4–5, 13–14; APUE Ch. 3, 5, 14; MOS Ch. 4–5; LKD Ch. 16; OC++ Ch. 11; OSTEP Ch. 36–40; SP Ch. 8 | CS 61 Unit 5, Pset 5 |
| 13 | C++ II: templates, STL, cost model | Tour Ch. 6–13 | EMC++ Ch. 1–4, 6; MEC++ Items 28–29; MCD Ch. 1–3, 7; MXC++ Items 1–11; CHP Ch. 4–6, 8, 10; TC++PL3 Ch. 13, 16–19; Sedg Parts 1–4 | Columbia lectures 10–17 |
| 14 | Concurrency I: threads and synchronization | CS:APP Ch. 12 | CCiA Ch. 1–4, 6; OSTEP Ch. 26–32; AMP Ch. 2, 7–9; perfbook Ch. 5–7; Tour Ch. 15; EMC++ Items 35–39; TLPI Ch. 29–33, 55; APUE Ch. 11–12; MOS §2.3–2.5, Ch. 6; OC++ Ch. 12; MC Ch. 18 | CS 61 Unit 6, Pset 6 |
| 15 | Concurrency II: memory model, atomics | CCiA Ch. 5, 7, 8 | MC Ch. 19; EMC++ Item 40; H&P Ch. 5; Drepper §6; CHP Ch. 11; LLP Ch. 17; LKD Ch. 9–10; AMP Ch. 3, 10–11, 16, App. B; perfbook Ch. 9, 15, App. C | MIT L6–L8, L16–L17; Columbia bonus |
| 16 | Capstone: performance and SIMD | CS:APP Ch. 5 | Fog manuals 1–4; H&P Ch. 3–4; COA Ch. 14, 17–18; MXA Ch. 4–16; OC++ Ch. 1, 3, 7; CHP Ch. 3, 14; LLP Ch. 16; Bakhvalov Ch. 2–6, 9–11, 13; SP Ch. 2, 6, 12–13; HD Ch. 2, 5; Drepper §6 | MIT L1–L4, L9–L10 |

Abbreviations as in the syllabus research: CS:APP = Bryant & O'Hallaron 3e; SM = CS:APP instructor's solution manual (2e); H&P = Hennessy & Patterson 6e; COA = Stallings 8e; MOS = Tanenbaum & Bos 4e; K&R = Kernighan & Ritchie 2e; T&G = Tondo & Gimpel; MC = Gustedt *Modern C* (2020); EC = Seacord *Effective C* (2020); SCC = Seacord *Secure Coding in C and C++* 2e (2013); ECP = van der Linden; Tour = Stroustrup *A Tour of C++* 2e; TC++PL3 = *The C++ Programming Language* 3e; EC++ / MEC++ / EMC++ = Meyers; MXC++ = Sutter *More Exceptional C++*; MCD = Alexandrescu *Modern C++ Design*; CCiA = Williams 2e (2019; 1e also on disk); OC++ = Guntheroth *Optimized C++*; CHP = Andrist & Sehr *C++ High Performance* 2e; ACC = Stevanovic *Advanced C and C++ Compiling*; TLPI = Kerrisk; APUE = Stevens & Rago 3e; LKD = Love 3e; LLP = Zhirkov *Low-Level Programming*; MXA = Kusswurm (2019); Fog = Agner Fog optimization manuals 1–5; Drepper = "What Every Programmer Should Know About Memory" (2007); Bakhvalov = *Performance Analysis and Tuning on Modern CPUs* 2e (2024); HD = Warren *Hacker's Delight* 2e (2012); OSTEP = Arpaci-Dusseau *Operating Systems: Three Easy Pieces* (v1.10, 2023); AMP = Herlihy, Shavit, Luchangco & Spear *The Art of Multiprocessor Programming* 2e (2020); SP = Gregg *Systems Performance* 2e (2020); perfbook = McKenney *Is Parallel Programming Hard, And, If So, What Can You Do About It?* (v2025.12.18a); Sedg = Sedgewick *Algorithms in C++* Parts 1–4; Lakos; PCM = Scott *Professional CMake*.

## Bibliography

**Primary**
- Bryant, R. E.; O'Hallaron, D. R. *Computer Systems: A Programmer's Perspective*, 3rd ed. Pearson, 2016. — spine for units 01–03, 05–12, 14, 16. **On disk: Global Edition**; section numbers match the North American edition (the CS 61 and CMU section maps apply), homework problems can differ. The 2nd ed. (2011) is also on disk.
- Stroustrup, B. *A Tour of C++*, 2nd ed. Addison-Wesley, 2018. — units 04, 13 (C++17).
- Williams, A. *C++ Concurrency in Action*, 2nd ed. Manning, 2019. — units 14–15 (C++17: Ch. 1–4, 6 for Unit 14; Ch. 5 *The C++ memory model and operations on atomic types*, Ch. 7 *Designing lock-free concurrent data structures*, Ch. 8 *Designing concurrent code* for Unit 15; Ch. 10 *Parallel algorithms*). File `C++ Concurrency in Action{Williams, Anthony}(2019, MANNING Publications){93321746} libgen.li.pdf`. Replaces the 1st ed. (2012, C++11), which stays on disk. No exercise sets.

**Complementary**
- C: Kernighan & Ritchie 2e (1988) with Tondo & Gimpel *The C Answer Book* (scanned, no text layer); Gustedt *Modern C* (2020, C17; free C23 edition: https://hal.inria.fr/hal-02383654); Seacord *Effective C* (2020); Seacord *Secure Coding in C and C++* 2e (2013); van der Linden *Expert C Programming* (1994).
- C++: Meyers *Effective C++* 3e (2005), *More Effective C++* (1996; 2014 printing on disk), *Effective Modern C++* (2014); Sutter *More Exceptional C++* (2001); Alexandrescu *Modern C++ Design* (2001); Guntheroth *Optimized C++* (2016); Andrist & Sehr *C++ High Performance* 2e (2020).
- Machine and OS: Hennessy & Patterson *Computer Architecture* 6e (2017; solutions manual on disk); Stallings *COA* 8e (2010, dated: concepts only); Tanenbaum & Bos *MOS* 4e (2014; a 3e solutions file is on disk); Love *LKD* 3e (2010, kernel 2.6.34: concepts only); Kerrisk *TLPI* (2010; file dated 2018); Stevens & Rago *APUE* 3e (2013); Zhirkov *Low-Level Programming* (2017); Kusswurm *Modern X86 Assembly Language Programming* (2019; MASM, Windows x64 ABI).
- Build and link: Stevanovic *Advanced C and C++ Compiling* (2014); Scott *Professional CMake* (2018 edition on disk); Lakos *Large-Scale C++ Software Design* (1996, pre-modern C++).
- Performance: Agner Fog manuals 1–5 on disk, newer versions (1 *Optimizing software in C++*, 2026-09-10; 2 *Optimizing subroutines in assembly language*, 2025-12-18; 3 *The microarchitecture of Intel, AMD, and VIA CPUs*, 2026-05-23; 4 *Instruction tables*, 2025-09-20; 5 *Calling conventions*, 2023-02-01) — units 06 (manual 5) and 16 (1–4); no exercises. Bakhvalov, D. *Performance Analysis and Tuning on Modern CPUs*, 2nd ed. (2024, free PDF, `PerformanceAnalysisAndTuningOnModernCPUs_SecondEdition.pdf`) — measurement, microarchitecture, `perf`/top-down (Ch. 2–7), memory, computation, branch and code-layout tuning (Ch. 8–11), multithreading (Ch. 13); units 08, 10, 16; end-of-chapter "Questions and Exercises" (no answers; used in lists L10, L16). Gregg, B. *Systems Performance: Enterprise and the Cloud*, 2nd ed. (2020) — methodologies (Ch. 2), OS (Ch. 3), CPUs (Ch. 6), memory (Ch. 7), file systems (Ch. 8), benchmarking (Ch. 12), `perf` (Ch. 13); units 10, 12, 16; end-of-chapter exercises, no answers (used in L12). Warren, H. S. *Hacker's Delight*, 2nd ed. (2012) — bit manipulation (Ch. 2 *Basics*, Ch. 5 *Counting Bits*, Ch. 7, Ch. 17 *Floating-Point*); units 02, 16; exercises with answers in the book.
- Memory: Drepper, U. "What Every Programmer Should Know About Memory" (2007, `what every programmer should know about memory.pdf`) — DRAM (§2), caches (§3), virtual memory (§4), NUMA (§5), what programmers can do (§6), tools (§7); units 08, 10, 15, 16; no exercises.
- OS and concurrency: Arpaci-Dusseau, R. & A. *Operating Systems: Three Easy Pieces* (v1.10, 2023) — processes (Ch. 4–6), memory virtualization (Ch. 13–23), concurrency (Ch. 26–32), persistence (Ch. 36–40); units 03, 09–12, 14; homework at chapter ends, no answers (used in L03, L09, L10, L14). The PDF numbers pages per chapter. Herlihy, M.; Shavit, N.; Luchangco, V.; Spear, M. *The Art of Multiprocessor Programming*, 2nd ed. (2020, epub `Shavit, Nir _ - libgen.li.epub`) — mutual exclusion (Ch. 2), consistency (Ch. 3), spin locks (Ch. 7), lists and locking (Ch. 9), queues and ABA (Ch. 10), stacks (Ch. 11), work distribution (Ch. 16), hardware basics (App. B); units 08, 14, 15; exercises, no answers, code in Java (used in L08, L15). McKenney, P. E. (ed.) *Is Parallel Programming Hard, And, If So, What Can You Do About It?* (perfbook, v2025.12.18a, free) — hardware (Ch. 3), counting (Ch. 5), partitioning (Ch. 6), locking (Ch. 7), deferred processing/RCU (Ch. 9), memory ordering (Ch. 15), why memory barriers (App. C); units 14–15; quick quizzes with answers in App. E (used in L15).

**Reference**
- Stroustrup *The C++ Programming Language* 3e (C++98: mechanics only); Sedgewick *Algorithms in C++* Parts 1–4 (1998); Bryant & O'Hallaron instructor's solution manual (2e, 2010; Ch. 3 is IA32-based).
- On disk but not in the syllabus: Van Hoey *Beginning x64 Assembly Programming* (2019; NASM, SIMD chapters); Fabian *Data-oriented design* (2018).
- Web: Regehr UB guide https://blog.regehr.org/archives/213; Lattner UB series https://blog.llvm.org/2011/05/what-every-c-programmer-should-know.html; cppreference https://en.cppreference.com; Compiler Explorer https://godbolt.org.

Found/missing status, files and page counts: `Livros/BOOKS.md`.

## Missing books that would improve the course

All six books of the research's missing list arrived on 2026-12-12 (Drepper; Bakhvalov 2e; Williams 2e; Warren 2e; OSTEP; Agner Fog manuals 4–5, with newer versions of manuals 1–3) and are in the bibliography above, together with three that were not on the list (Herlihy et al. 2e, Gregg 2e, McKenney's perfbook). None from that list is still missing.

| Book | What it fills | Free? | URL |
|---|---|---|---|
| (none remaining) | | | |

Honourable mentions (research §4): Patterson & Hennessy *Computer Organization and Design* (RISC-V or ARM edition; paid; https://shop.elsevier.com/books/computer-organization-and-design/hennessy/978-0-12-820109-1); *Dive into Systems* (free, https://diveintosystems.org/); Pyeatt & Ughetta *ARM 64-bit Assembly Language* (COS 217 text); Regehr's UB posts (free).

## Directory structure

| Dir | Purpose |
|---|---|
| `Aula/` | `COURSE.md` (model courses, units, cadence), `_preamble.tex`, `class-NN/` Beamer decks |
| `Labs/` | `CMakeLists.txt`, `README.md` (index, environment), `lab-NN-<slug>/README.md` |
| `Listas/` | exercise lists; `lista-exam.tex` template |
| `Livros/` | books (gitignored) + `BOOKS.md` |
| `Monitoria/`, `Resolucao/`, `Simulados/`, `Leituras/` | tutorials, solutions, quizzes for `quiz.html`, reading extracts and narrations |
| `Map/` | Obsidian maps: `class-plan.md`, `books-index.md`, `study-guide.md` |
| `NotebookLM/` | prompts and `sources/` (gitignored) |
| `rules/` | `00_` assessment style, `01_`–`16_` unit rules, `99_` this file; other files are governance packs |
| `.agent/` | `plans/`, `notes/` (syllabus research, book TOC check) |

## Rules index

| File | Content |
|---|---|
| `rules/00_estilo_avaliacao.md` | list / mock-exam style, rubric, check scripts |
| `rules/01_toolchain-abstract-machine.md` | unit 01 |
| `rules/02_bits-integers-floats.md` | unit 02 |
| `rules/03_memory-pointers-ub.md` | unit 03 |
| `rules/04_cpp-object-model-raii.md` | unit 04 |
| `rules/05_x86-64-basics.md` | unit 05 |
| `rules/06_procedures-stack-security.md` | unit 06 |
| `rules/07_linking-loading.md` | unit 07 |
| `rules/08_caches.md` | unit 08 |
| `rules/09_malloc.md` | unit 09 |
| `rules/10_kernel-virtual-memory.md` | unit 10 |
| `rules/11_processes-signals-shell.md` | unit 11 |
| `rules/12_system-io.md` | unit 12 |
| `rules/13_cpp-templates-stl.md` | unit 13 |
| `rules/14_concurrency.md` | unit 14 |
| `rules/15_memory-model-atomics.md` | unit 15 |
| `rules/16_performance-simd-capstone.md` | unit 16 |
