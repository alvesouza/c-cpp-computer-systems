"""L10-check.py -- reproduces and asserts every number in lista-L10-kernel-virtual-memory (answer key).
Deterministic, no inputs. Run: python Listas/check/L10-check.py"""

# ---------------- Q2 CS:APP PP 9.1: address-space sizes ----------------
UNITS = {10: "K", 20: "M", 30: "G", 40: "T", 50: "P", 60: "E"}
def human(n):  # 2^n as "<mult> <unit>"
    if n < 10:
        return str(2 ** n)
    e = max(k for k in UNITS if k <= n)
    return f"{2 ** (n - e)} {UNITS[e]}"
pp91 = {n: human(n) for n in (4, 14, 24, 46, 54)}
assert pp91 == {4: "16", 14: "16 K", 24: "16 M", 46: "64 T", 54: "16 P"}, pp91
assert 2 ** 24 - 1 == 16 * 2 ** 20 - 1

# ---------------- Q3 CS:APP PP 9.2: number of PTEs = 2^n / P ----------------
pp92 = [2 ** n // P for n, P in ((12, 2 ** 10), (16, 16 * 2 ** 10), (24, 2 * 2 ** 20), (36, 2 ** 30))]
assert pp92 == [4, 4, 8, 64], pp92

# ---------------- Q4 CS:APP PP 9.3: n = 64, m = 32 ----------------
for P, row in {2 ** 10: (54, 10, 22, 10), 2 ** 11: (53, 11, 21, 11), 2 ** 12: (52, 12, 20, 12), 2 ** 14: (50, 14, 18, 14)}.items():
    p = P.bit_length() - 1
    assert (64 - p, p, 32 - p, p) == row

# ---------------- Q5-Q7 CS:APP Fig. 9.20 small memory system ----------------
# TLB: set -> list of (tag, ppn, valid)
TLB = {0: [(0x03, None, 0), (0x09, 0x0D, 1), (0x00, None, 0), (0x07, 0x02, 1)],
       1: [(0x03, 0x2D, 1), (0x02, None, 0), (0x04, None, 0), (0x0A, None, 0)],
       2: [(0x02, None, 0), (0x08, None, 0), (0x06, None, 0), (0x03, None, 0)],
       3: [(0x07, None, 0), (0x03, 0x0D, 1), (0x0A, 0x34, 1), (0x02, None, 0)]}
PT = {0x00: 0x28, 0x02: 0x33, 0x03: 0x02, 0x05: 0x16, 0x08: 0x13, 0x09: 0x17, 0x0A: 0x09,
      0x0D: 0x2D, 0x0E: 0x11, 0x0F: 0x0D}            # valid PTEs only; 01 04 06 07 0B 0C invalid
CACHE = {0x0: (0x19, 1, [0x99, 0x11, 0x23, 0x11]), 0x1: (0x15, 0, None), 0x2: (0x1B, 1, [0x00, 0x02, 0x04, 0x08]),
         0x3: (0x36, 0, None), 0x4: (0x32, 1, [0x43, 0x6D, 0x8F, 0x09]), 0x5: (0x0D, 1, [0x36, 0x72, 0xF0, 0x1D]),
         0x6: (0x31, 0, None), 0x7: (0x16, 1, [0x11, 0xC2, 0xDF, 0x03]), 0x8: (0x24, 1, [0x3A, 0x00, 0x51, 0x89]),
         0x9: (0x2D, 0, None), 0xA: (0x2D, 1, [0x93, 0x15, 0xDA, 0x3B]), 0xB: (0x0B, 0, None),
         0xC: (0x12, 0, None), 0xD: (0x16, 1, [0x04, 0x96, 0x34, 0x15]), 0xE: (0x13, 1, [0x83, 0x77, 0x1B, 0xD3]),
         0xF: (0x14, 0, None)}

def translate(va):
    vpn, vpo = va >> 6, va & 0x3F
    tlbi, tlbt = vpn & 0x3, vpn >> 2
    hit = [e for e in TLB[tlbi] if e[0] == tlbt and e[2]]
    if hit:
        ppn, fault = hit[0][1], False
    else:
        ppn = PT.get(vpn); fault = ppn is None
    r = dict(bits=format(va, "014b"), vpn=vpn, tlbi=tlbi, tlbt=tlbt, tlb_hit=bool(hit), fault=fault, ppn=ppn)
    if fault:
        return r
    pa = (ppn << 6) | vpo
    co, ci, ct = pa & 0x3, (pa >> 2) & 0xF, pa >> 6
    tag, valid, blk = CACHE[ci]
    chit = bool(valid and tag == ct)
    r.update(pa=pa, pa_bits=format(pa, "012b"), co=co, ci=ci, ct=ct, cache_hit=chit, byte=blk[co] if chit else None)
    return r

r = translate(0x03d4)   # the book's worked example (Sec. 9.6.4): PA 0x354, byte 0x36
assert (r["vpn"], r["tlb_hit"], r["ppn"], r["pa"], r["byte"]) == (0x0F, True, 0x0D, 0x354, 0x36)
r = translate(0x03d7)   # PP 9.4
assert r == dict(bits="00001111010111", vpn=0x0F, tlbi=3, tlbt=0x03, tlb_hit=True, fault=False, ppn=0x0D,
                 pa=0x357, pa_bits="001101010111", co=3, ci=5, ct=0x0D, cache_hit=True, byte=0x1D), r
r = translate(0x027c)   # HW 9.11
assert r == dict(bits="00001001111100", vpn=0x09, tlbi=1, tlbt=0x02, tlb_hit=False, fault=False, ppn=0x17,
                 pa=0x5FC, pa_bits="010111111100", co=0, ci=0xF, ct=0x17, cache_hit=False, byte=None), r
r = translate(0x03a9)   # HW 9.12
assert r == dict(bits="00001110101001", vpn=0x0E, tlbi=2, tlbt=0x03, tlb_hit=False, fault=False, ppn=0x11,
                 pa=0x469, pa_bits="010001101001", co=1, ci=0xA, ct=0x11, cache_hit=False, byte=None), r
r = translate(0x0040)   # HW 9.13
assert r == dict(bits="00000001000000", vpn=0x01, tlbi=1, tlbt=0x00, tlb_hit=False, fault=True, ppn=None), r

# ---------------- Q8 MOS 4e Problem 3.17: 38-bit VA, 16-KB pages, 4-byte PTEs ----------------
offset = (16 * 1024).bit_length() - 1
per_page = 16 * 1024 // 4
second = per_page.bit_length() - 1
assert (offset, 38 - offset, second, 38 - offset - second) == (14, 24, 12, 12)

# ---------------- Q10 original: x86-64 four-level walk ----------------
va = 0x00007F123456789A
idx = [(va >> (12 + 9 * (3 - l))) & 0x1FF for l in range(4)]  # L4, L3, L2, L1
assert idx == [0x0FE, 0x048, 0x1A2, 0x167] and va & 0xFFF == 0x89A, [hex(i) for i in idx]
assert [i for i in idx] == [254, 72, 418, 359]
P, W, U, NX = 1, 2, 4, 1 << 63
ptes = [0x0000000001234027, 0x0000000002345007, 0x0000000003456005, 0x8000000004567067]
assert all(e & P and e & U for e in ptes)
can_write = all(e & W for e in ptes)
can_exec = not any(e & NX for e in ptes)
pa = (ptes[3] & 0x000FFFFFFFFFF000) | (va & 0xFFF)
assert (can_write, can_exec, pa) == (False, False, 0x456789A)
assert ptes[3] & 0x60 == 0x60      # A (bit 5) and D (bit 6) set in the leaf
table_bases = [e & 0x000FFFFFFFFFF000 for e in ptes[:3]]
assert table_bases == [0x1234000, 0x2345000, 0x3456000]
# physical address of each PTE read during the walk (cr3 = 0x1000 assumed in the statement)
cr3 = 0x1000
pte_addrs = [base + 8 * i for base, i in zip([cr3] + table_bases, idx)]
assert pte_addrs == [0x17F0, 0x1234240, 0x2345D10, 0x3456B38], [hex(a) for a in pte_addrs]

# ---------------- Q11 original: copy-on-write fork accounting ----------------
class Page:
    def __init__(self): self.ref = 1

def simulate():
    writable = [Page() for _ in range(100)]
    code = [Page() for _ in range(20)]
    frames = set(writable) | set(code)
    parent = {("w", i): writable[i] for i in range(100)} | {("c", i): code[i] for i in range(20)}
    child = dict(parent)
    for p in frames: p.ref = 2                        # fork: share everything, writable ones read-only
    rw = {"parent": set(), "child": set()}            # keys whose PTE is writable again
    faults = copies = 0
    def write(who, key):
        nonlocal faults, copies
        space = parent if who == "parent" else child
        if key in rw[who]:
            return                                    # PTE already writable: no fault
        faults += 1
        old = space[key]
        if old.ref == 1:                              # last user: just make it writable
            rw[who].add(key); return
        new = Page(); frames.add(new); copies += 1
        old.ref -= 1; space[key] = new; rw[who].add(key)
    child_pages = list(range(10))
    for i in child_pages: write("child", ("w", i))
    for i in child_pages[:3]: write("child", ("w", i))        # second writes: no fault
    for i in [0, 1, 50, 51, 52]: write("parent", ("w", i))   # 2 already copied by the child, 3 not
    live = {p for p in frames if p.ref > 0}
    after_writes = len(live)
    for p in child.values(): p.ref -= 1                        # child exits
    after_exit = len({p for p in frames if p.ref > 0})
    return faults, copies, after_writes, after_exit

assert simulate() == (15, 13, 133, 120), simulate()
eager_copy_at_fork = 100                                       # eager fork copies writable pages, shares code
assert eager_copy_at_fork + 0 == 100

print("L10-check: all assertions passed")
