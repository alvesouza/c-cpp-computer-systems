# Assessment style — lists, mock exams and grading (C and C++ through Computer Systems)

Specification of the style of this course's exercise lists and mock exams. Single source of truth for `/exam-gen` (list + answer key) and `/exam-grade` (grading a learner's solution). Paired with the template `Listas/lista-exam.tex` (shared template: set `\disciplina` to "C and C++ through Computer Systems" and `\listatema` to the list's topic; its printed labels are Portuguese and the macro names below are its identifiers). Adapted on 2026-12-11 from the shared MPE style guide to a systems-programming course: the anatomy (blocks, objective + discursive, rubric, `Ref:`) is unchanged; scenarios, question types, references and checks are specific to this course. The model is the exam style of Harvard CS 61 (Tests 1–5 and the 2025 Final, public with solutions) and CMU 15-213.

## 1. Document structure

- Organised in **thematic blocks** (1 to 4). Each block maps to a set of units (`rules/01_`–`16_`) and is worth a point total (full mock exam: 4 blocks × 25 = 100 pts; a topic list: 1–2 blocks).
- Each block typically has **two questions**:
  - **Objective question** (10 pts): items **a) and b)** multiple choice (3 pts each, 4–5 options, no penalty for wrong answers) + items **c) and d)** **True/False** (2 pts each).
  - **Discursive question** (15 pts): one scenario with code, a memory diagram, an assembly listing or a trace, plus sub-items **a), b), c)** (5 pts each), with a "Resolução:" space (`\resolespaco`).
- In an **exercise list** the size is flexible (the learner picks the scope); keep the same question anatomy.

### True/False rule (always on the cover/instructions)
Score of the T/F items $=\max\{0,\ \text{correct}-\text{wrong}/2\}\times$ item value. Blank items do not count as wrong.

## 2. Question taxonomy

- **Multiple choice (a, b):** predict an output, a value, a size/offset, a register content, a miss count, or name the mechanism. 4–5 options. Plausible distractors of the **same length** as the key, built from real mistakes: signed vs unsigned comparison, `-O0` vs `-O2` reasoning, forgetting padding, off-by-one in the frame layout, confusing tag/set bits, assuming SC on x86.
- **True/False (c, d):** test false converses and conceptual traps ("signed overflow wraps on x86, so it is defined in C" is F; "a data race on a `bool` is UB" is T; "ASan proves the absence of heap overflows" is F; "acquire/release gives a single total order" is F). One statement per item, unambiguous.
- **Discursive (a, b, c):** rising progression — read/trace (what does this code/assembly do, draw the memory or the stack) → reason/derive (why, under which rule of the abstract machine or the hardware) → fix/design/measure (rewrite the code, choose the data structure, predict the effect of a change and how to measure it). Each sub-item tests a distinct aspect of the same scenario.
- **Item kinds specific to this course:** "what does this print" (with the exact compiler flags stated); "is this UB, and what may the optimiser do"; "translate this assembly to C"; "fill in the stack frame / page-table walk / cache state"; "find the race and give an interleaving"; "which syscalls does this make, and how many"; "compute the miss count / CPE / speedup".

## 3. Context (the style's signature)

- **Every** question is anchored in a plausible, concrete systems scenario: a real program or component (a shell, an allocator, a stdio layer, a key-value store, a game loop, a network proxy, a kernel), a real tool (gdb, ASan, `perf`, Compiler Explorer) or a real incident type (a CVE-style buffer overflow, a lost update in a counter, a slow loop over a linked list). The context is the shell; the core is the course's model.
- State the platform: **x86-64 Linux, System V ABI, LP64, gcc or clang with the flags given**, unless the question is about a different platform (then say so: Windows LLP64, AArch64, TSO vs weak ordering).
- Numbers are chosen to give clean answers (powers of two for cache geometry, small arrays, short traces). Hardware latencies and timings are labelled "illustrative values" unless taken from a cited source.
- Only the course's models: do not ask about features outside `rules/99_course_program.md`.

## 4. Solution format (answer key)

- **Objective:** `\gabarito{X}` + 1–3 lines justifying it (the computation, the rule of the standard, or the hardware mechanism).
- **Discursive:** numbered steps with `\passo{title}{text}` (set-up → derivation/trace → result → check). Include:
  - **Intuition** (`\intuicao`): a short paragraph with the machine-level "why".
  - **Ref** (`\refbib`): book anchor (chapter + section; page when `Map/books-index.md` has it), and the standard clause or man page when it decides the answer.
  - **Rubric** (`\rubrica`): points per step, with
    - **Caps for conceptual errors** (e.g. "treats signed overflow as defined → max. 1 pt on the sub-item"; "reasons from `-O0` code for an `-O2` question → max. half"; "claims a race-free result without a happens-before argument → 0 for that line").
    - **Light penalties** for slips with the right method (e.g. wrong hex digit, $-1$ pt).
    - **Non-cumulativity:** conceptual caps prevail over light penalties (they do not add up).
  - **Residual risk** (optional): a common trap or an ambiguity of the statement to avoid.
- **Diagrams.** When a question is solved in a diagram (stack frame, page-table walk, heap layout, cache sets, interleaving timeline), the rubric scores **labels (addresses, offsets, registers), the order of the elements and the state change** separately from the verbal conclusion. Diagrams in TikZ, never raster images.

- **Code, notation and layout (every solution).**
  1. Number every equation or listing line a later step uses and name the source at each step ("from line 4 of the listing", "using (2) for the set index"). *Why:* a step that does not say where it comes from cannot be checked line by line.
  2. Open each solution with a **Notation** list (`notacao` environment): every symbol and its meaning ($S,E,B,m$ for caches; $w$ for word size; $T_1,T_\infty$ for work/span), plus the platform and flags assumed.
  3. One operation per displayed line; show bit-level arithmetic column by column, address decompositions field by field, and every substitution as its own line before simplifying (e.g. $C = S\cdot E\cdot B = (64)\cdot(8)\cdot(64)$, then $=32768$).
  4. Code in solutions compiles as written (state the flags). Assembly is AT&T syntax unless the question says Intel.

## 5. Use of the bibliography (mandatory)

Anchor content and references in the course books, via `Map/` and `rules/`:
- **CS:APP3e** — the floor: chapter/section in every question on units 01–03, 05–12, 14, 16. The copy on disk is the Global Edition: cite **sections**, and for book exercises check the problem text in the PDF.
- **Tour 2e / Meyers / Sutter** — C++ units 04 and 13.
- **Williams *CCiA*** — units 14–15.
- **K&R, *Modern C*, *Effective C*** — C language rules; the ISO standard clause or cppreference when the answer depends on the exact rule.
- **H&P 6e, Fog manuals** — hardware detail and latency/throughput tables.

**Book questions used in a list or mock exam.** Reproduce the question's text verbatim, every part, table, code listing and number, never only its number and page. Open it with an explicit source line before the text: author (year), title, chapter, exercise number (Practice Problem or Homework Problem), printed page (PDF page in brackets), whether the book gives the answer, and "reproduced verbatim". Mark anything added or changed ("Added parts (not in the book)", "numbers changed", "parts (a)–(c) only"). Take the text from the PDF, not from a `.md` conversion. CS:APP practice problems have solutions at the end of each chapter; homework problems do not (the instructor's manual on disk is the 2nd edition and its numbering differs). The same applies to past exams from the model courses (CS 61 Tests 1–5 and 2025 Final, CMU exams): cite the URL and the question number. Questions you create stay original and are marked as such: do not disguise a book exercise as your own.
Use `Map/` for topic weights and for pages in the `Ref:` lines.

## 6. LaTeX conventions

- Template: `Listas/lista-exam.tex`. One `.tex` with `\ifsolucoes`:
  - `\solucoesfalse` → **blank list** (space to solve).
  - `\solucoestrue` → **answer key + rubric** (same file).
- Macros: `\bloco`, `\questao`, `alternativas`, `\gabarito`, `\resolespaco`, `\passo`, `\intuicao`, `\refbib`, `\rubrica`, `notacao`; solution blocks inside the `sol` environment (excluded in the blank list through the `comment` package).
- Code with `listings` (`language=C` or `language=C++`, `basicstyle=\ttfamily\small`); frames containing listings in Beamer are `[fragile]`.
- **Copyable PDF (global rule):** the preamble has `\usepackage{lmodern}` and `\usepackage{cmap}` after `fontenc`. Compile with `pdflatex` twice and check `pdffonts` (all **Type 1**, never Type 3).
- Math in `$...$`/`\[...\]`. Never a bare `$` for currency. Hex in `\texttt{0x...}`.

### Check scripts (every list and mock exam)

An independent check verifies every computed answer before the list ships: `Listas/<list>-check.sh` (or `.py`) that **compiles and runs every code listing** with the stated flags (and with `-fsanitize=address,undefined` on Linux where the answer claims "no UB"), asserts every printed output, size, offset and bit pattern the key gives, recomputes cache address splits and miss counts with a small simulator, and aborts on a mismatch. Claims that depend on the compiler (e.g. "gcc -O2 removes this check") are checked against the stated gcc/clang version, or stated as "may", never as "will". *Why:* systems answers are easy to get subtly wrong by one byte or one flag, and the reader cannot catch it by eye.

## 7. Anti-patterns

- Going beyond the course's content (check `rules/99_course_program.md`).
- **Format guessing:** the key cannot systematically be the longest option, nor the only one with code, a number or a parenthesis. Write distractors at the same level of detail and in the same style. Spread the key's position (not always A).
- **Majority-vote guessing.** If every distractor changes exactly one feature of the key, the key is the feature-by-feature majority of the options: at least one distractor per item combines two named mistakes. Check the key letters across the whole list too.
- Questions whose answer depends on unstated compiler, flags or platform.
- "What does this UB program print" with one exact answer: UB has no defined output; ask what the optimiser *may* do instead.
- T/F without a trap = weak question; prefer converses and hypotheses that break (TSO vs ARM, `-O0` vs `-O2`, LP64 vs LLP64).
- A solution without a rubric and without intuition is incomplete.

## 8. Graduate level (opt-in for lists and mock exams)

Chosen in `/exam-gen` Step 3 (*Graduate level* depth). In this course "graduate" means advanced systems depth, not more mathematics. The anatomy of §1–§4 stays; the bar moves.

- **Scope does not grow.** What rises is the depth on the course's own models (deeper ABI detail, longer traces, multi-level caches with write policies, weak memory models, lock-free reclamation).
- **Cross-unit questions.** Every discursive question chains at least two units inside one scenario, where one result is the input to the other (e.g. struct layout × cache misses; allocator metadata × UB × ASan; fork × page tables × copy-on-write; atomics × MESI × false sharing; template instantiation × linking × ODR). Name the units in the question heading.
- **Integrative block.** Each graduate list has one block in which three or more units from at least two blocks of the course cross in one program (e.g. a multithreaded `io61` with a custom allocator measured with `perf`).
- **Derive, do not quote.** The learner derives what an intermediate list would give (the frame layout, the address split, the happens-before chain, the CPE bound) and then uses it.
- **Parameter analysis.** Ask what changes when a parameter changes (block size, associativity, number of threads, optimisation level, memory order, ISA width), with the direction proved by the model and confirmed by the check script.
- **Length:** 10 to 15 pages of answer key per list, in the same format; add questions (integrative first) if shorter, cut questions (never steps) if longer.
- **Rubric caps:** a special-case result used in the general case (max. half); a result the item asks to derive that is quoted instead (max. a third); an ordering, sign or safety claim without proof (0 for that line); a cross-unit question answered inside one unit only (max. half).

## 9. Study-roadmap PDF and practice-plan solutions (every exercise list)

- After building any exercise list (`/exam-gen` lists and mock exams, `/exercise-plan` practice plans), ask once, at the end, whether to split its study roadmap into a PDF (`/study-pack <roadmap file>`). For an `/exam-gen` list, first write the reading and roadmap tables to `Listas/roteiro-<topic>.md`.
- After an `/exercise-plan` practice plan, also ask (same question call) whether to write the solutions of its exercises as a PDF: solve each with `/solution` in plan order, citing each by number and page, and compile one pdflatex PDF (lmodern + cmap) from `Listas/pratica-<topic>-solutions.tex`, with the check script of §6 for every computed answer.
