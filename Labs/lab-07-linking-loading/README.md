# Lab 07 - Compilation, linking and loading

**Unit:** [rules/07_linking-loading.md](../../rules/07_linking-loading.md) · **Deck:** `Aula/class-07/class-07-linking-loading.pdf`

> **Origin: original lab, built on CS:APP 3e ch. 7 and Stevanovic *Advanced C and C++ Compiling*.** The CS:APP parts are ch. 7 *Linking*: §7.6 symbol resolution and static libraries, §7.7 relocation, §7.10–7.12 shared libraries, PIC, GOT and PLT, and §7.13 *Library Interpositioning*. The Stevanovic parts are ch. 2 *Simple Program Lifetime Stages*, 5 *Working with Static Libraries*, 6 and 8 *Designing Dynamic Libraries* (ch. 8 covers lazy binding), 7 *Locating the Libraries* (`LD_PRELOAD`), 9 *Handling Duplicate Symbols When Linking In Dynamic Libraries* and 12 *Linux Toolbox*.
>
> This lab mirrors no course. None of the verified model courses has a public graded linking lab: Harvard CS 61, CMU 15-213, Brown CSCI 0300, MIT 6.172, Princeton COS 217, Cornell CS 3410, Stanford CS107 and Columbia W4995. CMU teaches CS:APP ch. 7 in lecture only. The learner approved an original lab on 2026-12-11.

## Goal

Watch the linker and the loader do the work of ch. 7 on code you build yourself:

- static versus shared libraries from one source;
- symbols and relocation entries read with the tools;
- the duplicate-symbol rules under today's `gcc` defaults;
- the measured cost of lazy versus eager binding;
- the three interpositioning methods, compared on one program.

## Setup

The reference platform is **Linux x86-64**: WSL2 Ubuntu or a VM with `gcc`, binutils, `make` and `python3`. `perf` or `hyperfine` is optional. Most tasks also run on Windows under MSYS2 MinGW-w64. There the objects are PE/COFF, not ELF, so read the PE notes in each task.

| Task | Linux / WSL2 | Windows (MSYS2, `mingw32-make`) |
|---|---|---|
| 1 Two libraries | `make all` | `mingw32-make all` (builds a `.dll`) |
| 2 Look inside | `make inspect` (`readelf`, `objdump -R`, PLT) | `mingw32-make inspect` (`objdump -p`, import stub) |
| 3 Duplicate-symbol puzzle | `make puzzle` | `mingw32-make puzzle` |
| 4 Lazy vs eager binding | `make bind` | **Linux only**: PE has no lazy binding of ordinary imports |
| 5a–b Compile- and link-time interposition | `make interpose` | `mingw32-make interpose` |
| 5c Run-time interposition | `make interpose-rt` | **Linux only**: `LD_PRELOAD`, `dlsym(RTLD_NEXT, ...)` |

On Windows, put `D:\Programas\msys64\mingw64\bin;D:\Programas\msys64\usr\bin` first on `PATH` in PowerShell. Git Bash's own `mingw64` breaks `gcc`. All outputs go to `build/`, which git ignores.

**Starter files**

| File | Role |
|---|---|
| `vector.h` | header of the CS:APP §7.6.2 `libvector` example, with an `extern "C"` guard |
| `addvec.c`, `multvec.c` | the two library members; each also defines a call counter |
| `main2.c` | the program; it calls `addvec` only |
| `puzzle/main.c`, `bump.c`, `reset.c`, `extra.c` | the duplicate-symbol puzzle; `extra.c` goes into `libextra.a` |
| `bind/gen.py` | generator for Task 4: a library with `N` functions, plus `call_all.c` and `call_one.c` |
| `interpose/prog.c` | the program to instrument; it leaks one block on purpose |
| `interpose/malloc.h`, `mymalloc_ct.c`, `mymalloc_lt.c`, `mymalloc_rt.c` | wrappers that pass every call through; completing them is Task 5 |
| `Makefile` | one target per task |

## Tasks

1. **One source, two libraries.**
   - `make all` builds the static archive `libvector.a` from `addvec.o` and `multvec.o`. It builds the shared `libvector.so` (Windows: `libvector.dll`) from the same sources compiled with `-fPIC`. It links `main2.o` against each library to make `prog_s` and `prog_d`.
   - Explain why the archive needs no `-fPIC` and the shared library does (CS:APP §7.12).
2. **Look inside** (`make inspect`).
   - (a) Make a table of every relocation entry in `main2.o`, from `objdump -dr`: offset, type and symbol.
   - (b) Take the `call addvec` in `prog_s`. Compute by hand the 4-byte value that the linker wrote, using CS:APP Fig. 7.10 and the addresses from `nm prog_s` / `objdump -d prog_s`. Compare it with the bytes in the disassembly.
   - (c) Show that `prog_s` contains `addvec` but not `multvec`, and explain why with the archive algorithm of §7.6.3.
   - (d) Linux: in `prog_d`, find the PLT stub of `addvec` (`.plt` or `.plt.sec`) and its `R_X86_64_JUMP_SLOT` entry (`objdump -R`). Find the dynamic relocation type that `addcnt` gets in `prog_d` and in `libvector.so` (`objdump -R` on both), then explain the difference. Hint: a PIE executable uses a copy relocation. Windows: `objdump -p` lists the imports from `libvector.dll`, and `addvec` in `prog_d.exe` is the stub `jmp *__imp_addvec(%rip)`. Say which part of the ELF machinery this plays, and why it needs no resolver.
3. **Duplicate-symbol puzzle.**
   - Before running anything, write down for each configuration whether it links and, if it does, what it prints:
     1. the default flags;
     2. `-fcommon`;
     3. `-fcommon` with `libextra.a` added;
     4. `-fcommon -DUSE_EXTRA` with `libextra.a`.
   - Then run `make puzzle`. Explain every result with the rules of CS:APP §7.6.1, the `-fno-common` default of GCC 10, local `static` symbols and the archive algorithm.
4. **Lazy versus eager binding** (Linux).
   - `make bind N=5000` generates `libmany.so`, which has 5,000 functions. It links two programs against it, each twice: `-Wl,-z,lazy` and `-Wl,-z,now`. `call_all` calls every function once; `call_one` references every function but, run without arguments, calls only `f0` (the other calls sit behind an `argc` test, so they stay in the binary).
   - Confirm with `readelf -d` that only the `_now` binaries carry `BIND_NOW`. Some distributions link with `-z now` by default, which is why the Makefile states the flag explicitly.
   - Measure:
     - (a) `LD_DEBUG=statistics ./build/bind/call_one_lazy`, and the same for the other three binaries. Record the number of relocations and the relocation time.
     - (b) Wall time of each binary over at least 200 runs: `perf stat -r 200 ./build/bind/call_one_lazy`, or `hyperfine -N --warmup 20`.
     - (c) Run `LD_BIND_NOW=1 ./build/bind/call_one_lazy` and compare it with `call_one_now`.
   - Explain the results with the PLT/GOT walk-through of CS:APP §7.12.
5. **Interpositioning.** Complete the three wrapper files. Each version must count the `malloc` and `free` calls and the bytes still allocated at exit, and print one line at exit:

   ```
   <method>: malloc=<n> free=<n> outstanding=<bytes>
   ```

   `free` receives no size, so keep a small table of live (pointer, size) pairs. A `free` of a pointer you never saw allocated must not crash the program: count it.
   - (a) Compile time: `mymalloc_ct.c`. `prog.c` includes `<malloc.h>`, and `-I interpose` swaps in the macros.
   - (b) Link time: `mymalloc_lt.c`, linked with `-Wl,--wrap,malloc -Wl,--wrap,free`.
   - (c) Run time (Linux): `mymalloc_rt.c` with `LD_PRELOAD`. Do not call `printf` inside the wrappers: print the report from a destructor with `write(2)`.
   - (d) Rebuild `prog.o` with `-O2` instead of `-O0` and rerun (b). Explain the new counts; `gcc -O2 -S interpose/prog.c` shows why.

## Measurable targets

- **Task 1:**
  - both programs print `z = [4 6], addcnt = 1`;
  - `nm prog_s` lists `addvec` and `addcnt` but no `multvec`;
  - `prog_d` imports `addvec` from `libvector`: Linux `readelf -d` shows `NEEDED libvector.so`; Windows `objdump -p` shows `DLL Name: libvector.dll`.
- **Task 2:**
  - every relocation entry of `main2.o` is listed;
  - your hand-computed value for the `addvec` call **equals** the 4 bytes in the disassembly of `prog_s`, with the arithmetic shown;
  - (d) answered for your platform.
- **Task 3:** your predictions match all 4 configurations. For any miss, write a one-line explanation of what you got wrong.
- **Task 4:**
  - a table with 4 rows (the four binaries) and three columns: relocations processed, relocation time, and median wall time with its spread over at least 200 runs;
  - the ratio `call_one_now / call_one_lazy` of the median times. Expect it to be above 1: eager binding resolves all 5,000 referenced symbols at load time, while the lazy binary resolves only `f0`, the one it calls;
  - the ratio `call_all_now / call_all_lazy`. Expect it near 1;
  - repeat at `N=500` and `N=20000` to show how the gap grows with `N`.
- **Task 5:** one report line per method, with every count explained down to the caller that made the call.
  - Without `-O2`, (a) gives `malloc=3 free=3 outstanding=100`: the leaked 100-byte block. The extra `free` is of `strdup`'s pointer, which was allocated inside the C library.
  - On Linux, expect (b) to report the same 3/3. Expect (c) to report more: run-time interposition also sees the `malloc` inside `strdup` and the C library's own allocations, such as the `stdout` buffer. The `strdup` pointer's `free` is then no longer unknown.
  - On Windows (reference run below), (b) reports 2 more `malloc`s than (a). The MinGW start-up code is statically linked and copies `argv` with 1 + `argc` `malloc` calls. Rerun with 3 arguments and check that the count rises by 3.
  - (d): explain why the link-time counts drop at `-O2`.

## Deliverable

Your completed `interpose/mymalloc_*.c`, plus `RESULTS.md` with:

- the relocation table and the hand computation of Task 2;
- the Task 3 predictions next to the observed results;
- the Task 4 table: CPU, distribution, `gcc` and glibc versions (`ldd --version`), and median and spread for each binary;
- the Task 5 report lines with the explanation of each count.

## Checked on this machine (2026-12-11, Windows 11, MSYS2 MinGW-w64 gcc 15.2.0, GNU Make 4.4.1 as `mingw32-make`)

- **`mingw32-make all inspect puzzle interpose`** runs without errors.
- **Task 1:** both programs print `z = [4 6], addcnt = 1`. `prog_s` defines `addvec` and `addcnt` but not `multvec`. `objdump -p prog_d.exe` lists `DLL Name: libvector.dll`, importing `addcnt` and `addvec`. `addvec` in `prog_d.exe` disassembles to `jmp *0x6b7a(%rip)  # <__imp_addvec>`.
- **Task 3:**
  - configuration 1 fails: `multiple definition of 'count'`, `bump.c` against `main.c`;
  - configurations 2 and 3 link and print `3` then `3`;
  - configuration 4 fails: `multiple definition of 'count'`, `libextra.a(extra.o)` against `main.c`.
- **Task 4:** I ran `bind/gen.py 5000` and built the generated sources as a DLL on Windows. `call_all` printed `12502500` and `call_one` printed `1`, the checksums `gen.py` predicts. The measurements themselves need Linux and were **not run here**.
- **Task 5:**
  - The starter wrappers build and run, and the program prints `hello`.
  - A reference solution, kept outside the repo, printed:
    - (a) `compile-time: malloc=3 free=3 outstanding=100 unknown_free=1`;
    - (b) `link-time: malloc=5 free=3 outstanding=185 unknown_free=1`, where the extra 85 bytes are MinGW's copy of `argv`;
    - (b) with 3 arguments: `malloc=8`;
    - (d) at `-O2`, `link-time: malloc=2 free=1`, because `gcc -O2 -S` keeps only the calls to `strdup`, `puts` and `free`.
  - `mymalloc_rt.c` passes `gcc -fsyntax-only` against a stub `dlfcn.h`. Building and running it needs Linux and was **not run here**.
- **Not checked here:** the ELF parts of Task 2 (`readelf`, `objdump -R`, PLT), all of Task 4, and Task 5c. This machine has no Linux distribution under WSL. Run them in WSL2 Ubuntu or a VM.

## Readings

- CS:APP 3e ch. 7, especially §7.6–7.7, §7.10–7.13 and Homework Problems 7.6–7.12 (done in list L07).
- Stevanovic ch. 2, 5–9, 12.
- Zhirkov ch. 5, 15.
- van der Linden ch. 5.
- Kerrisk *TLPI* ch. 41–42.
- The glibc manual, *Replacing malloc*.
- Scott *Professional CMake* ch. 16, 20.
