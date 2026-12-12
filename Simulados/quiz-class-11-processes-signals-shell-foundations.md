---
quiz: "Class 11 — Processes, signals and the shell: foundations"
tags:
  foundations: "Foundations: process control and signal delivery"
  formal-setup: "Formal setup: descriptor tables and exec"
  conditions: "Conditions: safe handlers and race-free reaping"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: pipes and command status"
  empirics: "Testing and measuring process control"
---

## foundations

Q: A shell installs a `SIGCHLD` handler, blocks `SIGCHLD`, and while it is blocked three of its children terminate; then it unblocks `SIGCHLD`. Which statement correctly connects the signal model, the delivery condition and how the handler must reap?
- Each process has a queue of pending signals; the three `SIGCHLD`s are delivered one by one when the mask is cleared, so a handler that calls `waitpid` once per run still reaps all three children
- Each process has a pending bit vector; a signal is delivered at once when it is sent, even if blocked, and the mask only delays the handler, so it runs three times and one `waitpid` per run is enough
- Each process has pending and blocked bit vectors; a pending, unblocked signal is received on return to user mode, and one bit per type means the handler may run once, so it must loop `waitpid` with `WNOHANG`
- Each process has pending and blocked bit vectors; a pending, unblocked signal is received on return to user mode, and the three terminations set three bits of the vector, so the handler runs three times
<!-- YW5zOjI= -->
> Definition: per process, the kernel keeps a *pending* bit vector and a *blocked* bit vector (the signal mask); sending sets a pending bit. Condition: a signal is received when the kernel is about to return to that process in user mode and finds a bit that is pending and not blocked. Result: one bit per signal type means standard signals do not queue; three `SIGCHLD`s sent while blocked collapse into one pending signal, so the handler runs once after the unblock. It must therefore reap every terminated child it can find: `while (waitpid(-1, &st, WNOHANG) > 0)`. Calling `waitpid` once leaves two zombies. Each signal type has a single bit, not one bit per sender, and blocking does delay receipt; that is its purpose.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Signals, Reaping), Common pitfalls; CS:APP3e ch. 8 *Exceptional Control Flow* (§8.5.1 *Signal Terminology*, §8.5.5 *Writing Signal Handlers*); Aula/class-11 deck, "Signals: a software exception" and "Writing a safe handler"

Q: A program sets `int x = 1;`, calls `pid = fork()`; if `pid == 0` it prints `child: x=` followed by `++x` and calls `exit(0)`; otherwise it prints `parent: x=` followed by `--x` and then calls `waitpid(pid, NULL, 0)`. Which statement correctly connects the fork semantics, the possible outputs and the child's lifetime?
- `fork` returns 0 in the child and the child's PID in the parent; each process has its own copy of `x`, so they print 2 and 0, in either order; the child is a zombie from its exit until `waitpid` reaps it
- `fork` returns 0 in the child and the child's PID in the parent; the two processes share `x` until one writes it, so they print 2 and 1, child first; the child is a zombie from its exit until the parent exits
- `fork` returns the child's PID in the child and 0 in the parent; each process has its own copy of `x`, so they print 2 and 0, in either order; the child is a zombie only if the parent never calls `waitpid`
- `fork` returns 0 in the child and the child's PID in the parent; each process has its own copy of `x`, so they print 2 and 0, parent first because of `waitpid`; the child is never a zombie in this program
<!-- YW5zOjA= -->
> Definition: `fork` is called once and returns twice, 0 in the child and the child's PID in the parent; the child starts with a *copy* of the address space. Copy-on-write is an implementation detail that is invisible to the program, so the child's `++x` and the parent's `--x` act on different variables: 2 and 0. Condition on ordering: the two flows are concurrent, and any topological order of the process graph is a legal output; `waitpid` comes *after* the parent's print, so it orders nothing between the two lines. Result on lifetime: a terminated child stays a zombie until its parent reaps it, here at `waitpid`; zombie status does not depend on whether the parent reaps, only on when.
> Ref: rules/11_processes-signals-shell.md, Key concepts (fork, Reaping); CS:APP3e ch. 8 *Exceptional Control Flow* (§8.4.2 *Creating and Terminating Processes*, §8.4.3 *Reaping Child Processes*); Aula/class-11 deck, "fork: called once, returns twice" and "execvp and waitpid"

## formal-setup

Q: Process P opens a regular file and then forks a child, and both write 100 bytes through that descriptor; separately, process Q calls `open` twice on the same file and writes 100 bytes through each descriptor. In the descriptor, open-file and v-node tables, which statement is correct?
- In P, parent and child get separate open-file entries after `fork`, each copied with the offset at that moment, so their writes overwrite each other; in Q, the two descriptors share one entry and one offset
- In P, parent and child share the open-file entry, but each process keeps its own offset in its descriptor table, so their writes overwrite each other; in Q, the two descriptors also overwrite each other
- In P, parent and child share one v-node entry only, so the kernel serialises their writes through the inode lock; in Q, the two descriptors share one open-file entry, since they name the same file
- In P, parent and child point to the same open-file entry and share its offset, so neither write overwrites the other; in Q, two entries with their own offsets point to one v-node, so the writes overwrite
<!-- YW5zOjM= -->
> Definition: the per-process descriptor table points into the system-wide open-file table, which holds the file position and status flags, and that points to the v-node table, one entry per file. `fork` copies the descriptor table, so both processes point to the *same* open-file entry and therefore share its offset: each write moves the shared position, and the 200 bytes end up one after the other. Each `open` creates a *new* open-file entry with its own offset at 0, so Q's two writes both start at offset 0 and the second overwrites the first; the shared v-node only means they reach the same file. The offset never lives in the descriptor table, which is why `dup`/`dup2` and `fork` share it.
> Ref: rules/11_processes-signals-shell.md, Key concepts (fork, Descriptor tables); CS:APP3e ch. 10 *System-Level I/O* (§10.8 *Sharing Files*); Aula/class-11 deck, "File descriptors: three tables"

Q: `execve` replaces the calling process's code, data, heap and stack with a new program. Which statement about what survives, and why caught signals behave differently, is correct?
- The PID, the open descriptors and the caught-signal handlers survive, while the signal mask is reset to empty; the handlers survive because the kernel copies their code into the new image
- The PID, the descriptors without close-on-exec, the signal mask and ignored signals survive; caught signals reset to the default action, as the handler's address pointed into the replaced code
- The PID changes, as a new program gets a new process, while descriptors survive unless close-on-exec is set; caught signals reset to the default action, as handlers belong to the old PID
- The PID, the descriptors without close-on-exec and the caught-signal handlers survive, while the mask is reset to empty; ignored signals reset to the default action, as `exec` restarts signal state
<!-- YW5zOjE= -->
> Definition: `exec` keeps the *process* and replaces the *program*. The PID, parent and descriptor table stay (except descriptors marked `O_CLOEXEC`/`FD_CLOEXEC`), which is what lets a shell set up redirections and pipes in the child before `exec`. The signal mask and "ignore" dispositions are kernel state with no reference to user code, so they survive too, and so do pending signals. A *caught* signal's disposition is a code address in the old image; after `exec` that address means nothing, so it is reset to the default. Consequence used in the deck: because the mask survives `fork` and `exec`, a shell child that inherited a blocked `SIGCHLD` must restore the old mask before `execvp`.
> Ref: rules/11_processes-signals-shell.md, Key concepts (exec); CS:APP3e ch. 8 *Exceptional Control Flow* (§8.4.5 *Loading and Running Programs*); Aula/class-11 deck, "execvp and waitpid" and "The classic race: the child exits before you record it"

## conditions

Q: A shell needs a `SIGCHLD` handler that reaps children and tells the main flow that the foreground job finished. Which handler meets the async-signal-safety conditions?
- It loops on `waitpid(-1, &st, WNOHANG)`, saving `errno` on entry and restoring it on exit, sets a `volatile sig_atomic_t` flag, and reports any message with `write` rather than with `printf`
- It loops on `waitpid(-1, &st, WNOHANG)`, saving `errno` on entry and restoring it on exit, and appends each reaped PID to a job list with `malloc`, holding a mutex so that the main flow cannot race
- It loops on `waitpid(-1, &st, WNOHANG)`, sets a plain global `int` flag, and reports each child with `printf` followed by `fflush`, so that the output reaches the terminal before the handler returns
- It loops on `waitpid(-1, &st, WNOHANG)`, sets a `volatile sig_atomic_t` flag, and leaves `errno` alone, since the kernel saves the main flow's registers, `errno` included, before the handler runs
<!-- YW5zOjA= -->
> Conditions: a handler can interrupt the main flow between any two instructions, including in the middle of `malloc` or `printf`. So it may call only async-signal-safe functions (`write`, `waitpid`, `_exit`, `sigprocmask`…); `printf` and `malloc` take internal locks or update shared state, and re-entering them can deadlock or corrupt it. A mutex does not help: if the main flow holds it when the signal lands, the handler waits forever on its own thread. `waitpid` may set `errno`, which is a user-space variable the kernel does not save, so the handler must save and restore it. A shared flag must be `volatile sig_atomic_t` so that the compiler re-reads it and writes it in one access.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Async-signal safety), Code patterns; CS:APP3e ch. 8 *Exceptional Control Flow* (§8.5.5 *Writing Signal Handlers*); Aula/class-11 deck, "Writing a safe handler" and "Pitfalls"

Q: A shell's `SIGCHLD` handler calls `deletejob(pid)` for each child it reaps, and the main flow calls `addjob(pid)` after `fork`. Which sequence makes this race-free, and why?
- Call `fork`, then block `SIGCHLD` in the parent, call `addjob`, and unblock; the child cannot terminate before the parent's next instruction, so blocking right after `fork` closes the window
- Block `SIGCHLD` before `fork`, call `addjob`, and unblock; the child needs no change, because a blocked mask is reset to empty by `fork` and the child's program never sees it
- Block `SIGCHLD` before `fork`, call `addjob`, and unblock; a `SIGCHLD` that arrives meanwhile stays pending until the unblock, and the child restores the old mask before `execvp`
- Leave `SIGCHLD` unblocked but have the handler skip any PID not yet in the job list; the main flow then adds the job safely, since a skipped child is reaped later by the next `SIGCHLD`
<!-- YW5zOjI= -->
> Condition: `addjob(pid)` must happen before `deletejob(pid)` can run for the same child. Without control, the child may run and exit first, the handler deletes a job that is not there, and then the main flow adds a dead child that stays in the list forever. Blocking `SIGCHLD` *before* `fork` guarantees that any `SIGCHLD` sent in the window is held pending; at the unblock, after `addjob`, it is received and the handler finds the job. Blocking after `fork` is too late, since the scheduler may run the child to completion first. The mask is inherited by `fork` and survives `exec`, so the child must restore it, or the new program starts with `SIGCHLD` blocked. Skipping unknown PIDs leaves a ghost job, as nothing tells the handler the child was already reaped.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Races), Code patterns; CS:APP3e ch. 8 *Exceptional Control Flow* (§8.5.6 *Synchronizing Flows to Avoid Nasty Concurrency Bugs*); Aula/class-11 deck, "The classic race: the child exits before you record it"

## assumptions

Q: A shell installs its handlers with `sigaction` and the `SA_RESTART` flag, and its main flow blocks in `read` on the terminal. What does `SA_RESTART` buy, and what must the code do if the flag is dropped?
- It makes the kernel queue the signals that arrive during the call and deliver them after it returns; without the flag, signals arriving during a slow call are lost, so the handler must be reinstalled
- It makes a slow system call interrupted by the handler resume transparently once the handler returns; without the flag, that call may fail with `EINTR`, so each slow call must be retried when it does
- It makes the handler itself run again if a second signal of the same type arrives while it runs; without the flag, the second signal is dropped, so the handler must loop until no signal is pending
- It makes the whole program restart from `main` when an unhandled signal ends it; without the flag, the process simply terminates, so the shell must catch every signal that could end it while it reads
<!-- YW5zOjE= -->
> Assumption: the main flow's slow calls (`read` on a terminal or pipe, `waitpid`) can be interrupted when a signal handler runs. With `SA_RESTART` the kernel restarts most of them after the handler returns, so the main flow can assume a call completes or fails for a real reason. What breaks without it: the call returns $-1$ with `errno == EINTR`, and code that treats every $-1$ as an error, or that loses a partial result, misbehaves; each slow call needs a retry loop on `EINTR`. `SA_RESTART` does not make signals queue (one pending bit per type still holds), does not re-run the handler, and has nothing to do with restarting the program.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Signals); CS:APP3e ch. 8 *Exceptional Control Flow* (§8.5.5 *Writing Signal Handlers*); Aula/class-11 deck, "Writing a safe handler" and "Pitfalls"

Q: The course's cost reasoning says `fork` copies page tables and kernel structures but not data pages. What assumption does that rest on, and when does it stop making `fork` cheap?
- It rests on the parent being single-threaded, since only one thread's stack is copied; it stops being cheap for multithreaded parents, where `fork` must copy every thread's stack and registers
- It rests on the child calling `exec` within one scheduler tick, after which the kernel discards the copy; it stops being cheap when the child runs longer, since the kernel then copies all pages
- It rests on the shell using `posix_spawn` behind `fork`, so no address space is duplicated; it stops being cheap when a program calls `fork` directly, which always copies every mapped page
- It rests on copy-on-write, which shares frames until a write; the remaining cost grows with the parent's mapped memory, so it stops being cheap for a large parent forking per request
<!-- YW5zOjM= -->
> Assumption: copy-on-write (Class 10). `fork` copies the page tables and marks private writable pages read-only, so data frames are copied only when written. What it buys: for a small shell, `fork` + `exec` copies almost nothing. What it does not remove: the page tables and kernel bookkeeping are proportional to the parent's *mapped* memory, and later writes by either side add faults and copies. A big server forking per request pays that each time, which is why `posix_spawn` and `vfork` exist: they skip the page-table copy in the fork-then-exec case. There is no time limit on copy-on-write, and in a multithreaded parent only the calling thread is duplicated.
> Ref: rules/11_processes-signals-shell.md, Key concepts (fork); CS:APP3e ch. 9 *Virtual Memory* (§9.8.2 *The fork Function Revisited*); Aula/class-11 deck, "Cost reasoning" and "How a shell runs one command"

## formal-results

Q: Pipes obey stated rules about end-of-file, a full buffer and a missing reader. Which statement of them is correct and complete?
- `read` on the read end returns 0 once the writer that created the pipe closes its write end; a write to a full pipe fails with an error; a write with no reader is discarded silently
- `read` on the read end returns 0 when the buffer is empty; a write to a full pipe blocks the writer; a write with no reader blocks until some process opens the read end of the pipe again
- `read` on the read end returns 0 only when every write-end descriptor, in every process, is closed; a write to a full pipe blocks the writer; a write with no reader raises `SIGPIPE`
- `read` on the read end returns 0 only when every write-end descriptor, in every process, is closed; a write to a full pipe overwrites the oldest bytes; a write with no reader raises `SIGPIPE`
<!-- YW5zOjI= -->
> Result with its quantifier: end-of-file on a pipe means "no data and no writer can ever add more", so the kernel returns 0 only when the buffer is empty *and* every descriptor for the write end, in every process that inherited or duplicated one, is closed. An empty buffer with a live writer blocks the reader instead. This is why the pipeline recipe closes both ends in the parent and the unused end in each child: one stray write end, even in the reader itself, makes it wait forever. A full buffer blocks the writer (the pipe never drops or overwrites data). A write with no reader left raises `SIGPIPE`, whose default action terminates the writer; if it is ignored, the write fails with `EPIPE`.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Descriptor tables, Pipeline recipe), Common pitfalls; CS:APP3e ch. 10 *System-Level I/O* (§10.9 *I/O Redirection*), ch. 12 *Concurrent Programming* (§12.1); Aula/class-11 deck, "Pipes: ls | wc -l" and "Signals a shell must know (x86-64 Linux numbers)"

Q: In an `sh61`-style shell, a conditional joins pipelines with `&&` and `||`, and the status comes from `waitpid` decoded with `WIFEXITED` and `WEXITSTATUS`. Which statement of the execution rules is correct and complete?
- A pipeline's status is that of its first failing command, or 0 if all succeed; `&&` runs its right side iff the left status is 0, and a child killed by a signal counts as 0, as it did not exit with an error
- A pipeline's status is that of its last command; `&&` runs its right side iff the left status is non-zero, `||` iff it is 0, and a child killed by a signal counts as failure, since `WIFEXITED` is false
- A pipeline's status is that of its last command; `&&` runs its right side iff the left status is 0, `||` iff it is non-zero, and a child killed by a signal counts as status 0, since `WEXITSTATUS` reads 0
- A pipeline's status is that of its last command; `&&` runs its right side iff the left exited with 0, `||` iff it did not, and a child killed by a signal counts as failure, since `WIFEXITED` is false
<!-- YW5zOjM= -->
> Result: the deck's rules are that a pipeline's status is its *last* command's, `&&` runs the right side iff the left exited with 0, and `||` iff it did not. The hypothesis hidden in "exited with 0" is `WIFEXITED(status)`: `WEXITSTATUS` is meaningful only when the child terminated normally. A child killed by a signal has `WIFEXITED` false (and `WIFSIGNALED` true), so it did not exit with 0 and counts as failure; reading `WEXITSTATUS` without the check would read bits that do not encode an exit code. The "first failing command" rule is what bash's `pipefail` option adds, not the default. Swapping the two operators reverses short-circuiting.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Reaping), Code patterns; CS:APP3e ch. 8 *Exceptional Control Flow* (§8.4.3 *Reaping Child Processes*); Aula/class-11 deck, "Structure of a shell (sh61-style)" and "execvp and waitpid"

## empirics

Q: A student's shell passes every test on their laptop, but the grader reports a job list that sometimes keeps a finished job. Which way of testing for this kind of bug is sound?
- Force each interleaving on purpose, with a short delay in the child before it exits or in the parent before `addjob`, and repeat each test many times; "always works" only shows that one order is likely
- Run the test suite once under a debugger with breakpoints in the handler; stepping through every line in order checks every interleaving the scheduler could choose, and so proves the code free of races
- Run the test suite again on the same laptop with output redirected to a file; if the results match the earlier run, the grader's failure came from its machine, since a shell is deterministic
- Add `printf` calls to the `SIGCHLD` handler and the main flow to log each step; the log shows the order the scheduler chose, and if the logs from ten runs agree the race cannot occur in practice
<!-- YW5zOjA= -->
> Method and threat: the scheduler decides whether parent or child runs first, and the course says ordering is never guaranteed; a race that "always works" on one machine only reflects the order that machine usually picks. Nondeterministic scheduling hides the bug, so the test must create the rare order on purpose: delay the child's exit to test one side and delay the parent's `addjob` to test the other, then repeat many runs (and under load). A debugger serialises execution and shows one order, not all of them. Logging with `printf` from a handler breaks async-signal safety, and agreeing logs from ten runs are the same sampling problem. The grader's reference traces compare output to a reference shell, which is the measurable target.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Races, Async-signal safety); CS:APP3e ch. 8 *Exceptional Control Flow* (§8.5.6 *Synchronizing Flows to Avoid Nasty Concurrency Bugs*); Aula/class-11 deck, "Pitfalls" and "Lab brief"

Q: A student wants to know how the cost of a `fork` + `exec` + `wait` round trip depends on the size of the parent. Which measurement plan matches the course's advice?
- Run the shell under `strace -c` once and read the time it reports for `fork`; `strace` measures each system call inside the kernel, so a single run with a small parent already gives the dependence on size
- Time many round trips with `clock_gettime` or `perf stat`, for a small parent and for one with a large mapped and touched buffer, repeat the runs, and expect the gap to come from page-table copying
- Time one round trip with `clock_gettime` for a small parent, then scale it by the ratio of the two parents' sizes; the cost of `fork` is linear in the bytes of data that it copies, so one run is enough
- Time many round trips with `clock_gettime` for a large parent only, as small parents fork too quickly to measure; compare the result with the published figures for the machine, which already include the size
<!-- YW5zOjE= -->
> Method: the deck gives no timings on purpose; it asks for `fork`+`exec`+`wait` round trips measured with `perf stat` or `clock_gettime`, for a small and a large parent, on your own machine. Many round trips per sample beat timer resolution, and repeated runs show the noise. The hypothesis under test is the cost model: with copy-on-write, `fork` copies page tables, not data, so its cost should grow with the parent's mapped memory, while `exec`'s cost shows up later as page faults. Scaling one run by size assumes the very linear model you want to test, and assumes data copying, which copy-on-write avoids. `strace` stops the process at every call, so its times are inflated, and published figures belong to other machines.
> Ref: rules/11_processes-signals-shell.md, Key concepts (fork); CS:APP3e ch. 8 *Exceptional Control Flow* (§8.4 *Process Control*), ch. 9 *Virtual Memory* (§9.8.2 *The fork Function Revisited*); Aula/class-11 deck, "Cost reasoning"
