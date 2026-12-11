# C and C++ through Computer Systems

Self-study project for learning C (C17) and modern C++ (C++20) in depth by following them down to the machine: data representation, x86-64 assembly, the C++ object model, linking, caches, allocators, the kernel and virtual memory, processes and I/O, threads and the memory model, and performance engineering with SIMD. The spine is Harvard CS 61 (Fall 2026) on CS:APP3e, with C++ from Columbia W4995, labs from CMU 15-213/CS:APP, and performance from MIT 6.172. Code: C17 + C++20 with gcc/g++ and CMake.

Course page and model courses: [Aula/COURSE.md](Aula/COURSE.md). Programme, unit × book map, bibliography and missing books: [rules/99_course_program.md](rules/99_course_program.md). Books found / missing: `Livros/BOOKS.md` (local, gitignored).

## Structure

| Dir | Purpose |
|---|---|
| `Aula/` | `COURSE.md`; `_preamble.tex`; one Beamer deck per unit in `class-NN/` (`.tex` + compiled `.pdf`) |
| `Labs/` | `CMakeLists.txt` (C17/C++20, warnings, `-DSANITIZE=ON`), `README.md` (index, environment), `lab-NN-<slug>/README.md` |
| `Listas/` | exercise lists; `lista-exam.tex` (LaTeX template, `\ifsolucoes` toggles blank list vs. key + rubric) |
| `Livros/` | textbooks + `BOOKS.md` (gitignored) |
| `Monitoria/` | tutorial material |
| `Simulados/` | quiz MD files for `quiz.html` |
| `Resolucao/` | generated solutions |
| `Leituras/` | chapter extracts and `/speechify` narrations |
| `Map/` | Obsidian maps: `class-plan.md`, `books-index.md`, `study-guide.md` |
| `NotebookLM/` | prompts in `slides/`, `audio/`, `video/`; upload-ready originals in `sources/` (gitignored) |
| `Videos/` | one subdir per `/explainer` video (created on first use) |
| `rules/` | `00_` assessment style, `01_`–`16_` unit rules, `99_` course programme; the rest are governance packs |
| `.agent/` | `plans/` (written before non-trivial changes), `notes/` (syllabus research, book TOC check) |
| `tools/` | governance tooling: `sync_rules.py`, `token_report.py` |

## Units

01 toolchain and abstract machine · 02 bits, integers, floats · 03 memory, pointers, UB · 04 C++ object model and RAII · 05 x86-64 basics · 06 procedures, stack, security · 07 linking and loading · 08 caches · 09 malloc · 10 kernel and virtual memory · 11 processes, signals, shell · 12 system I/O · 13 C++ templates and the STL · 14 concurrency · 15 memory model and atomics · 16 performance and SIMD (capstone). Plan: [Map/class-plan.md](Map/class-plan.md).

## Commands

| Command | Example |
|---|---|
| `/convert` | `/convert Leituras/` — PDFs and handouts to Markdown |
| `/summarize` | `/summarize Aula/class-08/` |
| `/list-exercises` | `/list-exercises Listas/` |
| `/solution` | `/solution Listas/lista-L09.md` |
| `/exam-gen` | `/exam-gen strict aliasing, struct padding, sanitizers` — exam-style list + key & rubric (LaTeX); asks depth and level first |
| `/exam-grade` | `/exam-grade Listas/lista-L09.tex Resolucao/my-answers.pdf` |
| `/exercise-plan` | `/exercise-plan cache address split, blocking` — real book exercises (number + page), weighted by subtopic |
| `/quiz-gen` | `/quiz-gen rules/15_memory-model-atomics.md` |
| `/quiz-analyze` | `/quiz-analyze <paste results>` |
| `/notes` | `/notes 10` — dense study notes for one unit |
| `/study-map` | `/study-map .` |
| `/notebooklm` | `/notebooklm Aula/` — slide, audio and video prompts |
| `/speechify` | `/speechify rules/11_processes-signals-shell.md` (`--split`, `--short`) |
| `/intake` | `/intake Listas/cs61-test3.pdf` — front door for new material; asks once what to derive |
| `/explainer` | `/explainer x86-64 four-level page-table walk` — narrated Manim video; needs `SPEECHIFY_API_KEY` in `.env` |
| `/manim-kit` | `/manim-kit .` — shared drawing layer from `../Video explainer` |
| `/companion` | `/companion set-associative cache (S, E, B)` — interactive page for one model, only on request |

`/lab`, `/lab-init`, `/lab-data` build **Python/Jupyter** notebooks; they are not used for this course. The labs are C/C++ in [Labs/](Labs/README.md).

## Building the labs

```bash
cmake -S Labs -B Labs/build            # add -G "MinGW Makefiles" on Windows, -DSANITIZE=ON on Linux
cmake --build Labs/build
```

On Windows, put `D:\Programas\msys64\mingw64\bin` first on PATH (PowerShell or the MSYS2 MINGW64 shell, not Git Bash) and use the CMake bundled with Visual Studio if `cmake` is not on PATH; details in `Labs/README.md`.

**Linux-only labs: 02, 03, 05, 06, 07, 08, 09, 10, 11, 12, 14** (ELF binaries such as the bomb and attack targets, POSIX processes and signals, `LD_PRELOAD`, WeensyOS on QEMU, valgrind, sanitizers), plus CS 61 Pset 0 and the CMU C Programming Lab in 01, the TSan/OpenCilk parts of 15 and the `perf` parts of 16. Use **WSL2** (Ubuntu), a Linux VM, or the CS 61 Docker image. MinGW gcc has no ASan/UBSan/TSan runtime. Native Windows covers lab 01's skeleton, 04, 13 and the plain C++ kernels of 15–16.

## Quizzes

1. `cd` into this directory
2. `python -m http.server`
3. Open `http://localhost:8000/quiz.html`
4. Pick a quiz MD file from `Simulados/`

## Obsidian

Open the project root as a vault; `Map/` holds the wiki-linked cross references.

## NotebookLM

1. In NotebookLM, confirm **Settings → Output language = English** (prompts never carry a language line).
2. Upload everything in `NotebookLM/sources/`.
3. Run `/notebooklm Aula/` to generate prompts.
4. Open each prompt file → Ctrl+A → Ctrl+C → paste into NotebookLM.

## Missing books

Six titles would improve the course (Drepper's memory paper, Bakhvalov's performance book, *CCiA* 2e, *Hacker's Delight*, *OSTEP*, Agner Fog manuals 4–5); four are free. Table with links: [rules/99_course_program.md](rules/99_course_program.md#missing-books-that-would-improve-the-course).
