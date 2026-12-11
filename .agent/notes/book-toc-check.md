# Book TOC check (2026-12-11)

Chapter numbers the syllabus research marked [M], confirmed with `pdftotext` on the PDFs in `Livros/`.
Everything listed here is **confirmed from the on-disk copy**; use it instead of the [M] marks.

| Book (abbrev.) | Confirmed on disk |
|---|---|
| CS:APP 3e | **Global Edition** (ISBN 1-292-10176-8). Printed page = PDF page. Sections 1.1–1.9, 2.1–2.5, 3.1–3.12 (3.10 *Combining Control and Data in Machine-Level Programs*, 3.11 *Floating-Point Code*), 5.1–5.15, 6.1–6.7, 7.1–7.15 (7.12 PIC, 7.13 *Library Interpositioning*), 8.1–8.8 (8.6 *Nonlocal Jumps*), 9.1–9.12 (9.7 Core i7/Linux case study, 9.9 *Dynamic Memory Allocation*, 9.10 GC, 9.11 *Common Memory-Related Bugs in C Programs*), 10.1–10.12, 12.1–12.8. Global Edition homework problems can differ from the North American edition. |
| CS:APP 2e (2011) | also on disk; IA32-first ch. 3 |
| K&R 2e | ch. 1–8 titles; §5.1–5.12; §6.8 Unions, §6.9 Bit-fields; §8.7 *Example—A Storage Allocator* |
| T&G | scanned, no text layer (218 pp.) |
| MC (Gustedt 2020) | Level 0 = ch. 1–2; Level 1 = ch. 3–8; Level 2 = ch. 9–14; Level 3 = ch. 15–19. ch. 5 *Basic values and data*, 11 *Pointers*, 12 *The C memory model*, 13 *Storage*, 15 *Performance*, 16 *Function-like macros*, 18 *Threads*, 19 *Atomic access and memory consistency* |
| EC (Seacord 2020) | ch. 1 *Getting Started with C* … 11 *Debugging, Testing, and Analysis* (2 *Objects, Functions, and Types*, 3 *Arithmetic Types*, 4 *Expressions and Operators*, 6 *Dynamically Allocated Memory*, 8 *Input/Output*, 10 *Program Structure*) |
| Tour 2e | 1 *The Basics*, 2 *User-Defined Types*, 3 *Modularity*, 4 *Classes*, 5 *Essential Operations*, 6 *Templates*, 7 *Concepts and Generic Programming*, 8 *Library Overview*, 11 *Containers*, 12 *Algorithms*, 13 *Utilities*, 15 *Concurrency* |
| EC++ 3e | ch. 2 *Constructors, Destructors, and Assignment Operators* (Items 5–12); ch. 3 *Resource Management* (13–17); ch. 7 *Templates and Generic Programming*; ch. 8 *Customizing new and delete* (49–52) |
| EMC++ | ch. 1 *Deducing Types*, 2 *auto*, 3 *Moving to Modern C++*, 4 *Smart Pointers*, 5 *Rvalue References, Move Semantics, and Perfect Forwarding* (Items 23–30), 6 *Lambda Expressions*, 7 *The Concurrency API* (Items 35–40; 40 = `std::atomic` vs `volatile`) |
| MEC++ | Items 8 (meanings of `new`), 24 (costs of virtual functions, MI, virtual base classes, RTTI), 28 (smart pointers), 29 (reference counting) |
| MXC++ | section *Generic Programming and the C++ Standard Library* (Items 1–11); *Exception Safety Issues and Techniques* (Items 17–23); *Memory and Resource Management* (29–31) |
| MCD | ch. 1 *Policy-Based Class Design*, 2 *Techniques*, 3 *Typelists*, 4 *Small-Object Allocation*, 6 *Implementing Singletons*, 7 *Smart Pointers* |
| CCiA 1e | ch. 1–10: 2 *Managing threads*, 3 *Sharing data between threads*, 4 *Synchronizing concurrent operations*, 5 *The C++ memory model and operations on atomic types*, 6 *Designing lock-based concurrent data structures*, 7 *Designing lock-free concurrent data structures*, 8 *Designing concurrent code* |
| OC++ | 1 *An Overview of Optimization*, 2 *Computer Behavior Affecting Optimization*, 3 *Measure Performance*, 6 *Optimize Dynamically Allocated Variables*, 7 *Optimize Hot Statements*, 10 *Optimize Data Structures*, 11 *Optimize I/O*, 12 *Optimize Concurrency*, 13 *Optimize Memory Management* |
| CHP 2e | 3 *Analyzing and Measuring Performance*, 4 *Data Structures*, 5 *Algorithms*, 6 *Ranges and Views*, 7 *Memory Management*, 8 *Compile-Time Programming*, 10 *Proxy Objects and Lazy Evaluation*, 11 *Concurrency*, 14 *Parallel Algorithms* |
| ACC | 1 *Multitasking OS Basics* … 14 *Windows Toolbox*; 2 *Simple Program Lifetime Stages*, 5 *Working with Static Libraries*, 6/8 *Designing Dynamic Libraries*, 7 *Locating the Libraries*, 9 *Handling Duplicate Symbols…*, 10 *Dynamic Libraries Versioning*, 12 *Linux Toolbox* |
| LLP | 4 *Virtual Memory*, 5 *Compilation Pipeline*, 6 *Interrupts and System Calls*, 14 *Translation Details*, 15 *Shared Objects and Code Models*, 16 *Performance*, 17 *Multithreading*, App. A *Using gdb* |
| TLPI | ch. 4–5 File I/O, 7 Memory Allocation, 13 File I/O Buffering, 14 File Systems, 20–22 Signals, 24–28 process creation/exec, 29–33 Threads, 34 Process Groups, Sessions, and Job Control, 41–42 Shared Libraries, 44 Pipes and FIFOs, 49 Memory Mappings, 50 Virtual Memory Operations, 55 File Locking |
| APUE 3e | 3 *File I/O*, 5 *Standard I/O Library*, 7 *Process Environment*, 8 *Process Control*, 9 *Process Relationships*, 10 *Signals*, 11 *Threads*, 12 *Thread Control*, 14 *Advanced I/O* |
| LKD 3e | 5 *System Calls*, 9 *An Introduction to Kernel Synchronization*, 10 *Kernel Synchronization Methods*, 12 *Memory Management*, 15 *The Process Address Space*, 16 *The Page Cache and Page Writeback* |
| MXA | ch. 1–16 as in the syllabus (1–3 core, 4–7 AVX, 8–11 AVX2, 12–14 AVX-512, 15 *Optimization Strategies and Techniques*, 16 *Advanced Programming*) |
| MOS 4e | 2 *Processes and Threads* (2.1 Processes, 2.2 Threads, 2.3 IPC, 2.5 Classical IPC Problems), 3 *Memory Management*, 4 *File Systems*, 5 *Input/Output*, 6 *Deadlocks* |
| COA 8e | 4 *Cache Memory*, 5 *Internal Memory Technology*, 8 *Operating System Support*, 9 *Computer Arithmetic*, 10–11 *Instruction Sets*, 14 *Instruction-Level Parallelism and Superscalar Processors*, 17 *Parallel Processing*, 18 *Multicore Computers* |
| H&P 6e | 2 *Memory Hierarchy Design*, 3 *Instruction-Level Parallelism and Its Exploitation*, 4 *Data-Level Parallelism in Vector, SIMD, and GPU Architectures*, 5 *Thread-Level Parallelism*, App. B *Review of Memory Hierarchy* |
| SCC 2e (2013) | 2 *Strings*, 3 *Pointer Subterfuge*, 4 *Dynamic Memory Management*, 5 *Integer Security*, 7 *Concurrency* |
| ECP | 3 *Unscrambling Declarations in C*, 4 *The Shocking Truth: C Arrays and Pointers Are NOT the Same!*, 5 *Thinking of Linking*, 6 *Poetry in Motion: Runtime Data Structures*, 7 *Thanks for the Memory*, 9 *More about Arrays*, 10 *More About Pointers*, 11 *You Know C, So C++ is Easy!* |
| PCM (2018) | 1 *Introduction*, 2 *Setting Up A Project*, 4 *Building Simple Targets*, 13 *Build Type*, 14 *Compiler And Linker Essentials*, 15 *Language Requirements*, 16 *Target Types*, 20 *Libraries*, 24 *Testing*, 25 *Installing* |
| Lakos | 3 *Components*, 4 *Physical Hierarchy*, 5 *Levelization*, 6 *Insulation*, 7 *Packages* |
| Sedg | ch. 3–5 data structures/ADTs/recursion and trees, 6–11 sorting, 12–16 searching (12 *Symbol Tables and BSTs*, 14 *Hashing*) |
| TC++PL3 | 10 *Classes*, 11 *Operator Overloading*, 12 *Derived Classes*, 13 *Templates*, 16 *Library Organization and Containers*, 17 *Standard Containers*, 18 *Algorithms and Function Objects*, 19 *Iterators and Allocators* |
| Fog | On disk: manual 1 *Optimizing software in C++* (2021-08-11), 2 *Optimizing subroutines in assembly language* (2023-06-22), 3 *The microarchitecture of Intel, AMD, and VIA CPUs* (2023-05-26). **Manuals 4 (instruction tables) and 5 (calling conventions) are not on disk** (free at agner.org). |
| On disk, not in the syllabus | Van Hoey *Beginning x64 Assembly Programming* (2019; ch. 15 *Calling Conventions*, 26–38 SIMD/AVX); Fabian *Data-oriented design* (2018); H&P 6e solutions manual; MOS 3e solutions |
