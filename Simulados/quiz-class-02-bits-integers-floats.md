---
quiz: "Class 02 — Bits, integers and floating point: concepts"
tags:
  integers: "Unsigned and two's-complement encodings"
  conversions: "Casts and implicit conversions"
  overflow: "Overflow and its checks"
  floats: "IEEE 754 floating point"
---

## integers

Q: In $w$-bit two's complement, what is the machine result of negating $TMin_w$, the most negative value?
- It traps, because the hardware detects that the negation would leave the range
- It gives $TMax_w$, the largest positive value, after the hardware saturates the result
- It gives $TMin_w$ again, because the range has one more negative value than positive ones
- It gives zero, because inverting the bits and adding one carries out of every position
<!-- YW5zOjI= -->
> The two's-complement range $[-2^{w-1}, 2^{w-1}-1]$ is asymmetric, so $TMin_w$ has no positive counterpart and $\lnot x + 1$ maps it back onto itself. Saturation is the tempting answer, but x86-64 integer arithmetic wraps; it never clamps. In C, `-INT_MIN` is signed overflow and therefore UB.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Two's complement); CS:APP3e §2.1–2.4 (*Integer Representations*)

Q: x86-64 is little-endian. What does that say about how a multi-byte integer is stored in memory?
- The least significant byte is stored at the lowest address of the object
- The most significant byte is stored at the lowest address of the object
- The bits inside each byte are stored from least to most significant
- The sign byte is always stored first, so that negative values sort first
<!-- YW5zOjA= -->
> Little-endian puts the least significant byte at the lowest address, which is why a memory dump of `0x01234567` reads `67 45 23 01`. Byte order is about bytes, not bit order within a byte, which is not addressable.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Byte order); CS:APP3e §2.1–2.4 (*Information Storage*); Aula/class-02 deck, "Byte ordering"

## conversions

Q: What does a cast between `int` and `unsigned` of the same width do to the value's bits?
- It keeps the numerical value and fails to compile when that is impossible
- It replaces a negative value with zero, the closest value the other type holds
- It flips the top bit, so that the sign moves into the unsigned range
- It keeps the bit pattern and reinterprets it under the other encoding
<!-- YW5zOjM= -->
> Same-width signed/unsigned casts keep the bits and change only their interpretation; a negative $x$ becomes $x + 2^w$. C performs no range check and no clamping, so the "closest value" option describes behaviour C does not have.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Casts keep bits); CS:APP3e §2.1–2.4 (*Integer Representations*); Aula/class-02 deck, "Signed and unsigned: same bits, new meaning"

Q: Why does the C comparison `-1 < 0u` evaluate to false?
- Comparisons between mixed types are undefined, and gcc happens to return false for them
- The usual arithmetic conversions turn `-1` into `unsigned`, which is the largest such value
- The literal `0u` is promoted to `int`, and then the comparison is made between signed values
- The compiler folds any comparison against an unsigned zero to false, since nothing is below it
<!-- YW5zOjE= -->
> When an `int` meets an `unsigned` of the same rank, the `int` converts to `unsigned`; the bits of `-1` then read as $2^w-1$, which is not below 0. The promotion goes toward unsigned, not toward `int`, which is why `-Wsign-compare` warns here. The comparison is well defined, not UB.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Usual arithmetic conversions); CS:APP3e §2.1–2.4 (*Integer Representations*)

Q: Why does the loop `for (unsigned i = n - 1; i >= 0; --i)` never terminate?
- The compiler treats the loop as UB because `i` overflows, and the optimiser deletes the exit test
- The condition is evaluated in `int` after integer promotion, so it stays true while `i` is large
- The decrement is applied after the test, so the loop always runs one iteration past zero
- An unsigned value is never negative, and decrementing zero wraps around to the maximum value
<!-- YW5zOjM= -->
> `i >= 0` is always true for an unsigned `i`, and `--i` at zero wraps modulo $2^w$ to the largest value, so the loop restarts. Unsigned wrap-around is defined, so the UB explanation is wrong: there is no overflow UB to exploit here, only a condition that can never fail.
> Ref: rules/02_bits-integers-floats.md, Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Arithmetic*)

## overflow

Q: What is the status of signed `int` overflow in C, for example `INT_MAX + 1`?
- It is defined: the result wraps modulo $2^w$, exactly as the hardware adder does
- It is implementation-defined: each compiler documents whether it wraps or saturates
- It is undefined behaviour, even though the x86-64 hardware simply wraps the bits
- It is defined to raise a signal, which the program can catch to recover from it
<!-- YW5zOjI= -->
> Unsigned arithmetic wraps by definition; signed overflow is UB in the abstract machine, whatever the hardware does. The wrap option is the tempting one, because the hardware adder does wrap, but the optimiser reasons from the standard, not from the adder.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Addition: wrap versus undefined behaviour"

Q: Why may gcc compile `int f(int x) { return x + 1 > x; }` to `return 1;`?
- Comparisons involving a constant are always folded at compile time, whatever the types
- Signed overflow is UB, so the compiler may assume `x + 1` never wraps and the test holds
- The comparison is evaluated in `unsigned` after conversion, and that is always true
- The x86-64 `cmp` instruction ignores overflow, so the result is the same for every `x`
<!-- YW5zOjE= -->
> The only `x` for which the test could fail is `INT_MAX`, where `x + 1` overflows; since signed overflow is UB, the optimiser may assume it does not happen and fold the comparison to true. Nothing is converted to `unsigned` here: both operands are `int`.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow), Self-check questions; CS:APP3e §2.1–2.4 (*Integer Arithmetic*)

Q: Which is a correct way to detect overflow of a signed addition `a + b` in C?
- Compute `a + b` and test whether the sum is smaller than `a`, which signals a wrap
- Cast both operands to `unsigned`, add, and compare the sum's top bit with `a`'s
- Compute `a + b` and check `errno`, which the addition sets when it overflows
- Test the operands against `INT_MAX` and `INT_MIN` before adding, or use `ckd_add`
<!-- YW5zOjM= -->
> The check must happen before the operation (or through `__builtin_add_overflow` / C23 `ckd_add`). Computing `a + b` first and testing `sum < a` is the tempting idiom, but the overflow itself is already UB, so the optimiser may delete the test. Integer addition never sets `errno`.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow), Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Checking for overflow correctly"

## floats

Q: In IEEE 754, what do denormalized values (exponent field all zeros) provide?
- Gradual underflow toward zero, and the representations of $+0$ and $-0$
- Extra range above the largest normal value, before the format reaches $\infty$
- A quiet encoding for NaN, so that invalid operations do not trap the program
- Faster arithmetic for small values, because the implicit leading bit is skipped
<!-- YW5zOjA= -->
> With $e = 0$ the format uses $E = 1 - \text{bias}$ and $M = 0.f$, which fills the gap between zero and the smallest normal value evenly (gradual underflow) and gives $\pm 0$. Infinities and NaN use the opposite case, the exponent field all ones.
> Ref: rules/02_bits-integers-floats.md, Key concepts (IEEE 754); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "The three cases of the exponent field"

Q: Why does gcc not reorder the additions in a `float` array sum unless `-ffast-math` is given?
- Floating addition is not commutative, so swapping two operands changes the rounded sum
- Each addition rounds, so floating addition is not associative and a new order can change the sum
- Reordering is forbidden because the abstract machine requires every float to stay in memory
- Floating-point overflow is undefined behaviour, so the compiler cannot prove the new order is safe
<!-- YW5zOjE= -->
> Every floating-point operation rounds, so $(a + b) + c$ and $a + (b + c)$ can differ; reassociating would change results, which the as-if rule forbids. The commutativity option is the trap: floating addition is commutative, it is associativity that fails.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Rounding); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "Rounding and why FP addition is not associative"
