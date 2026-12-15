# Unit 11 - Processes, signals and the shell

> **Class** - 11 (deck: Aula/class-11/class-11-processes-signals-shell.pdf; lab: Labs/lab-11-processes-signals-shell/)
> **Main book** - CS:APP3e §8.4 *Process Control* – §8.8 (§8.5 *Signals*, §8.6 *Nonlocal Jumps*), §10.8 *Sharing Files*, §10.9 *I/O Redirection*, §12.1 *Concurrent Programming with Processes*, §12.2 (I/O multiplexing)
> **Other refs** - Kerrisk *The Linux Programming Interface* Ch. 20–22 (signals), 24–28 (process creation, termination, monitoring children, program execution), 34 *Process Groups, Sessions, and Job Control*, 44 *Pipes and FIFOs*; Stevens & Rago *Advanced Programming in the UNIX Environment* 3e Ch. 7 *Process Environment*, Ch. 8 *Process Control*, Ch. 9 *Process Relationships*, Ch. 10 *Signals*; Tanenbaum & Bos *Modern Operating Systems* 4e §2.1 *Processes*; Arpaci-Dusseau *Operating Systems: Three Easy Pieces* Ch. 4 *The Abstraction: The Process*, Ch. 5 *Interlude: Process API*
> **Model course** - Harvard CS 61 Unit 4 (Process control), Pset 4 Shell `sh61` (https://cs61.seas.harvard.edu/site/2026/Shell/), Section 7 (process control exercises); CMU 15-213 *Exceptional Control Flow* lectures (§8.1–8.8) and Shell Lab (`tsh`)

---
## Learning goals

- Use `fork`, `execvp`, `waitpid`, `_exit` correctly; predict the outputs of fork trees; reap every child (no zombies).
- Build pipelines and redirections with `pipe`, `dup2`, `close`, and the file-descriptor table rules across `fork`/`exec`.
- Implement conditionals (`&&`, `||`), sequencing (`;`), background jobs (`&`) and `cd` in a shell.
- Manage process groups and foreground/background job control (`setpgid`, `tcsetpgrp`, `SIGINT`, `SIGTSTP`, `SIGCHLD`).
- Write async-signal-safe handlers and close races between handlers and the main flow with `sigprocmask` and `sigsuspend`.

## Key concepts

- **fork.** Returns twice: 0 in the child, the child's PID in the parent. The child gets a copy of the address space (copy-on-write, Unit 10) and of the descriptor table (sharing the open-file entries and their offsets).
- **exec.** Replaces the program image; returns only on error. Open descriptors survive unless `O_CLOEXEC`/`FD_CLOEXEC`.
- **Reaping.** A terminated child stays a zombie until the parent calls `wait`/`waitpid`; orphans are re-parented to `init`/a subreaper. `WIFEXITED`/`WEXITSTATUS` decode the status; `WNOHANG` polls.
- **Descriptor tables.** Per-process descriptor table → system-wide open-file table (offset, flags) → v-node table. `dup2(old, new)` makes `new` refer to the same open-file entry. A pipe's read end sees EOF only when **every** write-end descriptor is closed.
- **Pipeline recipe.** For `a | b`: `pipe(fd)`; fork `a` with `dup2(fd[1], 1)`; fork `b` with `dup2(fd[0], 0)`; close both ends in all three processes; wait for both.
- **Process groups and job control.** Each job is a process group; the terminal sends `SIGINT`/`SIGTSTP` to its foreground group. The shell puts each job in its own group (`setpgid(0, 0)` in the child and `setpgid(pid, pid)` in the parent, to avoid the race).
- **Signals.** Pending/blocked bit vectors per process; a signal type is not queued (one pending bit). Handlers run asynchronously, between any two instructions of the main flow.
- **Async-signal safety.** Call only async-signal-safe functions (`write`, `_exit`, `waitpid`, `sigprocmask`…), not `printf`/`malloc`; save and restore `errno`; share only `volatile sig_atomic_t` flags; block signals around shared data.
- **Races.** Classic: the child exits and `SIGCHLD` arrives before the parent records the job. Fix: block `SIGCHLD` before `fork`, add the job, then unblock; wait with `sigsuspend`, not a busy loop or `pause`.

## Common pitfalls

- Not closing unused pipe ends: the reader never sees EOF and the pipeline hangs.
- `printf` before `fork` with buffered stdout: the buffer is duplicated and printed twice.
- Calling `exit` instead of `_exit` in a child after a failed `exec` (runs atexit handlers and flushes the parent's buffers).
- Assuming one `SIGCHLD` per child: reap in a loop `while ((pid = waitpid(-1, &st, WNOHANG)) > 0)`.
- `cd` run in a child (it must change the shell's own working directory).
- Signals and job control are POSIX-only: these labs need Linux (WSL2 or a VM).

## Code patterns

```c
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/* Run "argv1 | argv2" and return the second command's exit status. */
int run_pipe(char *const a[], char *const b[]) {
    int fd[2];
    if (pipe(fd) < 0) return -1;
    pid_t p1 = fork();
    if (p1 == 0) { dup2(fd[1], STDOUT_FILENO); close(fd[0]); close(fd[1]); execvp(a[0], a); _exit(127); }
    pid_t p2 = fork();
    if (p2 == 0) { dup2(fd[0], STDIN_FILENO); close(fd[0]); close(fd[1]); execvp(b[0], b); _exit(127); }
    close(fd[0]); close(fd[1]);                       /* parent keeps no pipe ends */
    int st = 0;
    waitpid(p1, NULL, 0);
    waitpid(p2, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}
```

```c
#include <errno.h>
#include <signal.h>

static volatile sig_atomic_t child_done = 0;
static void on_sigchld(int sig) {
    (void)sig;
    int saved = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0) child_done = 1;
    errno = saved;
}
/* Main flow: block SIGCHLD, fork, record job, then wait race-free:
   sigset_t mask, prev; sigemptyset(&mask); sigaddset(&mask, SIGCHLD);
   sigprocmask(SIG_BLOCK, &mask, &prev);  ...fork, add job...
   while (!child_done) sigsuspend(&prev);
   sigprocmask(SIG_SETMASK, &prev, NULL);                                  */
```

## Self-check questions

1. How many times does `fork(); fork(); printf("x\n");` print, and how many with stdout redirected to a file and the `printf` before the forks?
2. Why must the parent close both pipe ends in `a | b`?
3. What does `dup2(fd, 1)` change in the three kernel tables?
4. Why does the shell call `setpgid` in both the parent and the child?
5. Which functions are async-signal-safe, and why is `printf` not?
6. Show the race between `fork` and `SIGCHLD` and how `sigprocmask` closes it.
7. Why can't a signal handler count how many children exited?
