# Unit 12 - System I/O and caching I/O

> **Class** - 12 (deck: Aula/class-12/class-12-system-io.pdf; lab: Labs/lab-12-system-io/)
> **Main book** - CS:APP3e Ch. 10 *System-Level I/O* (§10.1–10.12; §10.5 *Robust Reading and Writing with the Rio Package*, §10.10 *Standard I/O*) and §9.3 *VM as a Tool for Caching*; storage background in §1.5–1.6 and §6.1
> **Other refs** - Kerrisk *The Linux Programming Interface* Ch. 4 *File I/O: The Universal I/O Model*, Ch. 5 *File I/O: Further Details*, Ch. 13 *File I/O Buffering*, Ch. 14 *File Systems*; Stevens & Rago *APUE* 3e Ch. 3 *File I/O*, Ch. 5 *Standard I/O Library*, Ch. 14 *Advanced I/O*; Tanenbaum & Bos *MOS* 4e Ch. 4 *File Systems*, Ch. 5 *Input/Output*; Love *LKD* 3e Ch. 16 *The Page Cache and Page Writeback*; Guntheroth *Optimized C++* Ch. 11 *Optimize I/O*; CS:APP Ch. 11 *Network Programming* (optional); Arpaci-Dusseau *Operating Systems: Three Easy Pieces* Ch. 36 *I/O Devices*, Ch. 39 *Interlude: Files and Directories*, Ch. 40 *File System Implementation*; Gregg *Systems Performance* 2e Ch. 8 *File Systems* (caching, read-ahead, write-back, logical vs. physical I/O)
> **Model course** - Harvard CS 61 Unit 5 (Storage), Pset 5 Stdio `io61` (https://cs61.seas.harvard.edu/site/2026/Stdio/), Section 8 (single-slot cache); Brown CSCI 0300 Project 3 Caching I/O; CMU 15-213 *System-Level I/O* lecture (Ch. 10)

---
## Learning goals

- Use `open`/`read`/`write`/`lseek`/`close` correctly, including short counts, `EINTR` and partial writes.
- Explain why every system call has a fixed cost and why buffering amortises it.
- Design and implement a **single-slot cache** (buffer + file-offset tag) for reads, writes, and seeks, forward and reverse.
- Compare `read` with a buffer against `mmap`; use readahead hints (`posix_fadvise`, `madvise`).
- Explain the kernel page cache, write-back, and what `fsync` guarantees.

## Key concepts

- **Unix I/O.** Everything is a file: regular files, pipes, sockets, terminals, devices. A descriptor is an index into the per-process table (Unit 11).
- **Short counts.** `read` may return fewer bytes than asked: at EOF, from pipes/terminals/sockets, or after a signal. A correct loop repeats until done, 0 (EOF), or a real error. `write` to a pipe or socket can also be partial.
- **Cost model.** Each syscall crosses into the kernel (mode switch, argument checks, copy between kernel and user buffers). Reading one byte per syscall is dominated by that fixed cost; measure it in the lab as a ratio against stdio rather than assuming a number.
- **stdio.** `FILE` = descriptor + user-space buffer. Full buffering for files, line buffering for terminals, none for `stderr`. `fflush`, `setvbuf` control it. Mixing `read(fd)` with `fread` on the same file desynchronises them.
- **Single-slot cache.** Keep one aligned block `[tag, tag + size)` of the file in memory, plus the current position. A read inside the slot is a `memcpy`; outside, refill at an aligned tag. Writes accumulate in the slot and flush when it fills, on seek outside, or on close. Invariants: `tag <= pos <= end_tag`, `end_tag - tag <= SLOT` (the slot size).
- **Access patterns.** Sequential forward is easy; reverse and strided patterns need the tag aligned so each refill serves many future accesses. Random access defeats a single slot, so the page cache or `mmap` must carry it.
- **mmap.** Maps the file into the address space; accesses become page faults served from the page cache; no per-call copy. Costs: page-table setup, faults, TLB pressure; not usable on pipes.
- **Page cache.** The kernel caches file pages in DRAM (VM as a cache, §9.3); `read` copies from it, `write` dirties it, and writeback happens later. `fsync` forces it to stable storage. Readahead prefetches sequential reads.
- **Durability vs speed.** A successful `write` means the data is in the page cache, not on disk.

## Common pitfalls

- Treating `read`'s return value as the requested size.
- Not retrying on `EINTR`.
- Forgetting to flush the write slot before `seek`, `close`, or a read of the same region.
- Using `feof()` as a loop condition (it becomes true only after a read has failed).
- Comparing `io61` against stdio with a warm page cache for one and cold for the other.
- `mmap` of a zero-length file (`EINVAL`) or of a file that shrinks underneath (`SIGBUS`).

## Code patterns

```c
#include <errno.h>
#include <unistd.h>

/* Read exactly n bytes unless EOF or error (CS:APP rio_readn shape). */
ssize_t readn(int fd, void *buf, size_t n) {
    size_t left = n; char *p = buf;
    while (left > 0) {
        ssize_t r = read(fd, p, left);
        if (r < 0) { if (errno == EINTR) continue; return -1; }
        if (r == 0) break;                 /* EOF */
        left -= (size_t)r; p += r;
    }
    return (ssize_t)(n - left);
}
```

```c
#include <string.h>
#include <sys/types.h>

/* Single-slot read cache (io61 shape). */
#define SLOT 4096
typedef struct { int fd; unsigned char buf[SLOT]; off_t tag, end_tag, pos; } rfile;

int rf_getc(rfile *f) {
    if (f->pos == f->end_tag) {                    /* slot exhausted: refill */
        f->tag = f->end_tag;
        ssize_t r = readn(f->fd, f->buf, SLOT);
        if (r <= 0) return -1;
        f->end_tag = f->tag + r;
    }
    return f->buf[f->pos++ - f->tag];
}
```

```bash
strace -c ./io61-cat big.txt > /dev/null      # count syscalls (Linux)
/usr/bin/time -v ./stdio-cat big.txt > /dev/null
```

## Self-check questions

1. Name three situations in which `read` returns a short count on a correct program.
2. Why is reading a file one byte per `read` call slow, and what does stdio change?
3. State the invariants of a single-slot cache and what each operation must do to keep them.
4. How should the slot tag be aligned for a program that reads a file backwards?
5. When is `mmap` faster than buffered `read`, and when slower?
6. What does a successful `write` guarantee about durability? What does `fsync` add?
7. Why does mixing `printf` and `write(1, …)` reorder output?
