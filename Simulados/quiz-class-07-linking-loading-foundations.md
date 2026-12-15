---
quiz: "Class 07 — Compilation, linking and loading: foundations"
tags:
  foundations: "Foundations: object files, resolution, relocation"
  formal-setup: "Formal setup: sections, symbols and relocation entries"
  conditions: "Conditions: resolution and archive scanning"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: relocation formulas and run-time binding"
  empirics: "Inspecting and measuring links"
---

## foundations

Q: `main.c` calls `long sum(long *a, long n)`, which is defined in `sum.c`; each file is compiled with `gcc -c`, and the two objects are then linked. Which statement correctly connects the object-file model with what the linker does?
- The linker reads the C declarations recorded in each object and checks that they agree before binding a reference, so a mismatch such as `extern int *a;` against `int a[10];` is a link error
- The linker patches every hole first and resolves names afterwards, since addresses must be final before any name can be bound; a reference may bind to several definitions, and the last one wins
- The compiler already bound `sum` to its final address while compiling `main.c`, as it saw the prototype; the linker only concatenates the `.text` sections and copies the data sections behind them
- Each object has a symbol table of definitions and undefined references, plus relocation entries marking holes; the linker binds each reference to one definition, then merges and patches
<!-- YW5zOjM= -->
> Definition: a relocatable object carries code and data in sections, a `.symtab` listing what it defines and what it references (`U` in `nm`), and `.rela.*` entries naming every place whose bytes depend on an address unknown at compile time. Condition: each reference must bind to exactly one definition. Result: the linker performs symbol resolution, then relocation (merge same-named sections, assign run-time addresses, patch each hole). It sees names, sections, sizes and bytes, never C types, which is why the `extern int *a;` versus `int a[10];` mismatch links silently. The compiler of `main.c` cannot know where `sum` will land, so it leaves a zero placeholder and a relocation entry.
> Ref: rules/07_linking-loading.md, Key concepts (Symbols, Relocation); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Static linking (CS:APP 7.2)" and "Anatomy of a relocatable ELF object (CS:APP 7.4, Figure 7.3)"

Q: A shared library may be mapped at a different address in each process, and its code pages must stay read-only and shared between processes. How does its code read `extern int g`, which may be defined in another module?
- The dynamic linker patches each instruction that reads `g` in `.text` with the absolute address of `g` at load time, then marks the pages read-only again, so each process keeps its own patched copy
- The distance from the library's code to its own data is fixed at link time, so code loads `g`'s address from a GOT slot by RIP-relative addressing; the dynamic linker fills the slot
- The code uses an absolute 32-bit address for `g`, which is valid because every shared library is linked below 4 GiB, so the dynamic linker never needs to touch either the code or the data
- The code reaches `g` by RIP-relative addressing directly, since the distance between the library's code and the data of any other module is fixed at link time; no table of addresses is needed
<!-- YW5zOjE= -->
> Definition: position-independent code must run unchanged at any load address. Condition: the text pages stay read-only and shared, so no load-time patching of `.text` is allowed (patching would also make each page private). Result: the only distance known at link time is between a module's own code and its own data, so the code reads `g`'s address from a Global Offset Table slot in its data segment (`movq g@GOTPCREL(%rip), %rax`, then `movl (%rax), %eax`); the dynamic linker writes the slot, which is data. The tempting "RIP-relative directly" option works only for the module's own data: another module's data can be mapped anywhere relative to this one. Absolute 32-bit addresses fail at arbitrary load addresses.
> Ref: rules/07_linking-loading.md, Key concepts (PIC, GOT, PLT); CS:APP3e Ch. 7 *Linking* (§7.12 *Position-Independent Code (PIC)*); Aula/class-07 deck, "Position-independent code (CS:APP 7.12): the problem" and "PIC data references: the Global Offset Table (Figure 7.18)"

## formal-setup

Q: A file `m.c` has at file scope `int buf[2] = {1, 2};`, `static int calls;` and `const char *msg = "hi";`, and inside `main` the declarations `static int once = 1;` and `int i = 0;`. Which classification for the ELF object is correct?
- `buf` global in `.data`; `calls` local in `.bss`; `msg` global in `.rodata`, since it is declared `const`; `once` local in `.data`; `i` a local symbol in `.bss`, zeroed by the loader
- `buf` global in `.data`; `calls` global in `.bss`, since `static` only limits its lifetime; `msg` global in `.data` with `"hi"` in `.rodata`; `once` on the stack of `main`; `i` not a symbol
- `buf` global in `.data`; `calls` local in `.bss`; `msg` global in `.data` with `"hi"` in `.rodata`; `once` local in `.data` under a decorated name; `i` not a symbol at all
- `buf` global in `.data`; `calls` local in `.bss`; `msg` global in `.data` with `"hi"` in `.rodata`; `once` global in `.data`, visible to other files; `i` an external symbol
<!-- YW5zOjI= -->
> Definition: the symbol table lists global symbols (defined here, visible), external ones (referenced, `U`) and local ones (`static`, invisible to other files); automatic variables like `i` live on the stack and are not symbols at all. Sections: initialised globals and `static` locals go to `.data`, zero or uninitialised ones to `.bss` (size only, no file bytes), string literals and `const` objects to `.rodata`. `msg` is a non-`const` pointer to `const char`, so the pointer is writable data while `"hi"` is read-only (PIC builds may use `.data.rel.local`, still `D` in `nm`). `once` keeps static storage but local linkage, with a decorated name such as `once.0`. `static` at file scope changes linkage, not lifetime.
> Ref: rules/07_linking-loading.md, Key concepts (Object files, Symbols); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Symbols in one file" and "Where does msg live? .data vs .data.rel.local"

Q: Which description of an x86-64 ELF relocation entry is correct?
- It names a place as a section offset, a symbol, a type such as `R_X86_64_PC32` or `R_X86_64_64`, and an addend kept in the `.rela` entry; the linker computes the value and writes it there
- It names the instruction to rewrite and the replacement bytes; the assembler precomputes both alternatives, and the linker picks one depending on whether the symbol was found in another object
- It names a place, a symbol and a type, and its addend sits in the hole itself, as in IA32 `.rel` sections; the loader, not the linker, applies every entry of a static executable each time it runs
- It names a symbol and a type but no place: the linker scans `.text` for the four zero bytes the assembler left and patches each one in order of appearance, matching the entries in order
<!-- YW5zOjA= -->
> Definition: the assembler cannot know final addresses, so it emits a placeholder and a relocation entry with four fields: offset (where in the section), symbol, type (how to compute: PC-relative, absolute 32 or 64 bits, GOT- or PLT-relative) and addend. x86-64 uses `.rela` sections, which store the addend in the entry; CS:APP's `.rel` notation and IA32 kept it in the hole. Result: after assigning addresses the linker evaluates the type's formula and writes the value at the offset. Without the offset the linker could not tell a placeholder from genuine zero bytes in the code, so the "scan for zeros" option cannot work. A fully linked static executable needs no load-time relocation.
> Ref: rules/07_linking-loading.md, Key concepts (Relocation); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Anatomy of a relocatable ELF object (CS:APP 7.4, Figure 7.3)" and "Relocation entries (CS:APP 7.7.1, Figure 7.9)"

## conditions

Q: With GCC 10 or later defaults, classify three links of `a.c` with `b.c`: (1) `int x = 1;` in `a.c` and `int x = 2;` in `b.c`; (2) `int x;` in both files; (3) `int x = 1;` in `a.c` and `__attribute__((weak)) int x = 5;` in `b.c`. Which classification is correct?
- (1) error; (2) links, and both names share one zero-filled object as COMMON symbols; (3) error, since the weak definition is initialised and so counts as strong
- (1) links, and the first file on the command line wins; (2) error, as both are strong `.bss` definitions; (3) links, and every reference uses the strong `x`
- (1) multiple-definition error; (2) error too, since `-fno-common` makes both strong `.bss` definitions; (3) links, and every reference binds to the strong `x = 1`
- (1) multiple-definition error; (2) error too, since `-fno-common` makes both strong; (3) links, but references in `b.c` use its own weak `x = 5`
<!-- YW5zOjI= -->
> Condition: every global must resolve to one definition. Functions and initialised globals are strong; `__attribute__((weak))` definitions are weak. Rules: two strong definitions are an error; one strong plus weak ones resolve to the strong; only weak ones resolve to any one of them. Since GCC 10 the default is `-fno-common`, so the uninitialised `int x;` is a strong `.bss` definition rather than a COMMON symbol, and case (2) becomes a multiple-definition error instead of the old silent sharing (which once let `int x;` and `double x;` overlap). In case (3) resolution is global: references from `b.c` bind to the strong `x` too, which is the point of a weak default. Initialisation does not make a weak definition strong.
> Ref: rules/07_linking-loading.md, Key concepts (Resolution); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Strong and weak symbols: the three rules (CS:APP 7.6.1)" and "Since GCC 10: -fno-common is the default"

Q: `main.o` calls `fx`, defined in a member of `libx.a`; that member calls `fy` in `liby.a`, whose member calls `gx`, defined in a different member of `libx.a`. Which link line is guaranteed to succeed with static archives, and why?
- `gcc -lx -ly main.o`, because placing the libraries first puts all their symbols into the defined set before `main.o` asks for them, so every later reference is already resolved
- `gcc main.o -lx -ly`, because the linker rescans every archive on the line until the undefined set stops shrinking, so one mention of each library suffices whatever the cycle
- `gcc main.o -ly -lx`, because `liby.a` is needed by `libx.a` and so must come first; `libx.a` then provides both `fx` and `gx` in a single pass over its members
- `gcc main.o -lx -ly -lx`, because an archive adds only members that resolve a symbol undefined at that moment, and `gx` becomes undefined only after `liby.a` is scanned
<!-- YW5zOjM= -->
> Condition: scanning left to right, the linker keeps $E$ (objects to merge), $U$ (unresolved references) and $D$ (defined symbols). An archive contributes only the members that define something in $U$ when it is scanned, iterating until no change, and is not revisited. Here $U = \{fx\}$ when `libx.a` is first scanned, so only `fx`'s member is pulled; `liby.a` then pulls `fy`'s member, which adds `gx` to $U$; only a second `-lx` (or `--start-group`) can resolve it. With libraries first, $U$ is empty when they are scanned and nothing is pulled. With `-ly -lx`, `fy` is not yet needed when `liby.a` is scanned. GNU `ld` does not rescan earlier archives by default.
> Ref: rules/07_linking-loading.md, Key concepts (Archives), Common pitfalls; CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "The archive algorithm (CS:APP 7.6.3)" and "Worked example 4: answers"

## assumptions

Q: The linker matches symbols by name only. One file declares `extern int *a;` and uses `a[0]`, while another defines `int a[10];`, and they share no header. What does that assumption imply here?
- The link succeeds silently; the pointer side reads the array's first 8 bytes as an address, undefined behaviour that a header shared by both files would have caught at compile time
- The link fails, because each ELF symbol records its C type and the linker compares the type of the reference with that of the definition before it binds the two names together
- The link succeeds and the program works, because the linker converts the array into a pointer to its first element, exactly as the C compiler does for array names in expressions
- The link succeeds only with `-fcommon`; with GCC 10 defaults the mismatch is reported as a multiple-definition error between the array `a` and the pointer declaration `*a`
<!-- YW5zOjA= -->
> Assumption: the linker trusts that equal names mean the same entity of the same type; it checks neither types nor sizes. What it buys: separate compilation with a simple, language-neutral object format. What breaks: a mismatched declaration binds anyway, so `a[0]` loads the first 8 bytes of the array (two `int`s) as a pointer and dereferences it, undefined behaviour with no diagnostic. The defence is at compile time: declare `extern int a[];` in a header that the defining file also includes, so the compiler sees both. Array-to-pointer decay is a compile-time conversion of an expression, not something the linker performs, and an `extern` declaration is not a definition, so no multiple-definition rule applies.
> Ref: rules/07_linking-loading.md, Key concepts (Symbols, Resolution); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "Symbol resolution (CS:APP 7.6): the problem" and "Pitfalls (1): definitions and declarations"

Q: Lazy binding defers resolving each imported function until its first call through the PLT. Which statement of what this buys and what it costs is correct?
- It buys faster calls ever after, since a resolved PLT call becomes a direct call; it costs nothing at startup, because the loader binds every symbol before `main` anyway
- It buys faster startup when many imported functions are never called; it costs a slow first call through the resolver and a GOT left writable, which `-z now` with full RELRO closes
- It buys smaller executables, since functions that are not yet resolved are not stored in the file; the cost is that a function first called after `main` returns cannot be resolved
- It buys faster startup when many imported functions are never called; the cost is that every call, not only the first one, enters the dynamic linker to look the name up again
<!-- YW5zOjE= -->
> Assumption: many imported functions are called rarely or never, so binding them at startup is wasted work. What it buys: startup skips those lookups; the first call to each function goes through `PLT[0]` to the resolver, which writes the real address into the GOT slot, and later calls cost one indirect jump. What it costs: the first call is slow, and the GOT must remain writable while the program runs, which an attacker who can write memory may exploit; hardened builds bind everything at load time (`-z now`) and make the GOT read-only (full RELRO). The "every call" option ignores the slot update. A PLT call stays an indirect jump through the GOT, and executables never contain library code.
> Ref: rules/07_linking-loading.md, Key concepts (PIC, GOT, PLT); CS:APP3e Ch. 7 *Linking* (§7.12 *Position-Independent Code (PIC)*); Aula/class-07 deck, "Lazy binding step by step (CS:APP 7.12)" and "Lazy versus eager binding"

## formal-results

Q: For an `R_X86_64_PC32` relocation entry $r$ in a section $s$ placed at $\mathrm{ADDR}(s)$, which formula gives the 4-byte value written at the reference, and why is the addend $-4$ for a `call`?
- $\mathrm{ADDR}(r.\mathit{symbol}) + r.\mathit{addend}$, the same as an absolute relocation; the $-4$ shortens the target by 4 bytes so that the call lands on the function's first instruction
- $\mathit{refaddr} - \mathrm{ADDR}(r.\mathit{symbol}) + r.\mathit{addend}$ with $\mathit{refaddr} = \mathrm{ADDR}(s) + r.\mathit{offset}$; the $-4$ is there because the CPU subtracts the field from the next instruction's address
- $\mathrm{ADDR}(r.\mathit{symbol}) + r.\mathit{addend} - \mathit{refaddr}$ with $\mathit{refaddr} = \mathrm{ADDR}(s) + r.\mathit{offset}$; the $-4$ is there because the CPU adds the field to the address of the call's first byte
- $\mathrm{ADDR}(r.\mathit{symbol}) + r.\mathit{addend} - \mathit{refaddr}$ with $\mathit{refaddr} = \mathrm{ADDR}(s) + r.\mathit{offset}$; the $-4$ is there because the CPU adds the field to the next instruction's address
<!-- YW5zOjM= -->
> Result: a PC-relative field must hold target minus the PC the CPU will use. The CPU adds the field to the address of the *next* instruction, which for a `call` whose 4-byte field ends the instruction is $\mathit{refaddr} + 4$. So the value is $\mathrm{ADDR}(\mathit{sym}) - (\mathit{refaddr} + 4) = \mathrm{ADDR}(\mathit{sym}) + (-4) - \mathit{refaddr}$, which is the formula with the addend carrying the $-4$. Each hypothesis matters: $\mathit{refaddr}$ needs both the section's final address and the entry's offset, and the addend depends on where the field sits in its instruction. The absolute formula $\mathrm{ADDR}(\mathit{sym}) + \mathit{addend}$ is for `R_X86_64_32`/`_64`. The call's first byte is the `e8` opcode, one byte before the field, so measuring from it would need an addend of $+1$, not $-4$.
> Ref: rules/07_linking-loading.md, Key concepts (Relocation); CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "The relocation algorithm (CS:APP Figure 7.10)" and "Computing both references (CS:APP 7.7.2, Figure 7.12)"

Q: A program run with `LD_PRELOAD=./mymalloc.so`, whose `malloc` calls `dlsym(RTLD_NEXT, "malloc")`, sees every call to `malloc` in the process go to the wrapper. Which statement of the run-time binding rule behind this is correct?
- The dynamic linker binds each reference to the last definition loaded, so preloaded libraries, loaded after all others, win; `RTLD_NEXT` returns the definition loaded just before the caller's object
- The dynamic linker binds each reference to the definition in the library named on the link line at build time, as recorded in the executable; `LD_PRELOAD` works by rewriting those names before `main`
- The dynamic linker binds each global reference to the first definition in its search order, where preloaded libraries come after the executable and before its needed libraries; `RTLD_NEXT` finds the next one
- The dynamic linker searches preloaded libraries first, but only calls made from the executable itself are interposed; calls from inside libc always bind to libc's own `malloc`, fixed when libc was linked
<!-- YW5zOjI= -->
> Result: at run time each global reference resolves to the first definition found in the global search order: the executable, then the `LD_PRELOAD` libraries, then the `NEEDED` libraries. Hypotheses: the reference must be dynamically bound (an exported, interposable symbol, reached through the GOT/PLT), which covers calls from libc to `malloc`. `dlsym(RTLD_NEXT, "malloc")` searches the objects *after* the caller's own, which is how the wrapper finds libc's real `malloc` instead of recursing into itself. The wrapper must still avoid calling functions that call `malloc` (the `printf` trap) or guard against it. The executable stores only symbol names and `NEEDED` entries, not bindings; nothing is rewritten.
> Ref: rules/07_linking-loading.md, Key concepts (Interposition), Common pitfalls; CS:APP3e Ch. 7 *Linking* (§7.13 *Library Interpositioning*); Aula/class-07 deck, "Run-time interpositioning with LD_PRELOAD (Linux)" and "Library interpositioning (CS:APP 7.13): three moments"

## empirics

Q: A C++ program calling `int vec_sum(const int *a, int n)` from a C library fails to link with an undefined reference to `_Z7vec_sumPKii`. Which diagnosis with the standard tools is sound?
- `ldd` on the program shows the library is missing at run time, so the fix is setting `LD_LIBRARY_PATH`; the mangled name is simply how the loader prints any unresolved function
- `nm main.o` shows `U _Z7vec_sumPKii` while `nm` on the library shows `T vec_sum`; `c++filt` confirms the C++ name, so the header lacks `extern "C"` and the fix belongs there
- `nm` on the library shows `T vec_sum`, so the library is fine and the link line is at fault: moving the library before `main.o` lets the linker see the definition earlier
- `readelf -r main.o` shows a relocation against `_Z7vec_sumPKii`, which proves the library was built without `-fPIC`; rebuilding it with `-fPIC` will add the mangled alias
<!-- YW5zOjE= -->
> Method: ask which object references the symbol, which one defines it, and under what name. `nm` on both sides shows the mismatch: the C++ compiler, seeing a declaration without `extern "C"`, emitted a reference to the mangled name `_Z7vec_sumPKii` (`c++filt` gives `vec_sum(int const*, int)`), while the C library defines plain `vec_sum`. The fix is the shared header guarded by `#ifdef __cplusplus` / `extern "C"`. Threats: `ldd` is a load-time tool and this failure happens at link time; putting the library *before* the object breaks the order rule rather than fixing it; `-fPIC` concerns position independence and never creates aliases under another name.
> Ref: rules/07_linking-loading.md, Key concepts (C++ and the linker), Common pitfalls, Code patterns; CS:APP3e Ch. 7 *Linking* (§7.1–7.15); Aula/class-07 deck, "C++ and the linker (3): calling C from C++" and "Tools for manipulating object files (CS:APP 7.14)"

Q: To measure what lazy binding saves, you link a program that references all 5,000 functions of a shared library, but calls only one, in two builds (`-z lazy` and `-z now`) and compare their startup. Which method is sound?
- Confirm the flag with `readelf -d`, where only the eager build shows `BIND_NOW`, count relocations with `LD_DEBUG=statistics`, and time many warm runs, reporting the spread
- Time one run of each build: startup is deterministic, since the dynamic linker does the same work every time, so a single measurement per build already gives the exact ratio
- Compare file sizes: the `-z now` executable stores the resolved addresses, so it is larger by 8 bytes per function, and that difference measures the binding work saved
- Use `ldd` to count the resolved symbols in each build; `ldd` runs the program to completion and reports how many functions were bound lazily and how many eagerly
<!-- YW5zOjA= -->
> Method: first verify the treatment actually differs (`readelf -d` shows the `BIND_NOW` flag or `FLAGS NOW` only in the eager build), then measure the mechanism (`LD_DEBUG=statistics` reports relocations processed and time spent in the dynamic linker) and the outcome (startup time). Threats: a single run is dominated by noise, and the first run also pays for reading files into the page cache, so warm up, repeat and report the spread. Binding happens in memory at load time; nothing resolved is stored in the file, so file size measures nothing here. `ldd` lists the libraries the loader would use; it neither runs `main` to completion nor counts bindings.
> Ref: rules/07_linking-loading.md, Key concepts (PIC, GOT, PLT), Code patterns; CS:APP3e Ch. 7 *Linking* (§7.12 *Position-Independent Code (PIC)*); Aula/class-07 deck, "Empirical (4): measuring lazy vs eager startup — method" and "Lazy versus eager binding"
