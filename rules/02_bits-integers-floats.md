# Unit 02 - Bits, integers and floating point

> **Class** - 02 (deck: Aula/class-02/class-02-bits-integers-floats.pdf; lab: Labs/lab-02-bits-integers-floats/)
> **Main book** - CS:APP3e §2.1–2.4 (*Information Storage*, *Integer Representations*, *Integer Arithmetic*, *Floating Point*)
> **Other refs** - CS:APP instructor's solution manual (2e) Ch. 2; Seacord *Effective C* Ch. 3 *Arithmetic Types*, Ch. 4 *Expressions and Operators*; Stallings COA 8e Ch. 9 *Computer Arithmetic*; Gustedt *Modern C* Ch. 5 *Basic values and data*; Seacord *Secure Coding in C and C++* 2e Ch. 5 *Integer Security*; Warren *Hacker's Delight* 2e Ch. 2 *Basics* (manipulating rightmost bits, De Morgan, overflow detection, shifts), Ch. 5 *Counting Bits*, Ch. 17 *Floating-Point* (exercises with answers at the back of the book)
> **Model course** - Harvard CS 61 Unit 1 (Data representation) and the Datarep exercises (https://cs61.seas.harvard.edu/site/2026/DatarepEx/); CMU 15-213 Data Lab

---
## Learning goals

- Convert between binary, hex and decimal; read a memory dump in little-endian order.
- Encode and decode unsigned and two's-complement integers of width $w$; predict the result of signed/unsigned casts and of the usual arithmetic conversions.
- Explain why `unsigned` arithmetic wraps modulo $2^w$ and signed overflow is undefined behaviour in C and C++.
- Decode an IEEE 754 binary32/binary64 value (sign, exponent, fraction), including denormals, infinities and NaN; predict rounding.
- Write branch-free bit manipulations with masks and shifts (Data Lab style).

## Key concepts

- **Unsigned.** $B2U_w(\vec x)=\sum_{i=0}^{w-1}x_i2^i$, range $[0,2^w-1]$. Addition, subtraction and multiplication are modulo $2^w$.
- **Two's complement.** $B2T_w(\vec x)=-x_{w-1}2^{w-1}+\sum_{i=0}^{w-2}x_i2^i$, range $[-2^{w-1},2^{w-1}-1]$. Negation: $-x = \lnot x + 1$. $TMin$ has no positive counterpart: $-TMin_w = TMin_w$ in the machine.
- **Casts keep bits.** Same-width signed↔unsigned casts reinterpret the bit pattern: $T2U_w(x)=x+2^w$ for $x<0$. Widening sign-extends a signed value and zero-extends an unsigned one; narrowing to an unsigned type is modular; to a signed type an out-of-range value gives an implementation-defined result (still so in C23; C++20 made it modular).
- **Usual arithmetic conversions.** In `int < unsigned`, the `int` converts to `unsigned`: `-1 < 0u` is false. Operands narrower than `int` are promoted to `int` first (integer promotion), so `uint8_t` arithmetic happens in `int`.
- **Overflow.** Unsigned: defined, wraps. Signed: **UB** in the abstract machine even though the hardware wraps; the optimiser uses it (e.g. `x + 1 > x` folds to `1`). Check before the operation, or use `__builtin_add_overflow` / C23 `ckd_add`.
- **Shifts.** Shifting by $\ge w$ or by a negative count is UB. Left-shifting a negative signed value is UB (C17). Right shift of a negative signed value is implementation-defined (arithmetic on gcc/clang).
- **Multiplication and division by constants.** $x\cdot 2^k$ = `x << k`; for signed division by $2^k$ the compiler adds a bias $2^k-1$ to negative $x$ before the arithmetic shift so the result rounds toward zero.
- **IEEE 754.** $V=(-1)^s\,M\,2^E$. Normalized: $E=e-\text{bias}$, $M=1.f$, bias $=2^{k-1}-1$ (127 for binary32, 1023 for binary64). Denormalized ($e=0$): $E=1-\text{bias}$, $M=0.f$, gives gradual underflow and $\pm0$. $e$ all ones: $\infty$ ($f=0$) or NaN.
- **Rounding.** Default is round-to-nearest, ties-to-even. Floating addition is commutative but **not associative**: $(10^{20}+(-10^{20}))+3.14 \ne 10^{20}+(-10^{20}+3.14)$. This is why compilers do not reassociate float sums without `-ffast-math`.
- **Byte order.** x86-64 and most AArch64 systems are little-endian: the least significant byte is at the lowest address.

## Common pitfalls

- `for (unsigned i = n - 1; i >= 0; --i)` never ends; `size_t` loop counters compared to `int` silently convert.
- `if (x + y < x)` as an overflow test for signed `int`: the test itself is UB and may be removed.
- `abs(INT_MIN)` is UB; `-INT_MIN` overflows.
- `1 << 31` with 32-bit `int` overflows (C17); write `1u << 31`.
- Comparing floats with `==` after arithmetic; equality is exact bit-level equality except that `+0 == -0` and `NaN != NaN`.
- `char` signedness is implementation-defined; use `unsigned char` for raw bytes.

## Code patterns

```c
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Signed add without UB: test before adding. */
bool add_ok(int a, int b, int *out) {
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) return false;
    *out = a + b;
    return true;
}
/* gcc/clang builtin: returns true on overflow; the result wraps. */
bool add_ovf(int a, int b, int *out) { return __builtin_add_overflow(a, b, out); }

/* Read the bits of a float without violating strict aliasing. */
uint32_t float_bits(float f) { uint32_t u; memcpy(&u, &f, sizeof u); return u; }

/* Data Lab style: x == y using only ! ~ & ^ | + << >> */
int is_equal(int x, int y) { return !(x ^ y); }

/* Branch-free sign mask: all ones if x < 0 (assumes arithmetic right shift). */
int32_t sign_mask(int32_t x) { return x >> 31; }
```

```c
/* Print the bytes of any object, lowest address first. */
#include <stdio.h>
void show_bytes(const void *p, size_t n) {
    const unsigned char *b = p;
    for (size_t i = 0; i < n; ++i) printf(" %.2x", b[i]);
    putchar('\n');
}
```

## Self-check questions

1. What is the 8-bit two's-complement encoding of $-37$, and what unsigned value has the same bits?
2. Why is `-1 < 0u` false, and what does `-Wsign-compare` say about it?
3. Why may `int f(int x){ return x + 1 > x; }` compile to `return 1;`?
4. Decode the binary32 bit pattern `0x3F800001`. What is the gap between it and 1.0?
5. Why do denormals exist? What would happen to $x-y$ for close $x,y$ without them?
6. How does the compiler compute `x / 4` for signed `x` with shifts, and why the bias?
7. Why is the floating sum of an array order-dependent, and when does that matter for vectorisation (Unit 16)?
