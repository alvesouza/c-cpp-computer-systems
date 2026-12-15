"""L09-check.py -- reproduces and asserts every number in lista-L09-malloc (answer key).
Deterministic, no inputs. Run: python Listas/check/L09-check.py
Program outputs quoted in the key come from Listas/check/L09/*.c (build lines in each file)."""


def roundup(x, a):
    return -(-x // a) * a


# ---------------- Q1 CS:APP PP 9.6 and Q2 HW 9.15: header-only implicit list, 8-byte alignment ----------------
def block(req, hdr=4, align=8):
    size = roundup(req + hdr, align)
    return size, hex(size | 1)          # allocated bit set


assert [block(r) for r in (2, 9, 15, 20)] == [(8, "0x9"), (16, "0x11"), (24, "0x19"), (24, "0x19")]
assert [block(r) for r in (4, 7, 19, 22)] == [(8, "0x9"), (16, "0x11"), (24, "0x19"), (32, "0x21")]


# ---------------- Q3 PP 9.7 (implicit) and Q4 HW 9.16 (explicit, 4-byte pred/succ) ----------------
def min_block(align, alloc_footer, free_ptrs):
    w = 4                                                   # header/footer word
    alloc = roundup(w + (w if alloc_footer else 0) + 1, align)   # payload >= 1 byte
    free = roundup(w + w + free_ptrs, align)                # header + footer (+ pred/succ)
    return max(alloc, free), alloc, free


rows = [(4, True), (4, False), (8, True), (8, False)]
assert [min_block(a, f, 0)[0] for a, f in rows] == [12, 8, 16, 8]       # PP 9.7 (book: 12, 8, 16, 8)
assert [min_block(a, f, 8)[0] for a, f in rows] == [16, 16, 16, 16]     # HW 9.16
assert [min_block(a, f, 8)[1:] for a, f in rows] == [(12, 16), (8, 16), (16, 16), (8, 16)]

# ---------------- Q5 CS:APP allocator: asize from mm_malloc, split threshold ----------------
def asize(size, DSIZE=8):
    return 2 * DSIZE if size <= DSIZE else DSIZE * ((size + DSIZE + DSIZE - 1) // DSIZE)


assert [asize(s) for s in (1, 8, 9, 16, 17, 24, 25)] == [16, 16, 24, 24, 32, 32, 40]
assert 4096 - asize(100) == 3984 and 3984 >= 16                 # first request splits the 4 KB chunk

# ---------------- Q6 HW 9.18: header-only allocated blocks ----------------
def asize_nofooter(size, WSIZE=4, DSIZE=8):
    return DSIZE * ((size + WSIZE + DSIZE - 1) // DSIZE)


assert [asize_nofooter(s) for s in (1, 4, 5, 12, 13)] == [8, 8, 16, 16, 24]
assert [asize(s) for s in (1, 4, 5, 12, 13)] == [16, 16, 16, 24, 24]
# requests of 1..12 bytes (the "small" trace): mean block size, book vs no-footer
book = sum(asize(s) for s in range(1, 13)) / 12
nof = sum(asize_nofooter(s) for s in range(1, 13)) / 12
assert (round(book, 2), round(nof, 2)) == (18.67, 13.33)        # 224/12 and 160/12 bytes
# observed program output (trace_test.c): small trace heap 8208 vs 4112 bytes for peak payload 2007
assert round(2007 / 8208, 3) == 0.245 and round(2007 / 4112, 3) == 0.488
assert round(102552 / 118800, 3) == 0.863

# ---------------- Q10 K&R Exercise 8-7: what the book's malloc does with UINT_MAX on 64-bit ----------------
UINT_MAX, INT_MAX, HDR = 2**32 - 1, 2**31 - 1, 16           # sizeof(Header) = 16 on x86-64 (MinGW and Linux)
nunits = ((UINT_MAX + HDR - 1) // HDR + 1) % 2**32           # size_t arithmetic, then stored in unsigned
assert nunits == 268435457
sbrk_arg = (nunits * HDR) % 2**32                            # converted to sbrk's int parameter
sbrk_arg = sbrk_arg - 2**32 if sbrk_arg > INT_MAX else sbrk_arg
assert sbrk_arg == 16                                        # program printed "sbrk supplied 16 bytes"
MAXBYTES = (INT_MAX // HDR - 1) * HDR
assert MAXBYTES == 2147483616 and (MAXBYTES + HDR - 1) // HDR + 1 <= INT_MAX // HDR

# ---------------- Q9 K&R Exercise 8-8: bfree(pool + 1, 999) with 8-byte Header alignment ----------------
for base in (0, 16, 32):                                      # any 8-aligned address of pool
    a = base + 1
    start = roundup(a, 8)
    assert (999 - (start - a)) // HDR == 62

# ---------------- Q11 OSTEP Ch. 14 HW Q8: doubling realloc vector, n = 10**7 ----------------
n = 10**7
caps = [16]
while caps[-1] < n:
    caps.append(2 * caps[-1])
assert len(caps) == 21 and caps[-1] == 2**24                  # 21 realloc calls, final capacity 16777216
assert sum(caps[:-1]) < 2 * n                                  # elements copied at most: 16 + ... + 2**23
assert caps[-1] * 4 == 67108864 and n * 16 == 160_000_000      # payload bytes: vector vs list nodes
assert round(160_000_000 / 67108864, 1) == 2.4
vec_s, list_s = (0.077, 0.074), (1.043, 1.331)                 # observed (vector.c, RESULTS.txt)
assert 13 < list_s[0] / vec_s[0] < 14 and 17 < list_s[1] / vec_s[1] < 18.5

print("L09-check: all assertions passed")
