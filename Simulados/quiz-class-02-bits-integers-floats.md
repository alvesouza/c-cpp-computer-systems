---
quiz: "Class 02 — Bits, integers and floating point: concepts"
tags:
  foundations: "Foundations: overflow rules and how they are verified"
  integers: "Unsigned and two's-complement encodings"
  conversions: "Promotions, casts and implicit conversions"
  overflow: "Overflow, undefined behaviour and how to catch it"
  floats: "IEEE 754 floating point and compiler flags"
---

## foundations

Q: For $w$-bit two's-complement values $x$ and $y$, let $s = x +^t_w y$ be their integer sum truncated to $w$ bits and read as two's complement. Which statement of the overflow-detection result, and of its use in C, is correct?
- Overflow occurred exactly when $s < x$, for operands of either sign; in C the test `x + y < x` on `int` is therefore a valid check, because it reads the same bits that the machine's `add` produces
- Positive overflow iff $x>0$, $y>0$ and $s \le 0$; negative overflow iff $x<0$, $y<0$ and $s \ge 0$; in C this rule describes the machine only, since computing `x + y` on `int` is already UB, so check before adding
- Overflow occurred exactly when $x$ and $y$ have opposite signs and $s$ has the sign of neither; in C the rule applies as written, because C23 made two's complement mandatory and so fixed the overflowing result
- Positive overflow iff $x>0$, $y>0$ and $s \le 0$; negative overflow iff $x<0$, $y<0$ and $s \ge 0$; in C this rule is a valid test as written, because the hardware wraps and gcc compiles `int` addition to that `add`
<!-- YW5zOjE= -->
> The result (CS:APP §2.3.2) has a hypothesis about where it lives: on the machine, $s$ is the wrapped sum, and overflow needs operands of the same sign; two positives overflow exactly when $s \le 0$, two negatives exactly when $s \ge 0$. In C the hypothesis fails for `int`: producing `x + y` when it overflows is already undefined behaviour, so the optimiser may fold away a test that inspects the result. The C-level check avoids producing the sum (`x <= INT_MAX - y` for $y > 0$, `x >= INT_MIN - y` otherwise) or uses `__builtin_add_overflow` / `ckd_add`, which compiles to `add` plus a read of the overflow flag. The tempting distractor states the theorem correctly but applies it in C; $s < x$ is the *unsigned* rule, and C23 fixed the representation, not the overflow rule.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Theorem 7: detecting two's-complement overflow" and "Worked example 2: answer and interpretation"

Q: A test loops over all $256 \times 256$ pairs of 8-bit two's-complement values, computes the exact sum `z = x + y` in `int`, and compares the overflow rule's verdict with `z > 127 || z < -128`. What does a run with 0 failures establish, and why is the reference computed in `int`?
- It proves the rule for $w = 8$ by enumeration, since every input is tried; the `int` reference cannot overflow on 8-bit sums, so it neither shares the bug it is meant to catch nor adds UB of its own
- It proves the rule for every width $w$, since the 8-bit case is the base step of an induction; the `int` reference is chosen only because 8-bit arithmetic runs more slowly on x86-64 than 32-bit arithmetic
- It is a statistical sample with high confidence, since the inputs are fixed rather than drawn at random; the `int` reference is needed because an 8-bit type cannot hold the verdict 0 or 1 that the rule returns
- It shows the rule holds for this compiler only, since an exhaustive test still depends on the optimiser; the `int` reference is used so that a trapping sanitizer can stop on any overflow inside the 8-bit model
<!-- YW5zOjA= -->
> An exhaustive test on a small width is the theorem with $w = 8$, checked by enumeration: every pair is tried, so 0 failures is a proof for that width, not a sample. It says nothing directly about $w = 32$; full width needs either the proof, an exhaustive run when one input suffices, or property tests with edge values. The reference is computed in a wider type because the classic threat is an oracle that shares the bug: an 8-bit reference would overflow exactly where the rule is being tested, and in C a signed overflow in the test is itself UB. The tempting distractor treats the 8-bit case as an induction base; nothing in the run carries the result to other widths.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Two's complement; Overflow); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Exhaustive tests of the 8-bit model" and "Empirical side: how do we know the arithmetic is right?"

## integers

Q: In $w$-bit two's complement, what is the machine result of negating $TMin_w$, the most negative value?
- It traps, because the hardware detects that the negation would leave the range
- It gives $TMax_w$, the largest positive value, after the hardware saturates the result
- It gives $TMin_w$ again, because the range has one more negative value than positive ones
- It gives zero, because inverting the bits and adding one carries out of every position
<!-- YW5zOjI= -->
> The two's-complement range $[-2^{w-1}, 2^{w-1}-1]$ is asymmetric, so $TMin_w$ has no positive counterpart and $\lnot x + 1$ maps it back onto itself: $TMin_w + TMin_w = -2^w \equiv 0$. Saturation is the tempting answer, but x86-64 integer arithmetic wraps; it never clamps. In C, `-INT_MIN` and `abs(INT_MIN)` are signed overflow and therefore UB.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Two's complement); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Theorem 8: two's-complement negation"

Q: x86-64 is little-endian. What does that say about how a multi-byte integer is stored in memory?
- The least significant byte is stored at the lowest address of the object
- The most significant byte is stored at the lowest address of the object
- The bits inside each byte are stored from least to most significant
- The sign byte is always stored first, so that negative values sort first
<!-- YW5zOjA= -->
> Little-endian puts the least significant byte at the lowest address, which is why `show_bytes` on `0x01234567` prints `67 45 23 01`. Big-endian, the tempting alternative, is network order. Byte order is about bytes, not bit order within a byte, which is not addressable.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Byte order); CS:APP3e §2.1–2.4 (*Information Storage*); Aula/class-02 deck, "Byte ordering" and "Reading real memory: show_bytes"

## conversions

Q: Why does the C comparison `-1 < 0u` evaluate to false?
- Comparisons between mixed types are undefined, and gcc happens to return false for them
- The usual arithmetic conversions turn `-1` into `unsigned`, which is the largest such value
- The literal `0u` is promoted to `int`, and then the comparison is made between signed values
- The compiler folds any comparison against an unsigned zero to false, since nothing is below it
<!-- YW5zOjE= -->
> When an `int` meets an `unsigned` of the same rank, the `int` converts to `unsigned`; the bits of `-1` then read as $2^w-1$, which is not below 0. The conversion goes toward unsigned, not toward `int`, which is the tempting misreading. The comparison is well defined, not UB. `-Wsign-compare` (enabled by `-Wextra` in C) warns on such comparisons between variables; with the constant `-1 < 0u` the deck's gcc build printed no warning.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Usual arithmetic conversions); CS:APP3e §2.1–2.4 (*Integer Representations*); Aula/class-02 deck, "C rules: integer promotion and the usual arithmetic conversions" and "Motivation: three ``wrong'' answers"

Q: Why does the loop `for (unsigned i = n - 1; i >= 0; --i)` never terminate?
- The compiler treats the loop as UB because `i` overflows, and the optimiser deletes the exit test
- The condition is evaluated in `int` after integer promotion, so it stays true while `i` is large
- The decrement is applied after the test, so the loop always runs one iteration past zero
- An unsigned value is never negative, and decrementing zero wraps around to the maximum value
<!-- YW5zOjM= -->
> `i >= 0` is always true for an unsigned `i`, and `--i` at zero wraps modulo $2^w$ to the largest value, so the loop restarts. Unsigned wrap-around is defined, so the UB explanation is wrong: there is no overflow UB to exploit here, only a condition that can never fail. The same trap makes `i <= length - 1` with `length == 0` run off the end of an array.
> Ref: rules/02_bits-integers-floats.md, Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Signed and unsigned in C: the classic traps" and "Worked example 6: a loop bound in unsigned arithmetic"

Q: With 16-bit `unsigned short` and 32-bit `int`, the code `unsigned short us = 65535;` is followed by the expression `us * us`. Which statement about that expression in C17 is correct?
- Both operands are unsigned, so the product is reduced modulo $2^{16}$ and the expression has the well-defined value 1, whatever the width of `int`
- Both operands convert to `unsigned int`, so the product $65535^2$ fits in 32 bits and the expression is well defined with that exact value
- Integer promotion turns both operands into `int`, and $65535^2$ exceeds `INT_MAX`, so the multiplication is signed overflow and therefore UB
- The product is computed in `unsigned short` and then widened to `int`, so the result is the low 16 bits of $65535^2$ read as a signed value
<!-- YW5zOjI= -->
> Operands narrower than `int` are promoted to `int` before any arithmetic, because `int` can represent every `unsigned short` value. The multiplication is therefore `int * int`, and $65535^2 = 4294836225$ is larger than `INT_MAX`: signed overflow, undefined behaviour with no signed variable in sight. The tempting distractor converts to `unsigned int`; that would happen only if `int` could not hold every `unsigned short` value. C never computes in a type narrower than `int`, so neither the modulo-$2^{16}$ reading nor the 16-bit product applies.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Usual arithmetic conversions); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "C rules: integer promotion and the usual arithmetic conversions" and "Pitfalls (1): integers"

## overflow

Q: Which is a correct way to detect overflow of a signed addition `a + b` in C?
- Compute `a + b` and test whether the sum is smaller than `a`, which signals a wrap
- Cast both operands to `unsigned`, add, and compare the sum's top bit with `a`'s
- Compute `a + b` and check `errno`, which the addition sets when it overflows
- Test the operands against `INT_MAX` and `INT_MIN` before adding, or use `ckd_add`
<!-- YW5zOjM= -->
> The check must happen before the operation (or through `__builtin_add_overflow` / C23 `ckd_add`). Computing `a + b` first and testing `sum < a` is the tempting idiom, but the overflow itself is already UB, so the optimiser may delete the test. Comparing only `a`'s top bit misses that overflow needs both operands of the same sign, and integer addition never sets `errno`.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow), Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Checking for overflow correctly"

Q: With gcc, `(int)1e10` runs without a trap when built with `-fsanitize=undefined -fsanitize-trap=undefined`, but traps when built with `-fsanitize=float-cast-overflow -fsanitize-trap=float-cast-overflow`. What does this show?
- The conversion is defined after all, since `-fsanitize=undefined` checks every undefined operation, while the second flag also traps on conversions that are merely implementation-defined
- An out-of-range floating-to-integer conversion is UB, but gcc's `-fsanitize=undefined` group does not include that check; a clean run covers only the checks enabled and the paths run
- The first build folded the conversion at compile time, as gcc always does at `-O2`, while the second flag turns constant folding off so that the conversion has to execute at run time
- The conversion is UB only for negative values, so the first build was right to stay silent, while the second flag reports a positive out-of-range value that the standard does allow
<!-- YW5zOjE= -->
> Converting a floating value to an integer type is undefined when the truncated value is not representable, and $10^{10}$ does not fit a 32-bit `int`. gcc's `-fsanitize=undefined` does not enable `float-cast-overflow`, so the first build is a false negative, not evidence that the code is fine; the dedicated flag catches it. Sanitizers only see the checks you enable, on the paths you run. The tempting distractor reads silence as "defined". Out-of-range conversions are UB in both directions, and the sanitizer flags do not switch off constant folding.
> Ref: rules/02_bits-integers-floats.md, Key concepts (IEEE 754); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "Sanitizers: messages, coverage and false negatives" and "Floating point in C: conversions"

## floats

Q: With `-O3 -ffast-math`, gcc compiles `int is_nan(double x) { return x != x; }` to `return 0`. Why?
- `-ffast-math` makes the comparison run in integer registers, where a value always equals itself
- `-ffast-math` turns every NaN input into zero on entry, so the function never receives a NaN
- `-ffast-math` lets the compiler assume no value is a NaN, so `x != x` can never be true
- `-ffast-math` rounds every `double` to `float` first, and a `float` NaN compares equal to itself
<!-- YW5zOjI= -->
> Under IEEE rules NaN is the only value for which `x != x` holds, which is why it is the classic NaN test. `-ffast-math` licenses the compiler to assume there are no NaNs (and to reassociate sums, which made the deck's $10^7$-term `float` sum come out different), so the test folds to 0. The program's arithmetic is not changed at run time: no NaN is flushed and nothing is narrowed to `float`. Both results are legal for their flags, so pin the flags in the build.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Rounding); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "What -ffast-math changes" and "Special values: zeros, infinities, NaN"
