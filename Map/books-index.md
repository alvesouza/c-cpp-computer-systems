---
tags: [map, cross-reference]
date: 2026-12-11
---

# Books Index

Book → chapters → units. Chapter numbers confirmed against the PDFs in `Livros/` on 2026-12-11 (`.agent/notes/book-toc-check.md`). Files, editions and page counts: [[Livros/BOOKS]]. Units link to their rule files.

## CS:APP3e — Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed. (Global Edition on disk; printed page = PDF page)
#book/csapp

| Chapters / sections | Units |
|---|---|
| ch. 1 *A Tour of Computer Systems* §1.1–1.4 | [[rules/01_toolchain-abstract-machine\|01]] |
| §1.5–1.6 caches, storage hierarchy | [[rules/08_caches\|08]], [[rules/12_system-io\|12]] |
| §1.7 *The Operating System Manages the Hardware* | [[rules/10_kernel-virtual-memory\|10]] |
| §1.9 Amdahl's law | [[rules/16_performance-simd-capstone\|16]] |
| ch. 2 *Representing and Manipulating Information* §2.1–2.4 | [[rules/02_bits-integers-floats\|02]] |
| ch. 3 *Machine-Level Representation of Programs* §3.1–3.6 | [[rules/05_x86-64-basics\|05]] |
| §3.7–3.11 procedures, data, buffer overflow, floating-point code | [[rules/06_procedures-stack-security\|06]] |
| §3.8–3.9 arrays, structs, unions | [[rules/03_memory-pointers-ub\|03]] |
| ch. 5 *Optimizing Program Performance* | [[rules/16_performance-simd-capstone\|16]] |
| ch. 6 *The Memory Hierarchy* | [[rules/08_caches\|08]] |
| ch. 7 *Linking* | [[rules/07_linking-loading\|07]] |
| ch. 8 *Exceptional Control Flow* §8.1–8.3 | [[rules/10_kernel-virtual-memory\|10]] |
| §8.4–8.8 | [[rules/11_processes-signals-shell\|11]] |
| ch. 9 *Virtual Memory* §9.1–9.8 | [[rules/10_kernel-virtual-memory\|10]] |
| §9.3 *VM as a Tool for Caching* | [[rules/12_system-io\|12]] |
| §9.9–9.10 allocation, GC | [[rules/09_malloc\|09]] |
| §9.11 memory bugs | [[rules/03_memory-pointers-ub\|03]], [[rules/09_malloc\|09]] |
| ch. 10 *System-Level I/O* | [[rules/12_system-io\|12]] |
| §10.8–10.9 sharing files, redirection | [[rules/11_processes-signals-shell\|11]] |
| ch. 11 *Network Programming* (optional) | [[rules/12_system-io\|12]], [[rules/14_concurrency\|14]] |
| ch. 12 *Concurrent Programming* §12.1–12.2 | [[rules/11_processes-signals-shell\|11]] |
| ch. 12 (threads, semaphores, parallelism) | [[rules/14_concurrency\|14]] |

## SM — Bryant & O'Hallaron, *Instructor's Solution Manual*, 2nd ed. (2010)
#book/sm

| Chapters / sections | Units |
|---|---|
| ch. 2 solutions | [[rules/02_bits-integers-floats\|02]] |
| ch. 3 solutions (IA32-based; use with care) | [[rules/05_x86-64-basics\|05]] |

## K&R — Kernighan & Ritchie, *The C Programming Language*, 2nd ed. (1988); answers in T&G
#book/kr

| Chapters / sections | Units |
|---|---|
| ch. 1–4 | [[rules/01_toolchain-abstract-machine\|01]] |
| ch. 5 *Pointers and Arrays*, ch. 6 *Structures* | [[rules/03_memory-pointers-ub\|03]] |
| §8.7 *Example—A Storage Allocator* | [[rules/09_malloc\|09]] |

## MC — Gustedt, *Modern C* (2020)
#book/mc

| Chapters / sections | Units |
|---|---|
| Levels 0–1, ch. 1–8 | [[rules/01_toolchain-abstract-machine\|01]] |
| ch. 5 *Basic values and data* | [[rules/02_bits-integers-floats\|02]] |
| ch. 11 *Pointers*, 12 *The C memory model*, 13 *Storage* | [[rules/03_memory-pointers-ub\|03]] |
| ch. 18 *Threads* | [[rules/14_concurrency\|14]] |
| ch. 19 *Atomic access and memory consistency* | [[rules/15_memory-model-atomics\|15]] |

## EC — Seacord, *Effective C* (2020)
#book/ec

| Chapters / sections | Units |
|---|---|
| ch. 1–2 | [[rules/01_toolchain-abstract-machine\|01]] |
| ch. 3 *Arithmetic Types*, 4 *Expressions and Operators* | [[rules/02_bits-integers-floats\|02]] |
| ch. 2, 6 *Dynamically Allocated Memory*, 11 *Debugging, Testing, and Analysis* | [[rules/03_memory-pointers-ub\|03]] |

## SCC — Seacord, *Secure Coding in C and C++*, 2nd ed. (2013)
#book/scc

| Chapters / sections | Units |
|---|---|
| ch. 2 *Strings* | [[rules/03_memory-pointers-ub\|03]], [[rules/06_procedures-stack-security\|06]] |
| ch. 3 *Pointer Subterfuge* | [[rules/06_procedures-stack-security\|06]] |
| ch. 4 *Dynamic Memory Management* | [[rules/09_malloc\|09]] |
| ch. 5 *Integer Security* | [[rules/02_bits-integers-floats\|02]], [[rules/03_memory-pointers-ub\|03]] |

## ECP — van der Linden, *Expert C Programming* (1994)
#book/ecp

| Chapters / sections | Units |
|---|---|
| ch. 3–4, 9–10 declarations, arrays vs pointers | [[rules/03_memory-pointers-ub\|03]] |
| ch. 5 *Thinking of Linking* | [[rules/07_linking-loading\|07]] |

## Tour — Stroustrup, *A Tour of C++*, 2nd ed. (2018)
#book/tour

| Chapters / sections | Units |
|---|---|
| ch. 1–5 | [[rules/04_cpp-object-model-raii\|04]] |
| ch. 6–13 | [[rules/13_cpp-templates-stl\|13]] |
| ch. 15 *Concurrency* | [[rules/14_concurrency\|14]] |

## TC++PL3 — Stroustrup, *The C++ Programming Language*, 3rd ed. (C++98)
#book/tcpl

| Chapters / sections | Units |
|---|---|
| ch. 10–11 | [[rules/04_cpp-object-model-raii\|04]] |
| ch. 13, 16–19 | [[rules/13_cpp-templates-stl\|13]] |

## EC++ — Meyers, *Effective C++*, 3rd ed. (2005)
#book/ecpp

| Chapters / sections | Units |
|---|---|
| Items 5–17 | [[rules/04_cpp-object-model-raii\|04]] |
| Items 49–52 *Customizing new and delete* | [[rules/09_malloc\|09]] |

## MEC++ — Meyers, *More Effective C++* (1996)
#book/mecpp

| Chapters / sections | Units |
|---|---|
| Item 8 | [[rules/09_malloc\|09]] |
| Item 24 (cost of virtual functions) | [[rules/06_procedures-stack-security\|06]] |
| Items 28–29 (smart pointers, reference counting) | [[rules/13_cpp-templates-stl\|13]] |

## EMC++ — Meyers, *Effective Modern C++* (2014)
#book/emcpp

| Chapters / sections | Units |
|---|---|
| ch. 5, Items 23–30 | [[rules/04_cpp-object-model-raii\|04]] |
| ch. 1–4, 6 | [[rules/13_cpp-templates-stl\|13]] |
| ch. 7, Items 35–39 | [[rules/14_concurrency\|14]] |
| Item 40 | [[rules/15_memory-model-atomics\|15]] |

## MXC++ — Sutter, *More Exceptional C++* (2001)
#book/mxcpp

| Chapters / sections | Units |
|---|---|
| Items 17–23 exception safety | [[rules/04_cpp-object-model-raii\|04]] |
| Items 1–11 generic programming and the standard library | [[rules/13_cpp-templates-stl\|13]] |

## MCD — Alexandrescu, *Modern C++ Design* (2001)
#book/mcd

| Chapters / sections | Units |
|---|---|
| ch. 4 *Small-Object Allocation* | [[rules/09_malloc\|09]] |
| ch. 1–3, 7 | [[rules/13_cpp-templates-stl\|13]] |

## CCiA — Williams, *C++ Concurrency in Action*, 2nd ed. (2019; the 1st ed., 2012, is also on disk)
#book/ccia

| Chapters / sections | Units |
|---|---|
| ch. 1–4, 6 (threads, sharing data, synchronization, lock-based structures) | [[rules/14_concurrency\|14]] |
| ch. 10 *Parallel algorithms* | [[rules/14_concurrency\|14]], [[rules/16_performance-simd-capstone\|16]] |
| ch. 5 *The C++ memory model and operations on atomic types*, 7 *Designing lock-free concurrent data structures*, 8 *Designing concurrent code* | [[rules/15_memory-model-atomics\|15]] |

## OC++ — Guntheroth, *Optimized C++* (2016)
#book/occ

| Chapters / sections | Units |
|---|---|
| ch. 2 | [[rules/08_caches\|08]] |
| ch. 6, 13 | [[rules/09_malloc\|09]] |
| ch. 11 *Optimize I/O* | [[rules/12_system-io\|12]] |
| ch. 12 *Optimize Concurrency* | [[rules/14_concurrency\|14]] |
| ch. 1, 3, 7 | [[rules/16_performance-simd-capstone\|16]] |

## CHP — Andrist & Sehr, *C++ High Performance*, 2nd ed. (2020)
#book/chp

| Chapters / sections | Units |
|---|---|
| ch. 7 *Memory Management* | [[rules/09_malloc\|09]] |
| ch. 4–6, 8, 10 | [[rules/13_cpp-templates-stl\|13]] |
| ch. 11 *Concurrency* | [[rules/15_memory-model-atomics\|15]] |
| ch. 3, 14 | [[rules/16_performance-simd-capstone\|16]] |

## ACC — Stevanovic, *Advanced C and C++ Compiling* (2014)
#book/acc

| Chapters / sections | Units |
|---|---|
| ch. 2–11 | [[rules/07_linking-loading\|07]] |

## LLP — Zhirkov, *Low-Level Programming* (2017)
#book/llp

| Chapters / sections | Units |
|---|---|
| ch. 1–2 | [[rules/05_x86-64-basics\|05]] |
| ch. 14 *Translation Details* | [[rules/06_procedures-stack-security\|06]] |
| ch. 5, 15 | [[rules/07_linking-loading\|07]] |
| ch. 4, 6 | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 17 *Multithreading* | [[rules/15_memory-model-atomics\|15]] |
| ch. 16 *Performance* | [[rules/16_performance-simd-capstone\|16]] |

## MXA — Kusswurm, *Modern X86 Assembly Language Programming* (2019; MASM, Windows ABI)
#book/mxa

| Chapters / sections | Units |
|---|---|
| ch. 1–3 | [[rules/05_x86-64-basics\|05]] |
| ch. 4–16 (AVX, AVX2, AVX-512) | [[rules/16_performance-simd-capstone\|16]] |

## Van Hoey — *Beginning x64 Assembly Programming* (2019; NASM; not in the syllabus)
#book/vanhoey

| Chapters / sections | Units |
|---|---|
| ch. 1–10 | [[rules/05_x86-64-basics\|05]] |
| ch. 13, 15 | [[rules/06_procedures-stack-security\|06]] |
| ch. 26–38 SIMD/AVX | [[rules/16_performance-simd-capstone\|16]] |

## TLPI — Kerrisk, *The Linux Programming Interface*
#book/tlpi

| Chapters / sections | Units |
|---|---|
| ch. 7 *Memory Allocation* | [[rules/09_malloc\|09]] |
| ch. 49–50 memory mappings, VM operations | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 20–28, 34, 44 | [[rules/11_processes-signals-shell\|11]] |
| ch. 4–5, 13–14 | [[rules/12_system-io\|12]] |
| ch. 29–33, 55 *File Locking* | [[rules/14_concurrency\|14]] |
| ch. 41–42 shared libraries | [[rules/07_linking-loading\|07]] |

## APUE — Stevens & Rago, *Advanced Programming in the UNIX Environment*, 3rd ed. (2013)
#book/apue

| Chapters / sections | Units |
|---|---|
| ch. 7–10 | [[rules/11_processes-signals-shell\|11]] |
| ch. 3, 5, 14 | [[rules/12_system-io\|12]] |
| ch. 11–12 | [[rules/14_concurrency\|14]] |

## LKD — Love, *Linux Kernel Development*, 3rd ed. (2010)
#book/lkd

| Chapters / sections | Units |
|---|---|
| ch. 5, 12, 15 | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 16 *The Page Cache and Page Writeback* | [[rules/12_system-io\|12]] |
| ch. 9–10 kernel synchronization | [[rules/15_memory-model-atomics\|15]] |

## MOS — Tanenbaum & Bos, *Modern Operating Systems*, 4th ed. (2014)
#book/mos

| Chapters / sections | Units |
|---|---|
| ch. 3 *Memory Management* | [[rules/10_kernel-virtual-memory\|10]] |
| §2.1 *Processes* | [[rules/11_processes-signals-shell\|11]] |
| ch. 4–5 | [[rules/12_system-io\|12]] |
| §2.3, §2.5, ch. 6 *Deadlocks* | [[rules/14_concurrency\|14]] |

## COA — Stallings, *Computer Organization and Architecture*, 8th ed. (2010)
#book/coa

| Chapters / sections | Units |
|---|---|
| ch. 9 *Computer Arithmetic* | [[rules/02_bits-integers-floats\|02]] |
| ch. 10–11 *Instruction Sets* | [[rules/05_x86-64-basics\|05]] |
| ch. 4 *Cache Memory*, 5 *Internal Memory Technology* | [[rules/08_caches\|08]] |
| ch. 8 *Operating System Support* | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 14, 17–18 | [[rules/16_performance-simd-capstone\|16]] |

## H&P — Hennessy & Patterson, *Computer Architecture: A Quantitative Approach*, 6th ed. (2017; solutions manual on disk)
#book/hp

| Chapters / sections | Units |
|---|---|
| ch. 2 *Memory Hierarchy Design*, App. B | [[rules/08_caches\|08]] |
| ch. 5 *Thread-Level Parallelism* | [[rules/15_memory-model-atomics\|15]] |
| ch. 3 ILP, ch. 4 DLP/SIMD | [[rules/16_performance-simd-capstone\|16]] |

## Fog — Agner Fog optimization manuals 1–5 (all on disk; versions 2023-02-01 to 2026-09-10)
#book/fog

| Chapters / sections | Units |
|---|---|
| manual 5 *Calling conventions* | [[rules/06_procedures-stack-security\|06]] |
| manual 1 *Optimizing software in C++* (ch. 13 *Using vector operations*, ch. 14 multiple instruction-set versions), 2 *Optimizing subroutines in assembly language*, 3 *The microarchitecture of Intel, AMD, and VIA CPUs*, 4 *Instruction tables* | [[rules/16_performance-simd-capstone\|16]] |

## PCM — Scott, *Professional CMake* (2018)
#book/pcm

| Chapters / sections | Units |
|---|---|
| ch. 1–4, 14 | [[rules/01_toolchain-abstract-machine\|01]] |
| ch. 16, 20, 25 | [[rules/07_linking-loading\|07]] |

## Lakos — *Large-Scale C++ Software Design* (1996)
#book/lakos

| Chapters / sections | Units |
|---|---|
| ch. 3–6 | [[rules/07_linking-loading\|07]] |

## Sedg — Sedgewick, *Algorithms in C++*, Parts 1–4 (1998)
#book/sedg

| Chapters / sections | Units |
|---|---|
| Parts 1–4 | [[rules/13_cpp-templates-stl\|13]] |

## Fabian — *Data-oriented design* (2018; not in the syllabus)
#book/fabian

| Chapters / sections | Units |
|---|---|
| whole book, layout-first design | [[rules/08_caches\|08]], [[rules/13_cpp-templates-stl\|13]] |

## Drepper — "What Every Programmer Should Know About Memory" (2007; no exercises)
#book/drepper

| Chapters / sections | Units |
|---|---|
| §2 *Commodity Hardware Today*, §3 *CPU Caches* | [[rules/08_caches\|08]] |
| §4 *Virtual Memory* | [[rules/10_kernel-virtual-memory\|10]] |
| §6 *What Programmers Can Do* | [[rules/08_caches\|08]], [[rules/15_memory-model-atomics\|15]], [[rules/16_performance-simd-capstone\|16]] |
| §5 *NUMA Support*, §7 *Memory Performance Tools* | [[rules/16_performance-simd-capstone\|16]] |

## Bakhvalov — *Performance Analysis and Tuning on Modern CPUs*, 2nd ed. (2024; questions and exercises per chapter, no answers)
#book/bakhvalov

| Chapters / sections | Units |
|---|---|
| ch. 3 *CPU Microarchitecture* (caches, virtual memory, TLB; Questions 6–8 in list L10) | [[rules/08_caches\|08]], [[rules/10_kernel-virtual-memory\|10]], [[rules/16_performance-simd-capstone\|16]] |
| ch. 8 *Optimizing Memory Accesses* | [[rules/08_caches\|08]] |
| ch. 2 *Measuring Performance*, 4 *Terminology and Metrics*, 5 *Performance Analysis Approaches*, 6 *CPU Features for Performance Analysis*, 7 *Overview of Performance Analysis Tools* | [[rules/16_performance-simd-capstone\|16]] |
| ch. 9 *Optimizing Computations* (Question 2 in list L16), 10 *Optimizing Branch Prediction*, 11 *Machine Code Layout Optimizations*, 12 *Other Tuning Areas*, 13 *Optimizing Multithreaded Applications* | [[rules/16_performance-simd-capstone\|16]] |

## SP — Gregg, *Systems Performance*, 2nd ed. (2020; exercises per chapter, no answers)
#book/gregg

| Chapters / sections | Units |
|---|---|
| ch. 3 *Operating Systems*, ch. 7 *Memory* | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 7 *Memory* §7.2.8 *Allocators* | [[rules/09_malloc\|09]] |
| ch. 8 *File Systems* (Exercise 3 in list L12) | [[rules/12_system-io\|12]] |
| ch. 2 *Methodologies*, 6 *CPUs*, 12 *Benchmarking*, 13 *perf* | [[rules/16_performance-simd-capstone\|16]] |

## HD — Warren, *Hacker's Delight*, 2nd ed. (2012; exercises with answers)
#book/hd

| Chapters / sections | Units |
|---|---|
| ch. 2 *Basics*, 5 *Counting Bits*, 17 *Floating-Point* | [[rules/02_bits-integers-floats\|02]] |
| ch. 2, 5, 7 *Rearranging Bits and Bytes* (branch-free and bit-parallel code) | [[rules/16_performance-simd-capstone\|16]] |

## OSTEP — Arpaci-Dusseau, *Operating Systems: Three Easy Pieces* (v1.10, 2023; homework per chapter, no answers)
#book/ostep

| Chapters / sections | Units |
|---|---|
| ch. 14 *Interlude: Memory API* (Homework Q1–3, 5–6 in list L03) | [[rules/03_memory-pointers-ub\|03]] |
| ch. 14 (Homework Q4, 7–8 in list L09), ch. 17 *Free-Space Management* | [[rules/09_malloc\|09]] |
| ch. 5 *Interlude: Process API* (Homework Q1 in list L10), 6 *Limited Direct Execution*, 13–23 (address spaces to complete VM systems) | [[rules/10_kernel-virtual-memory\|10]] |
| ch. 4 *The Abstraction: The Process*, ch. 5 | [[rules/11_processes-signals-shell\|11]] |
| ch. 36 *I/O Devices*, 39 *Interlude: Files and Directories*, 40 *File System Implementation* | [[rules/12_system-io\|12]] |
| ch. 26–32 (concurrency, threads, locks, lock-based data structures — Homework Q4 in list L14, condition variables, semaphores, common concurrency problems) | [[rules/14_concurrency\|14]] |

## AMP — Herlihy, Shavit, Luchangco & Spear, *The Art of Multiprocessor Programming*, 2nd ed. (2020, epub; exercises, no answers)
#book/amp

| Chapters / sections | Units |
|---|---|
| App. B *Hardware basics* (Exercise B.4 in list L08) | [[rules/08_caches\|08]], [[rules/15_memory-model-atomics\|15]] |
| ch. 2 *Mutual exclusion*, 7 *Spin locks and contention*, 8 *Monitors and blocking synchronization*, 9 *Linked lists: The role of locking* | [[rules/14_concurrency\|14]] |
| ch. 3 *Concurrent objects*, 10 *Queues, memory management, and the ABA problem* (Exercise 10.2 in list L15), 11 *Stacks and elimination* (Exercise 11.3), 16 *Scheduling and work distribution* (Exercises 16.3, 16.5) | [[rules/15_memory-model-atomics\|15]] |

## perfbook — McKenney (ed.), *Is Parallel Programming Hard, And, If So, What Can You Do About It?* (v2025.12.18a; quick quizzes with answers in App. E)
#book/perfbook

| Chapters / sections | Units |
|---|---|
| ch. 3 *Hardware and its Habits*, 5 *Counting*, 6 *Partitioning and Synchronization Design*, 7 *Locking* | [[rules/14_concurrency\|14]] |
| ch. 9 *Deferred Processing*, 15 *Advanced Synchronization: Memory Ordering* (Quick Quiz 15.4 in list L15), App. C *Why Memory Barriers?* | [[rules/15_memory-model-atomics\|15]] |
