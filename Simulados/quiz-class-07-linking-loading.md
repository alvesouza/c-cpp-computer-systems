---
quiz: "Class 07 — Compilation, linking and loading: concepts"
tags:
  objects-symbols: "Object files, symbols and resolution"
  relocation-loading: "Relocation, loading and shared libraries"
  cpp-interposition: "C++ and the linker, interposition"
---

## objects-symbols

Q: What does the `.bss` section of an ELF object hold, and what does it cost in the file?
- The program's machine code, stored compressed until the loader expands it
- Read-only data such as string literals, stored once and shared by all processes
- Initialised globals and statics, stored byte for byte with their starting values
- Zero-initialised globals and statics, and it takes no space in the object file
<!-- YW5zOjM= -->
> `.bss` holds static-duration variables that start at zero; since their contents are known, the file records only the size, and the loader provides zeroed memory. Initialised data goes to `.data`, which does occupy file space, and string literals go to `.rodata`.
> Ref: rules/07_linking-loading.md, Key concepts (Object files); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Anatomy of a relocatable ELF object"

Q: A C file declares `static int counter;` at file scope. What kind of symbol does `counter` become for the linker?
- A global symbol, visible to every object file that declares it with `extern`
- A local symbol, defined in this object file and invisible to the other ones
- No symbol at all, since the variable lives on the stack of the calling function
- A weak symbol, which a strong definition in another file silently replaces
<!-- YW5zOjE= -->
> File-scope `static` gives internal linkage: the symbol appears in `.symtab` as local, so other object files cannot reference it and its name cannot clash. Linker locals are not stack variables; `counter` has static storage duration and lives in `.bss`.
> Ref: rules/07_linking-loading.md, Key concepts (Symbols); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Symbols"

Q: Two C files each contain the uninitialised global definition `int x;`. What does GCC 10 or later do when linking them?
- It reports a duplicate definition, since `-fno-common` is now the default
- It merges the two into one variable, since uninitialised globals are weak
- It keeps both, giving each file its own private copy of the variable `x`
- It accepts the link only if both files declare `x` with the same type
<!-- YW5zOjA= -->
> Uninitialised globals used to be "common" (weak) symbols that the linker merged; since GCC 10 the default is `-fno-common`, so each `int x;` is a strong definition and two of them are a duplicate-definition error. The merging option describes the old behaviour; the linker never checks types.
> Ref: rules/07_linking-loading.md, Key concepts (Resolution); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Symbol resolution and duplicate names"

Q: Why can `gcc -lfoo main.o` fail to resolve symbols that `gcc main.o -lfoo` resolves?
- The linker loads archives only after all object files, but in reverse order of the command line
- An archive listed first is treated as a shared library, so its members are never pulled in
- The linker scans archives in order and takes only members that resolve symbols still undefined
- Object files must come first because the linker reads their headers to choose the output format
<!-- YW5zOjI= -->
> When the linker reaches `libfoo.a`, it pulls only the members that define symbols currently undefined. If `main.o` has not been seen yet, nothing is undefined, no member is taken, and `main.o`'s references later stay unresolved. Archive members are not loaded wholesale, nor in reverse order.
> Ref: rules/07_linking-loading.md, Key concepts (Archives); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Static libraries and the order rule"

## relocation-loading

Q: What is a relocation entry in a relocatable object file?
- A record of a symbol that the loader must move to a random address at run time
- A note telling the linker where to patch a reference once addresses are known
- A copy of a function that the linker moves into the executable only if it is called
- A table of the sections that the linker is allowed to merge with other object files
<!-- YW5zOjE= -->
> The assembler cannot know final addresses, so it leaves a hole plus an entry saying where and how to fill it (for example `R_X86_64_PC32` or `R_X86_64_64`). The linker merges sections, assigns run-time addresses, then patches each hole. The "random address" option confuses relocation with ASLR.
> Ref: rules/07_linking-loading.md, Key concepts (Relocation); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Relocation entries"

Q: After the loader has mapped a dynamically linked program and set up its stack, where does execution of the program begin?
- At `main`, which the loader calls directly with `argc` and `argv` in registers
- At the first constructor in `.init`, which then calls `main` when it finishes
- At the dynamic linker's entry, which runs `main` after every library is mapped
- At `_start`, which calls `__libc_start_main`, which in turn calls `main`
<!-- YW5zOjM= -->
> The loader maps the segments from the program header table, puts `argc`, `argv` and `envp` on the stack, and jumps to the entry point `_start`; that startup code calls `__libc_start_main`, which calls `main`. `main` is an ordinary function, never the first code the process runs.
> Ref: rules/07_linking-loading.md, Key concepts (Loading); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Executable object files and loading"

Q: With lazy binding, what happens on the first and on later calls to `printf` from a dynamically linked program?
- The first call goes through a PLT stub that resolves `printf`; later calls skip that step
- Every call goes through the dynamic linker, which looks `printf` up by name each time
- The loader resolves `printf` before `main` runs, so the PLT stub is never actually used
- The first call copies `printf` into the program's text, and later calls jump to that copy
<!-- YW5zOjA= -->
> Calls into a shared library go through Procedure Linkage Table stubs; with lazy binding the first call triggers resolution and records the target, so later calls reach `printf` without resolving again. Resolving everything before `main` is what `-z now` does, so the third option is the non-lazy case.
> Ref: rules/07_linking-loading.md, Key concepts (PIC, GOT, PLT); CS:APP3e ch. 7 *Linking* (§7.12 *Position-Independent Code (PIC)*); Aula/class-07 deck, "Function calls through the PLT"

## cpp-interposition

Q: What does wrapping a C header's declarations in `extern "C"` change in the object files that C++ code produces?
- It forces the functions to be inlined so that no symbol is emitted for them
- It makes the C++ compiler check the C definitions against their declarations
- It turns off name mangling, so calls refer to the plain C names in the library
- It marks the symbols as weak, so the C definitions can replace C++ ones
<!-- YW5zOjI= -->
> C++ mangles names to encode overloads (`_Z3addii`); a C library defines plain names (`add`). `extern "C"` gives the declarations C linkage, so the references in the C++ object file use the unmangled names and the link succeeds. Without it, the linker reports an undefined reference to the mangled name.
> Ref: rules/07_linking-loading.md, Key concepts (C++ and the linker), Common pitfalls; CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "C++ and the linker"

Q: Two translation units both instantiate `std::vector<int>::push_back`. Why does linking them give no duplicate-symbol error?
- The compiler emits the template only in the first translation unit it compiles
- The standard library ships a precompiled copy, and the instantiations are unused
- Each copy gets a different mangled name, so the two never collide at link time
- The copies are emitted as COMDAT or weak symbols, and the linker keeps just one
<!-- YW5zOjM= -->
> Inline functions and implicitly instantiated templates are emitted in every translation unit that uses them, marked COMDAT/weak, and the linker keeps one copy. The ODR requires those copies to be identical; if they differ, the linker still silently picks one, which is why ODR violations are UB with no diagnostic.
> Ref: rules/07_linking-loading.md, Key concepts (C++ and the linker); CS:APP3e ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "C++ and the linker"

Q: An `LD_PRELOAD` wrapper for `malloc` logs each call with `printf`. Why does the program hang or crash?
- `printf` itself calls `malloc`, so the wrapper calls itself without end
- `LD_PRELOAD` loads the wrapper after libc, so `printf` is not yet available
- `printf` cannot be used from a shared library loaded with `LD_PRELOAD`
- `dlsym` returns the wrapper itself, so the real `malloc` is never reached
<!-- YW5zOjA= -->
> `printf` may allocate a buffer with `malloc`, which is now the wrapper, which calls `printf` again: infinite recursion. The fix is to record the call without allocating, for example with `write`. `dlsym(RTLD_NEXT, "malloc")` is precisely what finds the next, real `malloc`, so the last option is false.
> Ref: rules/07_linking-loading.md, Key concepts (Interposition), Common pitfalls; CS:APP3e ch. 7 *Linking* (§7.13 *Library Interpositioning*); Aula/class-07 deck, "Library interpositioning at run time"
