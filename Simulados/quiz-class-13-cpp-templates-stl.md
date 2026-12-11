---
quiz: "Class 13 — C++ templates, the STL and the cost model: concepts"
tags:
  templates: "Templates, concepts and lambdas"
  containers: "Containers, layout and invalidation"
  smart-ptr: "Smart pointers"
---

## templates

Q: Why must the definition of a function template usually live in a header?
- Templates are compiled once in the header's own object file and linked by name
- Each TU that uses it instantiates it, so each must see the full definition
- The linker can only merge template copies whose definitions sit in headers
- A template in a `.cpp` file is compiled as a plain function and loses its types
<!-- YW5zOjE= -->
> A template is a recipe: code is produced in every TU that uses a given argument set, and the compiler needs the definition there to produce it. The linker then merges the duplicates.
> A header has no object file of its own; putting the definition in a `.cpp` file is what produces undefined references at link time.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Templates*, *Concepts and Generic Programming*)

Q: What does an `extern template` declaration for a specialisation do in a translation unit?
- It suppresses implicit instantiation of that specialisation in this TU
- It exports the definition, so other TUs can use it without the header
- It forces that specialisation to be instantiated again in every TU
- It gives the template C linkage, so the linker skips name mangling
<!-- YW5zOjA= -->
> `extern template` promises that the instantiation exists elsewhere, so this TU does not generate it, cutting compile time and duplicate code.
> It does not remove the need for the definition in a header; it only stops this TU from instantiating it.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Templates*, *Concepts and Generic Programming*)

Q: Inside a function template, what does `if constexpr` do?
- It evaluates both branches at compile time and keeps the faster one for that type
- It becomes a run-time check that the optimiser may later remove for that type
- It discards the untaken branch at compile time, so it need not compile for that type
- It limits which types can instantiate the template, just like a `requires` clause
<!-- YW5zOjI= -->
> `if constexpr` picks a branch during instantiation and discards the other, so code valid only for some types can live in one body.
> Restricting which types may instantiate a template is the job of concepts and `requires`, not of `if constexpr`.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Templates*, *Concepts and Generic Programming*)

Q: According to the course, what is the lambda `[x, &y](int a){ return a + x + y; }`?
- A function pointer plus a heap block (copies of both `x` and `y`)
- A `std::function` storing `x` and `y` by value in a small buffer
- A macro expanded at each call site with `x` and `y` put inline
- An unnamed class with a copy `x`, a reference `y` and `operator()`
<!-- YW5zOjM= -->
> The compiler generates a closure class with one member per capture (by copy or by reference) and a call operator. Only captureless lambdas convert to function pointers.
> `std::function` is a separate type-erasing wrapper that may allocate; a lambda passed to a template is inlined instead.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Meyers *Effective Modern C++* ch. 6 *Lambda Expressions*

## containers

Q: Which description of `std::vector<T>` on x86-64 matches the course?
- Three pointers, 24 bytes; contiguous; amortised O(1) `push_back`
- One pointer, 8 bytes; contiguous storage; O(1) insertion at the front
- Two pointers, 16 bytes; fixed-size blocks; O(1) push at both ends
- Three pointers, 24 bytes; one heap node per element; stable on growth
<!-- YW5zOjA= -->
> A vector holds begin, end and capacity-end pointers; elements are contiguous and geometric growth makes `push_back` amortised constant time.
> Fixed-size blocks with constant-time push at both ends describe `std::deque`.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Containers*, *Algorithms*)

Q: Code keeps a reference to `v[0]` of a `std::vector<int> v`, then calls `v.push_back(x)` and the vector has to grow. What about the reference?
- It stays valid: `push_back` only appends at the end
- It stays valid: the vector updates live references
- It dangles: growth reallocates and moves every element
- It dangles only when the element type is not `noexcept`
<!-- YW5zOjI= -->
> Growth allocates a new buffer and moves all elements, invalidating every iterator, pointer and reference into the old one. Holding a reference across `push_back` is a listed pitfall.
> `noexcept` decides whether elements are moved or copied, not whether they leave the old buffer.
> Ref: rules/13_cpp-templates-stl.md, Key concepts and Common pitfalls; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Containers*)

Q: Why is traversing a `std::list` often slow even though each step is $O(1)$?
- Each step restarts from the head, since a list iterator stores only an element index
- Each element is its own heap node, so each step chases a pointer that may miss
- Each step takes the list's internal lock, since list nodes may be shared by threads
- Each step copies the node's value, since list iterators return elements by value
<!-- YW5zOjE= -->
> Big-O counts operations; the memory hierarchy prices them. Scattered nodes defeat prefetching, so a `vector` scan is usually much faster for the same $n$.
> Standard containers carry no internal locks, and list iterators hold a node pointer, not an index.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Stroustrup *A Tour of C++* 2e ch. 6–13 (*Containers*, *Algorithms*)

## smart-ptr

Q: A program creates two `std::shared_ptr<T>` objects by calling the constructor on the same raw pointer twice. What happens?
- They share one control block, so the count is two and the object dies once
- The second constructor finds the existing owner and throws an exception
- The second one silently becomes a `weak_ptr`, as the object has an owner
- Two control blocks each reach zero and delete the object: a double delete
<!-- YW5zOjM= -->
> Each construction from a raw pointer makes a new control block that does not know about the other, so the object is deleted twice. Create the first owner with `make_shared` and copy it.
> Only copying an existing `shared_ptr` shares a control block.
> Ref: rules/13_cpp-templates-stl.md, Common pitfalls; Meyers *Effective Modern C++* ch. 4 *Smart Pointers*

Q: What does a `std::shared_ptr<T>` hold, and how are its reference counts updated?
- One pointer to the object; counts sit in a global table under a lock
- Two pointers, to object and control block; counts change atomically
- Two pointers, to object and control block; counts change non-atomically
- One pointer to a block holding the object; counts change in the deleter
<!-- YW5zOjE= -->
> A `shared_ptr` is two pointers wide, and its control block holds strong and weak counts updated with atomic operations so copies can cross threads; that traffic is why `shared_ptr` everywhere is a pitfall.
> `unique_ptr` with the default deleter is the one that is a single raw pointer and costs nothing at run time.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Meyers *Effective Modern C++* ch. 4 *Smart Pointers*

Q: What does `std::make_shared<T>` save compared with `shared_ptr<T>(new T)`, and what is the catch?
- One allocation for object and control block; the object is destroyed only when no `weak_ptr` is left
- No allocation for the control block at all; the object can never be observed through a `weak_ptr`
- One allocation for object and control block; the memory lives until the last `weak_ptr` dies
- Two allocations made back to back; the counts give up their atomic updates as the price
<!-- YW5zOjI= -->
> Object and control block share one allocation. The object is destroyed when the strong count reaches zero, but the shared block cannot be freed until the weak count does too.
> Destruction still happens at the last strong owner; it is the memory, not the object's lifetime, that outlives it.
> Ref: rules/13_cpp-templates-stl.md, Key concepts; Meyers *Effective Modern C++* ch. 4 *Smart Pointers*
