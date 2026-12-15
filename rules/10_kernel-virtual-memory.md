# Unit 10 - Exceptions, the kernel and virtual memory

> **Class** - 10 (deck: Aula/class-10/class-10-kernel-virtual-memory.pdf; lab: Labs/lab-10-kernel-virtual-memory/)
> **Main book** - CS:APP3e §1.7, §8.1 *Exceptions* – §8.3 *System Call Error Handling*, §9.1–9.8 (§9.6 *Address Translation*, §9.7 *Case Study: The Intel Core i7/Linux Memory System*, §9.8 *Memory Mapping*, fork in §9.8.2)
> **Other refs** - Tanenbaum & Bos *Modern Operating Systems* 4e Ch. 3 *Memory Management*; Love *Linux Kernel Development* 3e Ch. 5 *System Calls*, Ch. 12 *Memory Management*, Ch. 15 *The Process Address Space*; Zhirkov *Low-Level Programming* Ch. 4 *Virtual Memory*, Ch. 6 *Interrupts and System Calls*; Kerrisk *The Linux Programming Interface* Ch. 49 *Memory Mappings*, Ch. 50 *Virtual Memory Operations*; Stallings COA 8e Ch. 8 *Operating System Support*; Arpaci-Dusseau *Operating Systems: Three Easy Pieces* (on disk, v1.10) Ch. 5 *Interlude: Process API*, Ch. 6 *Mechanism: Limited Direct Execution*, Ch. 13–23 (address spaces, address translation, paging, TLBs, smaller tables, swapping) (free: https://pages.cs.wisc.edu/~remzi/OSTEP/); Bakhvalov *Performance Analysis and Tuning on Modern CPUs* 2e Ch. 3 *CPU Microarchitecture* (virtual memory, TLB, huge pages); U. Drepper, "What Every Programmer Should Know About Memory" §4 *Virtual Memory*
> **Model course** - Harvard CS 61 Unit 3 (Kernel), Pset 3a WeensyOS and 3b Fork (https://cs61.seas.harvard.edu/site/2026/WeensyOS/), Section 5 (kernel questions), Section 6 (WeensyOS fork); Brown CSCI 0300 Project 4 WeensyOS and Lab 4

---
## Learning goals

- Classify exceptional control flow: interrupts (asynchronous), traps (syscalls), faults (page fault, recoverable), aborts.
- Trace a system call from `syscall` in user mode to the kernel handler and back, and explain why the mode bit and the kernel stack matter.
- Translate a virtual address through x86-64 4-level page tables; read PTE bits (P, W, U, NX, A, D).
- Explain how the TLB caches translations and what a context switch does to it (PCID/ASID).
- Implement process isolation, per-process page tables, and copy-on-write–style `fork` in WeensyOS.
- Use `mmap` for file-backed and anonymous memory and explain demand paging.

## Key concepts

- **Exception table.** Each exception number indexes a handler. After an interrupt the handler returns to the *next* instruction; after a fault it re-executes the faulting one (or aborts); a trap returns to the next instruction.
- **User vs kernel mode.** Privileged instructions (`cli`, writing `%cr3`) fault in user mode. A syscall (`syscall` on x86-64; number in `%rax`, args in `%rdi %rsi %rdx %r10 %r8 %r9`) switches to the kernel stack; errors come back as `-errno` in `%rax`, which libc turns into `-1` + `errno`.
- **Address spaces.** Each process sees its own virtual address space; the kernel maps it to physical pages. Benefits: caching (DRAM as a cache for disk), simple linking/loading, protection.
- **Paging.** Page size $P=2^p$ (4 KiB: $p=12$). VA = VPN | VPO; PA = PPN | PPO with VPO = PPO. x86-64 uses 48-bit VAs: four 9-bit indices (L4..L1) + 12-bit offset; each level is a 4 KiB page of 512 8-byte entries; `%cr3` holds the root's physical address.
- **PTE bits.** Present, Writable, User-accessible, NX (execute disable), Accessed, Dirty, plus the PPN. Protection combines along the walk: W and U are ANDed (every level must allow them), while NX is ORed (an NX bit at any level forbids execution).
- **TLB.** A small set-associative cache of VPN → PTE. A miss costs a page walk (up to four memory references, themselves cached). Huge pages (2 MiB) cut TLB pressure.
- **Page faults.** Not-present page → the kernel finds it (swap, file, zero page) and retries; protection violation → `SIGSEGV`.
- **fork and copy-on-write.** `fork` copies the page tables, marks writable private pages read-only in both processes, and copies a page only on the first write fault. WeensyOS Pset 3b first builds the eager-copy version.
- **mmap.** `mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0)` maps a file lazily; `MAP_ANONYMOUS` gives zero-filled memory (how `malloc` gets large blocks).

## Common pitfalls

- Confusing virtual and physical addresses in kernel code (WeensyOS: `kernel_pagetable` maps identity for the kernel; user mappings are not identity).
- Forgetting the U bit on intermediate page-table levels, so user access faults even with a correct leaf PTE.
- Leaking physical pages when a process exits or `fork` fails half-way.
- Mapping the console or kernel memory writable to user processes (isolation failure).
- Expecting `mmap` to read the file at call time; page faults do the I/O.
- Running WeensyOS outside its Docker/QEMU setup: it needs the CS 61 Linux toolchain (WSL2 or a Linux VM on Windows).

## Code patterns

```c
/* x86-64 4-level index extraction (WeensyOS / CS:APP §9.7). */
#include <stdint.h>
#define PAGEOFFBITS 12
#define PAGEINDEX(va, level) (((uint64_t)(va) >> (PAGEOFFBITS + 9 * (3 - (level)))) & 0x1FF)
/* level 0 = L4 (top), level 3 = L1 (leaf) */

#define PTE_P  0x1ull
#define PTE_W  0x2ull
#define PTE_U  0x4ull
#define PTE_NX (1ull << 63)
#define PTE_ADDR(pte) ((pte) & 0x000FFFFFFFFFF000ull)
```

```c
/* User-level view: anonymous and file mappings (Linux). */
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

long count_newlines(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    struct stat st;
    if (fstat(fd, &st) < 0 || st.st_size == 0) { close(fd); return 0; }
    const char *p = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);                                   /* mapping stays valid */
    if (p == MAP_FAILED) return -1;
    long n = 0;
    for (off_t i = 0; i < st.st_size; ++i) n += p[i] == '\n';
    munmap((void *)p, st.st_size);
    return n;
}
```

## Self-check questions

1. Classify: divide by zero, timer interrupt, `read` syscall, page fault on a valid lazily mapped page, machine check.
2. Split the VA `0x00007f12_3456_789a` into its four page-table indices and offset.
3. Why does every level of the page-table walk need the U bit for a user access to succeed?
4. How many memory references does a TLB miss cost in the worst case, and what caches help?
5. Walk through copy-on-write after `fork` when the child writes to a global variable.
6. Why does WeensyOS give each process its own page table, and what does `%cr3` switching cost?
7. What is the difference between `MAP_PRIVATE` and `MAP_SHARED` for a file mapping?
