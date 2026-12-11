---
quiz: "Class 04 — C++ object model, RAII and move semantics: concepts"
tags:
  raii: "Objects, lifetime and RAII"
  special-members: "Special members and the rule of 0/3/5"
  move: "Value categories, move and copy elision"
  guarantees: "Exception safety"
---

## raii

Q: What makes RAII work in C++?
- The compiler emits destructor calls at every scope exit, including exception unwinding
- The runtime runs a garbage collector that frees each resource once nothing refers to it
- The programmer registers a cleanup handler, which the C++ runtime calls at program exit
- The operating system reclaims every resource of the process when `main` finally returns
<!-- YW5zOjA= -->
> Construction starts an object's lifetime and destruction ends it; for automatic objects the compiler inserts the destructor call on every exit path, normal return or unwinding. That is what lets a wrapper release a resource reliably. C++ has no garbage collector, and process-exit cleanup is too late for files or locks held during the run.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Object = storage + lifetime); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Constructors and destructors are inserted calls"

Q: At the machine level under the System V ABI, how does a non-virtual member function receive the object it is called on?
- Through a pointer stored in the object's first eight bytes, read at the start of the call
- Through a global variable that the compiler sets to the current object just before the call
- Through a hidden `this` parameter, passed in `%rdi` like an ordinary first argument
- Through the stack, where the whole object is copied above the return address
<!-- YW5zOjI= -->
> A member function is an ordinary function with a hidden first parameter, `this`, which the System V ABI passes in `%rdi`. A pointer in the object's first bytes is the vptr, which exists only for classes with virtual functions and is used to find the function, not to receive the object.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Layout); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "A member function is a function with a hidden pointer"

## special-members

Q: A class's members are `std::string`, `std::vector<int>` and `std::unique_ptr<Node>`. What does the rule of zero say about its special members?
- Write all five, because the members manage heap memory that needs to be released
- Write none of the five: the members are RAII types and the defaults do the right thing
- Write only the destructor, so that the heap memory owned by the members is freed
- Delete the copy operations and write the moves, because a `unique_ptr` is involved
<!-- YW5zOjE= -->
> When every member already manages its own resource, the compiler-generated operations compose correctly (copying a `unique_ptr` member is simply ill-formed, which is the right outcome). Writing only a destructor is worse than writing nothing: it suppresses the implicit moves.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Rule of zero / three / five); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "The special member functions and the rule of 0/3/5"

Q: A class owns a buffer through a raw `char*` and relies on the implicitly generated copy constructor. What goes wrong when an object is copied?
- The copy fails to compile, because raw pointers cannot be copied implicitly
- The copy allocates a new buffer, but forgets to copy the characters into it
- The compiler generates a move instead, so the original object is left empty
- Both objects hold the same pointer, so both destructors free the same buffer
<!-- YW5zOjM= -->
> The implicit copy constructor copies members one by one, so the pointer is copied but not what it points to; the two destructors then free one buffer twice, which ASan reports as a double free. Copying a pointer is perfectly legal, which is why this bug compiles silently.
> Ref: rules/04_cpp-object-model-raii.md, Common pitfalls; Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "MyString: owning a buffer, deep copy"

Q: A class declares a destructor but no copy or move operations. What happens to its implicit move operations?
- They are not generated, so an rvalue argument falls back to the copy operations
- They are generated as usual, because only a user-declared copy would suppress them
- They are generated but deleted, so passing an rvalue of the class fails to compile
- They are generated as `noexcept` moves that call the destructor on the source
<!-- YW5zOjA= -->
> Declaring a destructor or a copy operation suppresses the implicit moves, so code that looks like it moves actually copies. The second option is the common belief; the destructor counts too. Declaring a move operation is the case that deletes the implicit copies, not the reverse.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Special members); Stroustrup *A Tour of C++* 2e ch. 1–5

## move

Q: What does `std::move(x)` do by itself?
- It transfers the resources of `x` into a temporary and leaves `x` empty
- It casts `x` to an rvalue reference, so that a move overload can be chosen
- It calls the move constructor of `x` and returns the newly built object
- It marks `x` as destroyed, so that its destructor will not run at scope exit
<!-- YW5zOjE= -->
> `std::move` is `static_cast<T&&>`: it changes the value category and moves nothing. The move happens only if the result binds to a move constructor or move assignment. The first option describes what that later move might do, not what `std::move` itself does.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Value categories); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Value categories and rvalue references"

Q: In C++17, given `MyString f();`, how is `s` built in `MyString s = f();`?
- By the move constructor, because the result of `f()` is a temporary that can be moved
- By the copy constructor, because only a named local can be moved out of a function
- By a copy that the optimiser may remove, depending on the optimisation level
- In place: initialising from a prvalue of the same type calls no copy or move constructor
<!-- YW5zOjM= -->
> Since C++17, initialising an object from a prvalue of the same type is guaranteed copy elision: `f` constructs its result directly in `s`, and no copy or move constructor is called or even required. The move option was the pre-C++17 view; NRVO, for a named local, is the case that stays optional.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Copy elision); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Copy elision and returning by value"

Q: What state is a standard-library object in after it has been moved from?
- It holds its old value, since moving only copies the value into the target
- It is destroyed, and any further use of it is undefined behaviour
- It is valid but unspecified: it can be assigned to or destroyed safely
- It is guaranteed to be empty, like a newly default-constructed object
<!-- YW5zOjI= -->
> A moved-from object remains valid but in an unspecified state: you may destroy it or assign a new value, but must not rely on its contents. It is not destroyed (its destructor still runs later), and "empty" is common in practice but not promised.
> Ref: rules/04_cpp-object-model-raii.md, Common pitfalls; Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Move: steal the buffer, leave the source empty"

## guarantees

Q: Why should a move constructor be marked `noexcept` for `std::vector` to use it when it reallocates?
- Otherwise the vector copies instead, to keep the strong guarantee if an element throws midway
- Otherwise the program fails to compile, because the vector requires `noexcept` element types
- Otherwise the vector moves anyway but calls `std::terminate` as soon as a move throws
- Otherwise the compiler cannot inline the move constructor into the reallocation loop
<!-- YW5zOjA= -->
> If a move threw halfway through reallocation, some elements would already be moved out and the old state could not be restored. So `std::vector` uses `std::move_if_noexcept`: it moves only when the move cannot throw and copies otherwise. Nothing fails to compile; growth just silently copies.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees); Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Exception safety and noexcept"

Q: Which exception-safety guarantee does copy-and-swap assignment provide?
- The basic guarantee: invariants hold and nothing leaks, but the target may be half-changed
- The no-throw guarantee: the assignment can never throw, whatever the copy constructor does
- The strong guarantee: either the assignment completes or the target keeps its old value
- No guarantee: if the copy throws, the target is left freed and must not be used again
<!-- YW5zOjI= -->
> The copy is made into the parameter before the target is touched; if it throws, the target is unchanged, and the swap that commits cannot throw. That is commit-or-rollback, the strong guarantee, paid for with a full copy. The no-throw option fails because building the copy can still throw.
> Ref: rules/04_cpp-object-model-raii.md, Key concepts (Exception guarantees), Code patterns; Stroustrup *A Tour of C++* 2e ch. 1–5; Aula/class-04 deck, "Copy assignment: copy-and-swap"
