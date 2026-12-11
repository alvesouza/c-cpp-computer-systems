"""L03 answer-key numbers: array sizes (PP 3.36), M and N (PP 3.38), struct layouts
(PP 3.41, 3.44, 3.45) under the x86-64 rule "a K-byte primitive is K-aligned".
Run: python Listas/check/L03-check.py  (the C programs in check/L03/ print the same numbers)."""

# (size, alignment) of the primitives on x86-64 Linux (LP64)
PRIM = {"char": (1, 1), "short": (2, 2), "int": (4, 4), "float": (4, 4),
        "long": (8, 8), "double": (8, 8), "ptr": (8, 8)}


def layout(fields):
    """fields: list of (name, (size, align), count). Returns offsets, size, align."""
    off, offs, al = 0, {}, 1
    for name, (sz, a), n in fields:
        off = (off + a - 1) // a * a
        offs[name] = off
        off += sz * n
        al = max(al, a)
    return offs, (off + al - 1) // al * al, al


def t(name, n=1):
    return (name, PRIM[name], n)


# PP 3.36: element size, total size
arrays = {"P": ("int", 5), "Q": ("short", 2), "R": ("ptr", 9), "S": ("ptr", 10), "T": ("ptr", 2)}
want = {"P": (4, 20), "Q": (2, 4), "R": (8, 72), "S": (8, 80), "T": (8, 16)}
for k, (ty, n) in arrays.items():
    assert (PRIM[ty][0], PRIM[ty][0] * n) == want[k], k

# PP 3.38: P is indexed 7i + j (N = 7 columns), Q is indexed 5j + i (M = 5 columns)
sols = [(m, n) for m in range(1, 20) for n in range(1, 20)
        if all(n * i + j == 7 * i + j and m * j + i == 5 * j + i for i in range(3) for j in range(3))]
assert sols == [(5, 7)], sols

# PP 3.41: struct test
inner = layout([("x",) + (PRIM["short"], 1), ("y",) + (PRIM["short"], 1)])
assert inner == ({"x": 0, "y": 2}, 4, 2)
offs, size, al = layout([("p", PRIM["ptr"], 1), ("s", (4, 2), 1), ("next", PRIM["ptr"], 1)])
assert (offs["p"], offs["s"], offs["s"] + 2, offs["next"], size, al) == (0, 8, 10, 16, 24, 8)

# PP 3.44
P1 = layout([("i", PRIM["short"], 1), ("c", PRIM["int"], 1), ("j", PRIM["ptr"], 1), ("d", PRIM["ptr"], 1)])
assert P1 == ({"i": 0, "c": 4, "j": 8, "d": 16}, 24, 8)
P2 = layout([("i", PRIM["int"], 2), ("c", PRIM["char"], 8), ("s", PRIM["short"], 4), ("j", PRIM["ptr"], 1)])
assert P2 == ({"i": 0, "c": 8, "s": 16, "j": 24}, 32, 8)
P3 = layout([("w", PRIM["long"], 2), ("c", PRIM["ptr"], 2)])
assert P3 == ({"w": 0, "c": 16}, 32, 8)
P4 = layout([("w", PRIM["char"], 16), ("c", PRIM["ptr"], 2)])
assert P4 == ({"w": 0, "c": 16}, 32, 8)
P5 = layout([("a", (P4[1], P4[2]), 2), ("t", (P1[1], P1[2]), 1)])
assert P5 == ({"a": 0, "t": 64}, 88, 8)

# PP 3.45
rec = layout([("a", PRIM["ptr"], 1), ("b", PRIM["float"], 1), ("c", PRIM["char"], 1), ("d", PRIM["short"], 1),
              ("e", PRIM["long"], 1), ("f", PRIM["double"], 1), ("g", PRIM["int"], 1), ("h", PRIM["ptr"], 1)])
assert rec == ({"a": 0, "b": 8, "c": 12, "d": 14, "e": 16, "f": 24, "g": 32, "h": 40}, 48, 8)
rec2 = layout([("a", PRIM["ptr"], 1), ("h", PRIM["ptr"], 1), ("f", PRIM["double"], 1), ("e", PRIM["long"], 1),
               ("b", PRIM["float"], 1), ("g", PRIM["int"], 1), ("d", PRIM["short"], 1), ("c", PRIM["char"], 1)])
assert rec2 == ({"a": 0, "h": 8, "f": 16, "e": 24, "b": 32, "g": 36, "d": 40, "c": 42}, 48, 8)
# sum of field sizes = 43, so 48 is the minimum multiple of 8 that holds them
assert sum([8, 4, 1, 2, 8, 8, 4, 8]) == 43 and (43 + 7) // 8 * 8 == 48

# Q9 (original): bit pattern of 2.0f
import struct
assert struct.unpack("<I", struct.pack("<f", 2.0))[0] == 0x40000000 == 1073741824

print("L03-check: all assertions passed")
