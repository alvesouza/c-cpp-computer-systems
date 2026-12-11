# Unit 07 - Compilation, linking and loading

> **Class** - 07 (deck: Aula/class-07/class-07-linking-loading.pdf; lab: Labs/lab-07-linking-loading/ — no public graded lab, see there)
> **Main book** - CS:APP3e Ch. 7 *Linking* (§7.1–7.15; §7.12 *Position-Independent Code (PIC)*, §7.13 *Library Interpositioning*)
> **Other refs** - Stevanovic *Advanced C and C++ Compiling* Ch. 2–11 (2 *Simple Program Lifetime Stages*, 5 *Working with Static Libraries*, 6 and 8 *Designing Dynamic Libraries*, 7 *Locating the Libraries*, 9 *Handling Duplicate Symbols When Linking In Dynamic Libraries*, 10 *Dynamic Libraries Versioning*); Zhirkov *Low-Level Programming* Ch. 5 *Compilation Pipeline*, Ch. 15 *Shared Objects and Code Models*; van der Linden *Expert C Programming* Ch. 5 *Thinking of Linking*; Kerrisk *The Linux Programming Interface* Ch. 41–42 (shared libraries); Lakos *Large-Scale C++ Software Design* Ch. 3 *Components*, 4 *Physical Hierarchy*, 5 *Levelization*, 6 *Insulation*; Scott *Professional CMake* Ch. 16 *Target Types*, Ch. 20 *Libraries*, Ch. 25 *Installing*
> **Model course** - CMU 15-213 *Linking* lecture (CS:APP Ch. 7) on https://www.cs.cmu.edu/afs/cs/academic/class/15213-s26/www/schedule.html. Harvard CS 61 does not cover linking.

---
## Learning goals

- Read an ELF relocatable object: sections (`.text .rodata .data .bss .symtab .rel.text`), symbols and relocation entries.
- Apply symbol resolution rules: strong vs weak (common) symbols, duplicate definitions, the order of archives on the command line.
- Explain static vs dynamic linking, PIC, the GOT and PLT, and lazy binding.
- Interpose library functions at compile, link (`--wrap`) and run time (`LD_PRELOAD`).
- Explain C++ name mangling, `extern "C"`, the one-definition rule (ODR), inline functions and template instantiation from the linker's point of view.
- Organise a multi-target CMake project with static and shared libraries.

## Key concepts

- **Object files.** Relocatable (`.o`), executable, shared object (`.so`). `.bss` holds zero-initialised statics and takes no file space.
- **Symbols.** Global (defined here, visible), external (referenced, defined elsewhere), local (`static`). Linker locals are not stack variables.
- **Resolution.** One strong definition wins over weak ones; two strong definitions are an error. Since GCC 10 the default is `-fno-common`, so two uninitialised globals with the same name are also a duplicate-definition error.
- **Archives.** The linker scans `.a` files left to right and pulls only members that resolve currently undefined symbols: `gcc main.o -lfoo` works, `gcc -lfoo main.o` may not.
- **Relocation.** The assembler leaves holes plus relocation entries; the linker merges sections, assigns run-time addresses, then patches PC-relative (`R_X86_64_PC32`) and absolute (`R_X86_64_64`) references.
- **Loading.** The loader (`execve` + `ld-linux.so`) maps segments from the program header table, sets up the stack with `argc/argv/envp`, and jumps to `_start` → `__libc_start_main` → `main`.
- **PIC, GOT, PLT.** Shared code must work at any address: data references go through the Global Offset Table (PC-relative load of an address); calls go through Procedure Linkage Table stubs that resolve the target on first call (lazy binding) unless `-z now`.
- **Interposition.** Compile-time (macro `#define malloc mymalloc`), link-time (`-Wl,--wrap,malloc` → `__wrap_malloc`/`__real_malloc`), run-time (`LD_PRELOAD=./mymalloc.so` with `dlsym(RTLD_NEXT, "malloc")`). CS:APP §7.13 works all three.
- **C++ and the linker.** Overloads get mangled names (`_Z3addii`); `extern "C"` turns mangling off for C linkage. Inline functions and implicitly instantiated templates are emitted in every translation unit that uses them as COMDAT/weak symbols, and the linker keeps one copy. The ODR requires those copies to be identical; violating it is UB with no diagnostic required.
- **Physical design.** Lakos: a component = one `.h` + one `.cpp`; dependencies must form a DAG (levelization); insulation (pimpl, opaque pointers) cuts compile-time coupling.

## Common pitfalls

- Defining a non-`inline` function or a non-`const` global in a header included twice: duplicate symbol.
- Wrong library order with static archives; circular archive dependencies.
- Calling a C library from C++ without `extern "C"` in its header: undefined reference to a mangled name.
- Two different inline definitions of the same function in different TUs (ODR violation): the linker silently picks one.
- `LD_PRELOAD` wrapper for `malloc` that calls `printf`, which calls `malloc`: infinite recursion.
- On Windows/MinGW the formats are PE/COFF and DLLs with import libraries, not ELF/PLT; the Ch. 7 tools (`readelf`, `LD_PRELOAD`) need Linux (WSL2).

## Code patterns

```bash
gcc -c -O2 main.c sum.c
readelf -S sum.o; readelf -s sum.o; readelf -r main.o     # sections, symbols, relocations
objdump -dr main.o                                         # disassembly with relocation entries
nm -C libfoo.so | c++filt                                  # demangle C++ symbols
gcc -shared -fPIC -o libvec.so addvec.c multvec.c          # shared library
LD_PRELOAD=./mymalloc.so ./prog                            # run-time interposition
```

```c
/* Run-time interposition (CS:APP §7.13 shape). Build: gcc -shared -fPIC -o mymalloc.so mymalloc.c -ldl */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>

void *malloc(size_t size) {
    static void *(*real)(size_t);
    if (!real) real = (void *(*)(size_t))dlsym(RTLD_NEXT, "malloc");
    void *p = real(size);
    /* record (p, size) without calling malloc again, e.g. write(2, ...) */
    return p;
}
```

```cpp
// header shared by C and C++
#ifdef __cplusplus
extern "C" {
#endif
int vec_sum(const int* a, int n);
#ifdef __cplusplus
}
#endif
```

```cmake
add_library(vec STATIC addvec.c multvec.c)      # or SHARED
target_include_directories(vec PUBLIC include)
add_executable(prog main.c)
target_link_libraries(prog PRIVATE vec)         # CMake orders the link line for you
```

## Self-check questions

1. Which section holds `static int x;`, `int y = 3;`, `const char *s = "hi";` and the string literal itself?
2. Why does `gcc -lfoo main.o` fail to resolve symbols that `gcc main.o -lfoo` resolves?
3. Walk through the first and the second call to `printf` through the PLT with lazy binding.
4. What does `extern "C"` change in the object file?
5. Two TUs instantiate `std::vector<int>::push_back`. Why is there no duplicate-symbol error?
6. Give one ODR violation the linker cannot detect.
7. Name the three interposition times and one use for each.
