---
quiz: "Class 10 — Exceptions, the kernel and virtual memory: concepts"
tags:
  ecf: "Exceptions and system calls"
  paging: "Paging, PTEs and the TLB"
  vm-tools: "fork, copy-on-write and mmap"
---

## ecf

Q: A page fault occurs on a valid but not-yet-loaded page. Where does execution resume after the kernel's handler brings the page in?
- At the next instruction, skipping the memory access that caused the fault
- Nowhere: the process gets SIGSEGV, since faults can never be recovered from
- At the faulting instruction, which runs again and finds the page present
- At a fixed recovery address that the exception table stores for each fault
<!-- YW5zOjI= -->
> A fault handler returns to the instruction that faulted so it can be retried; that is what makes demand paging invisible to the program.
> Returning to the next instruction is what interrupts and traps do, and it would silently skip the load or store.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*

Q: Which classification of exceptional events is correct?
- Timer interrupt: asynchronous interrupt; `read` syscall: trap; machine check: abort
- Timer interrupt: trap; `read` syscall: fault; machine check: asynchronous interrupt
- Timer interrupt: fault; `read` syscall: asynchronous interrupt; machine check: trap
- Timer interrupt: abort; `read` syscall: trap; machine check: recoverable fault
<!-- YW5zOjA= -->
> Interrupts come from outside the instruction stream (timer, devices); a trap is an intentional exception such as `syscall`; faults are possibly recoverable (page fault); aborts are unrecoverable hardware errors such as a machine check.
> A syscall is deliberate, so it is a trap rather than a fault, and it returns to the next instruction.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*

Q: On x86-64 Linux, how does a failing system call report its error, and what does the C program finally see?
- The kernel writes `errno` in user memory and returns 0 in `%rax` to signal a failure
- The kernel raises a fault, and a libc handler catches it and copies the code to `errno`
- The kernel returns -1 in `%rax` and the code in `%rdi`, which libc copies into `errno`
- The kernel returns `-errno` in `%rax`; libc turns it into -1 and sets `errno`
<!-- YW5zOjM= -->
> The raw kernel interface returns a negative error number in `%rax`; the libc wrapper converts that into the familiar `-1` plus `errno`.
> The kernel never writes `errno` itself: `errno` is a user-space (thread-local) variable owned by libc.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*

Q: A user-mode program executes a privileged instruction such as a write to `%cr3`. Why can it not take over the machine this way?
- The compiler refuses to emit privileged instructions in any user-mode program
- The CPU checks the mode bit and raises a fault, which hands control to the kernel
- The kernel scans each program at load time and removes privileged instructions
- The instruction runs, but the kernel undoes its effect at the next context switch
<!-- YW5zOjE= -->
> Protection needs hardware help: in user mode the processor itself refuses privileged instructions by raising an exception, so the kernel decides what happens.
> Relying on the compiler or a load-time scan would fail for hand-written machine code; only the hardware check is enforceable.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §8.1 *Exceptions* – §8.3 *System Call Error Handling*

## paging

Q: On x86-64 with 4 KiB pages and 48-bit virtual addresses, how is a virtual address split for translation?
- Four 9-bit page-table indices plus a 12-bit offset within the page
- Three 12-bit page-table indices plus a 12-bit offset within the page
- Four 12-bit page-table indices with no separate offset within the page
- Two 18-bit page-table indices plus a 12-bit offset within the page
<!-- YW5zOjA= -->
> Each level is one 4 KiB page of 512 eight-byte entries, so each index is 9 bits; four levels (L4..L1) plus the 12-bit page offset make 48 bits.
> The offset is never translated: VPO equals PPO, which is why it must stay a separate field.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §9.6 *Address Translation*, §9.7 *Case Study: The Intel Core i7/Linux Memory System*

Q: A user process touches an address whose leaf PTE has the Present and User bits set, yet the access faults. Which cause does the course warn about?
- The leaf's Dirty bit is clear, so the hardware refuses the first access to the page
- The leaf's Accessed bit is clear, and the CPU faults until the kernel sets it by hand
- An intermediate page-table level lacks the U bit; permissions are the AND along the walk
- The leaf's NX bit is set, which blocks every user read as well as instruction fetch
<!-- YW5zOjI= -->
> Protection is the AND of the permissions at every level of the walk, so forgetting U on an L4, L3 or L2 entry blocks user access even with a correct leaf. This is a listed WeensyOS pitfall.
> The Accessed and Dirty bits are set by hardware as a record of use; a clear bit does not cause a fault, and NX only forbids execution.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts and Common pitfalls; CS:APP3e §9.7 *Case Study: The Intel Core i7/Linux Memory System*

Q: What does the TLB cache, and what does a TLB miss cost?
- Recently used data lines; a miss costs one DRAM access to the physical page
- Whole page-table pages; a miss makes the kernel rebuild the process's table
- Physical-to-virtual mappings; a miss traps into the kernel's fault handler
- VPN-to-PTE translations; a miss costs a page walk of up to four memory references
<!-- YW5zOjM= -->
> The TLB is a small set-associative cache keyed by virtual page number. On a miss the hardware walks the four levels, and those references can themselves hit in the data caches.
> A TLB miss is handled by the hardware walker on x86-64, not by a trap to the kernel; only a missing or forbidden page causes a fault.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §9.6 *Address Translation*, §9.7 *Case Study: The Intel Core i7/Linux Memory System*

Q: Why do 2 MiB huge pages speed up some memory-hungry programs?
- Huge pages have no page offset, so translation needs no address arithmetic
- Each TLB entry covers far more memory, so there are fewer TLB misses
- Huge pages skip the protection bits, so the hardware checks fewer permissions
- Huge pages are backed by disk, so page faults never need to zero a new page
<!-- YW5zOjE= -->
> A TLB has a fixed number of entries; with 2 MiB pages each one maps 512 times the memory of a 4 KiB page, cutting TLB pressure.
> Huge pages still have an offset (a larger one) and still carry protection bits.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §9.6 *Address Translation*, §9.7 *Case Study: The Intel Core i7/Linux Memory System*

## vm-tools

Q: After a copy-on-write `fork`, the child writes to a global variable for the first time. What happens?
- The write succeeds at once, and the parent also sees the new value until the child calls `exec`
- The kernel already copied the whole address space in `fork`, so the write lands in the child's copy
- The write faults on a read-only PTE; the kernel copies that one page for the child and makes it writable
- The write raises SIGSEGV, since global variables become read-only in a child created by `fork`
<!-- YW5zOjI= -->
> `fork` copies the page tables and marks writable private pages read-only in both processes; the first write faults and the kernel copies just that page, so parent and child stay isolated.
> Eager copying of the whole address space is the simpler first version WeensyOS builds, not copy-on-write.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2)

Q: A program calls `mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0)` on a large file. When is the file data actually read?
- Lazily: the first access to each page faults and the kernel brings that page in
- Eagerly: `mmap` reads the whole range before it returns the mapped address
- At `munmap` time, when the kernel copies the mapped pages back to the file
- At `close(fd)`, which forces the mapping to load before the descriptor goes
<!-- YW5zOjA= -->
> Mapping a file only sets up the address range; page faults do the I/O on demand. Expecting `mmap` to read at call time is a listed pitfall.
> Closing the descriptor does not affect the mapping, which stays valid until `munmap`.
> Ref: rules/10_kernel-virtual-memory.md, Key concepts; CS:APP3e §9.8 *Memory Mapping* (fork in §9.8.2)
