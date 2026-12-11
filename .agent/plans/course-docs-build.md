# Plan: course documentation build (2026-12-11)

Source of truth: `.agent/notes/syllabus-research.md` (verbatim copy of the syllabus research).
Decks are written by other agents; this plan covers everything else.

1. Confirm the [M] chapter numbers from the PDFs' TOCs in `Livros/` (pdftotext); record results in
   `Livros/BOOKS.md` and use only confirmed numbers in rules/labs/maps.
2. `rules/01_…`–`16_…` (unit rule files), `rules/99_course_program.md`, adapt `rules/00_estilo_avaliacao.md`.
3. `Aula/COURSE.md`; `Labs/README.md` + 16 lab READMEs (07 and 13 stubs: no public graded lab).
4. `Labs/CMakeLists.txt` + lab-01 `hello.c`/`hello.cpp`; configure + build once, delete `Labs/build`.
5. `Map/class-plan.md`, `Map/books-index.md`, `Map/study-guide.md`, `Livros/BOOKS.md`, `README.md`.

Out of scope: `CLAUDE.md`, `AGENTS.md`, `.github/`, governance packs in `rules/` (no `NN_` prefix), git.
