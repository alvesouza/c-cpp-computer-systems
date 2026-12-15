---
quiz: "Class 08 — Memory hierarchy and caches: concepts"
tags:
  foundations: "Foundations: measuring the hierarchy and testing cache models"
  locality: "Locality and traversal order"
  organisation: "Cache organisation, conflicts and writes"
  code-layout: "Cache-friendly code and data layout"
---

## foundations

Q: The memory-mountain benchmark reads the first `size` bytes of an array with a given `stride`, calls the loop once untimed before timing it, uses its result, and plots read throughput over both parameters. Which reading of the benchmark is correct?
- `size` controls spatial locality and `stride` temporal locality; the ridges mark the stride at which each level's blocks are used up, and the slopes show which level the data fits in
- `size` controls temporal locality and `stride` spatial locality; the ridges show the level the working set fits in, and the slopes show fewer useful bytes per line as the stride grows
- `size` controls temporal locality and `stride` spatial locality; the untimed call loads the loop's code into the i-cache, so the ridges measure instruction-fetch costs per level
- `size` and `stride` both control spatial locality; the ridges show DRAM row-buffer hits, and a flat stride-1 ridge shows that the caches are bypassed for sequential reads
<!-- YW5zOjE= -->
> Measurement design: the working-set size decides which level the data can be re-read from (temporal locality), and the stride decides how many useful bytes each fetched line delivers (spatial locality). The untimed call warms the cache so the timing measures the steady state, not cold misses, and using the result stops `-O2` from deleting the loop. On this machine the stride-8 ridges sit near 33 GB/s in L1, 16–21 in L2, 7–10 in L3 and 2–3 GB/s from DRAM. A flat stride-1 ridge far beyond L2 is the work of hardware prefetchers, not of the caches being bypassed. The tempting first option swaps the two axes.
> Ref: rules/08_caches.md, Key concepts (Hierarchy, TLB and prefetching); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.6 *Putting It Together: The Impact of Caches on Program Performance*); Aula/class-08 deck, "The memory mountain: the benchmark (6.6.1, Figure 6.40)" and "Our mountain (1): ridges of temporal locality, stride 8"

Q: A test suite for a cache simulator checks properties on hundreds of random address traces. Which property is a theorem that the suite may assert for every trace?
- A 2-way LRU cache never misses more often than a direct-mapped cache of the same capacity
- A cache with larger blocks never misses more often than one of the same capacity with smaller blocks
- A direct-mapped cache never has capacity misses, since each block can only ever occupy one line
- A fully associative LRU cache with more lines never misses more often than one with fewer lines
<!-- YW5zOjM= -->
> Testing a model: oracle tests compare with known answers (the book's traces, Cache Lab's reference simulator), and property tests must assert only properties that are theorems. LRU is a stack algorithm: at every step the contents of a fully associative LRU cache with $L$ lines are a subset of those with $L+1$ lines, so adding lines never adds misses. "More ways never hurt" is false: the trace 0, 16, 48 repeated (one-word blocks, 32 words of cache) misses on every access in the 2-way cache but about two times in three in the direct-mapped one. Larger blocks mean fewer lines and can cost temporal locality, and a direct-mapped cache does have capacity misses whenever a fully associative cache of its size would also miss.
> Ref: rules/08_caches.md, Key concepts (Miss classes, Lookup), Common pitfalls; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Empirical (4): testing a cache simulator" and "Pitfalls (2): powers of two and alignment"

## locality

Q: What is spatial locality?
- A program soon touching addresses close to the ones it has just accessed
- A program reusing the same memory location several times within a short time
- A program keeping its working set inside one cache level for its whole run
- A program placing related data on the same page so that the TLB can map it
<!-- YW5zOjA= -->
> Spatial locality is about nearby addresses: after touching one byte, the program soon touches its neighbours, which is why caches fetch whole blocks. Reusing the same location is temporal locality, the near-miss option.
> Ref: rules/08_caches.md, Learning goals, Key concepts (Stride and order); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.1–6.7); Aula/class-08 deck, "Locality: definitions (CS:APP 6.2)"

Q: A C loop nest walks a 2-D array `a[i][j]` with `i` in the inner loop. Why is it slow, and what fixes it?
- C arrays are column-major, so the loop already runs at stride 1 and the cost lies elsewhere
- The compiler cannot vectorise a nested loop, so the nest should be flattened into one loop
- C arrays are row-major, so each inner step skips a row; swap the loops so `j` is inner
- Each access misses in the TLB whatever the order, so only bigger pages can make it faster
<!-- YW5zOjI= -->
> In row-major order `a[i][j]` and `a[i][j+1]` are adjacent, while `a[i+1][j]` is a whole row away; with `i` inner, the loop strides by a row and uses one element per fetched block. Loop interchange makes the last index the inner one, giving stride 1. C is row-major, not column-major, and the compiler will not interchange a floating-point sum for you, since that changes the rounding.
> Ref: rules/08_caches.md, Key concepts (Stride and order), Common pitfalls; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*); Aula/class-08 deck, "Rows vs columns: stride 1 vs stride N (CS:APP Figs. 6.18–6.19)" and "Pitfalls (1): traversal order and layout"

## organisation

Q: A cache has $S$ sets of $E$ lines each. What is the cache called when $S = 1$?
- Direct-mapped, because every address maps to that one set
- Set-associative, because the single set holds all $E$ lines
- Write-through, because every write goes straight to that set
- Fully associative, because a block may occupy any line at all
<!-- YW5zOjM= -->
> With one set, every block maps to it and can sit in any of the $E = C/B$ lines, so the cache is fully associative. Direct-mapped is the opposite extreme, $E = 1$: one line per set. Write-through is a write policy, unrelated to the geometry.
> Ref: rules/08_caches.md, Key concepts (Cache geometry); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Fully associative caches (CS:APP 6.4.4)"

Q: A column-wise sum over `int a[N][N]` runs through a 4 KB direct-mapped cache with 16-byte blocks. With $N = 64$ every access misses; with $N = 60$ only one in four does. Why?
- At $N = 64$ a row is 256 bytes, so rows $i$ and $i + 16$ share a set and evict each other
- At $N = 64$ the whole array is larger than the cache, while at $N = 60$ the array fits entirely inside it
- At $N = 60$ a row is 240 bytes, so the prefetcher can predict the next row's address but not at $N = 64$
- At $N = 64$ each row fills a 4 KB page, so every access in the column walk also misses in the TLB
<!-- YW5zOjA= -->
> The cache has 256 one-line sets. A 64-int row is 16 blocks, so rows 16 apart map to the same set: by the time the walk comes back for column $j + 1$, the block of row $i$ has been evicted by rows $i + 16$, $i + 32$ and $i + 48$. A 60-int row is 15 blocks, and since $\gcd(15, 256) = 1$ the 60 rows of a column land in 60 distinct sets, so each block survives for the next three columns. Both arrays (16 KB and about 14 KB) exceed the 4 KB cache, so size is not the difference; a power-of-two row length is. Padding the row removes it.
> Ref: rules/08_caches.md, Key concepts (Miss classes), Common pitfalls; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Worked example 11: interpretation" and "Pitfalls (2): powers of two and alignment"

Q: Four `int` arrays `a`, `b`, `c`, `d` lie exactly 2048 bytes apart, and a 2048-byte direct-mapped, write-back, write-allocate cache runs `d[i] = a[i] + b[i] * c[i]`. All four accesses of each iteration miss. Why does an iteration usually cost even more than four misses?
- Write-allocate makes the store to `d[i]` miss twice, once to fetch the line and once to write it
- The store to `d[i]` is also sent to memory at once, since a store that misses is written through
- The dirty line of `d` is evicted by the next load to that set, `a[i+1]`, and must be written back
- The loads of `a[i+1]`, `b[i+1]` and `c[i+1]` are each fetched twice, as the line is still being written
<!-- YW5zOjI= -->
> All four arrays map element by element to the same line, so each access evicts the previous one. The store makes `d`'s line dirty, and under write-back a dirty victim costs a write-back on top of the fetch of the new block: whenever `a[i+1]` lies in the same line as `a[i]`, its load evicts the dirty `d` line, in $1 - 4/L$ of the iterations for $L$-byte lines. Write-allocate fetches the line once and the store then hits it; nothing is written through, since that is the other write-hit policy. In a thrashing cache, every eviction of a dirty line doubles the cost of the miss.
> Ref: rules/08_caches.md, Key concepts (Writes); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Worked example 8: steps and answer" and "Writes (1): what to do on a write hit (CS:APP 6.4.5)"

## code-layout

Q: Why does blocking (tiling) help a matrix transpose but not a simple sum over an array?
- The sum is limited by additions, so memory behaviour does not matter for its speed
- The sum scans at stride 1 with no reuse; the transpose reads rows but writes columns
- Blocking only helps for writes, and a sum over an array only ever reads memory
- The transpose fits in L1 whatever its size, so tiles let the compiler unroll its loops
<!-- YW5zOjE= -->
> A sum touches each element once in order, so every fetched block is fully used and there is no reuse for tiles to capture. A transpose reads one matrix by rows and writes the other by columns; processing tiles that fit in the cache together lets both sides use each block fully before it is evicted (about 0.125 instead of 1.06 misses per element in the deck's simulation). The sum is still memory-bound for large arrays, so the first option is false.
> Ref: rules/08_caches.md, Key concepts (Blocking), Self-check questions; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*); Aula/class-08 deck, "Blocking (tiling): increase temporal locality" and "Blocking: how many misses it saves"

Q: A loop reads only the `x` field of a million records that have many fields. Which data layout suits it better, and why?
- Struct-of-arrays, because all `x` values are contiguous and every fetched block is used
- Array-of-structs, because each record arrives in one block and is then fully cached
- Array-of-structs, because the other fields act as padding that keeps `x` aligned
- Struct-of-arrays, because separate arrays let the cache store each field in its own set
<!-- YW5zOjA= -->
> With struct-of-arrays the `x` values sit next to each other, so each block brought in holds only data the loop uses. With array-of-structs most bytes of every block belong to fields the loop never reads (4 of every 16 bytes used for the deck's particle). Struct-of-arrays does not control set placement, so the last option gives the wrong reason.
> Ref: rules/08_caches.md, Key concepts (Data layout); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*); Aula/class-08 deck, "From the machine back to C and C++: data layout"

Q: The same elements fit in L3 both as a `std::vector` and as a `std::list`. Why is traversing the list still slower?
- The list stores extra pointers per node, which pushes its working set out of L3
- A list traversal must call the allocator for each node, while a vector does not
- The nodes are scattered, so each step is a load the prefetcher cannot predict
- A vector is kept in L1 by the hardware, while list nodes are only ever cached in L3
<!-- YW5zOjI= -->
> A vector is contiguous: a linear scan uses every byte of each fetched block, and the hardware prefetcher detects the sequential stream. List nodes sit wherever they were allocated, and each next address is known only after the previous load completes, so the loads serialise at full latency. The working-set option is ruled out by the stem: both fit in L3.
> Ref: rules/08_caches.md, Key concepts (TLB and prefetching, Data layout); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.1–6.7); Aula/class-08 deck, "Prefetching, the TLB and pointer chasing"
