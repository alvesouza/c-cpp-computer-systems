# Rule index

Grep this file to find the right pack. **Do not read packs to find a rule** — that is
the expensive path this index exists to avoid.

Packs are self-contained: every rule states its own mechanism and carries no citation,
so nothing here depends on an external library. Optional provenance for a curious
reader lives in `docs/09-bibliography.md` and is never required to apply a rule.

## Contract

| Pack | Covers | Skill |
|---|---|---|
| `core.md` | Tier 0: context budget, plan/verify, gates, scope | — |

## Engineering

| Pack | Covers | Skill |
|---|---|---|
| `context.md` | Retrieval ladder, graph/symbol tooling, cache hygiene | `/ctx` |
| `model-routing.md` | Model + effort selection, delegation over switching | `/route` |
| `codebase-work.md` | Reuse, refactor scope, minimal diff, doc comments, conventions | `/codebase` |
| `memory-safety.md` | Ownership, bounds, FFI, sanitizers, races | `/plan-guard` |
| `memory-management.md` | Allocators, GC, pooling, layout, leaks | `/plan-guard` |
| `computer-architecture.md` | Cache, branches, SIMD, NUMA, Amdahl | `/plan-guard` |
| `performance.md` | Measure-first, allocation, batching, async | `/plan-guard` |
| `testing.md` | Test shape, determinism, property tests, fixtures | — |
| `concurrency.md` | Routines, structured concurrency, bounding, cancellation | `/plan-guard` |

## Languages

| Pack | Covers | Skill |
|---|---|---|
| `lang-c-cpp.md` | C / C++ | `/langpack` |

## Domain

| Pack | Covers | Skill |
|---|---|---|

## Course content

Course rule files (tier-2, loaded on demand; not governance packs).

| File | Covers |
|---|---|
| `00_estilo_avaliacao.md` | Assessment style — lists, mock exams and grading (C and C++ through Computer Systems) |
| `01_toolchain-abstract-machine.md` | Unit 01 - The C toolchain and the C abstract machine |
| `02_bits-integers-floats.md` | Unit 02 - Bits, integers and floating point |
| `03_memory-pointers-ub.md` | Unit 03 - Objects in memory, pointers and undefined behaviour |
| `04_cpp-object-model-raii.md` | Unit 04 - C++ for C programmers I: the object model, RAII and move semantics |
| `05_x86-64-basics.md` | Unit 05 - Machine-level programming I: x86-64 basics |
| `06_procedures-stack-security.md` | Unit 06 - Machine-level programming II: procedures, the stack, objects in assembly and security |
| `07_linking-loading.md` | Unit 07 - Compilation, linking and loading |
| `08_caches.md` | Unit 08 - Memory hierarchy and caches |
| `09_malloc.md` | Unit 09 - Dynamic memory allocation: writing a malloc |
| `10_kernel-virtual-memory.md` | Unit 10 - Exceptions, the kernel and virtual memory |
| `11_processes-signals-shell.md` | Unit 11 - Processes, signals and the shell |
| `12_system-io.md` | Unit 12 - System I/O and caching I/O |
| `13_cpp-templates-stl.md` | Unit 13 - C++ for C programmers II: templates, the STL and the cost model |
| `14_concurrency.md` | Unit 14 - Concurrency I: threads and synchronization (C and C++) |
| `15_memory-model-atomics.md` | Unit 15 - Concurrency II: the memory model, atomics and parallel hardware |
| `16_performance-simd-capstone.md` | Unit 16 - Capstone: performance engineering and SIMD |
| `99_course_program.md` | Course programme — C and C++ through Computer Systems (self-study) |

## Rule citation

Rules are cited `<pack-id>#<number>` — e.g. `outbox-cdc#1`, `quant-ml#3`. Use the
citation in review comments, commit messages, and code comments where a non-obvious
constraint needs a reference.

## Editing

Use `/rulesmith`. One pack per change. `python tools/sync_rules.py` after every edit.
Never edit `CLAUDE.md`, `AGENTS.md`, or `.github/**` by hand — they are generated.
