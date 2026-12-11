# Lab 11 - Processes, signals and the shell

**Unit:** [rules/11_processes-signals-shell.md](../../rules/11_processes-signals-shell.md) · **Deck:** `Aula/class-11/class-11-processes-signals-shell.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 4 Shell** (`sh61`: commands, `;`, `&&`/`||`, pipes, background jobs, redirections, `cd`; parts 4a/4b): https://cs61.seas.harvard.edu/site/2026/Shell/
- CMU / CS:APP **Shell Lab** (`tsh`: job control and signal handling), self-study handout: http://csapp.cs.cmu.edu/3e/labs.html
- Short alternative: Cornell CS 3410 **A9 Subprocess** (https://www.cs.cornell.edu/courses/cs3410/2026fa/).

## Setup

Linux (WSL2/VM) or the CS 61 Docker image: `fork`, `exec`, signals and terminal job control are POSIX.

## Tasks

1. `sh61`: parse and run command lists, conditionals, pipelines, redirections, background jobs, `cd`, with every child reaped.
2. `tsh`: `jobs`, `bg`, `fg`, `SIGINT`/`SIGTSTP` forwarding to the foreground process group, `SIGCHLD` reaping with async-signal-safe handlers.
3. Show, in a 10-line program, the `fork`/`SIGCHLD` race and its fix with `sigprocmask` + `sigsuspend`.
4. Check for descriptor leaks: `ls -l /proc/<pid>/fd` of a long pipeline.

## Measurable target

- `sh61`: **every provided test passes** (record the handout's test command and count).
- `tsh`: output **identical to `tshref`** on every trace file shipped with the handout (compare `make testNN` with `make rtestNN`, ignoring PIDs).
- 0 zombie processes after each test run (`ps -o stat` shows no `Z`).

## Deliverable

`sh61.cc`, `tsh.c`, the race demo, `RESULTS.md` with test counts and trace diffs.

## Readings

CS:APP3e §8.4–8.8, §10.8–10.9, §12.1–12.2; Kerrisk *TLPI* ch. 20–28, 34, 44; Stevens & Rago *APUE* 3e ch. 7–10.
