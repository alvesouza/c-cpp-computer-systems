---
quiz: "Class 10 — Exceptions, the kernel and virtual memory: concepts"
tags:
  foundations: "Foundations: exception dispatch and parallel cache lookup"
  ecf: "Exceptions, system calls and fault handlers"
  paging: "Paging, the address split and the TLB"
  vm-tools: "Areas, execve and mmap"
---

## foundations

Q: On x86-64 Linux, both a page fault and a `syscall` instruction enter the kernel through tables the kernel set up at boot. Which description of how control reaches the right handler is correct?
- The event's exception number indexes the exception table, and a system call works the same way: its number in `%rax` selects an exception-table entry, and an unknown number makes the CPU raise a fault
- The event's exception number $k$ selects entry $k$ of the exception table, holding handler $k$'s address; `syscall` enters one entry stub, which uses `%rax` to index a separate system-call table
- The processor scans the exception table for the handler whose address range contains the faulting instruction; a system call is located the same way, from the address of its `syscall` instruction
- The event's exception number $k$ selects entry $k$ of the exception table, holding handler $k$'s address; a system call is dispatched by libc, which jumps to the kernel function `%rax` names
<!-- YW5zOjE= -->
> Definition: each event type has an exception number $k$; at boot the kernel fills the exception table (the IDT on x86-64) so that entry $k$ holds handler $k$'s address, and on event $k$ the processor calls through that entry. A system call is a trap with its own fast entry point: the entry stub saves registers, switches to the kernel stack, and uses the number in `%rax` as an index into the system-call table, a jump table separate from the exception table. The tempting first option merges the two tables and gets the failure wrong: an invalid number returns `-ENOSYS` in `%rax`, it does not fault. Libc cannot jump into kernel code: the only way into kernel mode is an exception, which is what makes the mode bit enforceable.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Exception table, User vs kernel mode); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; Aula/class-10 deck, "Definition: exception, exception table" and "Inside the kernel: from syscall to the handler"

Q: A physically tagged L1 cache has $S$ sets and $B$-byte blocks, on a machine with pages of $P$ bytes. Under which condition can the cache select its set while the TLB is still translating the address, and why?
- When $S \times B \ge P$, since the set index must then span the whole page offset; a smaller cache has to wait for the PPN, which carries the remaining set-index bits
- When $S \times B \le P$, since the set index is then taken from low VPN bits; the TLB lookup and the set selection can both read that virtual page number at the same time
- When $S \times B \le P$, since block offset and set index then lie inside the page offset, which translation leaves unchanged; the PPN is needed only to compare the tags
- When the cache is fully associative, since it then needs no set index at all; with $S > 1$ the set index always includes translated bits, so the lookup must wait for the PPN
<!-- YW5zOjI= -->
> Result with its hypothesis: translation keeps the page offset (PPO = VPO), so any address bits inside the low $\log_2 P$ are known before the TLB answers. Set selection uses the block-offset and set-index bits, $\log_2(S \times B)$ of them; they all lie in the page offset iff $S \times B \le P$, i.e. cache size $\le$ associativity $\times$ page size. Then the cache reads a set's tags in parallel with the TLB, and the PPN only enters the tag compare. Core i7: 32 KB, 8-way, 64-byte blocks gives 64 sets, $64 \times 64 = 4096 = P$. The tempting "VPN bits" option breaks the hypothesis: VPN bits are exactly what translation changes, so a physically indexed lookup could not start on them. A larger L1 at 4 KiB pages needs more ways, not more sets; 64 sets show that $S > 1$ works.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Paging, TLB); CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*; Aula/class-10 deck, "Integrating caches and VM: translate and look up in parallel"

## ecf

Q: Which classification of exceptional events is correct?
- Timer interrupt: asynchronous interrupt; `read` syscall: trap; machine check: abort
- Timer interrupt: trap; `read` syscall: fault; machine check: asynchronous interrupt
- Timer interrupt: fault; `read` syscall: asynchronous interrupt; machine check: trap
- Timer interrupt: abort; `read` syscall: trap; machine check: recoverable fault
<!-- YW5zOjA= -->
> Interrupts come from outside the instruction stream (timer, devices); a trap is an intentional exception such as `syscall`; faults are possibly recoverable (page fault); aborts are unrecoverable hardware errors such as a machine check.
> A syscall is deliberate, so it is a trap rather than a fault, and it returns to the next instruction.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Exception table); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; Aula/class-10 deck, "Four classes of exceptions (CS:APP 8.1.2)" and "Exercise 1 — answer"

Q: On x86-64 Linux, how does a failing system call report its error, and what does the C program finally see?
- The kernel writes `errno` in user memory and returns 0 in `%rax` to signal a failure
- The kernel raises a fault, and a libc handler catches it and copies the code to `errno`
- The kernel returns -1 in `%rax` and the code in `%rdi`, which libc copies into `errno`
- The kernel returns `-errno` in `%rax`; libc turns it into -1 and sets `errno`
<!-- YW5zOjM= -->
> The raw kernel interface returns a negative error number in `%rax`; the libc wrapper converts that into the familiar `-1` plus `errno`.
> The kernel never writes `errno` itself: `errno` is a user-space (thread-local) variable owned by libc.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (User vs kernel mode); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; Aula/class-10 deck, "The system call path on x86-64 Linux (described; not run here)" and "System-call error handling (CS:APP 8.3)"

Q: A Windows test makes a page read-only, installs a fault handler that makes the page writable again and increments a global `int handled`, then stores to the page and prints `handled`. Built with gcc `-O2` and `handled` not declared `volatile`, it prints 0 although the handler ran. Why?
- The store never faulted, since the optimiser merged it with an earlier store to the same page that the program made while the page was still writable
- The compiler loaded `handled` before the store, as a store cannot call a function; `volatile` forces the read to happen where the source code puts it
- The handler ran on another thread, and its increment stayed in that core's cache; only an atomic counter is guaranteed to be seen by the main thread
- The kernel restored the program's memory from before the fault on restart, so the increment was undone; handler writes to globals never survive a retry
<!-- YW5zOjE= -->
> The generated code reads `handled` into a register before the store that faults: to the compiler a store is just a store, it cannot call a function, so moving the read earlier is legal. The fault handler then runs "inside" the store and increments a value already read. Declaring `handled` `volatile` forces the read where the source puts it, and the fixed program prints 1. The handler does run, on the faulting thread, which is why the tempting "other thread" option is wrong; and the restart re-executes the store with the handler's changes in place, nothing is rolled back. Class 11's signal handlers have the same problem, hence `volatile sig_atomic_t`.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Exception table, Page faults); CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*; Aula/class-10 deck, "Pitfall, observed: a variable changed by a fault handler" and "Observed: output and interpretation"

## paging

Q: On x86-64 with 4 KiB pages and 48-bit virtual addresses, how is a virtual address split for translation?
- Four 9-bit page-table indices plus a 12-bit offset within the page
- Three 12-bit page-table indices plus a 12-bit offset within the page
- Four 12-bit page-table indices with no separate offset within the page
- Two 18-bit page-table indices plus a 12-bit offset within the page
<!-- YW5zOjA= -->
> Each level is one 4 KiB page of 512 eight-byte entries, so each index is 9 bits; four levels (L4..L1) plus the 12-bit page offset make 48 bits.
> The offset is never translated: VPO equals PPO, which is why it must stay a separate field.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Paging), Code patterns; CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*; Aula/class-10 deck, "x86-64: a four-level page table" and "The split by hand: 0x7f1234567abc"

Q: What does the TLB cache, and what does a TLB miss cost?
- Recently used data lines; a miss costs one DRAM access to the physical page
- Whole page-table pages; a miss makes the kernel rebuild the process's table
- Physical-to-virtual mappings; a miss traps into the kernel's fault handler
- VPN-to-PTE translations; a miss costs a page walk of up to four memory references
<!-- YW5zOjM= -->
> The TLB is a small set-associative cache keyed by virtual page number. On a miss the hardware walks the four levels, and those references can themselves hit in the data caches.
> A TLB miss is handled by the hardware walker on x86-64, not by a trap to the kernel; only a missing or forbidden page causes a fault.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (TLB); CS:APP3e §9.6 *Address Translation*; Aula/class-10 deck, "The TLB: caching translations (CS:APP 9.6.2)" and "Worked example 4: (d)–(e), and the check in C"

## vm-tools

Q: A program calls `mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0)` on a large file. When is the file data actually read?
- Lazily: the first access to each page faults and the kernel brings that page in
- Eagerly: `mmap` reads the whole range before it returns the mapped address
- At `munmap` time, when the kernel copies the mapped pages back to the file
- At `close(fd)`, which forces the mapping to load before the descriptor goes
<!-- YW5zOjA= -->
> Mapping a file only sets up the address range; page faults do the I/O on demand. Expecting `mmap` to read at call time is a listed pitfall.
> Closing the descriptor does not affect the mapping, which stays valid until `munmap`.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (mmap), Common pitfalls; CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "mmap in code: counting newlines (Linux; not run here)" and "Pitfalls in user code"

Q: When `execve` loads a program on Linux, how much of the executable file does `execve` itself read into memory?
- All of `.text` and `.data`, copied into fresh frames before the program's entry point starts to run
- Only `.text`, since `.data` and `.bss` are filled in later by the startup code of the C runtime
- None of it: it maps areas backed by the file, and the pages arrive by page faults as they are used
- The whole file, read into the page cache up front, so the program never faults on its own code
<!-- YW5zOjI= -->
> `execve` deletes the old user areas, maps private areas for `.text` and `.data` (backed by the file) and for `.bss`, heap and stack (demand-zero), maps the shared libraries, and sets the PC. No byte of the file is read by `execve` itself: each page is read on its first touch, by a page fault. The tempting "copies `.text` and `.data`" option is the eager-loading picture that demand paging replaces.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (Page faults, mmap); CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "execve revisited: loading is mapping (CS:APP 9.8.3)"

Q: A program opens `hello.txt`, which holds `Hello, world!`, for reading and writing, maps it with `mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0)`, stores `'J'` into the first byte, then calls `msync` and `munmap`. What does the file contain afterwards, and why?
- `Jello, world!`, because `msync` forces every dirty page of the mapping back to its file, whether the mapping is private or shared
- `Hello, world!`, because the store faulted and the kernel gave the process a private copy of the page, so the file's page never changed
- `Jello, world!`, but only after `munmap`, because a private mapping buffers its writes and flushes them when the area is deleted
- `Hello, world!`, because the store raised `SIGSEGV`: a private mapping of a file is always read-only, whatever `prot` requests
<!-- YW5zOjE= -->
> A private mapping is copy-on-write: its PTE is read-only even with `PROT_WRITE`, so the store takes a protection fault; the kernel sees a private, writable area, copies the page into a fresh frame for this process and restarts the store there. The page-cache page of the file is never modified, so neither `msync` nor `munmap` has anything to write back. The tempting `msync` option is true only of `MAP_SHARED`, where writes reach the file. The fault is legal here, so there is no `SIGSEGV`.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts (mmap, fork and copy-on-write), Self-check questions (7); CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2); Aula/class-10 deck, "Exercise 4: MAP_PRIVATE instead of MAP_SHARED" and "Memory mapping: every area is backed by an object (CS:APP 9.8–9.8.1)"
