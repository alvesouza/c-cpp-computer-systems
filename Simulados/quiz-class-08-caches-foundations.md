---
quiz: "Class 08 — Memory hierarchy and caches: foundations"
tags:
  foundations: "Foundations: cache geometry, hits, locality"
  formal-setup: "Formal setup: address split and write policy"
  conditions: "Conditions: hits, set conflicts and miss classes"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: AMAT and stride miss rates"
  empirics: "Measuring cache behaviour"
---

## foundations

Q: A cache has $S = 2^s$ sets of $E$ lines; each line holds a valid bit, a $t$-bit tag and a block of $B = 2^b$ bytes, and addresses have $m$ bits. Which statement correctly connects the address split, the hit condition and the capacity?
- Bits $b$ to $s+b-1$ pick the set and the low $b$ bits the byte; a hit needs a valid line in that set whose tag equals the top $t = m - s - b$ bits; capacity is $C = S\cdot E\cdot B$, tags and valid bits excluded
- The top $s$ bits pick the set and the low $b$ bits the byte; a hit needs a valid line in that set whose tag equals the middle $t = m - s - b$ bits; capacity is $C = S\cdot E\cdot B$, tags and valid bits excluded
- Bits $b$ to $s+b-1$ pick the set and the low $b$ bits the byte; a hit needs any line of the cache whose tag equals the top $t = m - b$ bits; capacity is $C = S\cdot B$, as the $E$ lines of a set copy one block
- Bits $b$ to $s+b-1$ pick the set and the low $b$ bits the byte; a hit needs a line in that set whose tag equals the top $t = m - s - b$ bits, valid or not; capacity is $C = S\cdot E\cdot B$ plus the tag bits
<!-- YW5zOjA= -->
> Definition: the $(S, E, B, m)$ model splits an address into tag ($t = m - s - b$ high bits), set index (the middle $s$ bits) and block offset (the low $b$ bits). Condition for a hit: set selection by the index, then a line *in that set* that is valid *and* whose tag matches; the valid bit matters because an empty line may hold a stale tag. Result: capacity counts data only, $C = S \cdot E \cdot B$; tags and valid bits are overhead. The tempting "top bits pick the set" option breaks spatial locality (consecutive blocks would share a set); searching every line of the cache describes only the fully associative case ($S = 1$), and the lines of a set hold different blocks, not copies.
> Ref: rules/08_caches.md, Key concepts (Cache geometry, Lookup); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Generic cache organisation (S, E, B, m) (§6.4.1, Fig. 6.25)" and "Lookup in three steps (CS:APP 6.4.2)"

Q: Without a cache every data access takes $T_{off}$ cycles. With the cache, a hit takes $T_{off} - G$ and a miss $T_{off} + L$ cycles ($G, L > 0$; the miss also pays the lookup), and $r$ is the miss rate over all accesses. Which condition for the cache to be slower, and which reading of it, is correct?
- The cache is slower iff $r \ge L/(G+L)$; since the lookup cost $L$ is small, any miss rate above a few percent makes the cache a loss, so it pays only for nearly perfect locality
- The cache is slower iff $r \ge G/L$; since the gain $G$ exceeds the loss $L$, the threshold is above 1, so a cache can never be slower than no cache, whatever the access pattern
- The cache is slower iff $r \ge G/(G+L)$; uniform random reads of an array far larger than the cache have $r$ near 1 and lose, while programs with locality sit far below the threshold
- The cache is slower iff $r \ge G/(G+L)$, where $r$ counts capacity and conflict misses only; compulsory misses are left out, since a program without a cache would pay them too
<!-- YW5zOjI= -->
> Result: with $N$ accesses, $T_{on} = (1-r)(T_{off} - G) + r\,(T_{off} + L) = T_{off} - (1-r)G + rL$, so $T_{on} \ge T_{off}$ iff $rL \ge (1-r)G$ iff $r \ge G/(G+L)$. Hypotheses: every hit saves the same $G$ and every miss costs the same $L$ (the AMAT model, $t_h + r\,p$). With the deck's numbers ($G = 104$, $L = 5$) the threshold is about 95.4%: a cache is a bet on locality that real programs win by a wide margin, but uniformly random reads of a 1 GB array through a 64 KB cache hit with probability $2^{-14}$, so AMAT is about 109.99 cycles against 105 without the cache. The tempting "compulsory misses left out" option is wrong because without a cache there are no misses at all: every miss of the cached run, compulsory ones included, pays $L$ more than the uncached access. The $L/(G+L)$ option swaps gain and loss.
> Ref: rules/08_caches.md, Key concepts (Metrics); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Worked example 9: steps and answer" and "Cache performance metrics (CS:APP 6.4.7)"

## formal-setup

Q: Caches take the set index from the middle bits of the address, between the tag and the block offset. Which statement about using the high-order bits as the set index instead is correct?
- It would make the cache return wrong data, since two blocks with equal high bits would become indistinguishable; the middle bits are the only choice that keeps every tag unique
- It would still be correct, with the tag taken from the remaining bits, but consecutive blocks would share one set, so a sequential scan thrashes it; middle bits spread neighbours over all sets
- It would be equivalent in every respect, since each address still maps to exactly one set; the middle bits are chosen only because they are cheaper to extract with the hardware's shift and mask
- It would be worse than using the low bits, which put consecutive bytes in different sets to be read in parallel; the middle bits are a compromise forced by the offset occupying the low bits
<!-- YW5zOjE= -->
> Definition: any split of the address into (index, tag, offset) is a correct mapping as long as the tag stores every bit the index and offset do not, so a lookup can still tell blocks apart. What changes is performance. With a high-order index, a contiguous region such as an array has the same high bits, so all its blocks map to one set and compete for its $E$ lines while the other sets stay empty; a stride-1 scan would suffer conflict misses. Middle bits make consecutive blocks fall into consecutive sets, so a contiguous chunk of size up to $C$ can be resident at once. The low bits must be the offset, since the bytes of one block travel together.
> Ref: rules/08_caches.md, Key concepts (Cache geometry, Lookup); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Why the set index uses the middle bits (CS:APP Figure 6.31)" and "In-class exercise 4: high-order indexing (CS:APP PP 6.11)"

Q: Under the write-back, write-allocate policy that CS:APP assumes and modern x86-64 data caches use, what happens on a store that misses, and later when that line is evicted?
- The store goes straight to the next level and the block is not loaded; on a later eviction nothing is written, since the cache never held modified data for that block
- The block is loaded and written, and the next level is updated at the same moment; on eviction the line is simply dropped, since the next level already holds the current data
- The block is loaded, written and marked dirty; on eviction it is dropped without a write, since the dirty bit only records that the line may be shared with another core
- The block is loaded, then written and marked dirty, with the next level left stale; on eviction a dirty line is written back, and a clean line is simply dropped
<!-- YW5zOjM= -->
> Definition: write-allocate decides the miss case (fetch the block, then write it in the cache, so later writes to the same block hit); write-back decides the hit case (update only the cache and set the dirty bit). Together: the next level is stale until eviction, when a dirty line must be written back, and a clean one is discarded. What breaks without the dirty bit: the cache could not tell which victims need a write-back and would lose data or write everything. One consequence: a store is like a load for locality, so `memset` of a big buffer first reads each line. The first option is no-write-allocate, the second write-through; coherence state is a separate mechanism (Class 15).
> Ref: rules/08_caches.md, Key concepts (Writes); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Writes (1): what to do on a write hit (CS:APP 6.4.5)" and "Writes (2): write misses, and the model to program against"

## conditions

Q: Misses are classed as compulsory, conflict or capacity. Which test classifies a miss correctly?
- It is a conflict miss whenever the block was cached at some earlier point, and a capacity miss whenever the cache was full at that moment; compulsory misses are the ones that evict a dirty line
- It is compulsory on the first reference to the block; otherwise it is a conflict miss if a fully associative LRU cache of the same capacity would have hit, and a capacity miss if it would miss too
- It is compulsory on the first reference to the block; otherwise it is a capacity miss if the selected set was full, and a conflict miss if that set still had a free line when the block was fetched
- It is compulsory on the first reference to the block; otherwise it is a conflict miss if a direct-mapped cache of the same capacity would also miss, and a capacity miss if larger blocks would have hit
<!-- YW5zOjE= -->
> Condition: the 3 Cs are defined by counterfactuals. Compulsory: the block was never referenced, so no cache could hit. Capacity: the working set exceeds $C$, so even a fully associative cache of the same size (LRU) would have evicted the block. Conflict: the cache as a whole had room, and only the mapping of too many blocks to one set caused the eviction, so the fully associative cache would have hit. That is why associativity fixes conflict misses and only a smaller working set (blocking, layout) fixes capacity misses. The tempting "set was full" test looks at the wrong thing: a set is always full when a conflict miss evicts, and a free line in the set means no eviction was needed.
> Ref: rules/08_caches.md, Key concepts (Miss classes); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "The three kinds of misses (the 3 Cs)" and "Worked example 3: answer and interpretation"

Q: A cache has $S$ sets of $E$ lines with $B$-byte blocks, and sets are indexed by the middle address bits. When do two byte addresses $x$ and $y$ in different blocks map to the same set, and when does that cause repeated misses?
- When $\lfloor x/B \rfloor \equiv \lfloor y/B \rfloor \pmod S$, for instance when $x - y$ is a multiple of $S\cdot B$; they then miss repeatedly only if more than $E$ such blocks are used in alternation
- When $x \equiv y \pmod B$, that is when they sit at the same offset in their blocks; they then miss repeatedly whenever both are used, whatever the associativity $E$ of the cache
- When $\lfloor x/B \rfloor \equiv \lfloor y/B \rfloor \pmod S$, for instance when $x - y$ is a multiple of $S\cdot B$; they then miss on every alternate access in any cache, as one set holds one block
- When $x - y$ is a multiple of the capacity $C = S\cdot E\cdot B$, and only then, whatever the index bits; they then miss repeatedly only if more than $E$ such blocks are used in alternation
<!-- YW5zOjA= -->
> Condition: the set index is the block number modulo $S$, i.e. $\lfloor x/B \rfloor \bmod S$, so addresses whose block numbers agree modulo $S$ compete for one set; a difference that is a multiple of $S \cdot B$ is the common case (16 bytes in the deck's direct-mapped trace, the 4 KB offset between `A` and `B` in the transpose exercise). Sharing a set causes thrashing only when more distinct blocks than the set's $E$ lines are used in rotation: in the deck's 2-way trace the first conflict disappears, and in its "more ways, more misses" example three words cycling through one 2-way set miss on every access. The "one set holds one block" option is true only for $E = 1$. The multiple of $C$ is sufficient but far from necessary.
> Ref: rules/08_caches.md, Key concepts (Cache geometry, Miss classes), Common pitfalls; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Splitting an address: tag, set index, block offset" and "Replacement on a miss, and the same trace in a 2-way cache"

## assumptions

Q: Hand simulations of set-associative caches in this course assume LRU replacement within each set. What does this assumption buy, and where does it stop?
- It buys an optimal policy: LRU evicts the line that will be used farthest in the future, so no policy has fewer misses on any trace, and real caches implement it exactly for that reason
- It buys a model in which conflict misses disappear, since LRU always keeps the most useful blocks of every set; only compulsory and capacity misses then remain to be counted by hand
- It matters most for direct-mapped caches, where LRU decides which line of a set to evict; for set-associative caches any replacement policy gives the same miss count on every trace
- It buys a fixed rule for the victim in a set, so a trace's misses follow by hand; real replacement details differ, and cycling through one block more than a set holds always misses
<!-- YW5zOjM= -->
> Assumption: when a set is full, evict its least recently used line. What it buys: determinism, so the hits, misses and evictions of a trace (and the Cache Lab simulator's output) follow from the addresses alone. Where it stops: real hardware has its own replacement details (cachegrind, too, models a simplified cache), so exact counts may differ from the model even when the miss classification is right; and LRU is not optimal (the optimal policy evicts the block used farthest in the future, which needs the future). Its known worst case is a cyclic pattern over $E+1$ blocks of one set, which misses on every access. A direct-mapped set has one line, so there is no choice to make; with $E > 1$ the policy changes the counts.
> Ref: rules/08_caches.md, Key concepts (Lookup); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "Replacement on a miss, and the same trace in a 2-way cache" and "Empirical (4): testing a cache simulator"

Q: CS:APP's table of misses per inner-loop iteration for the six matrix-multiply loop orders (1.25 for `ijk`, 2.0 for `jki`, 0.5 for `kij`) assumes $n\times n$ `double` arrays, 32-byte blocks and $n$ large enough that a row does not fit in the cache. What does the last assumption buy, and what changes if it is dropped?
- It buys the 0.25 figure for stride-1 access, which would rise to 1.0 for small $n$, since short rows leave blocks partly unused; the column figure of 1.0 holds at any size
- It buys the ranking itself: for small $n$ the order reverses, and the AC versions become fastest, since their column walks then reuse the blocks loaded by the previous iteration
- It ensures a column walk loses each block before needing its neighbour, so stride $n$ costs 1.0; if the matrices fit in cache, only compulsory misses remain and the orders converge
- It ensures that the hoisted value `A[i][k]` stays in a register at no cost; if a row fits in the cache, the compiler keeps the whole row in registers and every version drops to the same 0.25
<!-- YW5zOjI= -->
> Assumption: the per-iteration figures count a stride-1 access as $8/B = 0.25$ misses (4 doubles per 32-byte block) and a stride-$n$ access as 1.0. The 1.0 needs the column's blocks to be evicted before the walk returns to the neighbouring column, which is what "a row does not fit" guarantees for large $n$. Drop it and the matrices stay resident after their first touch: misses fall to roughly the $3n^2/4$ compulsory ones over $n^3$ iterations, so per-iteration miss rates approach 0 for every order and the ranking stops mattering. The 0.25 for stride 1 does not depend on $n$; registers hold scalars, not rows; and the AC class never becomes best, as its column walks cost at least as much as the others' row walks.
> Ref: rules/08_caches.md, Key concepts (Stride and order), Self-check questions; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.6 *Putting It Together: The Impact of Caches on Program Performance*); Aula/class-08 deck, "Matrix multiply: three of six versions (CS:APP Figure 6.44)" and "Inner-loop analysis: the three classes (CS:APP Figure 6.45)"

## formal-results

Q: A two-level hierarchy has hit times $t_1$ (L1) and $t_2$ (L2), memory penalty $t_M$, and miss rates $r_1$ (L1 misses per L1 access) and $r_2$. Which expression gives the average memory access time, and how must $r_2$ be counted?
- $t_1 + r_1\,(t_2 + r_2\, t_M)$, where L1's miss penalty is itself L2's average access time; $r_2$ must be counted over the accesses that reach L2, not over all references
- $t_1 + r_1\, t_2 + r_2\, t_M$, where each level's penalty is added independently; $r_2$ must be counted over the accesses that reach L2, just as $r_1$ is counted for L1
- $t_1 + r_1\,(t_2 + r_2\, t_M)$, where L1's miss penalty is L2's average access time; $r_2$ must be counted over all references, so that the two rates share one denominator
- $t_1 + r_1 r_2\,(t_2 + t_M)$, where only references that miss both levels pay anything beyond $t_1$; $r_2$ must be counted over the accesses that reach L2, not over all references
<!-- YW5zOjA= -->
> Result: AMAT $= t_{hit} + r_{miss}\cdot t_{penalty}$ applied level by level. Every reference pays $t_1$; the fraction $r_1$ that misses pays L1's penalty, which is the average time to get the block from L2, namely $t_2 + r_2\, t_M$. Hypothesis: $r_2$ is the *local* L2 miss rate, measured over the accesses that reach L2, because it multiplies a quantity already restricted to L1 misses. With $r_2$ counted over all references the product $r_1 r_2$ double-counts the restriction; the flat sum $t_1 + r_1 t_2 + r_2 t_M$ is right only if $r_2$ there is the global rate. The last option forgets that an L1 miss pays $t_2$ even when L2 hits.
> Ref: rules/08_caches.md, Key concepts (Metrics); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.4 *Cache Memories*); Aula/class-08 deck, "AMAT with several levels (H&P 6e App. B, B.3, p. B-31)"

Q: A loop reads every $k$-th element of an array of $w$-byte elements, with $B$-byte blocks. Which statement of the stride rule is correct and complete?
- A stride-$k$ scan misses about $kw/B$ times per access for every $k$, so a stride of $2B/w$ misses twice per access; the rule holds even when the array fits in the cache and is scanned repeatedly
- A stride-$k$ scan misses about $\min(1, kw/B)$ times per access, so stride 1 misses once per $B/w$ accesses and stride $\ge B/w$ up to every time, assuming a cold or oversized array, no prefetching
- A stride-$k$ scan misses about $w/(kB)$ times per access, so larger strides miss less often, as each block is passed more quickly; this assumes a cold or oversized array and no prefetching
- A stride-$k$ scan misses about $\min(1, kw/B)$ times per access, so stride 1 misses once per $B/w$ accesses; this holds for any array, as the hardware prefetcher already absorbs the first touch of each block
<!-- YW5zOjE= -->
> Result: a block holds $B/w$ elements, and a stride-$k$ scan uses $B/(kw)$ of them per block while $kw < B$, so it misses about $kw/B$ times per access; once $kw \ge B$ every access lands in a new block and the rate is capped at 1 (a single access cannot miss twice). Hypotheses: the blocks are not already resident (a cold cache, or an array larger than the cache so earlier passes are evicted) and no prefetcher fetches ahead; with prefetching, regular strides are cheaper than the rule predicts. For a repeatedly scanned array that fits in cache, only the first pass misses. The $w/(kB)$ option inverts the dependence on stride.
> Ref: rules/08_caches.md, Key concepts (Stride and order, TLB and prefetching); CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.5 *Writing Cache-Friendly Code*); Aula/class-08 deck, "Writing cache-friendly code (CS:APP 6.5)" and "Hit/miss patterns: sumarrayrows vs sumarraycols"

## empirics

Q: You measure the misses of a loop nest with both `perf stat -e L1-dcache-load-misses,LLC-load-misses` and `valgrind --tool=cachegrind`. Which statement about the two tools is correct?
- Cachegrind reads the CPU's counters through the kernel, so its per-line counts equal what `perf stat` reports; `perf` is preferable only because it runs without slowing the program
- `perf stat` results are deterministic, since counters count exact events, so one run suffices; cachegrind is the noisy one because it samples the program at random instants
- `perf stat` simulates the documented cache of the CPU model and needs no hardware support; cachegrind measures the real cache but cannot attribute misses to source lines
- `perf stat` counts real hardware events with CPU-specific names and run-to-run noise, so repeat and report the spread; cachegrind simulates a simple cache, deterministically, per line
<!-- YW5zOjM= -->
> Method: the two tools measure different objects. `perf` reads the processor's hardware performance counters (event names depend on CPU and kernel; `perf list` shows them), so it measures the real machine, including prefetchers and other processes, with run-to-run variation; repeat and report the spread. Cachegrind executes the program on a simulated, configurable L1/LL hierarchy and attributes every miss to a source line (`cg_annotate`): deterministic and slow, but a model, so its counts will not equal the hardware's. The pitfall the deck names is treating cachegrind's numbers as hardware numbers; the reverse error, treating counter readings as noise-free, ignores interference and frequency effects.
> Ref: rules/08_caches.md, Key concepts (TLB and prefetching), Common pitfalls, Code patterns; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.1–6.7); Aula/class-08 deck, "Empirical (3): counting misses instead of timing" and "Pitfalls (4): models and simulators"

Q: You time `sum_rows` (stride 1) against `sum_cols` (stride $N$) over `double a[N][N]` to measure the cost of stride on your machine. Which experimental design is sound?
- Use one small $N$ so the whole array fits in L1 and runs are quick; the stride effect measured there carries over to large arrays, since the miss rate per access does not depend on size
- Compile at `-O0` so the compiler cannot reorder the loops or keep the sum in a register; the measured ratio then reflects only the memory access pattern, free of any optimiser artefacts
- Sweep $N$ past the L1, L2 and L3 sizes, use the sum so the loop survives, repeat warm runs and report the spread, knowing prefetchers make regular strides cheaper than the model says
- Run each version once at one large $N$ and report the ratio; prefetchers make both patterns equally cheap on modern CPUs, so a ratio near 1 confirms the model and a larger one reveals noise
<!-- YW5zOjI= -->
> Method: the claim is about how access pattern interacts with working-set size, so the size must be swept across the cache capacities (the idea behind CS:APP's memory mountain, whose ridges and slopes show the levels and the stride effect). Threats: a working set that fits in L1 hides the effect entirely; an unused result lets `-O2` delete the loop (dead-code elimination); single runs suffer from noise, frequency scaling and cold starts; and hardware prefetchers make constant strides cheaper than the simple model, though not equal to stride 1. Compiling at `-O0` adds stack traffic per iteration that blurs the memory effect and measures code that never ships.
> Ref: rules/08_caches.md, Key concepts (Hierarchy, TLB and prefetching), Common pitfalls; CS:APP3e Ch. 6 *The Memory Hierarchy* (§6.6 *Putting It Together: The Impact of Caches on Program Performance*); Aula/class-08 deck, "Empirical (1): rows vs columns, measured on this machine" and "Empirical (2): method and threats to validity"
