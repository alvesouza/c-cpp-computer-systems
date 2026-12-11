"""L15 answer-key numbers (lista-L15-memory-model-atomics). Deterministic; run: python L15-check.py"""
import math

# Q1  MOS 4e ch. 8 Problem 10: block of 16 words, 1 bus cycle each, moved both ways per TSL (every 50 cycles)
cycles_per_move = 16
wasted = 2 * cycles_per_move
assert wasted / 50 == 0.64
assert 400e6 * 0.64 == 256e6                    # bus cycles per second spent shuttling the block

# Q4  H&P 6e Exercise 5.4, Implementation 1 of Fig. 5.38
N_mem, N_cache, N_inv, N_wb = 100, 40, 15, 10
msi = {
    "a": N_mem + N_inv,                         # read miss (memory) -> S; write hit on S -> invalidate
    "b": N_mem + N_inv,                         # read miss (memory, C3 shares) -> S; invalidate
    "c": N_mem + N_mem,                         # read miss; conflict miss on line 0, clean victim dropped silently
    "d": N_mem + N_mem,                         # read miss; C1 write miss satisfied by memory
    "e": N_mem + N_inv + N_cache + N_wb,        # read, upgrade, C1 write miss served by C0's M copy + write-back
}
mesi = {
    "a": N_mem + 0,                             # E -> M silently
    "b": N_mem + N_inv,                         # another sharer: S, so the upgrade still invalidates
    "c": N_mem + N_mem,
    "d": N_mem + N_mem,                         # E block is clean: memory supplies it
    "e": N_mem + 0 + N_cache + N_wb,
}
assert msi == {"a": 115, "b": 115, "c": 200, "d": 200, "e": 165}
assert mesi == {"a": 100, "b": 115, "c": 200, "d": 200, "e": 150}
# direct-mapped, 4 lines of one 8-address block each: line = (address / 8) mod 4
line = lambda a: (a // 8) % 4
assert [line(a) for a in (0xAC00, 0xAC08, 0xAC10, 0xAC18, 0xAC20, 0xAC28, 0xAC30)] == [0, 1, 2, 3, 0, 1, 2]

# Q5  H&P 6e Exercise 5.28: 32-byte lines, 4-byte ints
ints_per_line = 32 // 4
n = 1 << 20
assert ints_per_line == 8 and 4 * 4 <= 32                 # sum[4] = 16 bytes: one line
misses_interleaved = 4 * (n // ints_per_line)             # every block missed by all 4 processors
misses_blocked = n // ints_per_line                       # every block missed once
assert misses_interleaved // misses_blocked == 4
# measured (false_sharing.exe, 2026-12-11): orig 26.96, (b) 23.51, (c) 11.30, local 5.83 ms
assert math.isclose(23.51 / 11.30, 2.08, abs_tol=0.01) and math.isclose(26.96 / 5.83, 4.62, abs_tol=0.01)

# Q11 work/span (original): T1 = 1e9, Tinf = 1e6
T1, Tinf = 1e9, 1e6
par = T1 / Tinf
assert par == 1000
P = 64
TP_upper = T1 / P + Tinf
assert TP_upper == 16.625e6
assert math.isclose(T1 / TP_upper, 60.150, abs_tol=1e-3)   # guaranteed speedup of a greedy scheduler
assert min(P, par) == 64                                    # best possible speedup
# largest P with guaranteed efficiency >= 90 %: T1 / (P (T1/P + Tinf)) >= 0.9  <=>  P <= T1 / (9 Tinf)
assert math.floor(T1 / (9 * Tinf)) == 111
eff = lambda p: T1 / (p * (T1 / p + Tinf))
assert eff(111) >= 0.9 > eff(112)
# divide-and-conquer sum of n = 2^20 numbers, unit-cost additions
n = 2 ** 20
work, span = n - 1, 20
assert (work, span) == (1048575, 20) and math.isclose(work / span, 52428.75)
print("L15-check: all assertions passed")
