---
quiz: "Class 13 — C++ templates, the STL and the cost model: concepts"
tags:
  foundations: "Foundations: deduction rules and measuring allocations"
  templates: "Templates and instantiation"
  containers: "Containers, layout and algorithms"
  smart-ptr: "Smart pointers"
---

## foundations

Q: In `template <class T> void f(T&& x);`, the parameter `T&&` with `T` deduced is a forwarding reference. Given `const int cx = 0;`, what are `T` and the type of `x` for the calls `f(cx)` and `f(27)`?
- `f(cx)`: `T` is `const int`, `x` is `const int&&`; `f(27)`: `T` is `int`, `x` is `int&&`
- `f(cx)`: `T` is `int`, `x` is `const int&`; `f(27)`: `T` is `int&&`, `x` is `int&&`
- `f(cx)`: `T` is `const int&`, `x` is `const int&`; `f(27)`: `T` is `int`, `x` is `int&&`
- `f(cx)`: rejected, as `T&&` binds rvalues only; `f(27)`: `T` is `int`, `x` is `int&&`
<!-- YW5zOjI= -->
> Definition at work: when `T` is deduced, `T&&` is a forwarding reference, not an rvalue reference. For an lvalue argument `T` is deduced as an lvalue reference (`const int&`, keeping the `const`), and reference collapsing turns `const int& &&` into `const int&`; for the rvalue `27`, `T` is plain `int` and `x` is `int&&`. So `T` records the value category, which is what `std::forward<T>` reads later to move or copy.
> The tempting `const int&&` treats `T&&` as an ordinary rvalue reference, which could not bind the lvalue `cx` at all; without the special deduction rule and collapsing, one template could not accept both lvalues and rvalues, and perfect forwarding would break.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Forwarding); Meyers *Effective Modern C++* Ch. 1 *Deducing Types*; Aula/class-13 deck, "Template argument deduction (EMC++ Item 1, in brief)" and "Variadic templates and perfect forwarding"

Q: A program replaces the global `operator new` with a version that bumps an atomic counter, pushes 10,000 `int`s into a `std::vector` built with g++ 15 at `-O2`, and reads the counter before and after. It reports 0 allocations. Which explanation and fix match the course?
- libstdc++'s `std::vector<int>` keeps up to 10,000 elements in an inline buffer inside the object, so no heap call is made; use `std::deque`, whose blocks always come from the heap
- A replaced `operator new` is called only by `new` expressions in user code, never through `std::allocator`; count with a custom allocator passed as a template argument
- The counter's increments stay invisible to the reading code until a fence; load it with `memory_order_seq_cst` or build with `-pthread` so the updates become visible
- g++ may delete `new`/`delete` pairs and assumes a replaced `operator new` touches no global state; build with `-fno-allocation-dce -fno-assume-sane-operators-new-delete`
<!-- YW5zOjM= -->
> Empirical method and its threat: a replaced global `operator new` counts every allocation of every container, but only if the compiler keeps the calls and the counter reads where the source puts them. g++ may remove matching `new`/`delete` pairs (`-fallocation-dce`), and from g++ 15 it assumes a replaced `operator new` touches no global state, so counter reads move across the calls; the course observed exactly 0 allocations for 10,000 `push_back`s until both optimisations were turned off, after which the count matches the growth formula (15 for 10,000 `int`s).
> The tempting allocator explanation is wrong: `std::allocator` does call the global `operator new`, which is why one replacement counts every container the same way; and `std::vector` has no inline buffer (that is the small-buffer optimisation the lab adds to `small_vector`).
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Cost model); Andrist & Sehr *C++ High Performance* 2e Ch. 4 *Data Structures*; Aula/class-13 deck, "Counting allocations: replace the global operator new" and "Lab 13: allocation counts of the starter (real output)"

## templates

Q: Why must the definition of a function template usually live in a header?
- Templates are compiled once in the header's own object file and linked by name
- Each TU that uses it instantiates it, so each must see the full definition
- The linker can only merge template copies whose definitions sit in headers
- A template in a `.cpp` file is compiled as a plain function and loses its types
<!-- YW5zOjE= -->
> A template is a recipe: code is produced in every TU that uses a given argument set, and the compiler needs the definition there to produce it. The linker then keeps one copy of the duplicates (COMDAT).
> A header has no object file of its own; putting the definition in a `.cpp` file is what produces undefined references at link time, because the other TUs see only a declaration and instantiate nothing.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Instantiation), Common pitfalls; Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Templates*); Aula/class-13 deck, "Instantiation: definitions" and "Pitfalls: templates"

Q: What does an `extern template` declaration for a specialisation do in a translation unit?
- It suppresses implicit instantiation of that specialisation in this TU
- It exports the definition, so other TUs can use it without the header
- It forces that specialisation to be instantiated again in every TU
- It gives the template C linkage, so the linker skips name mangling
<!-- YW5zOjA= -->
> `extern template` promises that the instantiation exists elsewhere, so this TU does not generate it (it may still inline it); one explicit instantiation definition in a single `.cpp` then provides the code for the whole program, cutting compile time and duplicate code.
> It does not export anything: the users still include the header with the definition; it only stops this TU from instantiating it.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Instantiation); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Templates*); Aula/class-13 deck, "Instantiation: definitions" and "Code bloat and extern template"

## containers

Q: Which description of `std::vector<T>` on x86-64 matches the course?
- Three pointers, 24 bytes; contiguous; amortised O(1) `push_back`
- One pointer, 8 bytes; contiguous storage; O(1) insertion at the front
- Two pointers, 16 bytes; fixed-size blocks; O(1) push at both ends
- Three pointers, 24 bytes; one heap node per element; stable on growth
<!-- YW5zOjA= -->
> A vector holds begin, end and capacity-end pointers (24 bytes observed with libstdc++); elements are contiguous and geometric growth makes `push_back` amortised constant time.
> Fixed-size blocks with constant-time push at both ends describe `std::deque`, and one heap node per element describes `std::list`.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "std::vector: three pointers and a contiguous buffer"

Q: Why is traversing a `std::list` often slow even though each step is $O(1)$?
- Each step restarts from the head, since a list iterator stores only an element index
- Each element is its own heap node, so each step chases a pointer that may miss
- Each step takes the list's internal lock, since list nodes may be shared by threads
- Each step copies the node's value, since list iterators return elements by value
<!-- YW5zOjE= -->
> Big-O counts operations; the memory hierarchy prices them. Scattered nodes give one cache line per node in an order the prefetcher cannot guess, so a `vector` scan is usually much faster for the same $n$.
> Standard containers carry no internal locks, and list iterators hold a node pointer, not an index.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::list`, Cost model); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "Choosing a container is choosing a memory layout" and "Node-based containers: list and map"

Q: A `std::vector<int> v` holds `1 2 3 1 2 3 1 2 3`. Right after `auto it = std::remove(v.begin(), v.end(), 3);`, with no other call, what is the state of `v`?
- Size 6: the three 3s are destroyed and `it` equals the new `v.end()`
- Size 6 but capacity 9, so `it` points at the first spare, unused slot
- Size 9: the kept values sit in order at the front, and `it` is their end
- Size 9: every 3 is moved to the back, so the tail is always `3 3 3`
<!-- YW5zOjI= -->
> `std::remove` sees only an iterator range, so it cannot change the container's size: it moves the kept elements to the front, in order, and returns the new logical end. The size stays 9 until `v.erase(it, v.end())` (or C++20 `std::erase(v, 3)`); the course observed `1 2 1 2 1 2 1 2 3` before the erase.
> The tempting "3s moved to the back" is wrong: the values past `it` are unspecified leftovers, not the removed elements, and `remove` without `erase` is a listed pitfall.
> Ref: rules/13_cpp-templates-stl.md, Other refs (Sutter, Items 1–11); Sutter *More Exceptional C++*, *Generic Programming and the C++ Standard Library* (Items 1–11); Aula/class-13 deck, "Worked example 2: steps and observed output" and "Pitfalls: containers"

## smart-ptr

Q: A program creates two `std::shared_ptr<T>` objects by calling the constructor on the same raw pointer twice. What happens?
- They share one control block, so the count is two and the object dies once
- The second constructor finds the existing owner and throws an exception
- The second one silently becomes a `weak_ptr`, as the object has an owner
- Two control blocks each reach zero and delete the object: a double delete
<!-- YW5zOjM= -->
> Each construction from a raw pointer makes a new control block that does not know about the other, so the object is deleted twice. Create the first owner with `make_shared` and copy it.
> Only copying an existing `shared_ptr` shares a control block.
> Ref: rules/13_cpp-templates-stl.md, Common pitfalls; Meyers *Effective Modern C++* Ch. 4 *Smart Pointers*; Aula/class-13 deck, "Pitfalls: ownership and closures"

Q: What does a `std::shared_ptr<T>` hold, and how are its reference counts updated?
- One pointer to the object; counts sit in a global table under a lock
- Two pointers, to object and control block; counts change atomically
- Two pointers, to object and control block; counts change non-atomically
- One pointer to a block holding the object; counts change in the deleter
<!-- YW5zOjE= -->
> A `shared_ptr` is two pointers wide (16 bytes observed), and its control block holds strong and weak counts updated with atomic operations so copies can cross threads; that traffic is why `shared_ptr` everywhere is a pitfall.
> `unique_ptr` with the default deleter is the one that is a single raw pointer and costs nothing at run time.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Smart pointers); Meyers *Effective Modern C++* Ch. 4 *Smart Pointers*; Aula/class-13 deck, "Smart pointers: where the counts live" and "Where the bytes live: check with sizeof (observed)"

Q: What does `std::make_shared<T>` save compared with `shared_ptr<T>(new T)`, and what is the catch?
- One allocation for object and control block; the object is destroyed only when no `weak_ptr` is left
- No allocation for the control block at all; the object can never be observed through a `weak_ptr`
- One allocation for object and control block; the memory lives until the last `weak_ptr` dies
- Two allocations made back to back; the counts give up their atomic updates as the price
<!-- YW5zOjI= -->
> Object and control block share one allocation. The object is destroyed when the strong count reaches zero, but the shared block cannot be freed until the weak count does too; the course measured `~Big()` at the last `shared_ptr` and the deallocation only at the last `weak_ptr`.
> Destruction still happens at the last strong owner; it is the memory, not the object's lifetime, that outlives it.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Smart pointers); Meyers *Effective Modern C++* Ch. 4 *Smart Pointers*; Aula/class-13 deck, "The shared_ptr lifecycle as a state machine" and "Worked example 5: answers, verified"
