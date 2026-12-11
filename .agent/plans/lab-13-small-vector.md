# Plan: original Lab 13 (small_vector) + deck brief

Approved by the learner: original lab for unit 13 (no public graded lab exists).

1. `Labs/lab-13-cpp-templates-stl/`: `small_vector.hpp` (working heap-only baseline with TODOs for
   SBO and concepts), `alloc_count.hpp` (global operator new/delete replacement = counting allocator),
   `test_small_vector.cpp` (randomized differential test vs `std::vector` + PASS/FAIL target checks),
   `bench_small_vector.cpp` (sizeof, allocation counts, push_back throughput), `CMakeLists.txt`.
2. One `add_subdirectory(lab-13-cpp-templates-stl)` line in `Labs/CMakeLists.txt`; row 13 of
   `Labs/README.md`.
3. `README.md` in the shape of the other labs, marked "Origin: original lab, built on ...".
4. Deck `Aula/class-13/class-13-cpp-templates-stl.tex`: lab-brief frame; rebuild twice; pdffonts; clean aux.
5. Verify: configure + build with MinGW g++ 15 (bundled VS cmake), run test (starter: SBO and concept
   checks FAIL by design) and bench.
