# 8. Random numbers

## The problem

An engine of `<random>` gives the same numbers with every library, because the standard says which.
What a distribution makes of them is left open. So a game that builds a world from a seed builds
another one with GCC than with clang or Visual C++, and a program whose numbers have to be the same
for everybody can't use a distribution at all. None of them works in a constant, and the header takes
1,600 to 2,035 million instructions of the compiler.

## The promise

**The same generator and the same distribution give the same numbers**: with every compiler, on every
system, in a constant and at run time, and in every later version of Headstart. The tests have the
first six numbers of each distribution. They come from a program that isn't made of this library, and
nobody may change them.

It needs two things:

- **Functions that are always right.** Two libraries agree about a logarithm if both return the number
  that is nearest to the exact result. Ours do ([7. Mathematics](0007-mathematics.md)). Those of a C
  library needn't.
- **The same steps.** Some processors multiply and add at once, and then round once instead of twice.
  A compiler uses that where it likes to. `detail::round_now()` keeps the two apart.

It doesn't hold for

- `long double`, which isn't the same type everywhere,
- the 80-bit registers of an i386, which have more digits than a `double`. With SSE2 it holds,
- options that let the compiler calculate as it likes, such as `-ffast-math`, and `-ffp-contract=fast`
  with clang,
- `shuffle` and `sample`. They pick their numbers in another way, which may still become faster.

## Which numbers

The standard only says how likely each number is, so no choice is wrong. Ours goes by this, the most
important first:

1. Each number is as likely as it should be, or as close to that as a `double` can come.
2. It is fast.
3. Many programs know the numbers already.

For `uniform_int_distribution` all three say the same. Lemire's way takes one multiplication, and a
division once in millions of numbers. GCC has had it since version 11. The newest Visual C++ gives the
same numbers, if the generator makes 32 or 64 random bits and one of its numbers is enough.

`generate_canonical` is what C++26 asks for (P0952). Before that its sum was rounded, so the result
could be 1, and some numbers were more likely than others. GCC 16 follows as well, but it still rounds
the bits that a `double` has no room for, where C++26 drops them. With
`_GLIBCXX_GENERATE_CANONICAL_STRICT` it drops them too, and then `uniform_real`, `geometric`,
`discrete` and `piecewise_constant` are the same as ours to the last bit.

`binomial`, `negative_binomial` and `poisson` have numbers of their own:

- GCC compares logarithms of factorials. For a mean of 10^15 the last digit of such a logarithm is
  worth more than what has to be compared. Among 100,000 of its numbers 148 pairs were equal, where
  45 should be. One number out of 10^18 tries takes it 0.8 s.
- libc++ goes from one count to the next: 1 µs for a number out of 10^6 tries, 31 µs for 10^9 and
  985 µs for 10^12.
- Ours only looks at how far a count is from the mean, which stays exact enough up to 2^63. There were
  45 equal pairs, and a number takes 67 to 87 ns, however many tries there are.

| Distribution | GCC 11 to 16 | libc++ 23 | Visual C++ |
|---|---|---|---|
| `uniform_int` | same | other | same |
| `uniform_real` | near | near | same |
| `bernoulli` | same | same | same |
| `exponential` `weibull` | near | near | near |
| `extreme_value` `cauchy` | near | near | other |
| `geometric` | same | other | other |
| `normal` `lognormal` | near | near, but the two of each pair change places | other |
| `gamma` `chi_squared` `fisher_f` `student_t` | near | other | other |
| `discrete` | same | same | near |
| `piecewise_constant` `piecewise_linear` | near | near | other |
| `binomial` `negative_binomial` `poisson` | other | other | other |

This is about 200,000 numbers of each, from a generator of random bits such as `mt19937`. *Near* means
the same number, but for its last digits: with GCC 16 a third of the numbers of `uniform_real` are
equal to the last bit. Three things aren't in the table:

- A `float` from a generator of 64 bits is another one with GCC 16, which takes the lower half of them.
- From a generator like `minstd_rand`, whose numbers aren't random bits, only GCC 16 makes the same
  ones.
- The column for Visual C++ says what its source code does. Nobody has run it.

## The formulas

Whoever needs the same numbers in another language can take these. u is the next number of
`generate_canonical` with all bits of the type, and u > 0 means the next one that isn't 0. Every
step is rounded to the type, from the left to the right.

| Distribution | Formula |
|---|---|
| `uniform_real` | u (b - a) + a. If that is b, the number before b |
| `bernoulli` | u < p |
| `exponential` | -ln(1 - u) / lambda |
| `weibull` | b (-ln(1 - u))^(1 / a) |
| `extreme_value` | a - b ln(-ln(1 - u)), where u > 0 |
| `cauchy` | b (sin(pi u) / cos(pi u)) + a, where u isn't 1 / 2 |
| `geometric` | ln(1 - u) / ln(1 - p), without its fraction. `detail::log_of_rest()` has the second one |
| normal, for all below | x = 2u - 1, then y = 2u - 1 with the next u, and s = x^2 + y^2, again until 0 < s <= 1. With f = sqrt(-2 ln(s) / s) the first number is y f, and the second one x f |
| `normal` | normal * stddev + mean |
| `lognormal` | e^(s * normal + m) |
| gamma, for all below | d = alpha - 1 / 3, where alpha is 1 more if it is less than 1. z is normal, r = 1 + 1 / sqrt(9 d) z, again until r > 0. With v = r^3 and u it is all done again until u <= 1 - 0.0331 z^2 z^2, or ln(u) <= z^2 / 2 + d (1 - v + ln(v)). The number is d v. For an alpha below 1 it is u^(1 / alpha) d v with another u > 0 |
| `gamma` | gamma * beta |
| `chi_squared` | 2 gamma, with alpha = n / 2 |
| `fisher_f` | (gamma * n) / (gamma * m), with m / 2 and n / 2, each with a normal of its own |
| `student_t` | normal * sqrt(n / (2 gamma)), with n / 2, each with a normal of its own |
| `discrete` | how many sums of the first chances are u or less |
| `piecewise_constant` | in the interval that `discrete` gives: its begin + (u - the sum before it) / its density |
| `piecewise_linear` | the same with the mean of its first density and sqrt(first^2 + 2 slope (u - the sum before it)) |
| `poisson`, a mean below 10 | the first k where u is less than the sum of the chances from 0 to k |
| `poisson`, a mean from 10 on | PTRS, from Hörmann's "The Transformed Rejection Method for Generating Poisson Random Variables", 1993 |
| `binomial` | the same with BTRS from "The Generation of Binomial Random Variates", 1993. For p > 1 / 2 it counts what fails |
| `negative_binomial` | `poisson` with a mean of gamma * ((1 - p) / p), with alpha = k |

`normal` and those with a normal number in them keep the second one for the next call, until `reset()`.

## How we know that it is right

| What | How many | Result |
|---|---|---|
| the first numbers against a second program, in Python with 60 digits | 6 of each distribution | the same |
| 42 builds with GCC 10 to 16 and clang 14 to 23, with and without optimization, for old and new processors | 50,000 numbers of each of 34 distributions, from 4 generators | 41 are the same. clang with `-ffp-contract=fast` isn't |
| mean and variance | 200,000 numbers of each | off by less than 5 times what is usual |
| the shape of `binomial` and `poisson` from 10^6 to 10^18 (Kolmogorov and Smirnov) | 100,000 numbers of each | 0.69 to 0.87. More than 1.63 would be suspicious |
| the tests of libc++ | 486 | 474 pass. [known.txt](../../tests/libcxx/known.txt) has a reason for each of the others |
| mistakes that were put into the code on purpose | 80 | the tests notice all of them |
