---
quiz: "Class 11 — Processes, signals and the shell: concepts"
tags:
  foundations: "Foundations: process graphs and race-free waiting"
  proc: "fork, exec and reaping"
  fds: "Descriptors and redirection"
  shell: "Job control, builtins and testing"
---

## foundations

Q: A program prints `Start` and calls `fork`; each process then prints `!pid` (1 in the child, 0 in the parent). The child then prints `Child` and `Stop` and exits with status 2; the parent calls `waitpid` on it, prints the exit status `2`, then `Stop`. Each `printf` writes its line at once. Under the process-graph model, which statement about the possible outputs is correct?
- Exactly 1 order: `waitpid` makes the parent wait for the child, so the three child lines come right after `Start` and every parent line follows them
- Exactly 2 orders: either the parent or the child runs first after `fork`, and that process prints all of its lines before the other one starts
- Exactly 4 orders: program order and the `waitpid` edge fix every line but the parent's `0`, which may sit anywhere among the child's three lines
- Every interleaving of the two processes' lines is possible, since the scheduler is free after `fork` and `waitpid` only collects the exit status
<!-- YW5zOjI= -->
> Formal result: the possible outputs are exactly the topological sorts of the `printf` vertices of the process graph, whose edges are program order inside each process plus one edge from the child's `exit` to the parent's `waitpid`. Here `Start` precedes everything; the child's `1`, `Child`, `Stop` must precede the parent's `2` (the `waitpid` edge), and `2` precedes the final `Stop`. The only unconstrained vertex is the parent's `0`, printed *before* `waitpid`, so it can sit in any of 4 slots relative to the child's three lines. The tempting "one order" answer forgets that the parent prints `0` before it waits; "every interleaving" drops the `waitpid` edge, which is what makes the output almost deterministic.
> Ref: rules/11_processes-signals-shell.md, Learning goals, Key concepts (fork, Reaping); CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "Process graphs (CS:APP 8.4.2)" and "Worked example 3: answer and interpretation"

Q: A shell's `SIGCHLD` handler sets a `volatile sig_atomic_t` flag `fg_done`. The main flow, with `SIGCHLD` blocked and the old mask saved in `prev`, must sleep until the foreground job ends. Why is `while (!fg_done) sigsuspend(&prev);` correct where `while (!fg_done) pause();` with `SIGCHLD` unblocked is not?
- `sigsuspend` installs the mask `prev` and sleeps as one atomic step, so the signal cannot land between the test of the flag and the sleep and leave the process asleep for good
- `sigsuspend` makes the kernel queue every `SIGCHLD` that arrives while it sleeps, so a handler that reaps once per signal cannot miss a child, unlike `pause`, which drops them
- `sigsuspend` polls the flag inside the kernel at every timer tick, so it wakes as soon as the flag changes even if no signal arrives, unlike `pause`, which reacts to signals only
- `sigsuspend` blocks every signal except `SIGCHLD` while it sleeps, so Ctrl-C cannot cut the wait short, unlike `pause`, which any signal ends and which then reports `EINTR`
<!-- YW5zOjA= -->
> Condition: a check-then-sleep on a flag set by a handler is correct only if the check and the sleep are atomic with respect to the signal. With `pause`, the handler may run after `!fg_done` was tested true but before `pause` starts; the flag is then set, no further signal will come, and the process sleeps forever (a lost wake-up). Keeping `SIGCHLD` blocked during the test and letting `sigsuspend(&prev)` unblock it and sleep in one step closes that gap; a `SIGCHLD` that arrived earlier is pending and wakes it at once. A spin loop is correct but burns a core. `sigsuspend` does not make signals queue (one pending bit per type) and polls nothing.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Races), Code patterns; CS:APP3e §8.5 *Signals*; Aula/class-11 deck, "Waiting for a signal without a race"

## proc

Q: When does a call to `execvp` return to its caller?
- After the new program exits, returning its exit status
- At once, while the new program runs in a second thread
- After the new program loads, just before its main runs
- Only on error; on success the program is replaced
<!-- YW5zOjM= -->
> `exec` replaces the calling process's program (same PID), so on success there is no caller left to return to. A shell's child therefore follows `execvp` with `_exit(127)` for the failure case.
> Waiting for the program to finish is the parent's job with `waitpid`, not something `exec` does.
> Ref: rules/11_processes-signals-shell.md, Key concepts (exec); CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "execve and waitpid: definitions" and "Misconceptions"

Q: What is a zombie process?
- A child whose parent died first, now re-parented to `init` or a subreaper
- A child that has terminated but not yet been reaped with `wait` or `waitpid`
- A child stopped by SIGTSTP that waits in the background for a `fg` command
- A child whose `exec` failed and that keeps running as a copy of the shell
<!-- YW5zOjE= -->
> A terminated child keeps a PID and its exit status in the kernel until the parent reaps it; a long-running shell that never reaps accumulates zombies until `fork` fails.
> A child whose parent died first is an orphan, a different case: `init` adopts and reaps it.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Reaping); CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "Termination, zombies and orphans"

Q: A program calls `printf("x\n")` and then `fork()`, with stdout redirected to a file. Why does the file end up containing x twice?
- Output to a file is fully buffered, so x sits in a user buffer that `fork` duplicates
- The child re-executes main from the start, so it repeats every call made before `fork`
- Both processes share one file offset, so the kernel writes the same bytes to it twice
- The newline flushes the buffer in each process, and the kernel replays it after `fork`
<!-- YW5zOjA= -->
> Redirected to a file, stdout is fully buffered, so the newline does not flush it; `fork` copies the address space including that buffer, and both processes flush it at exit. The fix is `fflush(stdout)` before `fork`.
> On a terminal stdout is line buffered, so the same program prints x once; the child never re-runs code before `fork`.
> Ref: rules/11_processes-signals-shell.md, Common pitfalls; CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "Proposition: unflushed stdio buffers are duplicated"

## fds

Q: In terms of the kernel's descriptor tables, what does `dup2(fd, 1)` change?
- Descriptor 1 gets a fresh open-file entry for the same file, at offset zero
- The file behind `fd` is copied, and descriptor 1 points at the new copy
- Descriptor 1 now refers to the open-file entry of `fd`, sharing its offset
- Descriptor `fd` is closed and renumbered to 1 in the open-file table
<!-- YW5zOjI= -->
> Each process has a descriptor table pointing into the system-wide open-file table (offset, flags). `dup2(old, new)` closes `new` if open, then copies the pointer in slot `old` into slot `new`, raising the entry's reference count; this is how a shell redirects stdout.
> Opening the file again would create a separate entry with its own offset; `dup2` shares the existing one.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Descriptor tables); CS:APP3e §10.9 *I/O Redirection*; Aula/class-11 deck, "dup2(oldfd, newfd), step by step"

Q: A shell processes redirections left to right, turning `> f` into `open` plus `dup2(fd, 1)` and `2>&1` into `dup2(1, 2)`. Where do stdout and stderr go for `cmd 2>&1 > f`?
- Both go to `f` and share one offset, since `2>&1` makes descriptor 2 follow descriptor 1 wherever it is pointed later
- Both go to `f`, each through its own open-file entry and offset, so the stderr text overwrites the stdout text in the file
- Stdout goes to `f` and stderr is closed, since `dup2(1, 2)` freed slot 2 and `> f` then filled only slot 1 with the file
- Stdout goes to `f` and stderr to the terminal, since `dup2(1, 2)` copied slot 1 while it still pointed to the terminal
<!-- YW5zOjM= -->
> `dup2` copies the pointer slot 1 holds *at that moment*. In `2>&1 > f`, slot 2 copies slot 1 while it is still the terminal, and only afterwards does slot 1 move to `f`: stdout to the file, stderr to the terminal. The order of redirections is the order of `dup2` calls.
> The tempting "both to `f`" answer describes `> f 2>&1`, where slot 1 already points at the file when slot 2 copies it, so both share one entry and offset.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Descriptor tables); CS:APP3e §10.9 *I/O Redirection*; Aula/class-11 deck, "Worked example 5: the two table states" and "Redirection: cmd > out.txt"

## shell

Q: Why must a shell's `cd` builtin run in the shell process itself rather than in a forked child?
- Changing directory is not async-signal-safe, so a child cannot do it before exec
- The working directory is per-process, so a child's change dies with the child
- A child may change directory only once it has joined the foreground process group
- The kernel refuses a directory change from a process that has not yet called exec
<!-- YW5zOjE= -->
> Each process has its own current directory; a child that calls `chdir` changes only itself and then exits, leaving the shell where it was.
> Async-signal safety governs what a handler may call, not what a child may do after `fork`.
> Ref: rules/11_processes-signals-shell.md, Common pitfalls; CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "Structure of a full shell (sh61-style)" and "Pitfalls: process control"

Q: Why does a job-control shell call `setpgid` both in the parent and in the child right after `fork`?
- Either may run first, so doing it in both closes the race before the group is used
- The parent's call sets the process group and the child's call sets the session
- Only the child's call takes effect; the parent's call just records the job number
- Each call attaches one terminal stream to the group, input in one, output in other
<!-- YW5zOjA= -->
> After `fork` the scheduler may run either process first. If only the child set the group, the parent might call `tcsetpgrp` or signal the group before it exists; if only the parent did, the child might `exec` and read the terminal while still in the shell's group. `setpgid(0, 0)` in the child and `setpgid(pid, pid)` in the parent make the same request, so whichever runs first wins and the other is harmless.
> Both calls set the same thing, the process group; sessions are not involved.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Process groups and job control); Kerrisk *The Linux Programming Interface* Ch. 34 *Process Groups, Sessions, and Job Control*; Aula/class-11 deck, "Why setpgid is called twice"

Q: After running a test of a shell on Linux, which check reveals children that the shell forgot to reap?
- `ls -l /proc/<pid>/fd` on the shell, where each unreaped child shows up as an extra open descriptor
- `strace -c` on the shell, whose summary counts every `fork` that had no matching `execve` after it
- `ps -o pid,stat,cmd`, where a child that terminated but was never reaped shows the `Z` state
- `perf stat -e context-switches`, where every unreaped child adds one context switch per second
<!-- YW5zOjI= -->
> An unreaped child is a zombie, and `ps` shows it with state `Z`; the course's shell tests require no `Z` entries after each run.
> `/proc/<pid>/fd` is the check for a different bug, descriptor leaks such as an unclosed pipe end; a zombie holds a PID and an exit status, not a descriptor of the shell.
> Ref: rules/11_processes-signals-shell.md, Key concepts (Reaping); CS:APP3e §8.4 *Process Control*; Aula/class-11 deck, "Testing a shell (Linux; described)"
