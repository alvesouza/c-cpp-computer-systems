---
quiz: "Class 04 — C++ object model, RAII and move semantics: concepts"
tags:
  foundations: "Foundations: type properties and exception-safe class design"
  object-model: "Classes in the machine: layout, vptr and mangling"
  raii: "Ownership and RAII"
  move: "Value categories and moves"
  guarantees: "Exception safety"
---

## foundations

Q: `struct Point { int x, y; };` is trivially copyable, standard-layout and an aggregate. A programmer adds an empty user-written destructor `~Point() {}`. Which consequence follows, and why?
- It stops being standard-layout, so the compiler may reorder `x` and `y` and `offsetof` becomes undefined; it stays trivially copyable, since an empty destructor copies nothing
- It gains a vptr, because any user-written destructor makes the class polymorphic, so `sizeof` grows from 8 to 16 bytes and every member call goes through the vtable
- It stops being trivially copyable, so `memcpy` copying is not sanctioned and the Itanium ABI passes it in memory; it stays standard-layout, with C layout and `offsetof`
- Nothing changes at the machine level, because a destructor runs only at scope exit and so cannot affect how objects of the class are copied or passed to functions
<!-- YW5zOjI= -->
> Definitions: a class is trivially copyable only if its copy/move operations and destructor are all trivial (compiler-written, doing nothing beyond copying bytes); a user-written destructor is not trivial, even when empty. Standard-layout depends only on virtuals, virtual bases, uniform access control and a few base rules, none of which a destructor touches, so the C layout and `offsetof` still hold (g++ confirms both traits with `static_assert`). What breaks: `memcpy` copying is no longer sanctioned, and the Itanium C++ ABI passes and returns the type in memory, with the caller destroying the argument, as `Owner` against `int *` shows. The tempting distractor says nothing changes; that intuition is exactly what the `pass_own` listing refutes. Only a `virtual` function adds a vptr.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "Definition 7: trivial, standard-layout, aggregate" and "What a non-trivial destructor costs at a call"

Q: `class Widget { T1 t1_; T2 t2_; };` holds both members by value, and any `T1` or `T2` operation may throw. Why can `Widget::operator=(const Widget&)` not give the strong guarantee as the class stands, and what change makes it nearly possible?
- It must change `t1_` and then `t2_`; if the second throws, undoing `t1_` is one more `T1` operation that may throw; holding both behind one pointer lets a nothrow swap commit
- The compiler-generated assignment skips the guarantee; a hand-written body inside one `try` block restores `t1_` automatically if `t2_` throws, with no change to the class layout
- It can, by assigning `t2_` before `t1_`: reversing the order means the member that can throw is handled first, so once `t1_` changes, nothing that could fail is left to run
- It can, by catching the exception and re-assigning a saved copy of the old `t1_` in the handler; the saved copy restores the old state on every path, with no change to the class
<!-- YW5zOjA= -->
> Definition: the strong guarantee is commit-or-rollback, and it is built from operations that cannot fail: do all the work off to the side, then commit with a nothrow step. With two members by value the state passes through "new `t1_`, old `t2_`"; if `t2_`'s assignment throws there, rolling `t1_` back is itself a `T1` operation that may throw, so no rollback is guaranteed. Exception safety therefore constrains class design: put `T1` and `T2` in an `Impl` held by one `unique_ptr`, copy into a temporary `Widget`, and swap the pointers, which cannot throw. The deck's run with an injected `T2` failure shows `t1=new1 t2=old2` for the naive version and `t1=old1 t2=old2` with Pimpl. The tempting "re-assign in the handler" answer forgets that the re-assignment can throw too. "Nearly": side effects of the constructors cannot be undone.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees); Sutter *More Exceptional C++*, *Exception Safety Issues and Techniques* (Items 17–23); Aula/class-04 deck, "Worked example 3: steps" and "Worked example 3: answer and check"

## object-model

Q: Adding one virtual function to `struct Point { int x, y; }` makes `sizeof` grow from 8 to 16 on x86-64. Where do the extra bytes come from, and what does a call through a `Point *` then cost?
- One pointer per virtual function is stored in each object, so a call loads that member and jumps; a second virtual function would grow the object to 24 bytes
- A copy of the class's function table is placed at the end of each object, so a call reads its slot directly, with no load from any other memory
- The `virtual` keyword raises the alignment of `int` members to 8, so `x` and `y` get padding, and the linker resolves each call by name, as for any function
- One vptr per object, at offset 0, points into the class's vtable, moving `x` and `y` to 8 and 12; a call loads the vptr, loads a slot, and calls indirectly
<!-- YW5zOjM= -->
> A polymorphic class gets one vptr per object, pointing into one read-only vtable per class (at the first function slot, after offset-to-top and typeinfo). For the deck's `VPoint` the real layout is vptr 0, `x` 8, `y` 12, 16 bytes. A virtual call costs two dependent loads plus an indirect call and usually blocks inlining; `final` or a known dynamic type lets the compiler devirtualise. One pointer per function, the tempting answer, would make every object grow with every virtual; the table is shared, so a second virtual function adds a slot to the table, not bytes to the object.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "Layout with virtual functions: the vptr" and "Virtual dispatch in real assembly"

Q: Why does g++ emit the member function `Counter::add(long long)` under the symbol `_ZN7Counter3addEx`?
- To hide the function from C code, since a C linker cannot call any function whose name carries the qualification of a C++ class
- The linker matches only names, so scope and parameter types go into the symbol and overloads differ; `extern "C"` turns it off
- To record the return type and size of the function, so that the linker can check each call site against the definition before it resolves it
- To mark the function as a member, since member functions are stored inside each object and the linker must find them through the class table
<!-- YW5zOjE= -->
> The linker knows nothing about C++ types, so the Itanium mangling encodes the qualified name (`N7Counter3addE`) and the parameter types (`x` for `long long`): `add(int)` and `add(long long)` become different symbols, and `c++filt` decodes them. `extern "C"` disables mangling so C and C++ can call each other. The tempting "return type" answer is wrong: return types are not part of an ordinary function's mangled name, which is why overloads cannot differ only in return type. Member functions live in `.text` like any function.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "Name mangling: how overloads survive a C-style linker"

## raii

Q: A class owns a buffer through a raw `char*` and relies on the implicitly generated copy constructor. What goes wrong when an object is copied?
- The copy fails to compile, because raw pointers cannot be copied implicitly
- The copy allocates a new buffer, but forgets to copy the characters into it
- The compiler generates a move instead, so the original object is left empty
- Both objects hold the same pointer, so both destructors free the same buffer
<!-- YW5zOjM= -->
> The implicit copy constructor copies members one by one, so the pointer is copied but not what it points to; when the copy dies the original reads freed memory, and the two destructors free one buffer twice (the deck's run ends with Windows' `STATUS_HEAP_CORRUPTION`; ASan on Linux reports `attempting double-free`). Copying a pointer is perfectly legal, which is why this bug compiles silently.
> Ref: rules/04_cpp-object-model-raii.md, Common pitfalls; Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "Motivation (2): a handle copied by accident" and "MyString: owning a buffer, deep copy"

Q: In `f(new T1, new T2);` with `void f(T1*, T2*);`, the constructor of the second object to be built throws. What happens, and what fixes it?
- Nothing leaks, because the landing pad of each `new` deletes every object created earlier in the same full expression before the exception leaves the call
- Both objects leak, because neither constructor completed before the exception, so neither allocation is undone, and only a `try` around the call can free them
- The first object, already built, leaks, its only pointer being an unnamed temporary; a `unique_ptr` version called with `std::make_unique` gives each an owner at once
- The second object's memory leaks, because a throwing constructor skips `operator delete`; marking both constructors `noexcept` makes the call safe, since nothing then throws
<!-- YW5zOjI= -->
> Each `new T` is an allocation plus a constructor, and its landing pad frees the memory only of *its own* object if that constructor throws. The object built first is complete, but no owner holds it yet, so nothing deletes it: the deck's run shows `live T2=1  LEAK` when `T1()` throws (g++ evaluated right to left; which one leaks depends on the order, that one can leak does not). RAII protects a resource only once an owner holds it; `g(std::make_unique<T1>(), std::make_unique<T2>())` closes the gap, and the run shows no leak. The tempting "nothing leaks" answer stretches the landing pad beyond its own allocation. `noexcept` would turn the throw into `std::terminate`.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (`new` vs `malloc`); Sutter *More Exceptional C++*, *Exception Safety Issues and Techniques* (Items 17–23); Aula/class-04 deck, "Worked example 5: two news in one call — problem" and "Worked example 5: answer and check"

## move

Q: What does `std::move(x)` do by itself?
- It transfers the resources of `x` into a temporary and leaves `x` empty
- It casts `x` to an rvalue reference, so that a move overload can be chosen
- It calls the move constructor of `x` and returns the newly built object
- It marks `x` as destroyed, so that its destructor will not run at scope exit
<!-- YW5zOjE= -->
> `std::move` is `static_cast<T&&>`: it changes the value category and moves nothing; `as_rvalue` compiles to `movq %rdi, %rax; ret`, the same address back. The move happens only if the result binds to a move constructor or move assignment (and on a `const` object it binds to the copy constructor instead). The first option describes what that later move might do, not what `std::move` itself does.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Value categories); Meyers *Effective Modern C++* Ch. 5 *Rvalue References, Move Semantics, and Perfect Forwarding* (Items 23–30); Aula/class-04 deck, "std::move is a cast: it compiles to nothing"

Q: What state is a standard-library object in after it has been moved from?
- It is valid but unspecified: it can be assigned to or destroyed safely
- It holds its old value, since moving only copies the value into the target
- It is destroyed, and any further use of it is undefined behaviour
- It is guaranteed to be empty, like a newly default-constructed object
<!-- YW5zOjA= -->
> A moved-from library object remains valid but in an unspecified state: operations without preconditions (`size()`, `clear()`, assignment, destruction) work, but its contents must not be relied on, and `v[0]` or `front()` may break their preconditions (`-D_GLIBCXX_ASSERTIONS` traps exactly that). It is not destroyed (its destructor still runs later), and "empty" is what libstdc++ happens to do for `vector`, not a promise.
> Ref: rules/04_cpp-object-model-raii.md, Common pitfalls; Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "The moved-from state"

## guarantees

Q: Which exception-safety guarantee does copy-and-swap assignment provide?
- The basic guarantee: invariants hold and nothing leaks, but the target may be half-changed
- The no-throw guarantee: the assignment can never throw, whatever the copy constructor does
- The strong guarantee: either the assignment completes or the target keeps its old value
- No guarantee: if the copy throws, the target is left freed and must not be used again
<!-- YW5zOjI= -->
> The copy is made into the by-value parameter before the target is touched; if it throws, the target is unchanged, and the swap that commits cannot throw. That is commit-or-rollback, the strong guarantee (Theorem 3, given a basic-safe copy constructor and a nothrow destructor and `swap`), paid for with a full copy even when the old buffer would do. The no-throw option fails because building the copy can still throw; the operator is `noexcept` only because the copy happens in the caller.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees), Code patterns; Sutter *More Exceptional C++*, *Exception Safety Issues and Techniques* (Items 17–23); Aula/class-04 deck, "Theorem 3: copy-and-swap assignment gives the strong guarantee" and "Copy assignment: copy-and-swap"

Q: In C++11 and later, what happens if an exception escapes a destructor that is not declared `noexcept(false)`?
- It propagates to the nearest matching `catch`, like any other exception
- It is silently discarded, because a destructor has no caller to report to
- It is undefined behaviour, so the run may go on with a half-destroyed object
- `std::terminate` is called, even inside a `try`: destructors are `noexcept`
<!-- YW5zOjM= -->
> Since C++11 destructors are implicitly `noexcept`, and a throw escaping a `noexcept` function calls `std::terminate`; the deck's `Bad` program terminates even though the object lives inside a `try` with `catch (...)`, and g++ warns that the throw "will always call terminate". Propagation, the tempting answer, is what a C++98 programmer expects; even with `noexcept(false)`, a destructor that throws during unwinding terminates. Release functions that can fail belong in an explicit `close()` member.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees); Stroustrup *A Tour of C++* 2e Ch. 1–5; Aula/class-04 deck, "Destructors must not throw"
