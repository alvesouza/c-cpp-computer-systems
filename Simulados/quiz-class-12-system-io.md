---
quiz: "Class 12 — System I/O and caching I/O: concepts"
tags:
  unix-io: "Unix I/O and short counts"
  buffering: "Buffering, stdio and the single-slot cache"
  page-cache: "Page cache, mmap and durability"
---

## unix-io

Q: In a correct program, which situation can make `read` return fewer bytes than requested?
- Reading a regular file from the middle, far away from its end
- Reading into a user buffer that is larger than one memory page
- Reading from a descriptor that was opened read-only, O_RDONLY
- Reading from a pipe that holds fewer bytes than were asked for
<!-- YW5zOjM= -->
> Short counts are normal at EOF and on pipes, terminals and sockets, and after a signal; a robust loop repeats until done, EOF or a real error.
> Buffer size relative to a page does not shorten a read of a regular file away from its end.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O* (§10.5 *Robust Reading and Writing with the Rio Package*)

Q: What does a return value of 0 from `read` mean?
- An error occurred, and the cause is stored in `errno`
- End of file: the descriptor has no more bytes to give
- A signal interrupted the call before any byte arrived
- The buffer was full, so the call must be retried later
<!-- YW5zOjE= -->
> Zero means EOF; errors return -1 with `errno` set, which is why `readn` breaks on 0 and retries only on -1 with `EINTR`.
> An interrupted call that read nothing returns -1 with `EINTR`, not 0.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O* (§10.5 *Robust Reading and Writing with the Rio Package*)

Q: Why is reading a file one byte per `read` system call slow?
- Each call pays a fixed kernel-crossing cost that one byte cannot amortise
- Each call makes the disk seek back to the start of the file before reading
- Each call bypasses the page cache and reads straight from the storage device
- Each call allocates a fresh kernel buffer that must be zeroed before use
<!-- YW5zOjA= -->
> Every syscall pays a mode switch, argument checks and a copy between kernel and user buffers; with one byte per call that fixed cost dominates. Buffering amortises it over many bytes.
> `read` normally serves data from the page cache, so the device is not touched on each call.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O*

## buffering

Q: Which default buffering modes does stdio use?
- Files line buffered, terminals fully buffered, `stderr` unbuffered
- Files unbuffered, terminals line buffered, `stderr` fully buffered
- Files fully buffered, terminals line buffered, `stderr` unbuffered
- Files fully buffered, terminals unbuffered, `stderr` line buffered
<!-- YW5zOjI= -->
> A `FILE` is a descriptor plus a user-space buffer: full buffering for files, line buffering for terminals, none for `stderr`, so error messages appear at once. `fflush` and `setvbuf` change this.
> Swapping the file and terminal modes is the common slip; an interactive terminal is the case that wants each line out promptly.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O* (§10.10 *Standard I/O*)

Q: A program mixes `printf` and `write(1, …)` on standard output. Why can the output appear out of order?
- `printf` sits in a user-space buffer; `write` goes straight to the kernel
- `write` waits in the page cache while `printf` goes straight to the terminal
- Both are buffered separately, and the kernel flushes the smaller buffer first
- The terminal driver sorts incoming bytes by the descriptor that sent them
<!-- YW5zOjA= -->
> `printf` stores bytes in stdio's buffer until a flush; `write` is a system call that hands its bytes to the kernel immediately, so it can overtake earlier `printf` output.
> `write` has no user-space buffer at all; that is exactly the difference.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O* (§10.10 *Standard I/O*)

Q: A single-slot read cache holds the file range from `tag` to `end_tag` in a buffer, plus a current position. What does a read that falls inside the slot cost?
- One `read` system call for exactly the bytes asked
- A refill of the slot starting at the next aligned tag
- A `lseek` back to the tag followed by a fresh `read`
- A `memcpy` out of the buffer, with no system call
<!-- YW5zOjM= -->
> Inside the slot the data is already in user memory, so serving it is a copy; only a read outside the slot triggers a refill from the kernel.
> Refilling on every read would throw away the whole point of the cache.
> Ref: rules/12_system-io.md, Key concepts and Code patterns; CS:APP3e ch. 10 *System-Level I/O*

Q: A program reads a file backwards, one byte at a time, through a single-slot cache. How should a refill place the slot?
- With the wanted byte at the slot's start, so the later bytes come in too
- Around just the wanted byte, since a backward walk defeats a larger slot
- With the wanted byte near the slot's end, so the earlier bytes come in too
- Anywhere at all, since `mmap` takes over once the file is read in reverse
<!-- YW5zOjI= -->
> Reverse and strided patterns need the tag aligned so each refill serves many future accesses; for a backward walk those are the bytes before the current one.
> Starting the slot at the wanted byte suits forward reading; going backwards, the next access would miss at once.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e ch. 10 *System-Level I/O* (§10.10 *Standard I/O*)

Q: When must a single-slot write cache flush its buffered bytes to the file?
- Only on close, since the kernel flushes user buffers by itself on each seek
- When it fills, on a seek outside it, on close, or before reading that region
- After every write call, since buffered bytes are otherwise lost at exit
- Only when the program calls `fsync`, which empties user and kernel buffers
<!-- YW5zOjE= -->
> Writes accumulate in the slot and must reach the kernel before the slot is reused (fill or seek outside), before the file is closed, and before anything reads that region.
> The kernel never sees a user-space buffer, so it cannot flush it on a seek; `fsync` concerns the kernel's page cache, not the slot.
> Ref: rules/12_system-io.md, Key concepts and Common pitfalls; CS:APP3e ch. 10 *System-Level I/O*

## page-cache

Q: What does a successful `write` to a regular file guarantee about durability?
- The data is on the disk; `fsync` only updates the file's modification time
- The data is in stdio's buffer; `fflush` alone makes it durable on the disk
- The data is on the disk if the file was opened for append, and not otherwise
- The data is in the kernel's page cache; `fsync` forces it to storage
<!-- YW5zOjM= -->
> `write` dirties pages in the page cache and returns; writeback happens later. `fsync` forces the file's dirty pages to stable storage.
> `fflush` only moves stdio's user buffer into the kernel; it says nothing about the disk.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e §9.3 *VM as a Tool for Caching*

Q: Which comparison of `mmap` with buffered `read` matches the course?
- `mmap` skips the per-call copy but pays for setup, page faults and TLB pressure
- `mmap` avoids page faults entirely but pays a kernel-to-user copy on every access
- `mmap` also works on pipes and sockets but is slower than `read` on regular files
- `mmap` reads the whole file at call time, so it only pays off for very small files
<!-- YW5zOjA= -->
> A mapping turns accesses into page faults served from the page cache, with no copy into a user buffer; the price is mapping setup, faults and TLB pressure. It cannot be used on pipes.
> Faults are how `mmap` works, so the option claiming it avoids them has it backwards.
> Ref: rules/12_system-io.md, Key concepts; CS:APP3e §9.3 *VM as a Tool for Caching*; Kerrisk *The Linux Programming Interface* ch. 13 *File I/O Buffering*
