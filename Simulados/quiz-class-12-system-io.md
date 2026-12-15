---
quiz: "Class 12 — System I/O and caching I/O: concepts"
tags:
  foundations: "Foundations: shared file positions and O_APPEND"
  unix-io: "Unix I/O and descriptors"
  buffering: "stdio and the single-slot cache"
  kernel: "Page cache, mmap and O_DIRECT"
---

## foundations

Q: A program runs `fd1 = open(f, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR); fd2 = dup(fd1); fd3 = open(f, O_RDWR);` and then `write(fd1, "abc", 3); write(fd2, "def", 3); write(fd3, "XY", 2);` on Linux. Which statement gives the final contents of `f` and the rule that decides it?
- `abcdefXY`: every descriptor of one file reaches the same v-node, and the file position is kept in that v-node
- `XYcdef`: fd1 and fd2 share one open-file entry and its offset, while fd3's own entry still sits at offset 0
- `XYf`: `dup` copied fd1's offset into a new entry for fd2, so `def` overwrote `abc`, and then fd3 overwrote the start
- `abcdef`: a second `open` of a file already open for writing fails, so the final `write` on fd3 returns -1
<!-- YW5zOjE= -->
> Formal result: two descriptors share a file position if and only if they point to the same open-file entry, which happens through `dup`, `dup2` and `fork`, never through a second `open`. Here `dup` makes fd2 a second name for fd1's entry: `abc` lands at 0, `def` at the shared offset 3. The second `open` creates a new entry whose offset starts at 0, so `XY` overwrites bytes 0–1: `XYcdef`. The tempting "v-node" answer puts the position in the wrong table: the v-node holds `stat` information (size, type), the position lives in the open-file entry. `dup` does not copy an offset into a new entry; it shares the existing entry. Two independent `open`s of one file clobber each other unless they use `O_APPEND`.
> Ref: rules/12_system-io.md, Key concepts (Unix I/O); CS:APP3e Ch. 10 *System-Level I/O*; Kerrisk *The Linux Programming Interface* Ch. 5 *File I/O: Further Details*; Aula/class-12 deck, "Sharing: two opens vs. one dup" and "Worked example 1: the tables and the trace"

Q: A file holds `abcdefghij`. On Linux a program opens it with `O_RDWR | O_APPEND`, calls `lseek(fd, 4, SEEK_SET)` and reads 3 bytes, then calls `lseek(fd, 0, SEEK_SET)` and writes `XY`. Which statement of the result, and of what `O_APPEND` guarantees, is correct?
- Reads `abc`, as `O_APPEND` pins the read position at 0; the file becomes `abcdefghijXY`, but two processes appending at once can still overwrite each other
- Reads `efg`; the file becomes `XYcdefghij`, as an explicit `lseek` before a write overrides the flag, which only sets the starting position when the file is opened
- The read fails, as a file opened for appending accepts only writes; the write still lands at the end, giving `abcdefghijXY` and leaving the offset at 12
- Reads `efg`; the file becomes `abcdefghijXY`, as before each write the kernel moves the position to the end atomically with it, so concurrent appenders lose nothing
<!-- YW5zOjM= -->
> Condition: `O_APPEND` is a status flag of the open-file entry that affects only writes. Before *every* `write` the kernel sets the position to the end of the file and writes, as one atomic step. Reads use the position set by `lseek`, so reading anywhere works; a write after `lseek(fd, 0, SEEK_SET)` still lands at the end. What the flag buys: without it, "append" is `lseek` to the end and then `write`, two steps between which another process can also seek to the old end, and one record overwrites the other. The tempting "explicit `lseek` overrides it" reading would make the flag useless for log files. Caveat from the deck: the Windows C runtime emulates the flag with a user-space seek, so the atomicity is POSIX's, not observed there.
> Ref: rules/12_system-io.md, Key concepts (Unix I/O); CS:APP3e Ch. 10 *System-Level I/O*; Kerrisk *The Linux Programming Interface* Ch. 5 *File I/O: Further Details*; Aula/class-12 deck, "O_APPEND: atomic positioning (APUE 3.11; TLPI 5.1)" and "Exercise 4 — answer: read anywhere, write only at the end"

## unix-io

Q: A process starts with descriptors 0, 1 and 2 open. It opens `foo.txt`, then `bar.txt`, closes the descriptor of `bar.txt`, and opens `baz.txt`. Which descriptor does `baz.txt` get?
- 4, since `open` returns the lowest descriptor not open, and 4 was just freed
- 5, since descriptors go up in order and are not reused while the process runs
- 3, since `open` always returns the first descriptor above the standard three
- -1, since a descriptor number that was closed cannot be reused by the process
<!-- YW5zOjA= -->
> `open` returns the smallest descriptor not currently open: `foo.txt` gets 3 and stays open, `bar.txt` gets 4, closing it frees 4, and `baz.txt` gets 4 again. A shell's redirection relies on the same rule.
> 3 would be right only if `foo.txt` had been closed too; it is still open, so 3 is taken.
> Ref: rules/12_system-io.md, Key concepts (Unix I/O); CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "open and close (CS:APP 10.3)" and "Exercise 1 — answer: fd2 = 3 and fd2 = 4"

Q: On this course's Windows machine (MinGW gcc, Microsoft C runtime), a program calls `open("o.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644)` without `O_BINARY` and writes the 4 bytes `"a\nb\n"`. What size was observed for the file?
- 4 bytes, since only `fopen` in mode "w" translates line ends and `open` is raw
- 8 bytes, since text mode stores every byte as a two-byte wide character
- 6 bytes, since the runtime opens in text mode by default and writes `\n` as `\r\n`
- 5 bytes, since text mode adds a single `\r` end-of-file mark after the last line
<!-- YW5zOjI= -->
> The Windows C runtime opens files in text mode by default, even through raw `open`, and turns each `\n` into `\r\n`: 4 bytes written, 6 in the file (`od -c` shows `a \r \n b \r \n`). Byte counts then stop matching offsets and binary data is corrupted; the fix is `"rb"`/`"wb"` and `O_BINARY`.
> The tempting "only `fopen` translates" answer is what POSIX would give, where there is no text mode at all.
> Ref: rules/12_system-io.md, Key concepts (Unix I/O); CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "On this machine: text mode rewrites your bytes"

## buffering

Q: Which default buffering modes does stdio use on Linux with glibc?
- Files line buffered, terminals fully buffered, `stderr` unbuffered
- Files unbuffered, terminals line buffered, `stderr` fully buffered
- Files fully buffered, terminals unbuffered, `stderr` line buffered
- Files fully buffered, terminals line buffered, `stderr` unbuffered
<!-- YW5zOjM= -->
> A `FILE` is a descriptor plus a user-space buffer: full buffering for files (and pipes), line buffering for terminals, none for `stderr`, so error messages appear at once. `setvbuf` and `fflush` change this.
> Swapping the file and terminal modes is the common slip; an interactive terminal is the case that wants each line out promptly.
> Ref: rules/12_system-io.md, Key concepts (stdio); CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "Buffering modes: setvbuf (TLPI 13.2)"

Q: A program mixes `printf` and `write(1, …)` on standard output. Why can the output appear out of order?
- `printf` sits in a user-space buffer; `write` goes straight to the kernel
- `write` waits in the page cache while `printf` goes straight to the terminal
- Both are buffered separately, and the kernel flushes the smaller buffer first
- The terminal driver sorts incoming bytes by the descriptor that sent them
<!-- YW5zOjA= -->
> `printf` stores bytes in stdio's buffer until a flush; `write` is a system call that hands its bytes to the kernel immediately, so with stdout redirected to a file (fully buffered) it overtakes earlier `printf` output, which reaches the file only at `exit`.
> `write` has no user-space buffer at all; that is exactly the difference.
> Ref: rules/12_system-io.md, Key concepts (stdio), Self-check questions; CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Aula/class-12 deck, "Same program, different output order" and "Worked example 2: steps, answer, interpretation"

Q: On a platform where plain `char` is unsigned (for example AArch64 Linux), what does `char c; while ((c = getchar()) != EOF) putchar(c);` do when the input ends?
- It stops normally, since `EOF` is converted to `char` the same way on both sides of the test
- It never stops: `EOF` stored in `c` becomes 255, which never equals `EOF`, so it emits `0xFF` forever
- It stops one byte early, since the comparison with `EOF` consumes the last byte of the input
- It does not compile, since storing the `int` that `getchar` returns in a `char` is a constraint error
<!-- YW5zOjE= -->
> `getchar` returns an `int`: a byte 0–255 or `EOF` (negative). An unsigned `char` cannot hold `EOF`; it becomes 255, which is promoted back to `int` 255 for the test and never equals `-1`, so the loop writes `0xFF` bytes endlessly. With a signed `char` the loop does stop, but a real `0xFF` byte ends it early. Fix: declare `c` as `int`.
> The conversion happens only on the `c` side: `EOF` itself stays an `int`, so the test is not symmetric.
> Ref: rules/12_system-io.md, Common pitfalls; CS:APP3e Ch. 10 *System-Level I/O* (§10.10 *Standard I/O*); Aula/class-12 deck, "Exercise 3 — answer: c must be an int" and "Pitfalls: return values"

Q: When must a single-slot write cache flush its buffered bytes to the file?
- Only on close, since the kernel flushes user buffers by itself on each seek
- After every write call, since buffered bytes are otherwise lost at exit
- When it fills, on a seek outside it, on close, or before reading that region
- Only when the program calls `fsync`, which empties user and kernel buffers
<!-- YW5zOjI= -->
> Writes accumulate in the slot and must reach the kernel before the slot is reused (fill or seek), before the file is closed, and before anything reads that region; a forgotten flush in close loses the tail of every output file.
> The kernel never sees a user-space buffer, so it cannot flush it on a seek; `fsync` concerns the kernel's page cache, not the slot.
> Ref: rules/12_system-io.md, Key concepts (Single-slot cache), Common pitfalls; CS:APP3e Ch. 10 *System-Level I/O*; Aula/class-12 deck, "Writing through the slot" and "Pitfalls: buffers and layers"

## kernel

Q: Which comparison of `mmap` with buffered `read` matches the course?
- `mmap` skips the per-call copy but pays for setup, page faults and TLB work
- `mmap` avoids page faults entirely but pays a kernel-to-user copy on every access
- `mmap` also works on pipes and sockets but is slower than `read` on regular files
- `mmap` reads the whole file at call time, so it only pays off for very small files
<!-- YW5zOjA= -->
> A mapping makes page-cache pages part of the address space: no copy into a user buffer, but mapping setup and teardown, a page fault per page first touched, and TLB work. It needs a regular (seekable) file, and which method wins is an experiment, not a rule.
> Faults are how `mmap` works, so the option claiming it avoids them has it backwards.
> Ref: rules/12_system-io.md, Key concepts (mmap); CS:APP3e §9.3 *VM as a Tool for Caching*; Aula/class-12 deck, "Pitfalls and misconceptions: the kernel side" and "Access patterns and the slot"

Q: What does opening a file with `O_DIRECT` on Linux do, according to the course?
- It makes each write wait for the device, like `O_SYNC`, so data is durable on return
- It moves data straight between user buffer and device, losing readahead and the cache
- It maps the file into memory, so reads become loads with no system call and no copy
- It speeds up any read by skipping the page cache, so most programs should use it
<!-- YW5zOjE= -->
> `O_DIRECT` bypasses the page cache: transfers go between the user buffer and the device, with buffer address, offset and length aligned to the block size. It loses readahead, block clustering and sharing of cached pages, so for most programs it is slower; databases with their own cache use it.
> "Skipping the cache is faster" is the misconception the deck names; durability is what `fsync` and `O_SYNC` provide.
> Ref: rules/12_system-io.md, Key concepts (Page cache); Kerrisk *The Linux Programming Interface* Ch. 13 *File I/O Buffering*; Aula/class-12 deck, "Bypassing the cache: O_DIRECT (TLPI 13.6)" and "Pitfalls and misconceptions: the kernel side"
