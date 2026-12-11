---
id: memory-safety
title: Memory safety
tier: 2
applyTo: "**/*.{c,h,cpp,hpp,cc,cxx,hh,rs,cs,m,mm}"
skills: [plan-guard, langpack]
owner: repo-owner
---

Applies to C, C++, `unsafe` Rust, and every managed-to-native boundary
(P/Invoke, JNI, `dart:ffi`, `ctypes`/`cffi`, N-API, WASM imports). Memory-safety
defects are the failure class that is silent in test and exploitable in production.

## Non-negotiable

1. Every allocation has exactly **one** owner, and ownership is expressed in the type
   — `unique_ptr`, `shared_ptr`, `Box`, `Arc`, `SafeHandle`, an arena handle — never
   in a comment or a naming convention.
   *Why:* ownership that exists only in prose is ownership that diverges from the code
   on the first refactor.
   *Check:* no raw owning pointer crosses a function boundary.

2. Every buffer operation carries its length from the same source as the pointer.
   Never re-derive, never trust a separately-passed size.
   *Why:* pointer/length divergence is the mechanism behind most heap overflows.
   *Check:* `sg -p 'memcpy($D, $S, $N)' -l c` — each hit must show `$N` derived from
   the destination's own capacity.

3. Check every integer used in an allocation or index for overflow **before** the
   arithmetic. `n * sizeof(T)` on attacker-influenced `n` is a defect.
   *Check:* `__builtin_mul_overflow`, `checked_mul`, `Math.BigMul`, or an explicit
   bound before the multiply.

4. Pointers returned across an FFI boundary have a documented, enforced lifetime
   contract: who allocates, who frees, with which allocator, and how long the memory
   stays valid.
   *Why:* mismatched allocator pairs (`malloc`/`delete`, host-alloc/guest-free) corrupt
   the heap in ways that surface far from the cause.
   *Check:* every `extern` boundary has the contract in a comment on the declaration.

5. No use-after-move, use-after-free, or dangling reference escapes review. Assume
   nothing about a moved-from object beyond destructibility and assignability.

6. Data shared across threads is either immutable, owned by exactly one thread, or
   protected by a documented lock order.
   *Why:* a data race is undefined behavior, not a rare wrong answer — the optimizer is
   permitted to assume it cannot happen.
   *Check:* ThreadSanitizer clean on the concurrency test suite.

7. New or modified C/C++ runs under sanitizers in CI: ASan + UBSan on the test suite,
   TSan on anything concurrent.
   *Check:* `-fsanitize=address,undefined -fno-omit-frame-pointer`.

## Prefer

8. RAII / scope guards over manual paired cleanup. Every `goto cleanup` chain is a
   future leak on an early-return path someone adds later.

9. `std::span` / `gsl::span` / `Span<T>` / `&[T]` over pointer+length parameter pairs.
   The type then carries the invariant the rule above asks you to maintain by hand.

10. `std::array`, `std::vector`, `SmallVec` over C arrays with a separately-tracked
    size. Fixed-capacity types over raw stack buffers.

11. Arena or pool allocation for a batch with a shared lifetime — one free, no leak
    paths, and materially faster than per-object allocation.

12. In Rust, keep `unsafe` blocks minimal and immediately below a safe wrapper whose
    doc comment states the invariants the caller must uphold.
    *Check:* `#![deny(unsafe_op_in_unsafe_fn)]`; every `unsafe` block has a
    `// SAFETY:` comment naming the invariant.

13. In C#, `SafeHandle` over `IntPtr`; `stackalloc` bounded by a constant; `fixed`
    blocks as short as possible.

14. Valgrind or ASan leak-checking on integration tests, not just unit tests. Leaks
    live in error paths, and error paths are exercised by integration tests.

## Avoid

15. `strcpy`, `strcat`, `sprintf`, `gets`, `alloca` with a non-constant size,
    `scanf("%s")`. Use the `n`-suffixed forms with a size from the destination's type.

16. Casting away `const`. If you need to mutate it, it was not `const`.

17. Returning a pointer or reference to a local, or to a container element that a later
    operation may reallocate. Vector growth invalidates every outstanding reference.

18. `unsafe` in Rust to silence the borrow checker. The borrow checker is describing a
    real lifetime problem; `unsafe` does not fix it, it hides it.

19. Manual `new`/`delete` and `malloc`/`free` in new C++ code.

20. Sharing a mutable buffer across an `async`/`await` suspension point without a lock.
    The continuation may resume on a different thread.

21. Assuming a managed GC keeps a pinned buffer alive across a native call. Pin
    explicitly (`fixed`, `GCHandle.Alloc(..., Pinned)`) for the full duration of the call.

## Review checklist for any diff touching this pack's scope

- [ ] Owner identifiable for every allocation
- [ ] Every length paired with its pointer, from one source
- [ ] Allocation-size arithmetic checked for overflow
- [ ] FFI lifetime and allocator contract documented at the declaration
- [ ] No reference escapes a scope it can outlive
- [ ] Shared mutable state has a documented lock order
- [ ] ASan/UBSan (and TSan if concurrent) clean
- [ ] Every `unsafe` block carries a `// SAFETY:` invariant
