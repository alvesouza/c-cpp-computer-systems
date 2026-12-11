---
quiz: "Class 08 — Memory hierarchy and caches: concepts"
tags:
  locality: "Locality and the memory hierarchy"
  geometry: "Cache organisation and lookup"
  misses-writes: "Miss classes and write policies"
  code-layout: "Cache-friendly code and data layout"
---

## locality

Q: What is spatial locality?
- A program reusing the same memory location several times within a short time
- A program soon touching addresses close to the ones it has just accessed
- A program keeping its working set inside one cache level for its whole run
- A program placing related data on the same page so that the TLB can map it
<!-- YW5zOjE= -->
> Spatial locality is about nearby addresses: after touching one byte, the program soon touches its neighbours, which is why caches fetch whole blocks. Reusing the same location is temporal locality, the near-miss option.
> Ref: rules/08_caches.md, Learning goals, Key concepts (Stride and order); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.1–6.7)

Q: The same elements fit in L3 both as a `std::vector` and as a `std::list`. Why is traversing the list still slower?
- The list stores extra pointers per node, which pushes its working set out of L3
- A list traversal must call the allocator for each node, while a vector does not
- The nodes are scattered, so each step is a load the prefetcher cannot predict
- A vector is kept in L1 by the hardware, while list nodes are only ever cached in L3
<!-- YW5zOjI= -->
> A vector is contiguous: a linear scan uses every byte of each fetched block, and the hardware prefetcher detects the sequential stream. List nodes sit wherever they were allocated, and each next address is known only after the previous load completes. The working-set option is ruled out by the stem: both fit in L3.
> Ref: rules/08_caches.md, Key concepts (TLB and prefetching, Data layout); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.1–6.7)

## geometry

Q: A cache splits each address into tag, set index and block offset. What is the set index used for?
- To choose which set the block must live in, before the tags are compared
- To choose which byte within the block is returned to the processor
- To check that the line found really holds the block that was requested
- To decide which line in the set is evicted when the set is already full
<!-- YW5zOjA= -->
> Lookup uses the set bits to pick a set, compares the tag against every valid line in that set, then uses the offset bits to pick the bytes. Choosing a byte is the offset's job, and confirming the block is the tag's; the replacement policy, LRU in the lab, picks the victim.
> Ref: rules/08_caches.md, Key concepts (Cache geometry, Lookup); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*)

Q: A cache has $S$ sets of $E$ lines each. What is the cache called when $S = 1$?
- Direct-mapped, because every address maps to that one set
- Set-associative, because the single set holds all $E$ lines
- Write-through, because every write goes straight to that set
- Fully associative, because a block may occupy any line at all
<!-- YW5zOjM= -->
> With one set, every block maps to it and can sit in any of the $E$ lines, so the cache is fully associative. Direct-mapped is the opposite extreme, $E = 1$: one line per set. Write-through is a write policy, unrelated to the geometry.
> Ref: rules/08_caches.md, Key concepts (Cache geometry); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*)

## misses-writes

Q: A cache has free lines, yet a loop keeps missing because several of its blocks map to the same set. Which kind of miss is it, and what helps?
- A capacity miss, which only a cache with more total bytes can remove
- A compulsory miss, which disappears after the loop's first iteration
- A conflict miss, which more associativity or another stride reduces
- A write miss, which a write-allocate policy turns into a hit next time
<!-- YW5zOjI= -->
> The working set fits, but too many blocks compete for one set: that is a conflict miss, the kind that more lines per set fixes; power-of-two strides are the classic cause. A capacity miss happens when the working set exceeds the whole cache, which the stem rules out.
> Ref: rules/08_caches.md, Key concepts (Miss classes); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*)

Q: What is a compulsory miss?
- A miss on the first access to a block, which no cache size can avoid
- A miss forced by the program's working set being larger than the cache
- A miss on a block that another core has just written to its own cache
- A miss that the prefetcher triggers on purpose to bring in the next block
<!-- YW5zOjA= -->
> A compulsory (cold) miss is the first touch of a block: it has never been in the cache, so even an infinite cache misses. A working set larger than the cache causes capacity misses instead.
> Ref: rules/08_caches.md, Key concepts (Miss classes); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*)

Q: How does a write-back cache handle a write hit?
- It writes the new value to the cache and to the next level at the same moment
- It bypasses the cache line and sends the value directly to main memory
- It invalidates the line, so the next read fetches the updated value again
- It updates the line, marks it dirty, and writes it below only on eviction
<!-- YW5zOjM= -->
> Write-back keeps the change in the cache, sets the dirty bit, and writes the block to the next level only when it is evicted. Writing both levels at once is write-through, the near-miss option. Modern CPU data caches are write-back and write-allocate.
> Ref: rules/08_caches.md, Key concepts (Writes); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*)

## code-layout

Q: A C loop nest walks a 2-D array `a[i][j]` with `i` in the inner loop. Why is it slow, and what fixes it?
- C arrays are column-major, so the loop already runs at stride 1 and the cost lies elsewhere
- C arrays are row-major, so each inner step skips a row; swap the loops so `j` is inner
- The compiler cannot vectorise a nested loop, so the nest should be flattened into one loop
- Each access misses in the TLB whatever the order, so only bigger pages can make it faster
<!-- YW5zOjE= -->
> In row-major order `a[i][j]` and `a[i][j+1]` are adjacent, while `a[i+1][j]` is a whole row away; with `i` inner, the loop strides by a row and uses one element per fetched block. Loop interchange makes the last index the inner one, giving stride 1. C is row-major, not column-major.
> Ref: rules/08_caches.md, Key concepts (Stride and order), Common pitfalls; CS:APP3e ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*)

Q: Why does blocking (tiling) help a matrix transpose but not a simple sum over an array?
- The sum is limited by additions, so memory behaviour does not matter for its speed
- Blocking only helps for writes, and a sum over an array only ever reads memory
- The sum scans at stride 1 with no reuse; the transpose reads rows but writes columns
- The transpose fits in L1 whatever its size, so tiles let the compiler unroll its loops
<!-- YW5zOjI= -->
> A sum touches each element once in order, so every fetched block is fully used and there is no reuse for tiles to capture. A transpose reads one matrix by rows and writes the other by columns; processing tiles that fit in the cache together lets both sides reuse their blocks. The sum is still memory-bound for large arrays, so the first option is false.
> Ref: rules/08_caches.md, Key concepts (Blocking), Self-check questions; CS:APP3e ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*)

Q: A loop reads only the `x` field of a million records that have many fields. Which data layout suits it better, and why?
- Struct-of-arrays, because all `x` values are contiguous and every fetched block is used
- Array-of-structs, because each record arrives in one block and is then fully cached
- Array-of-structs, because the other fields act as padding that keeps `x` aligned
- Struct-of-arrays, because separate arrays let the cache store each field in its own set
<!-- YW5zOjA= -->
> With struct-of-arrays the `x` values sit next to each other, so each block brought in holds only data the loop uses. With array-of-structs most bytes of every block belong to fields the loop never reads. Struct-of-arrays does not control set placement, so the last option gives the wrong reason.
> Ref: rules/08_caches.md, Key concepts (Data layout); CS:APP3e ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*)
