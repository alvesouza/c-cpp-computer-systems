# Unit 08 - Memory hierarchy and caches

> **Class** - 08 (deck: Aula/class-08/class-08-caches.pdf; lab: Labs/lab-08-caches/)
> **Main book** - CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.1–6.7; §6.4 *Cache Memories*, §6.5 *Writing Cache-Friendly Code*, §6.6 *Putting It Together: The Impact of Caches on Program Performance*)
> **Other refs** - Hennessy & Patterson 6e Ch. 2 *Memory Hierarchy Design*, App. B *Review of Memory Hierarchy*; Stallings COA 8e Ch. 4 *Cache Memory*, Ch. 5 *Internal Memory Technology*; Guntheroth *Optimized C++* Ch. 2 *Computer Behavior Affecting Optimization*; U. Drepper, "What Every Programmer Should Know About Memory" (on disk) §2 *Commodity Hardware Today*, §3 *CPU Caches*, §6 *What Programmers Can Do* (free: https://people.freebsd.org/~lstewart/articles/cpumemory.pdf); Bakhvalov *Performance Analysis and Tuning on Modern CPUs* 2e Ch. 3 *CPU Microarchitecture* (memory hierarchy), Ch. 8 *Optimizing Memory Accesses*; Herlihy et al. *The Art of Multiprocessor Programming* 2e App. B *Hardware basics* (caches, locality; Exercises B.3–B.4); Fabian *Data-oriented design* (on disk, not in the syllabus)
> **Model course** - Harvard CS 61 Unit 5 (Storage: §1.5–1.6, Ch. 6); CMU 15-213 *Memory Hierarchy* (§6.1–6.3) and *Cache Memories* (§6.4–6.7) lectures; CMU Cache Lab

---
## Learning goals

- Explain temporal and spatial locality and score a loop nest for both.
- Decompose an address into tag, set index and block offset for a cache with parameters $(S, E, B, m)$.
- Simulate hits, misses and evictions under LRU by hand, and classify misses (compulsory, capacity, conflict).
- Explain write-back/write-allocate vs write-through, and inclusive multi-level caches.
- Restructure code for locality: loop interchange, blocking (tiling), array-of-structs vs struct-of-arrays.
- Measure with `perf stat -e cache-misses,…` and `valgrind --tool=cachegrind`.

## Key concepts

- **Hierarchy.** Registers → L1 → L2 → L3 → DRAM → SSD/disk; each level caches blocks of the next. Latency grows and bandwidth per byte falls down the hierarchy; check your CPU's numbers with a memory-mountain benchmark (CS:APP §6.6) rather than quoting them.
- **Cache geometry.** $S=2^s$ sets, $E$ lines per set, $B=2^b$ bytes per block; capacity $C=S\cdot E\cdot B$. An $m$-bit address splits into $t=m-s-b$ tag bits, $s$ set bits, $b$ offset bits. $E=1$: direct-mapped; $S=1$: fully associative.
- **Lookup.** Use the set bits to pick a set, compare the tag against every valid line in it, use the offset to pick bytes. On a miss, fetch the block, evicting a victim (LRU in the lab model).
- **Miss classes (3 Cs).** Compulsory (first touch), capacity (working set $> C$), conflict (too many blocks mapped to one set even though the cache has room). Power-of-two strides are the classic conflict generator.
- **Metrics.** Miss rate, hit time, miss penalty. Average memory access time $\text{AMAT} = t_{hit} + r_{miss}\cdot t_{penalty}$ (applied level by level).
- **Writes.** Write-hit: write-back (dirty bit, write on eviction) or write-through. Write-miss: write-allocate or no-write-allocate. Modern CPU data caches are write-back/write-allocate.
- **Stride and order.** C arrays are row-major: iterate the last index in the inner loop (stride 1). For matrix multiply, the $ikj$ order keeps the inner loop stride-1 on both `B` and `C`.
- **Blocking.** Process $b\times b$ tiles so that the tiles of all operands fit in the cache together; misses drop from $\Theta(n^3)$ blocks to roughly $\Theta(n^3/(bB))$ for matmul.
- **TLB and prefetching.** The TLB caches page translations (Unit 10); large strides touch a new page per access. Hardware prefetchers detect sequential and constant-stride streams, which is why linear scans beat pointer chasing.
- **Data layout.** A `std::list` or linked tree scatters nodes; `std::vector` keeps them contiguous. Struct-of-arrays helps when a loop reads one field of many records.

## Common pitfalls

- Benchmarking a working set that fits in L1 and generalising to large inputs.
- Column-major traversal of a C 2-D array.
- Matrix dimensions that are powers of two causing conflict misses (pad rows, or pick another block size).
- Treating cachegrind's simulated cache as the real one (it models a simplified L1/LL).
- Cache Lab: counting a "modify" (`M`) trace line as one access instead of a load followed by a store.

## Code patterns

```c
/* Address decomposition for the cache simulator (Cache Lab Part A). */
#include <stdint.h>
typedef struct { int valid; uint64_t tag; unsigned long lru; } line_t;

static inline uint64_t set_of(uint64_t a, int s, int b) { return (a >> b) & ((1ull << s) - 1); }
static inline uint64_t tag_of(uint64_t a, int s, int b) { return a >> (s + b); }
```

```c
/* Blocked transpose (Cache Lab Part B shape): B = A^T for an N x M matrix. */
void transpose_blocked(int M, int N, const int A[N][M], int B[M][N], int bs) {
    for (int ii = 0; ii < N; ii += bs)
        for (int jj = 0; jj < M; jj += bs)
            for (int i = ii; i < ii + bs && i < N; ++i)
                for (int j = jj; j < jj + bs && j < M; ++j)
                    B[j][i] = A[i][j];
}
```

```c
/* Loop order: same arithmetic, very different miss counts. */
void mm_ikj(int n, const double *A, const double *B, double *C) {
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < n; ++k) {
            double a = A[i*n + k];
            for (int j = 0; j < n; ++j) C[i*n + j] += a * B[k*n + j];   /* stride 1 */
        }
}
```

```bash
perf stat -e cycles,instructions,L1-dcache-load-misses,LLC-load-misses ./mm 1024   # Linux
valgrind --tool=cachegrind ./mm 512 && cg_annotate cachegrind.out.*
```

## Self-check questions

1. A 32 KiB, 8-way cache with 64-byte blocks and 48-bit addresses: what are $S$, $s$, $b$, $t$?
2. Give a 2-line access pattern that misses on every access in a direct-mapped cache but hits in a 2-way cache of the same size.
3. Rank the six loop orders of matrix multiply by inner-loop misses per iteration.
4. Why does blocking help transpose but not a simple sum over an array?
5. What is the difference between a capacity miss and a conflict miss, and which one does associativity fix?
6. Why is traversing a `std::list` slower than a `std::vector` of the same elements even when both fit in L3?
7. What does the memory mountain plot, and what do its ridges and slopes mean?
