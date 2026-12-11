"""Reproduce the numbers in the L01 answer key (K&R Exercise 2-1 ranges, Question 7 sizes).

Run: python Listas/check/L01-check.py   (deterministic; exits non-zero on the first mismatch)
The C programs under Listas/check/L01/ print the same values on MinGW-w64 (LLP64).
"""
import struct

# Integer ranges for a two's-complement w-bit type, LLP64 (Windows) and LP64 (Linux x86-64)
def srange(w):
    return -(1 << (w - 1)), (1 << (w - 1)) - 1


widths = {"LLP64": dict(char=8, short=16, int=32, long=32),
          "LP64": dict(char=8, short=16, int=32, long=64)}
assert srange(8) == (-128, 127) and (1 << 8) - 1 == 255
assert srange(16) == (-32768, 32767) and (1 << 16) - 1 == 65535
assert srange(32) == (-2147483648, 2147483647) and (1 << 32) - 1 == 4294967295
assert srange(64) == (-9223372036854775808, 9223372036854775807)
assert srange(widths["LLP64"]["long"]) == srange(32)        # sizeof(long) == 4 on MinGW
assert srange(widths["LP64"]["long"]) == srange(64)         # sizeof(long) == 8 on Linux

# (char)200 on a signed-char implementation: 200 - 256
assert 200 - 256 == -56

# Float/double limits from their bit patterns
def f32(bits):
    return struct.unpack("<f", struct.pack("<I", bits))[0]


def f64(bits):
    return struct.unpack("<d", struct.pack("<Q", bits))[0]


assert f32(0x00800000) == 2.0 ** -126 and f"{f32(0x00800000):.9g}" == "1.17549435e-38"
assert f32(0x7F7FFFFF) == (2 - 2.0 ** -23) * 2.0 ** 127 and f"{f32(0x7F7FFFFF):.9g}" == "3.40282347e+38"
assert f"{2.0 ** -23:.8g}" == "1.1920929e-07"
assert f64(0x0010000000000000) == 2.0 ** -1022
assert f"{f64(0x7FEFFFFFFFFFFFFF):.17g}" == "1.7976931348623157e+308"
assert f"{2.0 ** -52:.17g}" == "2.2204460492503131e-16"

# Question 9: area 6 x 7; Question 5: swap trace; Question 6: counter after 5 calls
assert 6 * 7 == 42
a, b, arr = 1, 2, [10, 20, 30]
a, b = b, a
arr[0], arr[2] = arr[2], arr[0]
if a > b:
    a, b = b, a
arr[0], arr[1] = arr[1], arr[0]
assert (a, b, arr) == (1, 2, [20, 30, 10])
assert sum(1 for _ in range(5)) == 5

print("L01: all answer-key numbers reproduced")
