---
quiz: "Class 13 — C++ templates, the STL and the cost model: foundations"
tags:
  foundations: "Foundations: instantiation, vector growth and invalidation"
  formal-setup: "Formal setup: closures and container layouts"
  conditions: "Conditions: iterator validity and compile-time branches"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: complexity guarantees and the growth bound"
  empirics: "Measuring containers and templates"
---

## foundations

Q: A `std::vector<T>` is three pointers (begin, end, capacity end) to one heap buffer. A program holds a reference `r` to `v[0]` and an iterator `it` to `v[1]`, then calls `v.push_back(x)` when the vector has size $s$ and capacity $c$. Which statement correctly connects the layout, the condition for reallocation and the fate of `r` and `it`?
- If $s < c$ the element is built at `end` and `end` advances; if $s = c$ the allocator extends the old buffer in place, so `r` and `it` stay valid in both cases and only `end()` changes
- If $s < c$ the element is built at `end` and `end` advances; if $s = c$ a buffer of $g \cdot c$ elements is allocated, and the vector repoints `r` and `it` into it, so both stay valid
- If $s < c$ the buffer is still reallocated to $c + 1$ elements, so `r` and `it` dangle after every call; reserving capacity ahead of time avoids the copy but not the invalidation
- If $s < c$ the element is built at `end`, so `r` and `it` stay valid; if $s = c$ a buffer of $g \cdot c$ elements ($g > 1$) replaces the old one, elements move over, and both dangle
<!-- YW5zOjM= -->
> Definition: `size()` is end minus begin and `capacity()` is capacity end minus begin. Condition: a reallocation happens exactly when the new size would exceed the capacity, $s = c$. Result: then the vector allocates $g \cdot c$ elements ($g > 1$, 2 in libstdc++), moves or copies the elements over and frees the old buffer, so every iterator, pointer and reference into it now points at freed memory; without a reallocation only the past-the-end iterator is invalidated. The invalidation rule follows from the layout: elements moved in memory break whatever pointed at them. `std::allocator` has no in-place `realloc`, and the vector cannot repoint iterators it does not know about; growing by one element per call would make `push_back` $O(n)$.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`), Common pitfalls; Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "Growth: what happens on a full buffer" and "Iterator invalidation"

Q: A header defines `template <Addable T> T sum(const std::vector<T>& v)`, where the concept `Addable` requires `a + b` to be convertible to `T`. Files a.cpp and b.cpp both call `sum` on a `std::vector<int>`, and c.cpp calls it on a `std::vector<std::mutex>`. Which statement correctly connects instantiation, the constraint check and the link?
- a.o and b.o each get their own `sum<int>` as a strong symbol, so the link fails with a duplicate definition unless one file declares `extern template`; c.cpp fails at the call with "constraints not satisfied"
- a.o and b.o each compile their own `sum<int>` as a COMDAT copy and the linker keeps one of them; c.cpp is rejected at the call with "constraints not satisfied", before the body is instantiated
- Only the first file compiled instantiates `sum<int>`, and b.o refers to it as an undefined symbol; c.cpp is rejected deep inside the body, where `acc + x` finds no operator for `std::mutex`
- a.o and b.o each compile their own `sum<int>` as a COMDAT copy and the linker keeps one of them; c.cpp compiles, since the concept is checked only when the body is instantiated at link time
<!-- YW5zOjE= -->
> Definition: a template is a recipe; each translation unit that uses `sum<int>` sees the definition (it lives in a header) and instantiates a full copy. Result at link time: each copy is emitted as a COMDAT copy (its own `.text$<mangled name>` section on PE, a weak `W` symbol in `nm -C` on ELF), and the linker keeps one, so there is no duplicate-definition error; `extern template` only saves compile time and object size. Condition: the concept is a requirement on the interface, checked at the call during overload resolution in the compiler; `std::mutex` has no `+`, so the call fails with "constraints not satisfied" and the body is never instantiated. Without the concept the error would surface inside the body, which is exactly what concepts (and SFINAE before them) avoid. Nothing about templates is checked at link time.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Instantiation, Concepts); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Templates*, *Concepts and Generic Programming*); Aula/class-13 deck, "Templates are recipes, not code" and "Concepts and compile-time branches"

## formal-setup

Q: The lambda `[base, &v](int x) { return x + base + (int)v.size(); }` captures an `int base` and a `std::vector<int> v`. It is passed once to a function template `apply(F f, int x)` and once stored in a `std::function<int(int)>`. Which model of the closure and of the two call paths is correct?
- A class with members `int base` (a copy) and `std::vector<int>& v`, whose type is shared by every lambda of that signature, so `apply` is instantiated once and `std::function` calls it directly
- A pointer to a generated function that reads `base` and `v` from the enclosing stack frame when it runs; `apply` inlines the call, and `std::function` stores that same function pointer
- A unique class with members `int base` (a copy) and `std::vector<int>& v` (an address); `apply` is instantiated for that type and can inline `operator()`, while `std::function` erases the type
- A unique class with members `int base` and `std::vector<int> v` (both copies, made at creation); `apply` is instantiated for that type and can inline it, while `std::function` erases the type
<!-- YW5zOjI= -->
> Definition: a lambda expression creates an object of a unique, unnamed closure class; a by-value capture becomes a member initialised with a copy now, a by-reference capture becomes a member that stores an address (here about 16 bytes: an `int`, padding, a pointer). The call is that class's `operator()`. Result: because the type is unique, a function template such as `apply` or `std::sort` is instantiated for it and can inline the body; `std::function` erases the type, may heap-allocate a large closure and calls indirectly, which the compiler usually cannot inline. Two lambdas never share a type, even with identical text. A capture by `&` does not copy the vector, and a lambda with captures cannot convert to a function pointer (only captureless ones can).
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Lambdas); Meyers *Effective Modern C++* Ch. 6 *Lambda Expressions*; Aula/class-13 deck, "Lambdas are closure objects" and "Template parameter vs. std::function (real g++ 15.2 -O2)"

Q: A dependent load is one whose address is known only after a prior load returns. Which description of the loads needed to reach one element of each container matches its layout?
- `vector[i]`: one load at begin plus i; `deque[i]`: a block-pointer load, then the element; `map::find`: one dependent load per tree level, $O(\log n)$ levels; `unordered_map::find`: hash, bucket load, then chain nodes
- `vector[i]`: one load at begin plus i; `deque[i]`: one load, since all blocks are adjacent in memory; `map::find`: one dependent load per tree level, $O(\log n)$ levels; `unordered_map::find`: hash, then the element itself
- `vector[i]`: a block-pointer load, then the element; `deque[i]`: one load at begin plus i; `map::find`: a binary search over one sorted array, $O(\log n)$ probes; `unordered_map::find`: hash, bucket load, then chain nodes
- `vector[i]`: one load at begin plus i; `deque[i]`: a block-pointer load, then the element; `map::find`: hash on the key, then $O(1)$ nodes; `unordered_map::find`: a scan of every bucket in order, $O(n)$ loads
<!-- YW5zOjA= -->
> Definition of the layouts: `vector` is one contiguous buffer, so the address of element $i$ is computed, not loaded. `deque` is fixed-size blocks plus an array of block pointers, so indexing is two loads, the second depending on the first. `map` is a red-black tree of separately allocated nodes: each step needs the child pointer from the current node, so lookup is $O(\log n)$ dependent loads and each level can miss in cache. `unordered_map` uses separate chaining: hash the key, load the bucket, then follow a short chain of nodes. Blocks of a `deque` are separate allocations, which is why references survive end insertion; `map` is a tree, not a sorted array, and hashing belongs to `unordered_map`.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::deque`, `std::map` / `set`, `std::unordered_map`); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "Node-based containers: list and map" and "unordered_map and deque"

## conditions

Q: For each of a full `std::vector`, a `std::deque`, a `std::list` and a `std::unordered_map`, a program holds a reference and an iterator to one existing element, then inserts one element (at the back for the sequences, a new key that triggers a rehash for the hash map). Which statement of what remains valid is correct?
- vector: both remain valid, since old elements are moved rather than destroyed; deque: both remain valid; list: both remain valid; unordered_map: both are invalidated by the rehash
- vector: both are invalidated; deque: the reference survives, the iterator does not; list: both remain valid; unordered_map: the reference survives, the iterator does not
- vector: both are invalidated; deque: both are invalidated; list: both remain valid; unordered_map: both are invalidated, since every node moves to new storage
- vector: both are invalidated; deque: the iterator survives, the reference does not; list: the reference survives, the iterator does not; unordered_map: both remain valid
<!-- YW5zOjE= -->
> Condition: an iterator or reference is valid only while the storage it denotes, and for iterators the bookkeeping they walk, is unchanged. A full `vector` reallocates and moves every element, so both die. A `deque` never moves an element once placed, so the reference survives an end insertion, but the block-pointer array may be reallocated, which invalidates every iterator. `list` nodes never move and nothing is invalidated. A rehash allocates a new bucket array and relinks the same nodes: references to elements survive, iterators do not. Assuming a rehash moves the nodes forgets that `unordered_map` is node-based precisely to keep references stable.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`, `std::deque`, `std::list`, `std::unordered_map`), Self-check questions; Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "Iterator invalidation" and "Deriving the invalidation rules from the layouts"

Q: A function template `put(std::ostream& os, const T& x)` writes raw bytes when `std::is_trivially_copyable_v<T>` holds and otherwise calls `x.serialize(os)`; `int` has no `serialize` member. Under which formulation does `put(os, 42)` compile, and why?
- With a plain `if`, because the optimiser sees that the `serialize` branch is never taken for `int` and removes it before the compiler checks the call
- With either a plain `if` or `if constexpr`, because a member call on `int` is diagnosed only if the program actually reaches it at run time
- With `if constexpr` only if `put` is an ordinary function taking `int`, since a branch is discarded for any constant condition (in or out of a template)
- With `if constexpr` inside the template, because the discarded branch is not instantiated for `int`, so the call `x.serialize(os)` is never checked
<!-- YW5zOjM= -->
> Condition for well-formedness: every statement that is instantiated must type-check, whether or not it ever runs. With a plain `if` both branches of `put<int>` are instantiated, and `x.serialize(os)` on an `int` is a compile error; optimisation happens after type checking and cannot rescue it. `if constexpr` with a condition that depends on `T` discards the branch not taken, and a discarded statement inside a template is not instantiated. Outside a template the discarded branch is still fully checked, so the rule needs the template, not just a constant condition. This is the in-body counterpart of concepts, which select at the interface.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Concepts); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Concepts and Generic Programming*); Aula/class-13 deck, "Concepts and compile-time branches"

## assumptions

Q: When a full `std::vector<T>` grows, it transfers each element with `std::move_if_noexcept`. Which statement of what `noexcept` on the move constructor of `T` buys, and what is lost without it, is correct?
- With it, growth moves elements and still gives the strong guarantee; without it (and `T` copyable) growth copies them, slower but leaving the old buffer intact if one copy throws
- With it, growth moves elements and still gives the strong guarantee; without it the compiler rejects `push_back` for `T`, since a move that may throw cannot be used by a reallocation
- With it, growth extends the old buffer in place and skips the new allocation; without it (and `T` copyable) growth allocates a new buffer and copies the elements across into it
- With it, growth moves elements but gives only the basic guarantee; without it (and `T` copyable) growth moves anyway, and a throw leaves some elements of the vector moved-from
<!-- YW5zOjA= -->
> Assumption: the move constructor cannot throw. What it buys: moving is cheap and, since no move can fail halfway, the old buffer is never left half-emptied, so `push_back` keeps the strong guarantee (all or nothing). If the move may throw and `T` is copyable, `move_if_noexcept` copies instead: a throw then leaves the original elements untouched, at the price of a copy per element, which is the silent slowdown the pitfall warns about. Only a type that is not copyable is moved with a throwing move, and then the guarantee weakens. Nothing is rejected at compile time, and `noexcept` has nothing to do with where the buffer lives.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`); Meyers *Effective Modern C++* Ch. 3 *Moving to Modern C++* (Item 14); Aula/class-13 deck, "Growth needs noexcept moves"

Q: A complexity table says `std::list` inserts in $O(1)$ and `std::vector` inserts in the middle in $O(n)$. A program inserts each new element at its sorted position in a sequence of $n$ small elements. Which statement of the assumptions behind the table, and of what breaks, is correct?
- It assumes the position is already known and every operation costs the same; both hold here, so `list` is faster at every $n$ and the gap widens as elements get smaller
- It assumes elements are large enough to fill a cache line; for small elements the $O(1)$ list insertion becomes $O(\log n)$, which is why `vector` wins at small $n$
- It assumes the position is already known and every operation costs the same; here finding it is an $O(n)$ pointer chase for `list`, against a scan and shift for `vector`
- It assumes the allocator returns adjacent nodes, so a list walk costs one miss per line; when nodes scatter, list insertion falls to moving elements just like a vector
<!-- YW5zOjI= -->
> Assumptions: the $O(1)$ for `list` holds "given an iterator" to the position, and Big-O treats every operation as costing the same. Here both fail. The position must be found by walking the list, an $O(n)$ chain of dependent loads the prefetcher cannot predict, while the `vector` does an $O(n)$ sequential scan and shift that touches each cache line once. Both are $O(n)$ per insertion, so the hierarchy decides, and for small elements the vector usually wins. The asymptotic class of list insertion does not change with element size; what changes is the price of each operation, which is why the course says measure, do not assume.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Cost model), Common pitfalls; Andrist & Sehr *C++ High Performance* 2e Ch. 4 *Data Structures*; Aula/class-13 deck, "The cost model: layout decides" and "Pitfalls: containers"

## formal-results

Q: Which statement of the C++ standard's complexity guarantees for `std::vector::push_back`, `std::map::find` and `std::unordered_map::find` is correct and complete?
- `push_back` is $O(1)$ worst case, `map::find` is $O(\log n)$, and `unordered_map::find` is $O(1)$ worst case; all three bound the cache misses as well as the element operations
- `push_back` is amortised $O(1)$, `map::find` is $O(\log n)$, and `unordered_map::find` is $O(1)$ on average, $O(n)$ worst; all three bound the cache misses as well as the operations
- `push_back` is amortised $O(1)$, `map::find` is $O(\log n)$, and `unordered_map::find` is $O(1)$ on average, $O(n)$ worst; all three count operations, not cache misses or allocations
- `push_back` is amortised $O(1)$, `map::find` is $O(1)$ on average, and `unordered_map::find` is $O(\log n)$ worst; all three count operations, not cache misses or allocations
<!-- YW5zOjI= -->
> Result as the standard states it: `push_back` is amortised constant (one call can reallocate and cost $\Theta(n)$); `map::find` is logarithmic in the size, from the balanced tree; `unordered_map::find` is constant on average and linear in the worst case, when many keys share a bucket. The quantity bounded is a count of operations such as comparisons, hash calls and element moves. Nothing in the guarantee prices a cache miss or a heap allocation, and those often decide real speed: a `map` lookup at $O(\log n)$ can be $\log n$ cache misses. Dropping "amortised" or "on average" turns a true statement into a false one, and the tree and hash bounds swapped are a layout confusion.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`, `std::map` / `set`, Cost model); Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "The cost model: layout decides" and "Pitfalls: ownership and closures"

Q: A `std::vector` starts empty, multiplies its capacity by $g$ whenever it is full, and receives $n$ calls to `push_back`. Which statement of the bound on total element moves, with its hypotheses, is correct?
- For every $g > 1$ total moves are at most $(n-1)g/(g-1)$, so each push is $O(1)$ amortised; one push may cost $\Theta(n)$, and growth by a constant $k$ costs $\Theta(n^2/k)$
- For every $g > 1$ total moves are at most $n/g$, so each push is $O(1)$ in the worst case; growth by a constant $k$ also costs $O(n)$ in total, just with a larger constant
- Only for $g \ge 2$ are total moves at most $2n$, so $g = 1.5$ gives $O(\log n)$ amortised per push; growth by a constant $k$ costs $\Theta(n^2/k)$ in total, as for any $g$
- For every $g > 1$ total moves are at most $n/(g-1)$, so each push is $O(1)$ amortised; one push never costs more than $g$ moves, as the copying is spread over later pushes
<!-- YW5zOjA= -->
> Result (the deck's proposition): a reallocation happens when size equals capacity $c$ and moves $c$ elements; the last one happens before push number $n$, so $c_{\text{last}} \le n-1$, and going backwards the capacities shrink by $g$, so the total is at most $c_{\text{last}}(1 + 1/g + 1/g^2 + \cdots) = c_{\text{last}}\,g/(g-1) \le (n-1)\,g/(g-1)$: $O(n)$ for $n$ pushes, $O(1)$ amortised each. Hypotheses: $g > 1$ and multiplicative growth. The tempting bound $n/(g-1)$ is false: with $g = 2$ and $n = 1000$ the moves are $1 + 2 + \cdots + 512 = 1023 > 1000$, because the last reallocation moves 512 elements, more than $n/g$. The quantifier matters: the bound is on the total over the sequence, so the push that triggers a reallocation still moves every element. With additive growth by $k$ the moves are $k + 2k + \cdots \approx n^2/(2k)$, $\Theta(n)$ amortised per push.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (`std::vector<T>`), Self-check questions; Stroustrup *A Tour of C++* 2e Ch. 6–13 (*Containers*); Aula/class-13 deck, "Proposition: push_back is amortized O(1)" and "Exercise 1 — answer"

## empirics

Q: A benchmark times `std::accumulate` over a `std::vector<long>` and a `std::list<long>` holding the same $n$ values, with `std::chrono::steady_clock`, and stores the sum in a `volatile long`. Which statement of what this measures and of its threats is correct?
- The `volatile` store makes every addition a memory access, so the ratio measures store bandwidth; list nodes are always scattered in memory, so no other threat applies
- The `volatile` store is decorative, since a compiler never removes a call into a library algorithm; the only threat is timer resolution, which `steady_clock` already fixes
- The `volatile` store keeps the compiler from deleting the sum; absolute times are portable across machines, so they can be compared with published numbers for that $n$
- The `volatile` store keeps the compiler from deleting the sum; report the ratio, and watch warm versus cold caches and a list whose nodes happened to be allocated adjacently
<!-- YW5zOjM= -->
> Method: the same reduction over two layouts isolates the cost of the layout: a contiguous scan with prefetching against a pointer chase. Threats: without an observable use of the result, the compiler may delete the whole loop (dead-code elimination), which `volatile` prevents with one store at the end, not one per addition. Absolute times depend on the machine, its frequency and its cache sizes, so the course reports the ratio. A list built by consecutive `push_back` calls may get adjacent nodes from the allocator and look faster than a long-lived, fragmented one; whether the data are already in cache from building them also changes the result. Inlined library templates are removed like any other code when unused.
> Ref: rules/13_cpp-templates-stl.md, Code patterns (traversal benchmark), Self-check questions; Andrist & Sehr *C++ High Performance* 2e Ch. 4 *Data Structures*; Aula/class-13 deck, "Benchmarking containers"

Q: A student must check, on their own toolchain, how many copies of a function template an object file holds, how big `std::shared_ptr<T>` is, and how many heap allocations `std::make_shared<T>()` makes. Which choice of tools and reading of the answers is correct?
- `sizeof` for the template copies, `nm -C` for the size of a `shared_ptr`, and a counting allocator for the allocations; each answer holds on every library, since the standard fixes all three
- `nm -C` with grep for the copies, a `static_assert` on `sizeof` for the size, and a replaced `operator new` that counts calls; each answer is specific to that standard library and platform
- `nm -C` with grep for the copies, a `static_assert` on `sizeof` for the size, and `perf stat` for the allocations; each answer holds on every library, since the standard fixes all three
- `size` on the executable for the copies, a `static_assert` on `sizeof` for the size, and a replaced `operator new` that counts calls; each answer is specific to that library and platform
<!-- YW5zOjE= -->
> Method: each instantiation appears in the object file as its own COMDAT symbol, so `nm -C a.o | grep -c` counts them; `static_assert(sizeof(std::shared_ptr<int>) == 16)` fails the build if the toolchain differs; replacing the global `operator new` with a counting version shows one allocation for `make_shared` and two for `shared_ptr(new T)`. Assumption to state with the result: 16 bytes, 24 for a vector and one allocation are libstdc++ on x86-64 choices, not standard guarantees (libc++ and MSVC differ). `size` reports section sizes of the linked binary, after the linker has already kept one copy of each instantiation, and `perf stat` counts hardware events, not calls to `operator new`. A further threat to the allocation count: g++ may delete `new`/`delete` pairs or, from g++ 15, cache the counter across the calls, so the course builds with `-fno-allocation-dce -fno-assume-sane-operators-new-delete`.
> Ref: rules/13_cpp-templates-stl.md, Key concepts (Instantiation, Smart pointers), Self-check questions; Meyers *Effective Modern C++* Ch. 4 *Smart Pointers*; Aula/class-13 deck, "Code bloat and extern template" and "Counting allocations: replace the global operator new"
