"""L16 answer-key numbers (lista-L16-performance-simd-capstone). Deterministic; run: python L16-check.py"""
from fractions import Fraction as F
import math

# Q1  CS:APP PP 5.2: which version is fastest for each integer n >= 0
def fastest(n):
    t = {1: 60 + 35 * n, 2: 136 + 4 * n, 3: 157 + 1.25 * n}
    return min(t, key=t.get)
for n in range(0, 10_000):
    want = 1 if n <= 2 else (2 if n <= 7 else 3)
    assert fastest(n) == want, n
assert (60 + 35 * 2, 136 + 4 * 2) == (130, 144) and (60 + 35 * 3, 136 + 4 * 3) == (165, 148)
assert (136 + 4 * 7, 157 + 1.25 * 7) == (164, 165.75) and (136 + 4 * 8, 157 + 1.25 * 8) == (168, 167)
assert math.isclose((157 - 60) / (35 - 1.25), 2.874, abs_tol=1e-3)   # crossing points v1/v3
assert math.isclose((136 - 60) / (35 - 4), 2.452, abs_tol=1e-3)      # v1/v2
assert math.isclose((157 - 136) / (4 - 1.25), 7.636, abs_tol=1e-3)   # v2/v3

# Q2  CS:APP PP 5.3: x = 10, y = 100 -> loop body runs 90 times; test runs 91 times
x, y = 10, 100
body = y - x
calls = {"A": (1, body + 1, body, body), "B": (body + 1, 1, body, body), "C": (1, 1, body, body)}
assert calls == {"A": (1, 91, 90, 90), "B": (91, 1, 90, 90), "C": (1, 1, 90, 90)}

# Q3  CS:APP PP 5.5 / 5.6 (Haswell latencies of Fig. 5.12: FP add 3, FP mul 5)
add, mul = 3, 5
n = 17
assert (2 * n, n) == (34, 17)            # poly: 2n mul, n add
assert max(mul, add) == 5                # poly: xpwr chain (mul) dominates the result chain (add)
assert mul + add == 8                    # polyh: mul then add on one chain
# i7-9750H (Skylake family, Fog manual 3 Table 11.1: FP add/mul/FMA latency 4)
assert (max(4, 4), 4 + 4) == (4, 8)

# Q4  CS:APP PP 5.8: P multiplications on the critical path per 3 elements, latency 5
P = {"A1": 3, "A2": 2, "A3": 1, "A4": 1, "A5": 2}
bound = {k: F(5 * p, 3) for k, p in P.items()}
assert {k: round(float(v), 2) for k, v in bound.items()} == {"A1": 5.0, "A2": 3.33, "A3": 1.67, "A4": 1.67, "A5": 3.33}
skl = {k: round(4 * p / 3, 2) for k, p in P.items()}      # same with latency 4
assert skl == {"A1": 4.0, "A2": 2.67, "A3": 1.33, "A4": 1.33, "A5": 2.67}

# Q7  CS:APP HW 5.13 / 5.14: bounds
assert (3.00, 1.00) == (float(add), 1.0)         # B double: FP add latency; C integer: int add latency
loads_per_elem, load_units = 2, 2
assert loads_per_elem / load_units == 1.0        # 5.14 A: CPE >= 1.00 for any scalar version

# Q9  H&P 4.12 FDTD kernel
loads = ["IDx", "Hz[index]", "Hz[index-incrementY]", "dy[y]", "Hy[index]", "Hy[index-incrementZ]",
         "dz[z]", "Ca[material]", "Cb[material]", "Ex[index]"]
bytes_moved = 4 * len(loads) + 4                 # + store Ex[index]
flops = 2 + 2 + 1 + 2 + 1                        # 2 sub, 2 div, (dH2-dH1), 2 mul, 1 add
assert (bytes_moved, flops) == (44, 8)
ai = flops / bytes_moved
assert math.isclose(ai, 0.1818, abs_tol=1e-4)
assert math.isclose(30 * ai, 5.4545, abs_tol=1e-4)      # attainable GFLOP/s at 30 GB/s
assert math.isclose(85 / 30, 2.8333, abs_tol=1e-4)      # ridge point, FLOP/byte
assert math.isclose(85 / 4, 21.25)                      # the manual's figure (FLOPs per 4-byte word)

# Q10 H&P 4.14(a): read B[2i+4] (always even), write B[4i+5] (always odd); GCD test
assert math.gcd(4, 2) == 2 and (5 - 4) % 2 != 0
assert not ({2 * i + 4 for i in range(100)} & {4 * i + 5 for i in range(100)})

# Q11 (Bakhvalov Ch. 9 Q2) worked example: AVX2 dot product, i7-9750H bounds (cycles per element)
lat, fp_ports, ld_ports = 4, 2, 2
scalar = lat / 1                                 # one add chain
acc4 = max(lat / 4, 2 / ld_ports, 2 / fp_ports)  # 4 chains; 2 loads and 2 FP ops (mul, add) per element
avx = max(4 / 32, 4 / 32, 2 / 32)                # per 32 elements: latency 4 (4 chains, 1 FMA each), 8 loads, 4 FMAs
assert (scalar, acc4, avx) == (4.0, 1.0, 0.125)

# Q6 HW 5.17 / Q11: measured ratios quoted in the key (from run.ps1 output, 2026-12-11)
assert math.isclose(1.359 / 0.374, 3.63, abs_tol=0.01)
assert math.isclose(3.823 / 0.189, 20.2, abs_tol=0.1)
print("L16-check: all assertions passed")
