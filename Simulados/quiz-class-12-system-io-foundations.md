---
quiz: "Class 12 — System I/O and caching I/O: foundations"
tags:
  foundations: "Foundations: Unix I/O, short counts and the cost model"
  formal-setup: "Formal setup: the slot state and the buffering layers"
  conditions: "Conditions: consistent seeks and durable writes"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: flushing and refill counts"
  empirics: "Measuring I/O"
---

## foundations

Q: A program calls `read(fd, buf, n)` with $n > 0$ on a descriptor that may name a regular file, a pipe or a terminal, and needs exactly $n$ bytes unless the input ends. Which statement correctly connects the I/O model, the correctness condition and the loop that meets it?
- `read` returns $n$ unless an error occurs, and the kernel advances the descriptor's own offset; a smaller value means EOF, so the loop stops at the first short count and reports how many bytes it got
- `read` returns between 0 and $n$ bytes and advances the shared offset; a short count means EOF on a pipe but not on a file, so the loop retries only on regular files and stops on the first short pipe read
- `read` returns between 0 and $n$ bytes and advances the shared offset; 0 can be a transient empty pipe, so the loop retries on 0 and on `EINTR`, stops at $n$ bytes, and treats any other $-1$ as an error
- `read` returns between 0 and $n$ bytes and advances the shared offset; a short count is not an error, so the loop retries on positive counts and `EINTR`, stops at $n$ bytes or 0 (EOF), and fails on other $-1$
<!-- YW5zOjM= -->
> Definition: in the Unix I/O model, `read` copies up to $n$ bytes from the current file position, which lives in the open-file entry (shared after `dup` or `fork`), and advances it by the count returned. Condition: a short count is legal and is not EOF; it happens at the end of a file, with a terminal line, with whatever a pipe or socket holds now, or after a signal. Only 0 means EOF and only $-1$ means an error, and $-1$ with `errno == EINTR` means "interrupted, try again". Result: the `readn`/`rio_readn` loop accumulates counts until $n$ bytes, 0 or a real error. An empty pipe with a live writer blocks; it does not return 0, so retrying on 0 would spin forever at a real EOF. The offset is not per descriptor.
> Ref: rules/12_system-io.md, Key concepts (Unix I/O, Short counts), Code patterns; CS:APP3e Ch. 10 *System-Level I/O* (§10.5 *Robust Reading and Writing with the Rio Package*); Aula/class-12 deck, "Definition: short count" and "Proposition: a read loop that survives short counts"

Q: Moving $n$ bytes in calls of $b$ bytes each costs $T(n,b) \approx (n/b)\,s + n\,c$, where $s$ is the fixed cost of one system call and $c$ the cost per byte copied, with $s \gg c$. Which statement correctly connects the model, the condition under which buffering pays, and its result for a user-level buffer of $B$ bytes?
- Doubling $b$ halves $T$ at every $b$, since $T$ is proportional to $1/b$; a buffer of $B$ bytes therefore makes byte-at-a-time reads exactly $B$ times faster at any file size
- Doubling $b$ from 1 to 2 nearly halves $T$, since the $s$ term dominates; at large $b$ the $n\,c$ term dominates, and a buffer of $B$ bytes turns $n$ one-byte reads into about $n/B$ system calls
- Doubling $b$ from 1 to 2 nearly halves $T$, since the $c$ term dominates; at large $b$ the $s$ term dominates, and a buffer of $B$ bytes saves the per-byte copy but still makes $n$ system calls
- Doubling $b$ changes $T$ little, since every byte must be copied whatever $b$ is; a buffer of $B$ bytes helps only on a cold page cache, where it lets the kernel read $B$ bytes per device access
<!-- YW5zOjE= -->
> Definition: the model splits I/O time into a per-call term $(n/b)s$ and a per-byte term $nc$. Condition for buffering to pay: the per-call term must dominate, i.e. small $b$ with $s \gg c$; then $T \approx n(s+c) \approx ns$ at $b = 1$, and doubling $b$ nearly halves it. Result: the first term shrinks as $1/b$ while $nc$ does not, so past a few pages bigger calls stop helping. A user buffer of $B$ bytes makes one system call serve $B$ single-byte requests, each hit costing a function call and a load: about $n/B$ calls in total. That is what stdio and the single-slot cache do. "Proportional to $1/b$" forgets the copy term, and the buffer saves system calls, not device accesses (the page cache does that).
> Ref: rules/12_system-io.md, Key concepts (Cost model, stdio); CS:APP3e Ch. 10 *System-Level I/O*; Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "A cost model for I/O" and "Consequences of the model"

## formal-setup

Q: A single-slot cache keeps a buffer `cbuf` of `bufsz` bytes and three file offsets: `tag` (the offset of `cbuf[0]`), `end_tag` (one past the last valid byte) and `pos_tag` (the next byte the program reads or writes). Which statement of the invariant and the read-hit condition is correct?
- Invariant $\texttt{tag} \le \texttt{end\_tag} \le \texttt{pos\_tag} \le \texttt{tag} + \texttt{bufsz}$; a read hits if $\texttt{pos\_tag} \le \texttt{end\_tag}$, and the byte returned is $\texttt{cbuf}[\texttt{pos\_tag}]$
- Invariant $\texttt{tag} \le \texttt{pos\_tag} \le \texttt{end\_tag} \le \texttt{bufsz}$; a read hits if $\texttt{pos\_tag} < \texttt{end\_tag}$, and the byte returned is $\texttt{cbuf}[\texttt{pos\_tag}]$
- Invariant $\texttt{tag} \le \texttt{pos\_tag} \le \texttt{end\_tag} \le \texttt{tag} + \texttt{bufsz}$; a read hits if $\texttt{pos\_tag} < \texttt{end\_tag}$, and the byte returned is $\texttt{cbuf}[\texttt{pos\_tag} - \texttt{tag}]$
- Invariant $\texttt{tag} \le \texttt{pos\_tag} \le \texttt{end\_tag} \le \texttt{tag} + \texttt{bufsz}$; a read hits if $\texttt{pos\_tag} \le \texttt{end\_tag}$, and the byte returned is $\texttt{cbuf}[\texttt{end\_tag} - \texttt{pos\_tag}]$
<!-- YW5zOjI= -->
> Definition: the slot names a contiguous range of the *file*, $[\texttt{tag}, \texttt{end\_tag})$, by file offsets, so a file offset $x$ in the slot sits at buffer index $x - \texttt{tag}$. The invariant says the position lies within the slot (it may equal `end_tag`, "just past the data") and the slot holds at most `bufsz` bytes; `end_tag` is bounded by $\texttt{tag} + \texttt{bufsz}$, not by `bufsz`, since tags are file offsets that can be far larger than the buffer. The hit condition is strict, $\texttt{pos\_tag} < \texttt{end\_tag}$: at equality the next byte is not in the slot and a refill is needed. Indexing by `pos_tag` directly works only while `tag` is 0, i.e. for the first block of the file.
> Ref: rules/12_system-io.md, Key concepts (Single-slot cache), Code patterns; CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "Designing a single-slot cache" and "Reading through the slot"

Q: Between a program and the disk sit a user-level buffer (stdio or a single-slot cache), the kernel's page cache and the device. Which assignment of operations to the layers they touch is correct?
- A `getc` that hits costs a function call and a load; a `read` of a cached page is a system call plus a copy from the page cache; a `read` of an uncached page also waits for a DMA transfer; an `mmap` access maps the page-cache page with no copy
- A `getc` that hits costs a system call, as every stdio call ends in `read`; a `read` of a cached page is a function call and a load; a `read` of an uncached page also waits for a DMA transfer; an `mmap` access maps the page-cache page with no copy
- A `getc` that hits costs a function call and a load; a `read` of a cached page is a system call plus a copy from the page cache; a `read` of an uncached page bypasses the page cache entirely; an `mmap` access copies the page into a user buffer
- A `getc` that hits costs a function call and a load; a `read` of a cached page goes to the device anyway, as the page cache only serves `mmap`; a `read` of an uncached page waits for a DMA transfer; an `mmap` access maps the page-cache page with no copy
<!-- YW5zOjA= -->
> Definition of the layers: program ↔ user buffer is a function call and a load; user buffer ↔ page cache is `read`/`write`, a system call plus a copy; page cache ↔ device is block I/O by DMA while the process sleeps. Each layer caches the one below, so a hit high up skips every layer beneath. A `read` of an uncached page fills the page cache first and then copies from it, so later reads of that page by any process hit in memory. `mmap` removes the user buffer: the process's page table points at page-cache pages, and the first touch of each page is a page fault, not a copy. A stdio hit makes no system call; that is the whole point of the buffer.
> Ref: rules/12_system-io.md, Key concepts (stdio, mmap, Page cache); CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*) and §9.3 *VM as a Tool for Caching*; Aula/class-12 deck, "Summary of I/O buffering (after TLPI Fig. 13-1)" and "The page cache: reads (TLPI 13.1; CS:APP 9.3)"

## conditions

Q: A read-mode single-slot cache keeps `tag`, `pos_tag` and `end_tag` (file offsets of the slot's start, the next byte and one past the last valid byte), and refills by calling `read` at the descriptor's current offset. Which `seek(pos)` keeps the cache consistent?
- Always set `pos_tag = pos` with no system call; the next read checks the hit condition, and a position outside the slot is simply treated as a miss that refills from the descriptor's offset
- Always call `lseek(fd, pos, SEEK_SET)` and set `pos_tag = pos` while keeping the slot's bytes; the old bytes remain valid, since they still hold the file's data at those offsets
- If `pos` lies within `[tag, end_tag]`, set `pos_tag = pos` with no system call; otherwise call `lseek` to `pos` and empty the slot at `pos`, so that the kernel offset equals `end_tag` again
- If `pos` lies within `[tag, end_tag]`, call `lseek` to `pos` and set `pos_tag = pos`; otherwise set `tag = pos_tag = end_tag = pos` with no system call, since the next refill moves the kernel offset
<!-- YW5zOjI= -->
> Conditions: two facts must hold after every operation. First, the slot invariant $\texttt{tag} \le \texttt{pos\_tag} \le \texttt{end\_tag}$, so the buffer index $\texttt{pos\_tag} - \texttt{tag}$ is valid. Second, an implicit one: in read mode the kernel's file offset equals `end_tag`, because the next refill reads from wherever the kernel offset is and stores those bytes as the slot starting at `pos_tag`. A seek inside the slot keeps both without a system call. A seek outside must move the kernel offset with `lseek` and reset `tag = pos_tag = end_tag = pos`. Setting `pos_tag` alone breaks the invariant and the refill reads the wrong bytes; calling `lseek` while keeping the slot breaks the second fact. The deck's `io61_seek` goes one step further and refills the aligned block holding `pos` at once (`lseek` to the block start, one `read`), which keeps both facts and makes backward reading cheap. In write mode the slot must also be flushed before moving.
> Ref: rules/12_system-io.md, Key concepts (Single-slot cache), Common pitfalls; CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "Seeking: aligned refills" and "Proposition: why readc keeps the invariant"

Q: A program writes a log record with `fprintf` to a `FILE *` opened on a regular file, and must not acknowledge the record until it would survive a power failure. Which sequence meets that condition?
- `fprintf` then `fclose`, checking its return value; `fclose` flushes the stdio buffer and closes the descriptor, and closing a file forces its dirty pages to the device before the call returns
- `fprintf` then `fflush`, checking its return value; once `fflush` has passed the bytes to the kernel with `write`, the record is on the device, since `write` returns only after the transfer ends
- `fprintf` then `fsync` on the descriptor from `fileno`, checking its return value; `fsync` covers every byte the program has written so far, including those still held in the stdio buffer
- `fprintf`, then `fflush` on the stream, then `fsync` on the descriptor from `fileno`, checking each return value; `fflush` moves the bytes to the page cache and `fsync` forces them to stable storage
<!-- YW5zOjM= -->
> Condition: "survives a power failure" means on stable storage, and each layer has its own flush. `fflush` (or `fclose`) empties the stdio buffer into the kernel with `write`; a successful `write` means the bytes are in the page cache, marked dirty, with writeback later. Only `fsync` (or `fdatasync`) forces the file's dirty pages to the device and returns when it is done. So both are needed, in that order, and each return value must be checked since either can fail. `fsync` alone misses bytes still in the user-space buffer, which the kernel cannot see; `close` does not imply `fsync`. The tempting reading of `write` as durable is the pitfall the course names.
> Ref: rules/12_system-io.md, Key concepts (stdio, Page cache, Durability vs speed); CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "Durability: fsync, fdatasync, sync, O_SYNC (TLPI 13.3)" and "Worked example 4: steps, answer, interpretation"

## assumptions

Q: stdio fully buffers output to a file, writing only when the buffer fills or is flushed. What does this assume about who needs to see the bytes, and which situation breaks the assumption?
- It assumes no one needs the bytes before a flush or a normal `exit`; it breaks when a direct `write` on fd 1 or a forked child shares the descriptor, or the process ends by `_exit` or a crash
- It assumes the file is read only by the same process later; it breaks when another process reads the file, since stdio keeps its buffer in the page cache, which other processes cannot see
- It assumes the program writes only whole lines, which full buffering flushes one by one; it breaks when a record has no newline, since such bytes stay in the buffer until the file is closed
- It assumes output goes to a terminal, where the kernel flushes the buffer at each newline; it breaks when output goes to a file, which is why redirected programs lose their output on a crash
<!-- YW5zOjA= -->
> Assumption: buffered output only has to appear when the buffer fills, on `fflush`/`fclose`, or at a normal `exit`; no one looks at the file before then. What it buys: one `write` per buffer instead of one per call. What breaks: anything that observes the descriptor in between. A direct `write(1, …)` bypasses the buffer and comes out *before* earlier `printf` text; a `fork` copies the unflushed buffer so it is printed twice; `_exit` and a crash skip the flush, so the tail is lost. The buffer lives in the process's own memory, not in the page cache. Newline flushing is *line* buffering, the default for a terminal, done by the library, not the kernel.
> Ref: rules/12_system-io.md, Key concepts (stdio), Self-check questions; CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Aula/class-12 deck, "When does a stdio output buffer reach the kernel?" and "Pitfalls: buffers and layers"

Q: Both a forward-refilling single-slot cache and the kernel's readahead are designed around one access pattern. Which assumption do they share, and what happens to a program that reads single bytes at random offsets in a file much larger than the slot?
- They assume the file fits in the page cache, so that every refill is a memory copy; random reads still hit the slot most of the time, since each refill brings in `bufsz` bytes around the requested one
- They assume sequential forward access, so one refill serves many later reads; random reads miss the slot almost every time, costing a system call each, and readahead fetches pages that are never used
- They assume sequential forward access, so one refill serves many later reads; random reads miss the slot almost every time, but readahead detects the pattern and prefetches the right pages in advance
- They assume a block size equal to the page size, so that refills align with pages; random reads are unaffected by the pattern, and only a slot smaller than one page would make them miss more often
<!-- YW5zOjE= -->
> Assumption: spatial locality in the forward direction. A slot refill brings `bufsz` bytes after the current position, and readahead reads pages after the last one read, so both pay off only if the program goes on to use those bytes. What it buys: one system call per `bufsz` bytes and reads that hit pages already fetched. What breaks with random access over a large file: the next offset is almost never in the slot, so each byte costs a refill system call, and readahead, if triggered, wastes device bandwidth on pages no one reads. Readahead cannot predict random offsets. The course's answers: accept the misses, use `posix_fadvise(..., POSIX_FADV_RANDOM)` to stop useless readahead, or `mmap` the file so each access is a load.
> Ref: rules/12_system-io.md, Key concepts (Access patterns, Page cache, mmap); CS:APP3e §9.3 *VM as a Tool for Caching*; Aula/class-12 deck, "Access patterns and the slot" and "Readahead and posix_fadvise (TLPI 13.5)"

## formal-results

Q: For a C `FILE *` stream on Linux with glibc, which statement of when buffered output reaches the kernel is correct and complete?
- A fully buffered stream writes at each newline once redirected to a file; a line-buffered one writes when the buffer fills; `fflush` and `fclose` write; `exit` flushes all streams, while `_exit` and a crash do not
- A fully buffered stream writes when its buffer fills; a line-buffered one writes only at each newline; `fflush` and `fclose` write; a normal `exit` flushes all streams, while a return from `main` and `_exit` do not
- A fully buffered stream writes when its buffer fills; a line-buffered one also writes at each newline; `fflush` writes but `fclose` discards; a normal `exit`, `_exit` and a crash all flush, since the kernel owns the buffer
- A fully buffered stream writes when its buffer fills; a line-buffered one also at each newline; `fflush` and `fclose` write; a normal `exit` or a return from `main` flushes all streams, while `_exit` and a crash do not
<!-- YW5zOjM= -->
> Result: the buffer is flushed when it fills (any mode), additionally at each newline in line-buffered mode, on `fflush` and `fclose`, and at normal termination. Returning from `main` is equivalent to calling `exit` with that value, so it flushes too. `_exit` skips the C library's cleanup and a crash never reaches it, so pending bytes are lost: the buffer is in the process's memory, not the kernel's. Two hypotheses matter: "normal" termination, and the mode, which depends on the destination (full for files, line for a terminal `stdout`, `stderr` never fully buffered). That is why a child after a failed `exec` must call `_exit`, and why a crash loses the last lines only when output was redirected.
> Ref: rules/12_system-io.md, Key concepts (stdio), Common pitfalls; CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "When does a stdio output buffer reach the kernel?" and "Buffering modes: setvbuf (TLPI 13.2)"

Q: A program reads a file of $n$ bytes backwards, one byte at a time, through a single-slot read cache with a slot of $b$ bytes; every refill is one `read` call. Which statement of the number of `read` calls is correct, with its hypothesis?
- About $n$ calls if a refill starts the slot at the requested byte, as the next request lies just below it; about $\lceil n/b \rceil$ if it loads the $b$-aligned block containing that byte
- About $\lceil n/b \rceil$ calls whatever the refill places, since each refill brings in $b$ bytes and each byte is requested once; alignment only changes how many of those bytes are wasted
- About $n$ calls whatever the refill places, since the slot only serves forward reads; a backward reader must bypass the slot and call `read` once per byte, aligned blocks or not
- About $\lceil n/b \rceil$ calls if a refill starts the slot at the requested position; about $n$ if a refill loads the $b$-aligned block containing it, since its end then lies before the request
<!-- YW5zOjA= -->
> Result with its hypothesis: a refill pays off only if the following requests fall inside the new slot. If the slot starts *at* the requested offset $x$, it covers $[x, x+b)$, but the next request is $x - 1$, outside it, so every byte costs a seek and a refill: about $n$ `read` calls. If the refill loads the aligned block $[\lfloor x/b \rfloor b, \lfloor x/b \rfloor b + b)$, which contains $x$, the next $b - 1$ backward requests hit, so each block is read once: about $\lceil n/b \rceil$ calls. Counting "$b$ bytes per refill" ignores whether those bytes are the ones requested next; the slot serves any direction once its range contains the requests.
> Ref: rules/12_system-io.md, Key concepts (Single-slot cache, Access patterns), Self-check questions; CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "Worked example 3: the three policies on the file" and "Seeking: aligned refills"

## empirics

Q: A student reports that their `io61` library is twice as fast as stdio on a test program. Which experimental setup makes that claim meaningful?
- Run stdio first and `io61` right after, once each, and report the ratio; the first run warms the page cache, which is fair because the faster library should get the benefit of a warm system
- Put both runs in the same page-cache state, both warm or both cold, and say which; repeat each run, report the time ratio, and count system calls separately with `strace -c`
- Time both under `strace -c`, which records the system calls and the time of each, and report the ratio of the totals; tracing slows both libraries equally, so the ratio is unaffected
- Run both with a cold page cache only, since a warm cache measures memory and not I/O; one run each is enough, as disk times are large and stable compared with any noise on the machine
<!-- YW5zOjE= -->
> Method: a ratio against a baseline is meaningful only if both sides face the same conditions. The page cache is the big confound: a second run reads from memory and can be many times faster than a cold first run, so "stdio cold, `io61` warm" measures the cache, not the library (a pitfall the course names). The lab asks for the ratio *with the page cache state stated*, and repeated runs to see the noise. Counting system calls with `strace -c` explains *why* one is faster, but `strace` stops the process at every call, adding a large per-call cost, so the library making more calls is slowed more and timings under it are not comparable. Cold-cache runs are noisy too.
> Ref: rules/12_system-io.md, Common pitfalls, Code patterns; CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Aula/class-12 deck, "Timing I/O: method and threats" and "Counting system calls (Linux; described)"

Q: To estimate the parameters of $T(n,b) \approx (n/b)\,s + n\,c$, where $n$ is the bytes read, $b$ the bytes per `read` call, $s$ the per-call cost and $c$ the per-byte cost, a student times reads of one file for $b = 1, 2, 4, \ldots, 2^{20}$. Which estimator and setup are sound?
- Use a cold page cache for every run so that the device is measured; then $T/n$ at large $b$ estimates $s$, and $T/n$ at $b = 1$ estimates $c$, since one-byte reads are dominated by the copy
- Use a warm page cache for every run; then $T/n$ at $b = 1$ estimates $c$ alone, since the per-call cost cancels when each call moves one byte, and the slope over $b$ gives $s$
- Use a warm page cache for every run; then $T/n$ at $b = 1$ estimates $s + c$, close to $s$, and $T/n$ at large $b$ estimates $c$; a cold run, stated as such, adds device time on top
- Use a warm page cache for the small $b$ and a cold one for the large $b$, so each regime shows its true cost; then $T/(n/b)$ estimates $s$ at every $b$, since the copy term is negligible
<!-- YW5zOjI= -->
> Method: the model has two terms, so two regimes identify them. At $b = 1$, $T/n = s + c \approx s$, since $s \gg c$; at large $b$, $T/n = c + s/b \to c$. Both estimates assume the cost per call is the same across runs, which requires the same page-cache state: with a warm cache every `read` is a system call plus a copy, which is what the model describes. A cold cache adds device time and readahead effects, which are worth measuring as a separate, stated experiment but are not $s$ or $c$. Mixing warm and cold runs across $b$ confounds the effect of $b$ with the effect of the cache. Repeat each point to see the timing noise.
> Ref: rules/12_system-io.md, Key concepts (Cost model, Page cache); CS:APP3e Ch. 10 *System-Level I/O*; Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "Timing I/O: method and threats" and "A cost model for I/O"
