---
quiz: "Class 10 — Exceptions, the kernel and virtual memory: foundations"
tags:
  foundations: "Foundations: faults, translation and isolation"
  formal-setup: "Formal setup: address split and page-table entries"
  conditions: "Conditions: legal faults and TLB coherence"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: physical addresses and table coverage"
  empirics: "Measuring kernel and VM costs"
---

## foundations

Q: On x86-64 Linux, a user-mode load reads virtual address $v$, and the leaf page-table entry for $v$ has its Present bit clear. Which statement correctly connects the translation step, the condition the kernel checks, and where control goes next?
- The MMU raises an interrupt, an asynchronous event; the kernel always treats a clear Present bit as a swapped-out page, reads it back from disk, sets the entry, and resumes at the instruction after the load
- The MMU raises a page fault, a synchronous fault; the kernel checks that $v$ lies in one of the process's areas and allows a load, then maps a frame and re-executes the load, or else sends `SIGSEGV`
- The MMU raises a page fault, a synchronous fault; the kernel checks the User and Writable bits of that same entry, then maps a frame and resumes at the instruction after the load, or else sends `SIGSEGV`
- The MMU raises a page fault, a synchronous trap; the kernel checks that $v$ lies below the program break, then maps a zero-filled frame and re-executes the load, since every not-present page is fresh memory
<!-- YW5zOjE= -->
> Definition: every access is translated by the MMU; a clear Present bit means no translation, so the hardware raises a *fault*, a synchronous exception caused by the instruction itself. Condition: the kernel decides legality from its own description of the address space, the list of areas (`vm_area_struct`: text, data, heap, mmap regions, stack), not from the empty entry. Inside an area with a compatible permission, the page is simply not resident yet (demand paging: file, swap or a zero page); outside every area, or against the area's permissions, it is an error and becomes `SIGSEGV`. Result: a fixed fault re-executes the *same* instruction, since the load never completed; returning to the next one would skip it. The heap is only one area among several, and a not-present page may hold file data or swapped-out data, so "always zero" and "always disk" are both wrong.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Exception table, Page faults); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*; Aula/class-10 deck, "Four classes of exceptions (CS:APP 8.1.2)" and "The Linux page-fault handler: three questions (CS:APP Fig.~9.28)"

Q: Isolation between processes on x86-64 rests on a mode bit that guards privileged instructions and an MMU that checks every access against page tables. Which statement correctly connects these pieces with the condition for a user-mode access to succeed?
- A user access succeeds when the leaf entry has Present and User set; a process cannot edit its own entries because the kernel encrypts the page-table pages, and the mode bit only decides which instructions may run
- A user access succeeds when every level of the walk has Present set; the User bit matters only on the leaf, and the mode bit stops a process from editing its own entries by trapping every store to a page table
- A user access succeeds when every level of the walk has Present and User set; a process can edit its own entries freely, but a change takes effect only after the kernel reloads `CR3` at the next process switch
- A user access succeeds when every level of the walk has Present and User set, plus Writable for a store; page tables are not user-mapped and loading `CR3` is privileged, so a process cannot grant itself access
<!-- YW5zOjM= -->
> Definition: protection is the AND of the permission bits along the walk, so a user access needs P and U at all four levels (and W at all four for a store); a missing U on an intermediate level is a pitfall the course names. Condition for isolation to hold: the process must be unable to change the map. Two hardware facts close that door: the page-table pages themselves are mapped without U (or not at all) in the user's view, so user stores to them fault, and pointing `CR3` at a different table is a privileged instruction, which faults in user mode. The only way to change a mapping is to ask the kernel through an exception. Nothing is encrypted, and the hardware does not trap stores by recognising page tables; it simply finds no user-accessible mapping of them.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (User vs kernel mode, PTE bits), Common pitfalls; CS:APP3e §9.1–9.8; Aula/class-10 deck, "Why a kernel? Protection needs hardware help" and "Proposition: permissions are the AND along the walk"

## formal-setup

Q: A hierarchical page table uses pages of $2^p$ bytes, 8-byte entries, and one page per table; virtual addresses have $n$ bits. Which expressions give the offset width, the index bits resolved per level, and the number of levels?
- Offset of $p$ bits, $p-3$ index bits per level, and $\lceil (n-p)/(p-3) \rceil$ levels, since each table holds $2^{p-3}$ entries and the offset is not translated
- Offset of $p$ bits, $p$ index bits per level, and $\lceil (n-p)/p \rceil$ levels, since each table holds $2^{p}$ entries and the offset is not translated
- Offset of $p-3$ bits, $p$ index bits per level, and $\lceil n/p \rceil$ levels, since each entry spends 3 bits of the offset on flags and the rest is indexed
- Offset of $p$ bits, $p-3$ index bits per level, and $\lceil n/(p-3) \rceil$ levels, since each table holds $2^{p-3}$ entries and every address bit is indexed
<!-- YW5zOjA= -->
> Definition: the offset selects a byte inside a page, so it needs $p$ bits, and it is not translated (VPO = PPO). One table fills one page of $2^p$ bytes holding $2^p / 2^3 = 2^{p-3}$ entries, so each level resolves $p-3$ bits of the VPN. The VPN has $n - p$ bits, hence $\lceil (n-p)/(p-3) \rceil$ levels. For x86-64, $4 \times 9 + 12 = 48$, which is exactly why the course's index macro shifts by $12 + 9k$ and masks with `0x1FF`. The second option forgets that an entry takes 8 bytes, not 1 bit; the last divides the whole address, offset included, among the levels.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Paging), Code patterns; CS:APP3e §9.6 *Address Translation*; Aula/class-10 deck, "Proposition: how many bits per level, and how many levels" and "x86-64: a four-level page table"

Q: A kernel walks page tables in software: it reads an L4 entry `pte`, computes `PTE_ADDR(pte)`, defined as `pte & 0x000FFFFFFFFFF000`, and next wants to read an entry of the L3 table. Which statement about that value and how to use it is correct?
- It is the virtual address of the L3 table, valid in every process; its low 12 bits are zero because flags are stored in a separate word, so the kernel can dereference it directly at any time
- It is the physical address of the L3 table plus the flag bits, which the kernel must strip again with `0xFFF` before use; since the kernel runs with paging disabled, it then reads that memory directly
- It is the physical address of the L3 table; flags fit in the low 12 bits as tables are page-aligned, and the kernel must read it through a virtual alias of its own, as its loads are translated too
- It is the physical address of the data page itself, since the walk stops at the first present entry; the low 12 bits are zero because the offset is added only after the L1 lookup has finished
<!-- YW5zOjI= -->
> Definition: a PTE is one 64-bit word holding a physical page number and flag bits. Every table and every page starts on a 4 KiB boundary, so the low 12 bits of its physical address are always zero, and the hardware stores P, W, U, A, D there; NX sits in bit 63. The mask keeps bits 12 to 51, the physical frame address. Condition the kernel must respect: it, too, runs with paging on, so every load it issues is a *virtual* address; to read the L3 table it needs a mapping of that physical frame, which Linux gets by mapping all of physical memory and WeensyOS by an identity map. Treating the value as a virtual address is the "mixing VA and PA" pitfall. The walk goes through all four levels for a 4 KiB page; it stops early only at an entry with the page-size bit.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (PTE bits), Common pitfalls, Code patterns; CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*; Aula/class-10 deck, "The PTE format (Core i7, CS:APP Figs.~9.23–9.24)" and "Pitfalls in kernel code (WeensyOS and friends)"

## conditions

Q: After a copy-on-write `fork`, a process stores to a global variable and, separately, to a string literal in `.rodata`; in both cases the leaf PTE has Present set and Writable clear. Why does one store succeed and the other end in `SIGSEGV`?
- The kernel compares the access with the permissions of the area holding the address: the data area is writable and private, so it copies the frame and sets Writable; the `.rodata` area is read-only
- The kernel compares the access with the Accessed and Dirty bits of each entry: the global's page was written before `fork`, so its Dirty bit marks it as copy-on-write; the literal's page was never written
- The kernel compares the address with the program break: the global lies below the break, so it treats the page as heap and copies it; the literal lies in the text segment, which no write may touch
- The kernel compares the two processes' entries: the global's frame is shared by parent and child, so it copies it; the literal's frame is mapped in only one process, so the fault cannot be copy-on-write
<!-- YW5zOjA= -->
> Condition: a protection fault is legal or not according to the *area* (`vm_area_struct`) that contains the address, because after `fork` the PTE bit no longer says what the program may do; it was cleared on purpose. A write to a private area that is writable is a copy-on-write fault: the kernel copies the frame (or reuses it if no one else shares it any more), sets W in the writer's entry and re-executes the store. A write to an area without write permission, such as `.rodata` or `.text`, is a genuine protection violation and becomes `SIGSEGV`. The Dirty bit records writes for page replacement; it does not encode copy-on-write. Both pages are shared after `fork`, so sharing cannot be the test either.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Page faults, fork and copy-on-write); CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*; CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "The Linux page-fault handler: three questions (CS:APP Fig.~9.28)" and "Copy-on-write fork (CS:APP 9.8.2)"

Q: During `fork`, the kernel clears the Writable bit in the parent's own entries for private writable pages so that both processes share the frames copy-on-write. Which additional step does correctness require, and why?
- None for the parent, since a cleared Writable bit takes effect at the next access; only the child's `CR3` must be loaded, which also invalidates the parent's cached translations on that core
- Invalidating the parent's stale TLB entries for those pages, with `invlpg` or a `CR3` reload; otherwise a cached writable translation lets the parent write into the frame the child shares
- Setting the Dirty bit on every shared page, so that each page is written back to disk before it is shared; otherwise a later copy would read stale data from the swap area into the child's new frame
- Marking the parent's pages not present instead of read-only, because a TLB never caches entries with Present clear; otherwise the TLB would keep serving the old writable entries until the next switch
<!-- YW5zOjE= -->
> Condition: the TLB caches translations *with their permissions*, and it is not kept coherent with page-table writes by the hardware. The correctness invariant is that no TLB holds a translation more permissive than the current page table. After downgrading a PTE the kernel must flush the stale entry (`invlpg` for one page, a `CR3` reload for all non-global entries). If it does not, the parent's next store hits the old writable entry, takes no fault, and writes into a frame the child is supposed to see unchanged, which breaks the copy-on-write illusion silently. Marking pages not present would turn every *read* into a fault too, and the Dirty bit is about write-back, not sharing.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (TLB, fork and copy-on-write); CS:APP3e §9.6 *Address Translation*; CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "Context switches, stale entries and the TLB" and "Copy-on-write fork (CS:APP 9.8.2)"

## assumptions

Q: A full x86-64 page walk is four dependent memory loads before the data load, yet ordinary programs barely notice translation. Which assumption makes that true, and what happens when it fails?
- Programs are assumed to run with huge pages by default, so each walk has a single level; when a program maps 4 KiB pages explicitly, every access pays four extra loads and runs about five times slower
- Page-table entries are assumed to stay in the L1 data cache, so a walk costs four cache hits; when they are evicted, the walk falls back to disk, which is why programs with large tables swap
- Accesses are assumed to have locality, so most hit in the TLB, whose reach is entries times page size; a random walk over a working set far beyond that reach misses on most accesses, even when the data hits in L2 or L3
- Accesses are assumed to have locality, so most hit in the TLB, whose reach is entries times page size; a random walk over a larger working set misses in the TLB but costs nothing extra, as long as the data hits in L2 or L3
<!-- YW5zOjI= -->
> Assumption: locality, the same one that makes data caches work. The TLB caches recent translations; with locality, consecutive accesses fall in the same few pages and find their translation cached, so the walk is rare. What it buys: translation at near-zero cost on a hit. What breaks without it: when the working set exceeds the TLB reach (entries $\times$ page size) and accesses are random, most loads miss the TLB and pay a walk, even when the data line itself is in L2 or L3; the walk's own loads are cacheable, which softens but does not remove the cost. Huge pages are an option that raises the reach, not the default for ordinary allocations, and a page-table entry evicted from the cache is reloaded from DRAM, not from disk.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (TLB); CS:APP3e §9.6 *Address Translation*; Aula/class-10 deck, "TLB reach and huge pages" and "Why it works: locality and the working set (CS:APP 9.3.6)"

Q: Copy-on-write `fork` copies the page tables and marks private writable pages read-only in both processes, copying a frame only on the first write to it. What assumption about the child makes this cheaper than copying every page eagerly, and when does it stop paying off?
- It assumes the child never writes to memory at all, so no frame is ever copied; it stops paying off as soon as the child writes once, after which the kernel falls back to copying every page eagerly
- It assumes the parent exits right after `fork`, so the child inherits the frames outright; it stops paying off when the parent keeps running, because then every page is copied in both processes
- It assumes the child and parent run on different cores, so their TLBs never hold the same entries; it stops paying off on a single core, where the shared frames thrash the TLB on every switch
- It assumes the child writes to few pages, typically calling `exec` soon after, so most frames are never copied; it stops paying off when the child writes most pages, each one a fault plus a copy
<!-- YW5zOjM= -->
> Assumption: the common pattern is `fork` followed by `exec`, or a child that touches a small part of its memory, so most shared frames are never written by either side. What it buys: `fork` costs a page-table copy rather than a copy of every frame, and `fork` + `exec` copies almost nothing. What breaks when it fails: a child (or parent) that writes to most pages pays a protection fault, an exception round trip, plus the copy for each page, which is more than the eager copy WeensyOS Pset 3b builds first. Copy-on-write is page by page: one write copies one frame, not the whole address space. It is the writer, either process, that gets its own copy; which core each one runs on plays no role.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (fork and copy-on-write); CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "Copy-on-write fork (CS:APP 9.8.2)" and "Pitfalls in user code"

## formal-results

Q: On x86-64, a virtual address $va$ is translated either through a 4 KiB leaf entry or through an L2 entry with the page-size bit set (a 2 MiB page). Writing PPN for the physical page number found, which statement of the physical address is correct and complete?
- For 4 KiB pages, $PA = PPN \cdot 2^{12} + (va \mathbin{\&} \text{0xfff})$; a 2 MiB page uses the same formula, since the offset width is fixed by the hardware at 12 bits and the page-size bit only skips the L1 table
- For 4 KiB pages, $PA = PPN \cdot 2^{12} + (va \mathbin{\&} \text{0xfff})$; for a 2 MiB page the walk stops at L2 and $PA = PPN \cdot 2^{21} + (va \mathbin{\&} (2^{21}-1))$, as the offset grows to 21 bits
- For 4 KiB pages, $PA = PPN + (va \mathbin{\&} \text{0xfff})$, since the entry stores a byte address; for a 2 MiB page the walk stops at L2 and $PA = PPN + (va \mathbin{\&} (2^{21}-1))$ in the same way
- For 4 KiB pages, $PA = PPN \cdot 2^{12} + (va \gg 12)$, the offset being the bits after the VPN; for a 2 MiB page the walk stops at L2 and $PA = PPN \cdot 2^{21} + (va \gg 21)$ in the same way
<!-- YW5zOjE= -->
> Result: translation replaces the virtual page number and keeps the offset, $VPO = PPO$, so $PA = PPN \cdot P + (va \bmod P)$ for page size $P$. With $P = 2^{12}$ the offset is the low 12 bits. Hypothesis that changes the result: a page-size bit at L2 means the L2 entry maps a whole 2 MiB page, so the walk ends one level early and the 9 bits that would have indexed L1 become part of the offset, $P = 2^{21}$. Keeping a 12-bit offset for a huge page would drop 9 address bits. Shifting $va$ right gives the VPN, not the offset. If the stored value is taken as a byte address (`PTE_ADDR`), then $PA$ is that address plus the offset, which is the same thing as $PPN \cdot P$ plus the offset; adding the raw page number is the error.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Paging, TLB); CS:APP3e §9.6 *Address Translation*; Aula/class-10 deck, "Notation and the basic split (CS:APP 9.6, Fig.~9.11)" and "TLB reach and huge pages"

Q: In the x86-64 four-level page table with 4 KiB pages, number the levels $\ell = 1$ (leaf, L1) to $\ell = 4$ (root, L4). Which statement about how much address space one entry covers, and what that implies for the table's memory, is correct and complete?
- An entry at level $\ell$ covers $2^{9\ell}$ bytes, so an L4 entry covers $2^{36}$ bytes; a null entry still needs its full subtree allocated, so a sparse address space costs as much table memory as a dense one
- An entry at level $\ell$ covers $2^{12+9\ell}$ bytes, so an L1 entry covers 2 MiB; a null entry at any level saves only that level's table, and mapping one page needs a single leaf table page
- An entry at level $\ell$ covers $2^{12+9(\ell-1)}$ bytes, so an L4 entry covers 512 GiB; a null entry saves only the table directly under it, and mapping a single page needs one table page per level
- An entry at level $\ell$ covers $2^{12+9(\ell-1)}$ bytes, so an L4 entry covers 512 GiB; a null entry saves every table below it, and mapping a single page in an empty space needs one table page per level
<!-- YW5zOjM= -->
> Result: an L1 entry maps one 4 KiB page, $2^{12}$ bytes, and each level up multiplies by the 512 entries of the table below, so level $\ell$ covers $2^{12+9(\ell-1)}$ bytes: 4 KiB, 2 MiB, 1 GiB, 512 GiB. Hypotheses behind the memory claim: tables are allocated only where some entry below is present, so a null entry at level $\ell$ stands for its whole subtree and costs nothing beneath it. That is what makes a sparse 48-bit space affordable. Mapping one page into an otherwise empty space needs one table page at each of the four levels. The "$2^{12+9\ell}$" option is off by one level, and "a null entry saves only the table under it" misses that the tables further down are never created either.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Paging), Self-check questions; CS:APP3e §9.6 *Address Translation*; Aula/class-10 deck, "What one entry covers, and what each level is called" and "Exercise 3 — answer"

## empirics

Q: A student wants to measure the cost of one system call on a Linux x86-64 machine. Which plan is sound, and which threat does it face?
- Run the program under `strace -c`, which counts each call and the time spent in it; since `strace` reads kernel counters, its timings carry no overhead and need no repetition across runs
- Time one `getppid()` call with a cycle counter and report that number; repeating it would only measure a warm cache, which hides the real cost of the first entry into the kernel
- Time a loop of many raw `syscall(SYS_getppid)` calls against a loop of empty function calls, repeat the runs; the result depends on the CPU, kernel and its mitigations, so it holds for that machine
- Time a loop of many libc `getppid()` calls and divide by the count; the wrapper always enters the kernel, so the raw form adds nothing, and one run gives a figure that carries over to any machine
<!-- YW5zOjI= -->
> Method: one call is far below timer resolution, so time many and divide, against a baseline loop of empty function calls; repeat runs and report median and spread. Use the raw `syscall` path: a libc call might be answered in user space without entering the kernel, so it would not measure a system call at all. Threat: the cost depends on the CPU, the kernel version and its security mitigations (some add page-table switching on every kernel entry), so the figure is valid only for the machine measured. The tempting `strace -c` option confuses counting with timing: `strace` stops the process at every call, so its times are inflated; use it to count calls and errors, not to time them. A single timed call is below the timer's resolution.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (User vs kernel mode); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; Aula/class-10 deck, "Measuring system-call cost" and "The system call path on x86-64 Linux (described; not run here)"

Q: A benchmark allocates a 1 GiB buffer with `malloc`, then times two passes that write every byte; the first pass is much slower than the second. Which reading of this result is correct, and how would you confirm it?
- The first pass pays a page fault on the first touch of each page, as the memory is mapped lazily; confirm it with a page-fault counter such as `perf stat`
- The first pass pays for `malloc` zeroing the whole buffer before it returns, as large blocks come from `mmap`; confirm it by timing `malloc` alone
- The first pass pays for loading the buffer from the swap area, as a fresh mapping is backed by disk; confirm it by watching disk reads during that pass
- The first pass pays only for cold data caches, as the buffer is resident once `malloc` returns; confirm it by flushing the caches before the second pass
<!-- YW5zOjA= -->
> Method and threat: demand paging means a fresh mapping has no frames; each first touch of a 4 KiB page faults, and the kernel supplies a zeroed frame, a minor fault with no disk I/O. Timing the first pass therefore measures page faults, the "assuming `malloc` memory is resident" pitfall, while the second pass measures memory bandwidth. Confirm with a page-fault counter (`perf stat`, or the minor-fault count from `getrusage`), which should be about one per page on the first pass and near zero on the second. `malloc` of a large block returns quickly: anonymous `mmap` memory is zero by construction, filled lazily. Cache coldness alone cannot explain a large gap over 1 GiB, which no cache holds across passes anyway.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Page faults, mmap), Common pitfalls; CS:APP3e §9.1–9.8; Aula/class-10 deck, "Observed: memory you were given is not memory you have" and "Threats to VM measurements"
