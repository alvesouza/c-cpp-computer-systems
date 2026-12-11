"""L04 answer-key numbers. Run: python Listas/check/L04-check.py
The C++ programs in check/L04/ print the same numbers (observed with g++ 15.2, libstdc++)."""

# Q7: push_back of 5 rvalues into an empty std::vector, libstdc++ growth: capacity 0 -> 1 -> 2 -> 4 -> 8
def relocations(pushes, cap=0):
    moved = 0
    for size in range(pushes):          # size before this push
        if size == cap:
            cap = max(1, 2 * cap)
            moved += size               # every existing element is relocated
    return moved, cap

reloc, cap = relocations(5)
assert (reloc, cap) == (7, 8)
noexcept_moves, noexcept_copies = 5 + reloc, 0       # new element moved in + relocations moved
throwing_moves, throwing_copies = 5, reloc           # relocations copied (move_if_noexcept)
assert (noexcept_copies, noexcept_moves) == (0, 12)
assert (throwing_copies, throwing_moves) == (7, 5)

# Q2: special member calls (default, copy, move) per case under C++17 rules
cases = {
    "T r = f(T());": (1, 0, 1),          # param elided from prvalue; return of a parameter = implicit move
    "T a; T r = f(a);": (1, 1, 1),       # copy into parameter, move out
    "throw T(); catch (T t)": (1, 1, 0),  # exception object elided; handler copy
    "throw T(); catch (const T&)": (1, 0, 0),
    "T b = a; T c(a);": (1, 2, 0),
}
assert sum(c[1] for c in cases.values()) == 4

# Q8: sizes on x86-64 (int 4, pointer 8)
point = 4 + 4
vpoint = 8 + 4 + 4                       # vptr at 0, x at 8, y at 12, size multiple of 8
assert (point, vpoint) == (8, 16)

print("L04-check: all assertions passed")
