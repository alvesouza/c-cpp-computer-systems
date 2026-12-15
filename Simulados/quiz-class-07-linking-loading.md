---
quiz: "Class 07 — Compilation, linking and loading: concepts"
tags:
  foundations: "Foundations: the executable the loader sees, and asking the linker"
  objects-symbols: "Object files, symbols and resolution"
  loading-libraries: "Libraries, loading and dynamic binding"
  cpp-interposition: "C++ and the linker, interposition"
---

## foundations

Q: In an ELF executable, sections are what the linker works with and segments (program headers) are what the loader maps. The read/write `LOAD` segment shows `filesz 0x228` and `memsz 0x230`. Which reading of this contract is correct?
- The segment holds `.data` and then `.bss`; `.bss` has no bytes in the file, so the loader maps the `0x228` file bytes and zero-fills the last 8 bytes of memory
- The segment holds `.data` and its relocation entries; the loader reads the 8 extra bytes of entries from memory, applies them before `main` runs and then discards them
- The loader maps each section listed in the section header table on its own and pads it to an 8-byte boundary; that padding is the gap between the two sizes
- The segment holds `.data` and then the GOT; the GOT is written by the dynamic linker at load time, so it is reserved in memory but has no image in the file
<!-- YW5zOjA= -->
> Formal setup: the loader does not read sections; it maps the `LOAD` segments of the program header table, each with one set of permissions, copying `filesz` bytes from the file and providing `memsz` bytes of memory. The data segment is `.data` followed by `.bss`, and `.bss` (zero-initialised statics) is stored as a size only, so the 8-byte difference is `.bss`, which the loader zero-fills. Without that rule a large zeroed array would occupy the file: the deck's `static char big[1 << 20]` gives a 122,571-byte executable, but 1,171,147 bytes once one element is non-zero. The tempting relocation option fails because a fully linked non-PIE executable needs no relocation entries, and the GOT, when present, does have file contents.
> Ref: rules/07_linking-loading.md, Key concepts (Object files, Loading); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Executable object files (CS:APP 7.8, Figure 7.13)" and "The program header table and the size of .bss"

Q: A program linked with the static archive `libvector.a` is larger than expected, and you want to test the claim that the linker pulls only the archive members that resolve an undefined symbol. Which check answers this on the artefact itself?
- Run `ldd` on the program: it lists every archive member the static linker copied into the program, together with the symbol that caused each one to be pulled in
- Run `nm` on `libvector.a`: every member it lists was copied into the program, because the linker includes the whole archive once its name is on the link line
- Link with `-Wl,-Map=prog.map`: the map names each archive member included, the file and symbol that pulled it in, and each input section's final address and size
- Run `objdump -dr` on the program: the relocation entries left in the executable name the archive member that supplied each symbol, so they show what was pulled
<!-- YW5zOjI= -->
> Empirics: the archive algorithm predicts that a member enters the link only if it defines a symbol in the unresolved set $U$ when the archive is scanned. The link map tests that prediction directly ("Archive member included to satisfy reference by file (symbol)", e.g. `libvector.a(addvec.o)` for `main2.o (addvec)`), and `multvec.o` appears nowhere because nothing referenced it; `-Wl,--trace` adds the order in which `ld` opened every input. The tempting `nm libvector.a` lists what the archive contains, not what was linked. `ldd` reports shared libraries the loader would map, and a fully linked executable carries no relocation entries for its archive code.
> Ref: rules/07_linking-loading.md, Key concepts (Archives), Code patterns; CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Empirical (2): ask the linker — –trace and link maps" and "Static libraries (CS:APP 7.6.2, Figures 7.6–7.8)"

## objects-symbols

Q: What does the `.bss` section of an ELF object hold, and what does it cost in the file?
- The program's machine code, stored compressed until the loader expands it
- Read-only data such as string literals, stored once and shared by all processes
- Initialised globals and statics, stored byte for byte with their starting values
- Zero-initialised globals and statics, and it takes no space in the object file
<!-- YW5zOjM= -->
> `.bss` holds static-duration variables that start at zero; since their contents are known, the file records only the size, and the loader provides zeroed memory. Initialised data goes to `.data`, which does occupy file space, and string literals go to `.rodata`.
> Ref: rules/07_linking-loading.md, Key concepts (Object files); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Anatomy of a relocatable ELF object (CS:APP 7.4, Figure 7.3)"

Q: Built with `gcc -fcommon`, `foo5.c` defines `int x = 15213;` and `int y = 15212;` (laid out with `y` right after `x`), and `bar5.c` defines `double x;` and a function that stores `-0.0` into `x`. What happens?
- The link fails with a multiple-definition error, since two definitions of `x` exist
- It links; `bar5.c`'s `x` binds to the 4-byte `int x`, so the 8-byte store also hits `y`
- It links; each file keeps its own `x` because the types differ, so `x` and `y` are intact
- It links; the linker widens the `int x` to 8 bytes for the `double`, so `y` is untouched
<!-- YW5zOjE= -->
> With `-fcommon`, the uninitialised `double x;` is a weak (COMMON) symbol and `int x = 15213;` is strong, so rule 2 binds `bar5.c`'s references to the 4-byte `int`. The linker never compares types or sizes: the store of $-0.0$ (`0x8000000000000000`) writes zeros over `x` and `0x80000000` over `y`, and the program prints `x = 0x0 y = 0x80000000`. Under the GCC 10+ default `-fno-common` the same link is a multiple-definition error, which is the tempting option, but the stem asks for `-fcommon`.
> Ref: rules/07_linking-loading.md, Key concepts (Resolution); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Motivation (2): the linker used to overwrite your variables" and "The double x overwrite, byte by byte"

## loading-libraries

Q: A static archive has one member whose only job is a global constructor that registers a plug-in; no other file references any symbol it defines. After linking, the plug-in is never registered. Why?
- The linker pulls only members that resolve a currently undefined symbol, so it drops it
- The linker pulls every member, but constructors in archives are skipped unless called
- The loader runs only the constructors of the main program's own object files, not archives
- The member was linked, but the linker removed its constructor as unreachable dead code
<!-- YW5zOjA= -->
> An archive is scanned member by member: a member enters the link only if it defines a symbol that is undefined at that moment. A member referenced by nobody is never added, so its constructor does not exist in the executable. `-Wl,--whole-archive` forces every member in. Constructors that are linked do run, whatever file they came from, so the loader option is wrong.
> Ref: rules/07_linking-loading.md, Key concepts (Archives); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Pitfalls (2): libraries and order"

Q: Once the loader (and, for a dynamically linked program, the dynamic linker) has finished, at which function does the program's own code begin to run?
- At `main`, which the loader calls directly with `argc` and `argv` in registers
- At `_init` in `.init`, which runs the global constructors and then calls `main`
- At `__libc_start_main`, which the kernel enters directly on return from `execve`
- At `_start`, which calls `__libc_start_main`, which in turn calls `main`
<!-- YW5zOjM= -->
> The loader maps the segments, sets up the stack with `argc`, `argv` and `envp`, and jumps to the entry point recorded in the ELF header, `_start` (from `crt1.o`); it calls `__libc_start_main`, which initialises the environment (including C++ constructors), calls `main` and passes its return value to `exit`. `_init` is called by that start-up code, not the other way round, and `main` is never the first code to run.
> Ref: rules/07_linking-loading.md, Key concepts (Loading); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Loading (CS:APP 7.9): the run-time memory image"

Q: On Windows (PE/COFF), when are a program's ordinary DLL imports bound to their addresses?
- At each function's first call, through a resolver stub, as with ELF lazy binding
- By the loader, which fills every import address table slot before any code runs
- At link time, because the static linker copies the DLL's code into the executable
- Only when the program itself calls `GetProcAddress` for each imported name
<!-- YW5zOjE= -->
> The import address table plays the GOT's role, and the `jmp *__imp_addvec` stub plays the PLT entry's, without the resolver half: the Windows loader fills every IAT slot before any code runs, so ordinary imports are always bound eagerly (delay-load is a separate, opt-in mechanism). Lazy binding through a resolver is the ELF PLT behaviour, and the executable records only which DLL and which names it needs, never their code.
> Ref: rules/07_linking-loading.md, Key concepts (PIC, GOT, PLT), Common pitfalls; CS:APP3e Ch. 7 *Linking* (§7.12 *Position-Independent Code (PIC)*); Aula/class-07 deck, "The PE contrast: import address table, no lazy binding"

## cpp-interposition

Q: Two translation units both instantiate `std::vector<int>::push_back`. Why does linking them give no duplicate-symbol error?
- The compiler emits the template only in the first translation unit it compiles
- The standard library ships a precompiled copy, and the instantiations are unused
- The copies are emitted as COMDAT or weak symbols, and the linker keeps just one
- Each copy gets a different mangled name, so the two never collide at link time
<!-- YW5zOjI= -->
> Inline functions and implicitly instantiated templates are emitted in every translation unit that uses them, in COMDAT ("keep one") sections (`W` in `nm` on ELF), and the linker keeps one copy. The ODR requires those copies to be identical; if they differ, the linker still silently picks one, which is why ODR violations are UB with no diagnostic. The mangled name depends only on the function and its template arguments, so both copies share it.
> Ref: rules/07_linking-loading.md, Key concepts (C++ and the linker); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "C++ and the linker (2): COMDAT, inline functions and the ODR"

Q: An `LD_PRELOAD` wrapper for `malloc` logs each call with `printf`. Why does the program hang or crash?
- `printf` itself calls `malloc`, so the wrapper calls itself without end
- `LD_PRELOAD` loads the wrapper after libc, so `printf` is not yet available
- `printf` cannot be used from a shared library loaded with `LD_PRELOAD`
- `dlsym` returns the wrapper itself, so the real `malloc` is never reached
<!-- YW5zOjA= -->
> `printf` may allocate a buffer with `malloc`, which is now the wrapper, which calls `printf` again: infinite recursion. The fix is to report without allocating, for example with `write(2)`, or a re-entrancy guard. `dlsym(RTLD_NEXT, "malloc")` is precisely what finds the next, real `malloc`, so the last option is false.
> Ref: rules/07_linking-loading.md, Key concepts (Interposition), Common pitfalls; CS:APP3e Ch. 7 *Linking* (§7.13 *Library Interpositioning*); Aula/class-07 deck, "Pitfalls (4): interposition and dynamic linking"

Q: A program is built with a local `malloc.h` that defines `malloc(size)` as `mymalloc(size)` and `free(ptr)` as `myfree(ptr)`. Its `main` calls `malloc` three times, `strdup` once and `free` four times, one of them on `strdup`'s result. The counters report 3 calls to `malloc` and 4 to `free`. Why?
- The `free` macro also expands inside `myfree`, so one call to `free` is counted twice
- `strdup` is a macro for `malloc` plus `strcpy`, and the compiler merged two `malloc`s
- Only recompiled call sites are renamed; `strdup` allocates inside the C library
- The C library frees one block at exit through `myfree`, as the macro applies there too
<!-- YW5zOjI= -->
> Compile-time interposition is a preprocessor rename, so it sees only call sites in source compiled with the local header. The allocation inside `strdup` happens in the C library, which was not recompiled, so it is not counted, while `free(c)` sits in `main` and is: the counts cannot balance. Link-time `--wrap` and run-time `LD_PRELOAD` see progressively more call sites. The wrapper file itself is compiled without the local header, so `myfree` calls the real `free` and nothing is counted twice.
> Ref: rules/07_linking-loading.md, Key concepts (Interposition), Common pitfalls; CS:APP3e Ch. 7 *Linking* (§7.13 *Library Interpositioning*); Aula/class-07 deck, "Worked example 7: explain the counts — problem" and "Worked example 7: answers and the -O2 twist"
