"""L08 (caches): reproduce and assert every number in lista-L08-caches answer key.

Run: python Listas/check/L08-check.py   (deterministic; no external packages)
"""
from math import log2, isclose


class Cache:
    """(S, E, B) cache with LRU replacement, write-allocate, optional write-back counting.

    access(addr, write) -> True on hit. Counts hits, misses, write-backs of dirty victims.
    """

    def __init__(self, S, E, B):
        self.S, self.E, self.B = S, E, B
        self.sets = [[] for _ in range(S)]  # each set: list of [tag, dirty], MRU last
        self.hits = self.misses = self.writebacks = 0

    def access(self, addr, write=False):
        blk = addr // self.B
        s, tag = blk % self.S, blk // self.S
        lines = self.sets[s]
        for k, ln in enumerate(lines):
            if ln[0] == tag:
                lines.append(lines.pop(k))
                ln[1] |= write
                self.hits += 1
                return True
        self.misses += 1
        if len(lines) == self.E:
            if lines.pop(0)[1]:
                self.writebacks += 1
        lines.append([tag, write])
        return False


def params(m, C, B, E):
    S = C // (B * E)
    s, b = int(log2(S)), int(log2(B))
    return S, m - s - b, s, b


# ---------------- Q1: CS:APP PP 6.9 ----------------
assert params(32, 1024, 4, 1) == (256, 22, 8, 2)
assert params(32, 1024, 8, 4) == (32, 24, 5, 3)
assert params(32, 1024, 32, 32) == (1, 27, 0, 5)

# ---------------- Q2: CS:APP PP 6.8 (offsets visited inside one struct by clear2) ----------------
vel = lambda j: 4 * j
acc = lambda j: 12 + 4 * j
assert [o for j in range(3) for o in (vel(j), acc(j))] == [0, 12, 4, 16, 8, 20]

# ---------------- Q3: H&P B.1 ----------------
amat_a = 0.97 * 1 + 0.03 * 110
assert isclose(amat_a, 4.27)
h = (64 * 2**10) / 2**30
assert isclose(h, 2**-14) and isclose(h, 6.1035e-5, rel_tol=1e-4)
amat_b = h * 1 + (1 - h) * 110
assert isclose(amat_b, 109.9933, abs_tol=1e-4)
G, L = 104, 5
assert isclose(G / (G + L), 0.9541, abs_tol=1e-4)
assert isclose(109 / 114, 0.9561, abs_tol=1e-4)  # the solutions manual's figure (uses G = 109)
# at m = G/(G+L) the cached and uncached times coincide
m = G / (G + L)
assert isclose((1 - m) * 1 + m * 110, 105)

# ---------------- Q4: CS:APP PP 6.12-6.16 ----------------
cache612 = {  # set: [(tag, valid, bytes)]
    0: [(0x09, 1, [0x86, 0x30, 0x3F, 0x10]), (0x00, 0, None)],
    1: [(0x45, 1, [0x60, 0x4F, 0xE0, 0x23]), (0x38, 1, [0x00, 0xBC, 0x0B, 0x37])],
    2: [(0xEB, 0, None), (0x0B, 0, None)],
    3: [(0x06, 0, None), (0x32, 1, [0x12, 0x08, 0x7B, 0xAD])],
    4: [(0xC7, 1, [0x06, 0x78, 0x07, 0xC5]), (0x05, 1, [0x40, 0x67, 0xC2, 0x3B])],
    5: [(0x71, 1, [0x0B, 0xDE, 0x18, 0x4B]), (0x6E, 0, None)],
    6: [(0x91, 1, [0xA0, 0xB7, 0x26, 0x2D]), (0xF0, 0, None)],
    7: [(0x46, 0, None), (0xDE, 1, [0x12, 0xC0, 0x88, 0x37])],
}


def lookup612(a):
    co, ci, ct = a & 0x3, (a >> 2) & 0x7, a >> 5
    for tag, v, data in cache612[ci]:
        if v and tag == ct:
            return co, ci, ct, data[co]
    return co, ci, ct, None


assert lookup612(0x0D53) == (0x3, 0x4, 0x6A, None)
assert lookup612(0x0CB4) == (0x0, 0x5, 0x65, None)
assert lookup612(0x0A31) == (0x1, 0x4, 0x51, None)
assert format(0x0D53, "013b") == "0110101010011"
assert format(0x0CB4, "013b") == "0110010110100"
assert format(0x0A31, "013b") == "0101000110001"
hits_set3 = [a for a in range(2**13) if (a >> 2) & 7 == 3 and lookup612(a)[3] is not None]
assert hits_set3 == [0x064C, 0x064D, 0x064E, 0x064F]


# ---------------- Q5: CS:APP HW 6.34 / 6.35 (transpose 4x4, src @0, dst @64, B = 16) ----------------
def transpose_table(C, B=16, n=4, src=0, dst=64):
    c = Cache(C // B, 1, B)
    s_tab = [[None] * n for _ in range(n)]
    d_tab = [[None] * n for _ in range(n)]
    for i in range(n):
        for j in range(n):
            s_tab[i][j] = "h" if c.access(src + 4 * (i * n + j)) else "m"
            d_tab[j][i] = "h" if c.access(dst + 4 * (j * n + i), write=True) else "m"
    return ["".join(r) for r in d_tab], ["".join(r) for r in s_tab]


d32, s32 = transpose_table(32)
assert d32 == ["mmmm", "mmmm", "mmmm", "mmmm"], d32
assert s32 == ["mmhm", "mhmh", "mmhm", "mhmh"], s32
# The 2e instructor's manual (its Problem 6.35, same statement) prints dst = mhmh/mmhm/mhmh/mmhm and
# src = all m: that table does not match this simulation nor the hand trace in the answer key.
d128, s128 = transpose_table(128)
assert d128 == ["mhhh"] * 4 and s128 == ["mhhh"] * 4

# also PP 6.17 (2x2, B = 8, dst @16) as a sanity check against the book's printed solution
d16, s16 = transpose_table(16, B=8, n=2, src=0, dst=16)
assert d16 == ["mm", "mm"] and s16 == ["mm", "mh"]


# ---------------- Q6: CS:APP HW 6.36 (int x[2][128] at 0, B = 16) ----------------
def run636(S, E, B=16):
    c = Cache(S, E, B)
    for i in range(128):
        c.access(4 * i)          # x[0][i]
        c.access(512 + 4 * i)    # x[1][i]
    return c.misses / (c.hits + c.misses)


assert run636(512 // 16, 1) == 1.0           # case 1: 512 B direct-mapped
assert run636(1024 // 16, 1) == 0.25         # case 2: 1024 B direct-mapped
assert run636(512 // 32, 2) == 0.25          # case 3: 512 B 2-way LRU
assert run636(4096 // 32, 2) == 0.25         # D: bigger cache does not help
assert run636(512 // 64, 2, B=32) == 0.125   # E: 32-byte blocks halve the miss rate


# ---------------- Q7: CS:APP HW 6.37 (sumA/sumB/sumC, 4 KB DM, B = 16, a @0x08000000) ----------------
def run637(order, N):
    c = Cache(4096 // 16, 1, 16)
    base = 0x08000000
    a = lambda i, j: base + 4 * (i * N + j)
    if order == "A":
        for i in range(N):
            for j in range(N):
                c.access(a(i, j))
    elif order == "B":
        for j in range(N):
            for i in range(N):
                c.access(a(i, j))
    else:
        for j in range(0, N, 2):
            for i in range(0, N, 2):
                for (p, q) in ((i, j), (i + 1, j), (i, j + 1), (i + 1, j + 1)):
                    c.access(a(p, q))
    return c.misses / (c.hits + c.misses)


res637 = {(f, N): run637(f, N) for f in "ABC" for N in (64, 60)}
assert res637[("A", 64)] == 0.25 and res637[("A", 60)] == 0.25
assert res637[("B", 64)] == 1.0 and res637[("B", 60)] == 0.25
assert res637[("C", 64)] == 0.5 and res637[("C", 60)] == 0.25

# ---------------- Q8: H&P B.8 (d = a + b*c, 512 ints each, a@0 b@2048 c@4096 d@6144) ----------------
def run_b8(C, E, B):
    c = Cache(C // (B * E), E, B)
    for i in range(512):
        for base in (0, 2048, 4096):
            c.access(base + 4 * i)
        c.access(6144 + 4 * i, write=True)
    return c


for B, per_iter in ((16, 1.0), (64, 0.25)):
    c8 = run_b8(32 * 1024, 4, B)
    assert c8.misses / 512 == per_iter and c8.writebacks == 0
    assert 100 * c8.misses / 512 == {16: 100, 64: 25}[B]
# part (d): every access misses for any block size; write-backs = 512 (1 - 4/B)
for B, wb in ((4, 0), (16, 384), (64, 480), (2048, 511)):
    c8 = run_b8(2048, 1, B)
    assert c8.hits == 0 and c8.misses == 4 * 512 and c8.writebacks == wb, (B, c8.writebacks)
    assert wb == 512 * (1 - 4 / B)
assert 400 + 100 * 384 / 512 == 475 and 400 + 100 * 480 / 512 == 493.75
assert isclose(400 + 100 * 511 / 512, 499.8047, abs_tol=1e-4)  # manual's figure = one 2048-byte line


# ---------------- Q9: H&P B.9 (pathological trace, 32-word cache, 1-word blocks) ----------------
def run_b9(S, E, rounds=1000):
    c = Cache(S, E, 1)
    for _ in range(rounds):
        for w in (0, 16, 48):
            c.access(w)
    return c.misses, c.hits + c.misses


mD, nD = run_b9(32, 1)
m2, n2 = run_b9(16, 2)
assert mD == 1 + 2 * 1000 and isclose(mD / nD, 2 / 3, abs_tol=1e-3)
assert m2 == n2  # 100 % miss rate under LRU

# ---------------- Q10: CS:APP HW 6.45 (blocked transpose, miss model) ----------------
# Misses per element (cold cache, large dim, B = 64, 4-byte int): naive = 1/16 (src) + 1 (dst);
# blocked with b x b tiles whose 2b lines fit: 1/16 + 1/16.
assert isclose(1 / 16 + 1, 1.0625) and isclose(2 / 16, 0.125)


def transpose_misses(dim, bs, S, E, B=64):
    c = Cache(S, E, B)
    src, dst = 0, 4 * dim * dim + 4096 + 64 * 7   # dst offset breaks set aliasing with src
    for ii in range(0, dim, bs):
        for jj in range(0, dim, bs):
            for i in range(ii, min(ii + bs, dim)):
                for j in range(jj, min(jj + bs, dim)):
                    c.access(src + 4 * (i * dim + j))
                    c.access(dst + 4 * (j * dim + i), write=True)
    return c.misses / (dim * dim)


# 32 KiB, 8-way, 64-byte lines (the L1d of the measured machine), dim = 256
naive = transpose_misses(256, 256, 64, 8)
blocked = transpose_misses(256, 16, 64, 8)
assert isclose(naive, 1.0625, abs_tol=0.01), naive
assert isclose(blocked, 0.125, abs_tol=0.01), blocked


# ---------------- Q11: original, matmul loop orders with B = 64 ----------------
def mm_misses(order, n=64, lines=4, B=64):
    c = Cache(1, lines, B)     # fully associative, LRU, too small to hold a row (n*8 = 512 B > 4*64 = 256 B)
    A, Bm, Cm = 0, 1 << 20, 2 << 20
    at = lambda base, r, q: base + 8 * (r * n + q)
    it = 0
    if order == "ijk":
        for i in range(n):
            for j in range(n):
                for k in range(n):
                    c.access(at(A, i, k)); c.access(at(Bm, k, j)); it += 1
                c.access(at(Cm, i, j)); c.access(at(Cm, i, j), True)
    elif order == "jki":
        for j in range(n):
            for k in range(n):
                c.access(at(Bm, k, j))
                for i in range(n):
                    c.access(at(Cm, i, j)); c.access(at(A, i, k)); c.access(at(Cm, i, j), True); it += 1
    else:  # kij
        for k in range(n):
            for i in range(n):
                c.access(at(A, i, k))
                for j in range(n):
                    c.access(at(Cm, i, j)); c.access(at(Bm, k, j)); c.access(at(Cm, i, j), True); it += 1
    return c.misses / it


mm = {o: mm_misses(o) for o in ("ijk", "jki", "kij")}
# inner-loop model + one extra miss per middle-loop iteration (C in ijk, B in jki, A in kij): + 1/n
n = 64
assert isclose(mm["ijk"], 1.125 + 1 / n), mm
assert isclose(mm["jki"], 2.0 + 1 / n), mm
assert isclose(mm["kij"], 0.25 + 1 / n), mm

print("Q5 dst/src (32 B):", d32, s32)
print("Q7:", {k: f"{v:.0%}" for k, v in res637.items()})
print("Q10 misses/elem naive, blocked:", round(naive, 4), round(blocked, 4))
print("Q11 misses/iter:", {k: round(v, 4) for k, v in mm.items()})
print("L08-check: all assertions passed")
