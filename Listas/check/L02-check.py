"""Reproduce every number in the L02 answer key (bits, integers, floating point).

Run: python Listas/check/L02-check.py   (deterministic; exits non-zero on the first mismatch)
Integer arithmetic of a w-bit machine is modelled with Python ints reduced modulo 2^w.
"""
import struct
from fractions import Fraction as Fr

W = 32
MASK = (1 << W) - 1


def u(x, w=W):
    """Unsigned value of the low w bits of x (T2U / truncation)."""
    return x & ((1 << w) - 1)


def t(x, w=W):
    """Two's-complement value of the low w bits of x (U2T / truncation)."""
    x = u(x, w)
    return x - (1 << w) if x >> (w - 1) else x


# Q1 - CS:APP PP 2.12
x = 0x87654321
assert x & 0xFF == 0x21
assert u(x ^ ~0xFF) == 0x789ABC21
assert x | 0xFF == 0x876543FF

# Q2 - CS:APP PP 2.21: (left, op, right, either operand unsigned?) -> expected value
TMIN, TMAX = -(1 << 31), (1 << 31) - 1
rows = [
    (TMIN, "==", 2147483648, True, 1),
    (TMIN, "<", TMAX, False, 1),
    (u(TMIN), "<", TMAX, True, 0),          # -2147483647-1U is unsigned 2^31
    (TMIN, "<", -2147483647, False, 1),
    (u(TMIN), "<", -2147483647, True, 1),
]
for a, op, b, uns, want in rows:
    if uns:
        a, b = u(a), u(b)
    got = int(a == b) if op == "==" else int(a < b)
    assert got == want, (a, op, b)

# Q3 - Gustedt [Exs 12]-[Exs 15], exhaustive for w = 8 and 16
for w in (8, 16):
    for A in range(1 << w):
        notA = u(~A, w)
        assert u(A + notA, w) == (1 << w) - 1 == u(-1, w)
        assert u(A + u(notA + 1, w), w) == 0
assert u(~240, 16) == 65295 and u(-240, 16) == 65296          # Table 5.6
assert TMIN + TMAX == -1


# Q4 - CS:APP PP 2.23
def fun1(word):
    return t(u(word << 24) >> 24)


def fun2(word):
    return t(word << 24) >> 24        # Python >> on a negative int is arithmetic


table = {0x00000076: (0x76, 0x76), 0x87654321: (0x21, 0x21),
         0x000000C9: (0xC9, -55), 0xEDCBA987: (0x87, -121)}
for w_, (f1, f2) in table.items():
    assert fun1(w_) == f1 and fun2(w_) == f2
assert u(-55) == 0xFFFFFFC9 and u(-121) == 0xFFFFFF87

# Q5 - CS:APP PP 2.25: 0u - 1
assert u(0 - 1) == 4294967295

# Q6 - CS:APP PP 2.30: overflow iff the true sum leaves [TMin, TMax]
for a in (TMIN, -1, 0, 1, TMAX):
    for b in (TMIN, -1, 0, 1, TMAX):
        ok = TMIN <= a + b <= TMAX
        wrapped = t(a + b)
        book = not (a < 0 and b < 0 and wrapped >= 0) and not (a >= 0 and b >= 0 and wrapped < 0)
        assert ok == book

# Q7 - Seacord ch. 5 Ex. 3: |INT_MIN| = 2^31 does not fit in int, fits in unsigned
assert -TMIN == TMAX + 1 == 2147483648 <= MASK


# Q8 - CS:APP PP 2.42: div16 == C division (truncation toward zero)
def div16(x):
    bias = (x >> 31) & 0xF
    return t(x + bias) >> 4


def cdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


for v in list(range(-5000, 5000)) + [TMIN, TMIN + 1, TMAX, TMAX - 15]:
    assert div16(v) == cdiv(v, 16), v
assert (div16(-17), div16(-16), div16(-1), div16(17)) == (-1, -1, 0, 1)


# Q9 - CS:APP PP 2.47: 5-bit format, k = 2, n = 2, bias = 1
def row(bits):
    e, f = (bits >> 2) & 3, bits & 3
    if e == 3:
        return None
    E = 1 - 1 if e == 0 else e - 1
    fr = Fr(f, 4)
    M = fr if e == 0 else 1 + fr
    V = Fr(2) ** E * M
    return e, E, 2 ** E, fr, M, V


expected = {  # bits: (e, E, 2^E, f, M, V)
    0b00000: (0, 0, 1, Fr(0), Fr(0), Fr(0)),
    0b00001: (0, 0, 1, Fr(1, 4), Fr(1, 4), Fr(1, 4)),
    0b00010: (0, 0, 1, Fr(2, 4), Fr(2, 4), Fr(1, 2)),
    0b00011: (0, 0, 1, Fr(3, 4), Fr(3, 4), Fr(3, 4)),
    0b00100: (1, 0, 1, Fr(0), Fr(1), Fr(1)),
    0b00101: (1, 0, 1, Fr(1, 4), Fr(5, 4), Fr(5, 4)),
    0b00110: (1, 0, 1, Fr(2, 4), Fr(6, 4), Fr(3, 2)),
    0b00111: (1, 0, 1, Fr(3, 4), Fr(7, 4), Fr(7, 4)),
    0b01000: (2, 1, 2, Fr(0), Fr(1), Fr(2)),
    0b01001: (2, 1, 2, Fr(1, 4), Fr(5, 4), Fr(5, 2)),
    0b01010: (2, 1, 2, Fr(2, 4), Fr(6, 4), Fr(3)),
    0b01011: (2, 1, 2, Fr(3, 4), Fr(7, 4), Fr(7, 2)),
}
for bits, want in expected.items():
    assert row(bits) == want, bin(bits)
assert [float(expected[b][5]) for b in sorted(expected)] == \
    [0.0, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0, 3.5]
assert all(row(b) is None for b in range(0b01100, 0b10000))   # e = 11: inf and NaN

# Q10 - CS:APP PP 2.44 counterexamples under wrap-around (hardware) arithmetic
assert not ((TMIN > 0) or (t(TMIN - 1) < 0))                    # A
assert t(65535 * 65535) == -131071 and u(65535 * 65535) == 0xFFFE0001   # C
assert not ((TMIN > 0) or (t(-TMIN) >= 0))                      # E
for xv in (TMIN, -7, -1, 0, 5, 7, 15, TMAX):
    assert (xv & 7) != 7 or t(xv << 29) < 0                     # B
    for yv in (TMIN, -3, 0, 9, TMAX):
        assert u(xv + yv) == u(u(yv) + u(xv))                   # F
        assert u(xv * ~yv + u(yv) * u(xv)) == u(-xv)            # G


# Q11 - CS:APP PP 2.54 counterexamples
def f32(v):
    return struct.unpack("f", struct.pack("f", v))[0]


assert f32(TMAX) == 2.0 ** 31 != TMAX                            # B: rounds up to 2^31
FLT_MAX = (2 - 2.0 ** -23) * 2.0 ** 127
assert 1e40 > FLT_MAX                                             # C: overflows to +inf
f = f32(1e20)
assert f == 100000002004087734272.0 and (f + 1.0) - f == 0.0      # H
assert 1.0 / 2 == 1 / 2.0 == 0.5                                  # F

print("L02: all answer-key numbers reproduced")
