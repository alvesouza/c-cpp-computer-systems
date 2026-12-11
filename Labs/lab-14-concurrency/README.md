# Lab 14 - Concurrency I: threads and synchronization

**Unit:** [rules/14_concurrency.md](../../rules/14_concurrency.md) · **Deck:** `Aula/class-14/class-14-concurrency.pdf`

## Mirrors (real public labs)

- Harvard CS 61 **Pset 6 Flockchain** (thread-safe `io61` with byte-range locks): https://cs61.seas.harvard.edu/site/2026/Flockchain/
- Brown CSCI 0300 **Project 5A Concurrent Store** (fine-grained locking): https://cs.brown.edu/courses/csci0300/s26/schedule/
- Alternatives: Cornell CS 3410 **A10 Concurrent Hash Table** (https://www.cs.cornell.edu/courses/cs3410/2026fa/); capstone option CMU **Proxy Lab** (http://csapp.cs.cmu.edu/3e/labs.html).

## Setup

Linux (WSL2/VM) or the CS 61 Docker image. ThreadSanitizer (`-fsanitize=thread`) is not available with MinGW gcc.

## Tasks

1. Make `io61` thread-safe, then add byte-range locks (`io61_try_lock`, `io61_lock`, `io61_unlock` or the names the handout uses) with blocking waits on condition variables.
2. Argue deadlock freedom of your locking order in writing.
3. Run every test under TSan.
4. Measure throughput of the handout's multi-threaded test at 1, 2, 4 and 8 threads with a coarse lock and with your fine-grained version.

## Measurable target

- **Every provided test passes**, and TSan reports **0 data races** on all of them.
- Throughput table (ops/s, median of 5 runs) at 1/2/4/8 threads for coarse vs fine-grained; report the speedup ratio fine/coarse at each thread count.
- Depends on: core count (record `nproc`), WSL2 vs native.

## Deliverable

Code, TSan logs, `RESULTS.md` with the deadlock argument and the throughput table.

## Readings

CS:APP3e ch. 12; Williams *C++ Concurrency in Action* 1e ch. 2–4, 6; Stroustrup *Tour* 2e ch. 15; Meyers *EMC++* Items 35–39; Kerrisk *TLPI* ch. 29–33, 55; Tanenbaum & Bos *MOS* 4e §2.3, §2.5, ch. 6.
