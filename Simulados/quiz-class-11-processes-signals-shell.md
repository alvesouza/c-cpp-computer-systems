---
quiz: "Class 11 — Processes, signals and the shell: concepts"
tags:
  proc: "fork, exec and reaping"
  fds: "Descriptors, redirection and pipes"
  signals: "Signals, job control and races"
---

## proc

Q: What does `fork` return, and to whom?
- 0 in the child, and the child's PID in the parent
- The child's PID in the child, and 0 in the parent
- The parent's PID in the child, and 0 in the parent
- 0 in both, which then call `getpid` to tell apart
<!-- YW5zOjA= -->
> `fork` returns twice: the child sees 0 and the parent sees the child's PID, which is how each side knows its role and how the parent can later `waitpid` on that child.
> Swapping the two values is the usual slip; the child can always learn its own PID with `getpid`, so 0 is enough for it.
> Ref: rules/11_processes-signals-shell.md, Key concepts; CS:APP3e §8.4 *Process Control*

Q: When does a call to `execvp` return to its caller?
- After the new program exits, returning its exit status
- At once, while the new program runs in a second thread
- Only on error; on success the program is replaced
- After the new program loads, just before its main runs
<!-- YW5zOjI= -->
> `exec` replaces the calling process's program, so on success there is no caller left to return to. A shell's child therefore follows `execvp` with `_exit(127)` for the failure case.
> Waiting for the program to finish is the parent's job with `waitpid`, not something `exec` does.
> Ref: rules/11_processes-signals-shell.md, Key concepts; CS:APP3e §8.4 *Process Control*

Q: What is a zombie process?
- A child whose parent died first, now re-parented to `init` or a subreaper
- A child that has terminated but not yet been reaped with `wait` or `waitpid`
- A child stopped by SIGTSTP that waits in the background for a `fg` command
- A child whose `exec` failed and that keeps running as a copy of the shell
<!-- YW5zOjE= -->
> A terminated child keeps its process-table entry (exit status) until the parent reaps it; a shell must reap every child to avoid accumulating zombies.
> A child whose parent died first is an orphan, a different case: `init` adopts and reaps it.
> Ref: rules/11_processes-signals-shell.md, Key concepts; CS:APP3e §8.4 *Process Control*

Q: A program calls `printf("x\n")` and then `fork()`, with stdout redirected to a file. Why does the file end up containing x twice?
- The child re-executes main from the start, so it repeats every call made before `fork`
- Both processes share one file offset, so the kernel writes the same bytes to it twice
- The newline flushes the buffer in each process, and the kernel replays it after `fork`
- Output to a file is fully buffered, so x sits in a user buffer that `fork` duplicates
<!-- YW5zOjM= -->
> Redirected to a file, stdout is fully buffered, so the newline does not flush it; `fork` copies the address space including that buffer, and both processes flush it at exit.
> On a terminal stdout is line buffered, so the same program prints x once; the child never re-runs code before `fork`.
> Ref: rules/11_processes-signals-shell.md, Common pitfalls; CS:APP3e §8.4 *Process Control*

## fds

Q: In terms of the kernel's descriptor tables, what does `dup2(fd, 1)` change?
- Descriptor 1 gets a fresh open-file entry for the same file, at offset zero
- Descriptor 1 now refers to the open-file entry of `fd`, sharing its offset
- The file behind `fd` is copied, and descriptor 1 points at the new copy
- Descriptor `fd` is closed and renumbered to 1 in the open-file table
<!-- YW5zOjE= -->
> Each process has a descriptor table pointing into the system-wide open-file table (offset, flags). `dup2(old, new)` makes `new` point to the same entry as `old`, which is how a shell redirects stdout.
> Opening the file again would create a separate entry with its own offset; `dup2` shares the existing one.
> Ref: rules/11_processes-signals-shell.md, Key concepts; CS:APP3e §10.8 *Sharing Files*, §10.9 *I/O Redirection*

Q: A shell runs `a | b` but the parent forgets to close the write end of the pipe. What happens?
- `b` never sees EOF, since a write-end descriptor stays open, so it hangs
- `a` gets SIGPIPE at once, since the parent holds a second write descriptor
- `b` reads the data twice, once from `a` and once from the parent's copy
- Nothing changes, since the kernel closes unused pipe ends when `a` exits
<!-- YW5zOjA= -->
> A pipe's read end reports EOF only when every write-end descriptor is closed; the parent's copy keeps the pipe open after `a` finishes, so `b` waits forever.
> SIGPIPE goes to a writer when no reader remains, which is the opposite situation.
> Ref: rules/11_processes-signals-shell.md, Key concepts and Common pitfalls; CS:APP3e §10.9 *I/O Redirection*

Q: Why must a shell's `cd` builtin run in the shell process itself rather than in a forked child?
- Changing directory is not async-signal-safe, so a child cannot do it before exec
- A child may change directory only once it has joined the foreground process group
- The kernel refuses a directory change from a process that has not yet called exec
- The working directory is per-process, so a child's change dies with the child
<!-- YW5zOjM= -->
> Each process has its own current directory; a child that calls `chdir` changes only itself and then exits, leaving the shell where it was.
> Async-signal safety governs what a handler may call, not what a child may do after `fork`.
> Ref: rules/11_processes-signals-shell.md, Common pitfalls; CS:APP3e §8.4 *Process Control*

## signals

Q: Why does a job-control shell call `setpgid` both in the parent and in the child right after `fork`?
- The parent's call sets the process group and the child's call sets the session
- Only the child's call takes effect; the parent's call just records the job number
- Either may run first, so doing it in both closes the race before the group is used
- Each call attaches one terminal stream to the group, input in one, output in other
<!-- YW5zOjI= -->
> After `fork` the scheduler may run either process first. If only one side set the group, the other might act on it (for example `tcsetpgrp` or a signal) before it exists; calling `setpgid(0, 0)` in the child and `setpgid(pid, pid)` in the parent removes that window.
> Both calls set the same thing, the process group; sessions are not involved.
> Ref: rules/11_processes-signals-shell.md, Key concepts; Kerrisk *The Linux Programming Interface* ch. 34 *Process Groups, Sessions, and Job Control*

Q: Why should a signal handler not call `printf`?
- It is not async-signal-safe: the handler may interrupt it mid-update of its buffer
- It is too slow: the kernel kills any handler that runs longer than one timer tick
- It writes to stdout, which the kernel closes while a signal handler is running
- It allocates on the heap, which the kernel unmaps while a signal is pending
<!-- YW5zOjA= -->
> A handler can run between any two instructions of the main flow, possibly inside `printf` itself; re-entering it corrupts its buffer or deadlocks on its lock. Use `write`, save and restore `errno`, and share only `volatile sig_atomic_t` flags.
> Handlers have no time limit; the problem is re-entrancy, not speed.
> Ref: rules/11_processes-signals-shell.md, Key concepts; CS:APP3e §8.5 *Signals*

Q: A shell's SIGCHLD handler calls `waitpid` exactly once per invocation, and three children exit almost at the same moment. What goes wrong?
- Each exit queues its own SIGCHLD, so the handler runs three times and reaps extra
- The handler runs once per child, but `waitpid` blocks until all three have exited
- The kernel merges the three exit statuses, so the shell reports the wrong exit code
- Signals are not queued: one pending bit may stand for several exits, so zombies stay
<!-- YW5zOjM= -->
> A signal type has one pending bit, so several SIGCHLDs arriving while one is pending collapse into one; the handler must reap in a loop: `while ((pid = waitpid(-1, &st, WNOHANG)) > 0)`.
> This is also why a handler cannot count how many children exited.
> Ref: rules/11_processes-signals-shell.md, Key concepts and Common pitfalls; CS:APP3e §8.5 *Signals*
