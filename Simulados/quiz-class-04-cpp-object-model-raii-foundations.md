---
quiz: "Class 04 — C++ object model, RAII and move semantics: foundations"
tags:
  foundations: "Foundations: lifetime, construction and RAII"
  formal-setup: "Formal setup: object model and value categories"
  conditions: "Invariants and correctness of special members"
  assumptions: "Assumptions: noexcept moves and copy elision"
  formal-results: "Stated rules: vector guarantees and special members"
  empirics: "Checking call counts and costs"
---

## foundations

Q: In `void g() { A a; { B b(a); C c; work(c); } more(); }`, suppose the constructor of `C` throws after all of `C`'s own members were fully constructed. Which destructors run during unwinding, and why?
- `~C`, `~B` and `~A`, in that order, because every object named in the block has had its storage reserved on the stack, and unwinding destroys every object whose storage exists in the frame
- None of them, because destructors are emitted only at normal scope exits such as fall-through and `return`; on an exception the stack frame is released at once, so cleanup belongs in a `catch` block
- `~A` and then `~B`, because unwinding destroys objects in their order of construction, and `c` is skipped since its constructor threw; the members of `C` leak, as they belong to an object never built
- The destructors of `C`'s constructed members, then `~B` and `~A`; `c`'s lifetime never began, so `~C` does not run, and fully built objects are destroyed in reverse order of construction
<!-- YW5zOjM= -->
> Definition: an object's lifetime begins when its constructor completes and ends when its destructor starts. Condition: a destructor runs only for an object whose lifetime began, and the compiler emits destructor calls at every scope exit, exception unwinding included, in reverse order of construction. Result: `c` was never an object, so `~C` must not run (its invariant was never established), but the members `C` had already built are destroyed, then `b`, then `a`. That is exactly what RAII relies on: no resource acquired by a completed constructor leaks on any path. The tempting distractor runs `~C` because the storage exists; storage is not an object. Destruction order is reverse, not forward, and no `catch` is needed for cleanup.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Object = storage + lifetime); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Constructors and destructors are inserted calls"

Q: `Vec<T>` obtains raw storage with `::operator new(cap * sizeof(T))`, builds elements with placement `new`, and on growth calls `std::destroy` and `::operator delete`. Why separate allocation from construction this way, and which calls must pair?
- Separation only saves time; `new T[cap]` would be equivalent, since it also leaves the extra slots unconstructed, and a single `delete[]` would destroy exactly the elements that were ever pushed
- Storage for `cap` slots holds no objects until placement `new` begins each lifetime; each constructed element needs one explicit destructor call before `::operator delete` frees storage, which runs no destructors
- Placement `new` both allocates and constructs, so each element owns its own slot; `std::destroy` then frees every slot, and `::operator delete` is only needed for the bookkeeping pointers of the vector
- The split lets `Vec<T>` skip destructors entirely: `::operator delete` runs the destructor of every slot in the buffer, constructed or not, so the explicit `std::destroy` call only serves to zero the memory
<!-- YW5zOjE= -->
> The object model separates storage from objects: `new T(args)` is `operator new` (allocation) plus a constructor, and `delete p` is a destructor plus `operator delete`. A vector needs capacity without elements, so it allocates raw storage, begins each element's lifetime with placement `new` (constructor only, on storage you supply) and ends it with an explicit destructor call (`p->~T()` or `std::destroy`); `::operator delete` then returns the bytes and runs no destructor. The tempting distractor uses `new T[cap]`, which default-constructs all `cap` elements (and requires a default constructor), while `delete[]` destroys all of them, including slots that were never pushed. Placement `new` does not allocate.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (`new` vs `malloc`); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Vec<T>: a growable array from the machine up" and "Vec<T>::push_back with placement new"

## formal-setup

Q: On x86-64 Linux, which model of what a C++ class object contains, and of how its member functions reach it, is correct?
- The object holds only its non-static data members, in C struct layout; functions and static members live elsewhere, a call passes `this` as a hidden first argument, and virtuals add one vptr per object
- The object holds its data members followed by a pointer to each member function, which is how a call finds the code; static members are stored once per object, and virtual functions add no storage at all
- The object holds its data members and a copy of the class's function table, so that calls need no hidden argument; static members live outside it, and each virtual function adds one pointer to every object
- The object holds only its data members, but in an order the compiler chooses to minimise padding; member functions receive the object in `%rax`, and virtual functions are resolved by name at link time
<!-- YW5zOjA= -->
> The model is "C struct plus compiler-inserted calls". A class without virtual functions has the data layout of the C struct with the same members (`sizeof(Counter) == 8` for one `long long`). A non-static member function is an ordinary function whose first argument is `this`, in `%rdi` under the System V ABI (an `addq` of 1 to `(%rdi)` for `++n`), and static members are ordinary globals. Virtual functions add one vptr per object, pointing to one table per class; the table itself is not copied into objects. The tempting distractor stores function pointers in each object, which would make every object grow with every method. Members keep declaration order, as in C.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "A member function is a function with a hidden pointer" and "Layout with virtual functions: the vptr"

Q: Given the overloads `void take(MyString &&s);` and `void take(const MyString &s);`, the function `void f(MyString &&s) { take(s); }` is called as `f(MyString("x"))`. Which overload does the inner call select, and why?
- The `&&` overload, because `s` was declared as an rvalue reference and so keeps the category of the temporary it was bound to; no cast is needed to pass ownership on to `take`
- The call is ambiguous, because a named rvalue reference matches both overloads equally well, and the compiler rejects it until one of them is removed or `s` is cast explicitly
- The `const &` overload, because a named rvalue reference is an lvalue inside the function; to reach the move overload `f` must write `take(std::move(s))`, a cast to an xvalue
- The `&&` overload, because the argument `MyString("x")` is a prvalue, and overload resolution inside `f` looks at the category of the expression that the caller of `f` passed
<!-- YW5zOjI= -->
> Value category is a property of an *expression*, not of a variable's declared type. The expression `s` names a variable, so it is an lvalue even though its type is `MyString &&`; an lvalue cannot bind to `MyString &&`, so overload resolution picks `const MyString &`. `std::move(s)` is `static_cast<MyString &&>(s)`, which produces an xvalue and selects the move overload; it moves nothing by itself. The tempting distractor confuses the reference's type with the category of the expression that uses it. Overload resolution looks only at the argument expression at the call site, and there is no ambiguity, since only one overload is viable.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Value categories); Meyers *Effective Modern C++* ch. 5 (items 23–30); Aula/class-04 deck, "Value categories and rvalue references"

## conditions

Q: A move constructor `MyString(MyString &&o) noexcept` copies `o.data_` and `o.len_` into the new object. Which further condition must it meet before returning, and why?
- It must free `o.data_`, because the moved-from object will never be used again and its destructor is skipped, so the buffer would otherwise leak when `o` goes out of scope
- It must leave `o` satisfying the class invariant, such as `data_` null and `len_` 0, since `o` is still destroyed and may be assigned to; else both objects free one buffer
- It must leave `o` untouched, because `std::move` already marked `o` as expired, and the compiler will not call the destructor of an object whose resources were moved out of it
- It must copy the characters into a new buffer, because a move that shares the pointer would violate the strong guarantee, and `noexcept` promises that no allocation can fail
<!-- YW5zOjE= -->
> A moved-from object is still an object: its lifetime continues, its destructor will run, and it may be assigned to or destroyed. So the move constructor must leave it in a state that satisfies the class invariant. For `MyString` that is `data_ == nullptr`, `len_ == 0`; `delete[] nullptr` is a no-op, so the destructor needs no special case (`File` likewise leaves `fp_` null via `std::exchange`). Leaving `o` untouched, the tempting answer, means two objects own one buffer and both destructors free it: a double free that ASan reports. `std::move` is only a cast and marks nothing. Freeing the buffer would destroy what was just transferred, and copying the characters defeats the point of an $O(1)$ move.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Value categories), Code patterns; Meyers *Effective Modern C++* ch. 5 (items 23–30); Aula/class-04 deck, "Move: steal the buffer, leave the source empty" and "An RAII class for a C resource"

Q: A hand-written copy assignment for a class owning `char *data_` runs `delete[] data_; data_ = new char[o.len_ + 1];` and then copies the characters of `o`. Which correctness conditions does it violate?
- None, provided the class also has a destructor: a self-assignment `a = a` copies the characters onto themselves, and if `new` throws, the destructor later frees whatever `data_` holds
- Only efficiency: it allocates even when the old buffer is large enough, which copy-and-swap avoids by reusing the existing buffer whenever the new length fits inside the old capacity
- Only the rule of five: as long as the move operations are also declared, the compiler inserts a self-assignment test and a rollback, so the hand-written body itself is correct as it stands
- Self-assignment reads the buffer it just freed, and if `new` throws, `data_` dangles so the destructor frees it twice; it breaks the class invariant and gives not even the basic guarantee
<!-- YW5zOjM= -->
> Two conditions fail. Self-assignment safety: with `a = a`, `o.data_` is the buffer just deleted, so the copy reads freed memory. Exception safety: if `new` throws, `data_` still points at the freed buffer, so the invariant "`data_` owns a live buffer of `len_ + 1` bytes" no longer holds and the destructor will free it again; that is below even the basic guarantee (no leaks, invariants hold). Copy-and-swap fixes both: the copy is built in the by-value parameter before `*this` is touched (strong guarantee), and the swap cannot throw. The tempting "only efficiency" distractor inverts the trade-off: copy-and-swap always allocates, it never reuses the buffer. The compiler inserts no self-test or rollback.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees), Common pitfalls; Sutter *More Exceptional C++* (exception-safety items); Aula/class-04 deck, "Copy assignment: copy-and-swap"

## assumptions

Q: `Vec<T>::grow` allocates a new buffer, moves the elements into it with `std::uninitialized_move_n`, destroys the old ones and switches pointers last. Which assumption does this make about `T` if `push_back` is to keep the strong guarantee, and what breaks without it?
- It assumes `T` is trivially copyable; for any other `T` the move leaves the old buffer unchanged, so the only risk is a slower growth that ends up copying the bytes twice
- It assumes `T` has a default constructor; without one, `::operator new` cannot fill the new buffer, and the code fails to compile instead of failing at run time
- It assumes moving `T` cannot throw; if a move throws halfway, the old elements already moved from are left in unspecified states, so the vector cannot roll back to its previous value
- It assumes the destructor of `T` is `noexcept`; if a destructor throws, the moved elements are copied back, and the strong guarantee still holds because the old buffer is freed last
<!-- YW5zOjI= -->
> "Switch pointers last" gives commit-or-rollback only if every step before the commit leaves the old buffer intact. Copying does; moving does not, because each move modifies its source. If moving is `noexcept`, no step can fail after the first move, so the assumption buys the cheap $O(1)$-per-element transfer with the strong guarantee. Without it, a throw in the middle leaves some old elements moved-from and the original value is lost. That is why `std::vector` uses `std::move_if_noexcept` and copies when the move may throw, and why a missing `noexcept` silently turns growth into deep copies. The tempting answer about destructors misses that destructors are implicitly `noexcept` already; `::operator new` constructs nothing, so no default constructor is needed.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees); Meyers *Effective Modern C++* ch. 5 (items 23–30); Aula/class-04 deck, "Vec<T>::push_back with placement new" and "Exception safety and noexcept moves"

Q: A class `Lock` has its copy and move constructors deleted. In C++17, `Lock make1() { return Lock(m); }` compiles, but `Lock make2() { Lock l(m); return l; }` does not. What does relying on copy elision buy here, and why does it fail for `make2`?
- A prvalue that initialises an object of its type is that object, so `make1` needs no copy or move; NRVO is only permitted, so `make2` still needs an accessible move or copy constructor
- Both elisions are guaranteed since C++17, but `make2` fails because a named local can only be returned by reference; writing `return std::move(l);` makes it compile and keeps the elision intact
- `make1` compiles because the compiler silently generates a move constructor for prvalues even when it is deleted; `make2` fails because NRVO is forbidden for classes with deleted special members
- Elision is an optimisation applied only at `-O2`; `make1` compiles because the temporary is constructed directly in the caller's slot, while `make2` fails because gcc never elides named locals
<!-- YW5zOjA= -->
> Since C++17 a prvalue is not a temporary that gets copied: it initialises its result object directly (the callee builds in the caller's return slot, whose address arrives in `%rdi`). So `make1` needs no copy or move constructor at all, and non-movable types can be returned from factories. NRVO, returning a named local, is allowed but not required; the language still checks that the return could be done by moving (or copying), and both are deleted here, so `make2` is ill-formed even if the compiler would elide. The tempting distractor adds `std::move`: it still needs the deleted move constructor and, in general, blocks NRVO. Elision is a language rule, not an optimisation level.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Copy elision); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Copy elision and returning by value"

## formal-results

Q: The standard specifies what `std::vector<T>::push_back` guarantees if an exception is thrown while it reallocates. Which statement of the guarantee and of its hypotheses is correct and complete?
- It always has no effect, whatever `T` is, because the vector copies every element into the new buffer and only then frees the old one; moving is used only when `T` cannot be copied at all
- It has no effect only if the move constructor of `T` is `noexcept`; for every other `T` the guarantee is basic, as the vector always moves the elements whether or not moving can throw
- It has no effect if `T` is copyable, because the vector always copies during reallocation; for a move-only `T` the code does not compile, since `push_back` requires a copy constructor
- It has no effect if `T` is copy-insertable or has a `noexcept` move, which is why a throwing move is replaced by a copy; for a move-only `T` whose move may throw, effects are unspecified
<!-- YW5zOjM= -->
> The strong guarantee has a disjunctive hypothesis: `T` can be copied, or `T`'s move cannot throw. Under either, the vector can transfer elements without risking the old buffer: it moves when the move is `noexcept` and copies otherwise (`std::move_if_noexcept`). When neither holds (a move-only type whose move may throw), the vector has no safe option, moves anyway, and the standard leaves the effects unspecified. The tempting distractor says the vector always moves and settles for the basic guarantee; it copies precisely to avoid that. It does not always copy either, which would make a vector of `std::unique_ptr` impossible.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees); Meyers *Effective Modern C++* ch. 5 (items 23–30); Aula/class-04 deck, "Exception safety and noexcept moves"

Q: Which statement of the rules for implicitly declared special members, and of the rule of zero and the rule of five built on them, is correct and complete?
- Declaring a destructor or copy operation suppresses the implicit moves, so rvalues get copied; declaring a move deletes the implicit copies; self-managing members need none of the five, a raw resource all five
- Declaring any special member suppresses all the other implicit ones, so a class with a destructor has no copy constructor; the rule of five follows, and the rule of zero applies only to classes with no members
- Declaring a destructor suppresses the implicit copies but keeps the implicit moves, so such a class becomes move-only; declaring a move operation leaves the copies in place, and the rule of three covers all cases
- Declaring a move operation suppresses the implicit destructor, so the class must write one; declaring a copy operation has no effect on the moves, and the rule of zero means writing all five as `= default`
<!-- YW5zOjA= -->
> The generation rules have two directions. A user-declared destructor, copy constructor or copy assignment suppresses the implicit move operations; the copies are still generated, so moving an rvalue silently copies. A user-declared move operation makes the implicit copy operations deleted. The rules of thumb follow: if every member manages itself (`std::string`, `std::vector`, `std::unique_ptr`), declare none of the five (rule of zero); if the class owns a raw resource, it needs all five, or deleted copies. The tempting distractor says a destructor removes the copies: it does not, and that is the double-free trap of a class with an owning pointer and a destructor only. No declaration suppresses the implicit destructor.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Special members; Rule of zero / three / five); C++ Core Guidelines C.20–C.22; Aula/class-04 deck, "The special member functions and the rule of 0/3/5"

## empirics

Q: You add `puts` to every special member of `S` and run `S make2() { S s; return s; }` with `S x = make2();`, built with two compilers, or with g++ plus `-fno-elide-constructors`. How should differing outputs be read?
- Any difference is a compiler bug, because C++17 made every elision guaranteed: a conforming build prints exactly one default constructor and one destructor for `x` in all cases
- The output depends only on the optimisation level: at `-O0` every compiler prints a copy and at `-O2` none, so the test should be run at `-O2` and its result taken as the language rule
- Both conform, as NRVO is permitted, not required: one build prints only the default constructor, another adds a move and a destructor for `s`; `return S{};` gives one constructor everywhere
- The extra lines come from `puts` itself, which constructs temporary strings, so instrumenting special members with output cannot measure how many constructor calls really happen
<!-- YW5zOjI= -->
> Instrumenting special members is how the class checks predicted call counts, but the measurement is only meaningful against the rule it tests. Guaranteed elision (a prvalue such as `return S{};`) gives one constructor call on every conforming build, flags included. NRVO is a permission, so a build that does not apply it (another compiler, or `-fno-elide-constructors`) treats `s` as an rvalue and calls the move constructor, then destroys `s`; both outputs are correct. The tempting distractor reads one compiler's output at `-O2` as the language rule, which is exactly the threat: an observed count shows what one build did, not what the standard requires. `puts` takes a C string and constructs nothing.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Copy elision); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Worked exercise: count the special member calls" and "Copy elision and returning by value"

Q: A colleague claims `void take(std::unique_ptr<int> p)` costs the same as `void take(int *p)` because `sizeof(std::unique_ptr<int>) == sizeof(int *)`. How should the claim be tested, and what does the test show on x86-64 Linux?
- Time a million calls of each at `-O0` with a wall clock, since `-O0` keeps every call; equal times confirm the claim, and the equal `sizeof` already shows the ABI treats both alike
- Read the caller's `-O2` code in Compiler Explorer: the Itanium ABI passes a type with a non-trivial destructor in memory, so the caller makes a temporary, passes its address, destroys it
- Compare `sizeof` on several compilers; since the size matches everywhere, the claim holds on every ABI, and `-O2` code would only reveal the inlined body of `take`, not the calling convention
- Run both under ASan and compare the reports; no memory error shows that the smart pointer is passed in `%rdi` like the raw pointer, since a stack temporary would trigger an ASan report
<!-- YW5zOjE= -->
> Cost claims are tested by reading the optimised code, not by intuition about sizes: the deck's rule is to check them in Compiler Explorer at `-O2`. Equal `sizeof` is not the criterion the ABI uses. Under the Itanium C++ ABI, a class with a non-trivial copy/move constructor or destructor is passed in memory: the caller materialises the argument in a stack slot, passes its address, and runs the destructor after the call, where the raw pointer travels in `%rdi`. The tempting distractor times calls at `-O0`, which measures spilled, uninlined code and swamps the difference in noise. ASan checks memory errors; a correctly used stack temporary raises none.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "What it costs at the machine level"
