---
quiz: "Class 02 — Bits, integers and floating point: foundations"
tags:
  foundations: "Foundations: encodings, language rules, results"
  formal-setup: "Formal setup: bit-pattern to value maps"
  conditions: "Well-definedness of shifts and conversions"
  assumptions: "Assumptions and what they buy"
  formal-results: "Stated rules: rounding and overflow tests"
  empirics: "Testing integer and floating-point code"
---

## foundations

Q: For a $w$-bit vector $\vec x$, $B2U_w(\vec x) = \sum_{i=0}^{w-1} x_i 2^i$ and $B2T_w(\vec x) = -x_{w-1}2^{w-1} + \sum_{i=0}^{w-2} x_i 2^i$, and the range of $B2T_w$ is $[TMin_w, TMax_w]$. Which statement correctly connects these encodings with C's rules for `+`?
- Because the top bit weighs $-2^{w-1}$ in $B2T_w$ but $+2^{w-1}$ in $B2U_w$, the hardware needs separate signed and unsigned adders, and C selects one from the operand types, which is why signed overflow traps
- Since C17 requires two's complement, signed addition is defined to wrap modulo $2^w$ exactly like unsigned addition; the only difference is that the resulting bits are read back through $B2T_w$
- $B2T_w$ and $B2U_w$ agree modulo $2^w$, so one adder yields the right bits for both; C defines the unsigned sum as $(x+y) \bmod 2^w$, but a signed sum outside $[TMin_w, TMax_w]$ is UB, assumed never to happen
- The encodings agree only on non-negative values, so one adder serves both types only while the signed sum stays in $[0, TMax_w]$; beyond that range C defines the signed result as the saturated $TMax_w$ or $TMin_w$
<!-- YW5zOjI= -->
> Definition: both maps read the same bits and differ only in the weight of the top bit, $\pm 2^{w-1}$, so $B2T_w(\vec x) \equiv B2U_w(\vec x) \pmod{2^w}$ and a single $w$-bit adder produces the correct pattern for both (the two's-complement wheel). Condition: C defines unsigned arithmetic modulo $2^w$, but signed overflow is undefined in the abstract machine even though the hardware wraps. Result: the optimizer may assume no signed overflow. The tempting distractor says C17 mandates two's complement and wrapping: C17 still allows other signed representations, and even C23 and C++20, which require two's complement, keep signed overflow undefined. Nothing traps or saturates.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Unsigned; Two's complement; Overflow); CS:APP3e §2.1–2.4 (*Integer Representations*, *Integer Arithmetic*); Aula/class-02 deck, "The two's-complement wheel (w = 4)" and "The C abstract machine: wrap versus undefined behaviour"

Q: For `int x` with $x<0$ and a constant $k$ with $1 \le k \le 30$, C defines `x / (1 << k)` to truncate toward zero, while gcc's `>>` on a negative `int` copies the sign bit and so rounds toward $-\infty$. Which branch-free expression computes the C quotient for $x<0$, and why?
- $(x + 2^k - 1) \gg k$, because $\lfloor (x+2^k-1)/2^k \rfloor = \lceil x/2^k \rceil$, truncation toward zero for $x<0$; it relies on the arithmetic shift that C17 leaves implementation-defined
- $(x - 2^k + 1) \gg k$, because subtracting the bias moves $x$ away from zero so that the floor taken by the shift lands on $\lceil x/2^k \rceil$; it relies only on two's complement, which C17 requires of every signed type
- $(x \gg k) + 1$, because an arithmetic shift of a negative value is always exactly one below the quotient truncated toward zero; it relies on gcc filling the vacated high-order bits with copies of the sign bit
- $((\text{unsigned})\,x) \gg k$, because a logical shift of the same bits ignores the sign and so truncates toward zero; it relies on the cast keeping the bits, which C17 guarantees through $T2U_w(x) = x + 2^w$
<!-- YW5zOjA= -->
> Three pieces meet here. Definition: C's `/` truncates toward zero, while an arithmetic right shift computes $\lfloor x/2^k \rfloor$. Condition: right shift of a negative signed value is implementation-defined in C17 (gcc and clang define it as arithmetic), so the trick is valid for gcc, not for every implementation. Result: adding the bias $2^k-1$ before the shift turns the floor into a ceiling, $\lfloor (x+2^k-1)/2^k \rfloor = \lceil x/2^k \rceil$, which is what truncation means for negative $x$; this is the `leal 7(%rdi)` / `cmovns` / `sarl` (shift by 3) sequence for `x / 8`. The tempting $(x \gg k)+1$ fails whenever $2^k$ divides $x$ exactly. The logical shift treats $x$ as the large value $x + 2^w$ and gives a huge positive quotient, and subtracting the bias moves the floor the wrong way.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Multiplication and division by constants; Shifts); CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Theorem 11: the bias makes the shift round toward zero" and "Division in real compiler output"

## formal-setup

Q: An IEEE 754 value has a sign bit $s$, a $k$-bit exponent field $e$ and a fraction field $f$, with $Bias = 2^{k-1}-1$ and $V = (-1)^s \, M \, 2^E$. Which description of the three cases of the exponent field is correct?
- Normalised ($e \ne 0$, not all ones): $E = e - Bias$, $M = 1.f$; denormalised ($e = 0$): $E = -Bias$, $M = 1.f$; all-ones $e$: $\pm\infty$ when $f \ne 0$ and NaN when $f = 0$
- Normalised ($e \ne 0$, not all ones): $E = e$, $M = 1.f$; denormalised ($e = 0$): $E = 1 - Bias$, $M = 0.f$; all-ones $e$: $\pm\infty$ when $f = 0$ and NaN when $f \ne 0$
- Normalised ($e \ne 0$, not all ones): $E = e - Bias$, $M = 0.f$; denormalised ($e = 0$): $E = -Bias$, $M = 0.f$; all-ones $e$: the largest finite values, NaN only for $f$ all ones
- Normalised ($e \ne 0$, not all ones): $E = e - Bias$, $M = 1.f$; denormalised ($e = 0$): $E = 1 - Bias$, $M = 0.f$; all-ones $e$: $\pm\infty$ when $f = 0$ and NaN when $f \ne 0$
<!-- YW5zOjM= -->
> The encoding is a map from three fields to a value, with one rule per case. Normalised values have an implied leading 1 ($M = 1.f$) and a biased exponent $E = e - Bias$. Denormalised values drop the implied 1 ($M = 0.f$), which is what makes $\pm 0$ and gradual underflow possible, and use $E = 1 - Bias$ rather than $-Bias$ so that the largest denormal and the smallest normal are one step apart (with $-Bias$ there would be a gap of a factor 2). An all-ones exponent encodes $\pm\infty$ when $f = 0$ and NaN otherwise. The tempting distractor swaps the $f = 0$ / $f \ne 0$ roles of infinity and NaN and keeps the implied 1 for denormals; another forgets the bias entirely.
> Ref: rules/02_bits-integers-floats.md, Key concepts (IEEE 754); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "The three cases of the exponent field" and "Why the denormalized exponent is 1 - Bias"

Q: Let $x$ be the value of a $w$-bit integer that C17 converts to another integer type. Which formulation of the conversion maps is correct?
- Widening a signed value zero-extends and widening an unsigned value sign-extends; a same-width signed-to-unsigned conversion maps $x<0$ to $-x$; narrowing to $k$ bits saturates at the limits of the destination
- Widening sign-extends a signed value and zero-extends an unsigned one, preserving the value; signed-to-unsigned of the same width gives $x + 2^w$ for $x<0$; narrowing to an unsigned $k$-bit type gives $x \bmod 2^k$
- Widening sign-extends both kinds, since the top bit is a sign in either encoding; signed-to-unsigned of the same width gives $x + 2^{w-1}$ for $x<0$; narrowing to any $k$-bit type is UB when the value does not fit
- Widening preserves the value; signed-to-unsigned of the same width gives $x + 2^w$ for $x<0$; narrowing to a signed $k$-bit type is defined by C17 as $x \bmod 2^k$ reinterpreted through $B2T_k$
<!-- YW5zOjE= -->
> The conversions are value maps, and on two's complement they keep or extend the bits. Widening preserves the value: sign extension for signed sources (copy the top bit, `movsbl`), zero extension for unsigned (`movzbl`). A same-width signed-to-unsigned conversion is $T2U_w(x) = x + 2^w$ for $x<0$, the same bits read through $B2U_w$. Conversion to an unsigned type of width $k$ is always defined, modulo $2^k$. The tempting distractor claims the same for a *signed* destination: in C17 an out-of-range conversion to a signed type is implementation-defined (gcc documents modulo; C++20 defines it as modulo), so it is not a guarantee of the language. Saturation and UB are both wrong for integer-to-integer conversions.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Casts keep bits); CS:APP3e §2.1–2.4 (*Integer Representations*); Aula/class-02 deck, "Theorem 2: signed ↔ unsigned conversion" and "Theorem 4: truncation"

## conditions

Q: With 32-bit `int` and `unsigned`, consider `1 << 31`, `1u << 31`, `-1 >> 1`, and `x << 32` for an `unsigned x`. Which classification under C17 is correct?
- `1 << 31` is implementation-defined, `1u << 31` is defined, `-1 >> 1` is undefined, and `x << 32` is defined and gives 0, because every bit of `x` is shifted out of the word
- All four are defined, because shifts act on bit patterns: `1 << 31` gives $TMin_{32}$, `-1 >> 1` gives $-1$, and `x << 32` gives 0 on every conforming implementation
- `1 << 31` and `1u << 31` are both defined, `-1 >> 1` is undefined, and `x << 32` is implementation-defined, because x86 masks the shift count to its five low-order bits
- `1 << 31` is undefined, `1u << 31` is defined, `-1 >> 1` is implementation-defined (gcc: arithmetic), and `x << 32` is undefined even though x86 masks the count to 5 bits
<!-- YW5zOjM= -->
> Each shift has its own well-definedness condition. The count must be non-negative and smaller than the width of the promoted left operand, so `x << 32` is UB for a 32-bit type whatever the hardware does with the count. A left shift of a signed value is defined only if the value is non-negative and $x \cdot 2^k$ is representable; $2^{31}$ is not, so `1 << 31` is UB, while `1u << 31` is ordinary modular arithmetic. Right shift of a negative signed value is implementation-defined (gcc: arithmetic). The tempting distractor reasons from the bit pattern, which is the hardware model; the abstract machine's conditions differ from what `sall` and `sarl` do.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Shifts), Common pitfalls; CS:APP3e §2.1–2.4 (*Information Storage*); Aula/class-02 deck, "Shifts: the undefined cases" and "Logical operators and shifts"

Q: With 32-bit `int` and IEEE 754 `float` and `double`, consider `(int)3.99`, `(int)1e10`, `(float)16777217` and `(double)16777217`, where $16777217 = 2^{24}+1$. Which statement about these conversions is correct?
- `(int)3.99` rounds to nearest and gives 4; `(int)1e10` saturates at `INT_MAX`; both integer-to-floating conversions are exact, because $2^{24}+1$ fits in either format
- `(int)3.99` truncates toward zero; `(int)1e10` is undefined, the value being unrepresentable; `(float)16777217` rounds, as `float` has a 24-bit significand, but `(double)` is exact
- `(int)3.99` truncates toward zero; `(int)1e10` is implementation-defined and gives `0x80000000` on x86; `(float)16777217` is undefined, because the value has no exact `float` encoding
- `(int)3.99` truncates toward zero; `(int)1e10` wraps modulo $2^{32}$ like any narrowing; `(float)16777217` rounds and so does `(double)16777217`, as both formats keep 23 fraction bits
<!-- YW5zOjE= -->
> A floating-to-integer conversion discards the fraction (truncation toward zero), and it is defined only if the truncated value is representable in the destination; $10^{10}$ is not, so the behaviour is undefined. On x86 `cvttsd2si` happens to return `0x80000000`, but that is the hardware, not a guarantee, which is why the tempting "implementation-defined" option is wrong. Integer-to-floating is always defined for in-range values but may round: `float` has a 24-bit significand (23 stored fraction bits plus the implied 1), so $2^{24}+1$ is not representable, whereas `double`'s 53-bit significand holds it exactly. Floating-to-integer is not a modular narrowing, and it never saturates in C.
> Ref: rules/02_bits-integers-floats.md, Key concepts (IEEE 754); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "Floating point in C: conversions"

## assumptions

Q: The function `int32_t sign_mask(int32_t x) { return x >> 31; }` is meant to return all ones when $x<0$ and 0 otherwise. Which assumption does it rest on, and what breaks if the assumption is dropped?
- It assumes right shift of a negative signed value is arithmetic, which C17 leaves implementation-defined (gcc chooses it); with a logical shift a negative $x$ yields 1, not all ones
- It assumes little-endian byte order, since the shift reads the most significant byte first; on a big-endian machine the result is all ones for positive $x$ and 0 for negative $x$
- It assumes only that the shift count is below the width, which holds for 31 on any `int32_t`; nothing else matters, because C17 defines right shift of negative values as sign-filling
- It assumes the shift never overflows, which C17 guarantees only for unsigned types; for a negative $x$ the shift is undefined, so the compiler may fold the whole function to return 0
<!-- YW5zOjA= -->
> The Data Lab idiom buys a branch-free mask, and it buys it with an assumption about implementation-defined behaviour: right shift of a negative signed value. gcc and clang shift arithmetically (copy the sign bit), so $x \gg 31$ is $-1$ for negative $x$; an implementation that shifted logically would give 1. C++20 makes the shift arithmetic, C17 does not. The tempting distractor says C17 defines sign-filling; it does not. A right shift does not overflow and is not UB for negative values, and shifts act on values, not on bytes in memory, so byte order is irrelevant.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Shifts), Code patterns; CS:APP3e §2.1–2.4 (*Information Storage*); Aula/class-02 deck, "Data Lab style: bit tricks and how to verify them" and "Compile-time checks of the assumptions"

Q: A loop reads input with `char c; while ((c = getchar()) != EOF) putchar(c);`, where `getchar` returns an `int` that is either a byte value from 0 to 255 or `EOF`, a negative value. Which assumption does the loop make, and what breaks?
- It assumes `char` is unsigned; then every byte and `EOF` stay distinct, and the loop is wrong only on platforms where `char` is signed, which the x86-64 System V ABI rules out
- It assumes `EOF` equals 0, which C17 specifies; storing into `char` therefore loses nothing, and the loop ends correctly on every platform whatever the signedness of `char`
- It assumes `char` can hold all 257 results; if `char` is unsigned, `c` never equals `EOF` and the loop never ends; if signed, a `0xFF` byte equals `EOF` and ends it early
- It assumes `getchar` returns a `char`, which C17 specifies; the conversion is exact, so the only risk is a compiler warning about comparing a `char` with an `int` constant
<!-- YW5zOjI= -->
> `getchar` has 257 distinct results (256 byte values plus `EOF`), so storing them in an 8-bit `char` must merge two of them. Whether `char` is signed is implementation-defined (signed on x86-64 Linux, unsigned on ARM Linux). If unsigned, `EOF` (typically $-1$) becomes 255, the comparison after promotion to `int` is never true, and the loop runs forever; if signed, the byte `0xFF` becomes $-1$ and is mistaken for `EOF`. The fix is `int c`. The tempting distractor blames signedness in one direction only, but both choices break, and the x86-64 SysV ABI makes plain `char` signed, not unsigned. `EOF` is negative, never 0.
> Ref: rules/02_bits-integers-floats.md, Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Representations*); Aula/class-02 deck, "Extension and truncation in C and in the machine" and "Pitfalls (2): shifts, conversions and characters"

## formal-results

Q: IEEE 754 specifies the basic floating-point operations under the default rounding mode. Which statement of the guarantee, and of what follows from it, is correct and complete?
- Each operation is accurate to within one unit in the last place, in a direction the hardware may choose; addition is therefore commutative and associative up to that error, so reordering a sum changes it by at most one ulp
- Each operation returns the exact result rounded to the nearest representable value, ties to even, so $x \oplus y = y \oplus x$; each sum rounds separately, so $(x \oplus y) \oplus z$ and $x \oplus (y \oplus z)$ can differ
- Each operation is exact whenever both operands are exactly representable, and rounding happens only when a decimal constant is converted; a sum of representable numbers is therefore associative
- Each operation rounds to nearest with ties away from zero, so $x \oplus y = y \oplus x$ holds, and $(x \oplus y) \oplus z = x \oplus (y \oplus z)$ holds as well whenever no intermediate result overflows
<!-- YW5zOjE= -->
> The guarantee is "exact, then rounded": $x \oplus y = \mathrm{round}(x + y)$, with round-to-nearest, ties-to-even as the default. Because real addition is commutative and rounding is a function of the exact sum, $\oplus$ is commutative. Associativity fails because the two groupings round different intermediate sums: in `float`, $(3.14 + 10^{10}) - 10^{10} = 0$ while $3.14 + (10^{10} - 10^{10}) = 3.14$. That is why compilers may not reassociate a float reduction without `-ffast-math`. The tempting distractor bounds the reordering error by one ulp; errors compound across operations and can wipe out a term entirely, as in the example. Representable operands do not imply a representable sum, and the default tie rule is to even, not away from zero.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Rounding); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "Floating-point operations: what algebra survives" and "Rounding: the four IEEE modes"

Q: For $w$-bit unsigned `x` and `y`, C computes `s = x + y` as $(x+y) \bmod 2^w$. Which statement about detecting overflow from `s` is correct and complete?
- For unsigned operands, $s < x$ holds exactly when $x + y \ge 2^w$, and the test is valid C because the addition is defined; the same test after a signed addition is invalid, as the overflowing addition is already UB
- For unsigned operands, $s < x$ detects overflow only when $y > 0$, so the full test is $y > 0 \wedge s < x$; for signed operands the same test after the addition is valid, because C17 requires two's complement
- For unsigned operands, overflow is detected only by $s < x \vee s < y$, since either operand may be the larger; for signed operands, $s < x$ is valid when $y>0$ because hardware addition wraps in the same way
- For unsigned operands, no test is needed, since wrapping is defined and so the result is always the correct sum; for signed operands, testing $s < x$ after the addition is valid because overflow is implementation-defined
<!-- YW5zOjA= -->
> The result has a hypothesis that matters: the operands are unsigned, so the addition is defined. Then if $x + y < 2^w$, $s = x + y \ge x$; if $x + y \ge 2^w$, $s = x + y - 2^w < x$ because $y < 2^w$. So $s < x$ is necessary and sufficient, and no condition on $y$ or second comparison is needed. For signed `int` the hypothesis fails: the overflowing addition is UB before the test runs, so the compiler may fold the test away. The correct signed check runs *before* adding (`a > INT_MAX - b` for $b>0$) or uses `__builtin_add_overflow` / C23 `ckd_add`. The tempting distractor leans on two's complement, which does not make signed overflow defined.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Overflow), Code patterns; CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Corollary: detecting unsigned overflow" and "Checking for overflow correctly"

## empirics

Q: A test feeds $10^6$ uniformly random 32-bit inputs to `int my_abs(int x) { return x < 0 ? -x : x; }` and every output is non-negative. Which assessment of this evidence is correct?
- The test proves the function correct, since $10^6$ random inputs exercise the sign bit both ways and two's-complement negation $\lnot x + 1$ is exact for every negative input
- The test is sufficient once it is rerun at `-O0`, since the optimizer can only change the results of code that triggers warnings, and `-Wall -Wextra` print nothing for this function
- The test misses only performance issues: any input that breaks `my_abs` would show up as a negative output, none appeared, and so the absence of failures is conclusive here
- Random inputs almost surely miss $x = TMin_{32}$, where $-x$ overflows (UB); tests need the boundary values $TMin$, $TMax$, 0 and $-1$, and UBSan flags the overflow at run time
<!-- YW5zOjM= -->
> A passing test is evidence only about the inputs it tried. The one failing input is $TMin_{32} = -2^{31}$, which has no positive counterpart, so `-x` overflows: UB in the abstract machine (in practice often $TMin$ again, a negative result). A uniform draw hits it with probability $2^{-32}$ per sample, so $10^6$ samples almost never do. Boundary values are the standard fix, and `-fsanitize=undefined` reports the signed overflow when it happens. The tempting distractor cites $\lnot x + 1$, which is exact on the hardware wheel but does not make the C operation defined at $TMin$. Warnings are not a precondition for optimizer-visible UB.
> Ref: rules/02_bits-integers-floats.md, Key concepts (Two's complement; Overflow), Common pitfalls; CS:APP3e §2.1–2.4 (*Integer Arithmetic*); Aula/class-02 deck, "Empirical side: how do we know the arithmetic is right?" and "Theorem 8: two's-complement negation"

Q: A unit test accepts a computed `double` when `fabs(got - want) < 1e-9`. Which critique of this test design is correct?
- The bound suits any magnitude, because a `double` carries about 16 significant digits and so every error larger than the bound must indicate a real bug in the code under test
- The bound is too loose for every input, because IEEE operations are exact-then-rounded and a correct computation always reproduces `want` bit for bit; the test should compare with `==` instead
- An absolute bound ignores scale: large values have neighbouring doubles farther apart than it, so correct results fail, and tiny ones pass when wrong; scale the tolerance to the problem
- The bound fails only for NaN, since `fabs` of a NaN is infinite and so it always exceeds the bound; once NaN inputs are filtered out the absolute bound is a sound acceptance rule
<!-- YW5zOjI= -->
> The spacing between adjacent doubles grows with magnitude (a relative precision of about $2^{-52}$), so a fixed absolute tolerance is too tight for large values, where a correctly rounded result can differ from `want` by more than $10^{-9}$, and too loose for small ones, where it accepts any answer of the wrong size. The deck's rule is to choose the tolerance from the problem's scale (relative error). The tempting distractor asks for `==`: each operation rounds, so a different but equally valid order of operations gives a different last bit (`0.1 + 0.2 == 0.3` is false). A NaN makes the comparison false rather than infinite, so the test rejects it, which is not the bug here.
> Ref: rules/02_bits-integers-floats.md, Common pitfalls; Key concepts (Rounding); CS:APP3e §2.1–2.4 (*Floating Point*); Aula/class-02 deck, "Floating point in C: conversions" and "Pitfalls (3): floating point"
