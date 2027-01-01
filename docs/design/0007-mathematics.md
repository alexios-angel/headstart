# 7. Mathematics

## The problem

The functions of `<cmath>` are in a library that is built before the program. So a constant can't
use them before C++26, a program without a C library doesn't have them, and every C library gives
some results that another one doesn't. Reading the header of the usual libraries takes 275 to 818
million instructions of the compiler. Ours takes 126 to 138 million.

## What "right" means here

**Each function returns the number that is nearest to the exact result**, and in the middle between
two the even one. So no result is off by more than half a unit in its last place. That holds for
`float`, `double` and `long double`, in a constant and at run time, with every compiler and on every
processor. One number can't have two sines. With `-ffast-math` it holds for all numbers that this
option knows: it says that there is no infinity, NaN, -0 or subnormal number.

| Functions | The promise |
|---|---|
| `floor` `ceil` `trunc` `round` `rint` `nearbyint` `lrint` `lround` and relatives, `fmod` `remainder` `remquo`, `fabs` `copysign` `fmax` `fmin`, `frexp` `modf` `logb` `ilogb` `nextafter` | exact, there is nothing to round |
| `sqrt` `fma` `fdim` `ldexp` `scalbn` and all others | rounded once, to the nearest number |
| `lerp` | what the standard asks for: exact at both ends, never backwards, never outside. It isn't the nearest number |

- `rint`, `nearbyint`, `lrint` and `llrint` round the way that the program has set. So do `sqrt` and
  `fma` where they are an instruction of the processor, as `+` and `*` do. The functions that have a
  quick way calculate with doubles at run time, so in another direction than the usual one they can
  give the number beside the nearest. No other function looks at that.
- A result that doesn't exist, such as `sqrt(-1)`, is a NaN, also in a constant, where `std` refuses
  it. No function sets `errno`. Nothing is said about the flags of the processor.
- A `long double` of PowerPC is two doubles. It counts as a number of 106 bits, as the compiler does.
- An exact result can be so close to the middle between two numbers that the 200 bits which are right
  don't tell on which side it is. Nobody has proven that this never happens. If the digits behind the last one are as
  good as random, the chance is below 2^-100 for each call.

## How

The numbers are taken apart into whole ones, and `detail/wide_float.hpp` calculates with those: 256
bits, or 384 for a `long double` with 113. Processors agree about whole numbers. Contracting `a * b +
c`, the 80 bits of an i386 and the rounding mode change nothing there.

`detail/wide_functions.hpp` has the few series that all functions are made of:

- **e^x - 1.** x is halved eight times, then the series of Taylor needs about 24 parts, and
  (y + 1)^2 - 1 doubles it again. It stays exact for the smallest x. The hyperbolic functions, `pow`
  and `erf` come from it.
- **ln(1 + x).** A guess with 23 bits, and what is missing is the logarithm of almost 1.
- **sin and cos.** An angle can be as large as 2^16384. Quarter turns are taken out with the bits of
  2 / pi that matter for its exponent (Payne and Hanek), from a table of 2,112 bytes.
- **atan** from a guess with 20 bits, as ln.
- **Roots and divisions** with Newton's method, for 1 / x^(1/n).
- **Gamma** with Stirling's series, and Gamma(x) = Gamma(x + 1) / x for small x.

`pow` and `hypot` can be exact, or lie exactly in the middle between two numbers, as
134217729^2 does. A calculation misses such a point by its last bits. So these are cut off before
rounding, which makes exact again what was exact.

### The quick ways

The exact way takes 0.6 to 23 microseconds. So these functions of a `float` or `double` have quicker
ones in front of it: all but `erf`, `erfc`, `tgamma` and `lgamma`. Each knows how far off it can be.
If every number within that distance rounds to the same result, that is the right one, and else the
next way has to decide (Ziv).

The quick ways calculate with numbers of two doubles, as `detail/quick_number.hpp` has them. The
second one is what doesn't fit into the first, and a third one says how far off both together can be.
They have the operators of the numbers with 256 bits, so the formula of a function is written once,
and both kinds go through it.

For a number below 1 / 8, `sin`, `tan`, `asin`, `atan` and `atanh` begin with x + x^3 p(x^2), where p
has seven numbers. x is exact, and the rest is less than 1 / 2^7.5 of it, so its roundings hardly
count. A table knows less of a small result than of a large one. Of 1,000,000 such numbers, 8,100 to
16,800 go on to the next way.

1. **A shorter formula** with two doubles, at run time. It takes about as long as the C library, which
   doesn't promise the nearest number. Some functions don't have one: theirs is short enough. For
   `hypot` the exact way comes next.
2. **The formula with two doubles.** A constant begins here, and so do very large and small numbers.
3. **The formula with 256 bits**, which is the exact way. A `long double` begins here, and so do all
   numbers on processors with 80-bit registers, and the constants of GCC 10.

How many of 1,000,000 random numbers a way passes on to the next one:

| | Numbers from | A shorter formula | Two doubles |
|---|---|---|---|
| `exp` `exp2` `cosh` | -20 to 20 | 7,300 to 14,300 | 29 to 51 |
| `expm1` `sinh` `tanh` | -20 to 20 | | 20 to 82 |
| `log` `log2` `log10` `log1p` | 0.001 to 1,000 | 12 to 24 | 0 to 2 |
| `pow` | 0.01 to 20 | 9,000 | 39 to 47 |
| `cbrt` | -100 to 100 | | 1 to 2 |
| `hypot` | -100 to 100 | 0 | |
| `asinh` `acosh` | -100 to 100, 1 to 1,000 | 16 to 35 | 0 |
| `atanh` | -1 to 1 | | 0 |
| `sin` `cos` | -100 to 100 | 16,500 to 16,900 | 37 to 63 |
| `tan` | -100 to 100 | | 92 to 94 |
| `asin` `acos` | -1 to 1 | 38,000 and 17,000 | 1 to 3 |
| `atan` `atan2` | -100 to 100 | 11,900 and 41,700 | 0 to 1 |

Both quick ways have the same ideas and the same four tables:

- **exp.** x is n / 256 of ln(2) and a rest. The power of two for n comes from a table, that of the rest
  from a polynomial. Off by less than 1.4 / 2^61 of the result in the shorter formula, and 1.6 / 2^69
  in the other.
  `exp2` has the steps in the digits of x, and `cosh` takes the powers of x and -x from the table at
  once. `expm1`, `sinh` and `tanh` come from e^x - 1, which has a series of its own for a small x.
- **log.** A table has an inverse of the first bits of x. The product of both is almost 1, and exact, so
  a short polynomial does the rest. Off by less than 1 / 2^67, or 1 / 2^78. Close to 1 the second one
  is off by less than 1 / 2^65 of the result.
  `log2` and `log10` multiply that by a constant of two doubles, and `log1p` keeps what 1 + x rounds
  away.
  `asinh`, `acosh` and `atanh` are the logarithm of a sum or a quotient.
- **Roots.** What a rounded square root lacks is in x - root^2, which is exact. `cbrt` starts with a third
  of the bits of x, which has a third of its exponent. A polynomial makes 23 right bits of that, and a
  short series the rest. Off by less than 1 / 2^73 of the result.
- **sin and cos.** x is n / 256 of a quarter turn and a rest. The sines of both come from a table and a
  polynomial. The shorter formula is off by less than 1.04 / 2^62, and leaves each result below 1 / 2^7
  to the other one. That is off by less than 3 / 2^68 of the result and 1 / 2^113. From 1.5 on it takes
  the quarters out with the bits of 2 / pi, as the exact way does. So it also knows the sine of a
  double that is next to pi.
  `tan` divides one by the other.
- **atan.** A table has the angles of the slopes i / 128. Seen from the nearest one, the slope is at most
  1 / 256, and a short series gives its angle. Off by less than 1 / 2^50 of that angle in the shorter
  formula, and 1.5 / 2^68 in the other. `asin` and `acos` are angles between x and sqrt(1 - x^2).
- **pow** is exp(y log(x)), where the logarithm and the product have two doubles, too.

A power can be too large for a `double`, or so small that a part of its bits is missing. Then it keeps
its exponent apart, and is rounded only once.

What makes doubles exact enough: a product of two short numbers has no error, and neither has the sum
of numbers with the same last place. So x = n / 256 * ln(2) + r is exact in its larger part, because
that constant has 34 bits. Only small numbers are rounded, and the comment of each function adds up
what they lose.

A row of the tables for powers, sines and angles is a double and what that one misses, in 12 bytes.
The second number begins with the last four bytes of the first one, because 20 right bits of it are
enough.

A result for a `float` must be rounded only once. The nearest double can be the middle between two
floats when the exact number isn't, and rounding that again can go the wrong way. Of all floats, five
have such a logarithm. So a double only becomes a `float` if its bits aren't close to such a middle,
and else the next way has to decide.

### What has no quick way yet

Four functions work out the exact result each time, and so do all functions of
a `long double`. This is the time for one random `double`, with GCC 16 and clang 23 on an AMD EPYC
9R14, beside glibc 2.39:

| | ours | glibc |
|---|---|---|
| `erf` `erfc` | 9.6 to 11.4 µs | 0.012 to 0.013 µs |
| `tgamma` `lgamma` | 10.9 to 14.0 µs | 0.010 to 0.068 µs |

A `float` takes them as long.

The others, in nanoseconds, with GCC 14 and clang 18 on an AMD EPYC 7763:

| | GCC | clang | glibc |
|---|---|---|---|
| `cbrt` | 11.3 | 10.4 | 13.8 |
| `hypot` | 6.2 | 7.0 | 18.5 |
| `exp` | 4.7 | 4.7 | 5.9 |
| `exp2` | 4.3 | 4.5 | 3.9 |
| `expm1` | 11.1 | 11.0 | 13.2 |
| `sinh` | 22.1 | 22.4 | 21.1 |
| `cosh` | 7.0 | 7.6 | 7.9 |
| `tanh` | 20.4 | 19.6 | 18.3 |
| `log` | 5.1 | 5.3 | 5.2 |
| `log2` | 6.4 | 6.7 | 4.2 |
| `log10` | 6.5 | 6.7 | 8.7 |
| `log1p` | 6.9 | 7.1 | 12.2 |
| `asinh` | 12.9 | 12.4 | 10.2 |
| `acosh` | 12.4 | 12.3 | 8.9 |
| `atanh` | 26.6 | 27.6 | 23.9 |
| `pow` | 14.2 | 15.8 | 13.5 |
| `sin` | 8.9 | 8.7 | 20.1 |
| `cos` | 8.6 | 8.5 | 20.1 |
| `tan` | 24.8 | 22.7 | 27.0 |
| `asin` | 21.4 | 22.1 | 16.4 |
| `acos` | 22.4 | 23.9 | 16.4 |
| `atan` | 11.9 | 13.5 | 12.4 |
| `atan2` | 17.8 | 13.7 | 28.2 |

`sqrt` and `fma` are one instruction at run time where the processor has it (x86-64 and 64-bit ARM,
`fma` with FMA3).

## How we know that it is right

GNU MPFR rounds every function to the nearest number, too. No result of `float`, `double` and the
`long double` of x86 differs from it:

| What | How many | Different |
|---|---|---|
| 30 functions in three types, random numbers of all sizes | 2,340,000 | 0 |
| exact functions against `std` of GCC 16, random bits and special numbers | 54,555,086 | 2 |
| each function with a quick way, for a `double`: random numbers of all sizes and those near a multiple of pi / 2, near 1, below the normal ones, and next to the border between two rows of a table | 200,000,000 each | 0 |
| the same functions where the exact result is very close to the middle between two numbers, from the lists of [CORE-MATH](https://core-math.gitlabpages.inria.fr/) | 0.06 to 4 million each | 0 |
| each of them for a `float`: every one that there is | 4,294,967,296 each | 0 |
| `hypot`, `atan2` and `pow` of two random ones | 25,000,000 each | 0 |
| `sin`, `cos` and `tan` of each multiple of pi / 2 up to 2^20 and its neighbours, `double` and `float` | 14,680,064 each | 0 |
| each function with a quick way while the program rounds up, down or towards 0, `double` and `float`: more than one number beside the nearest | 20,000,000 each | 0 |

The two are `fmin` of 0 and -0, which may give either. The C library itself isn't always at the
nearest number: its `cbrt`, `sinh`, `tanh`, `lgamma` and others are off by one unit or more at times.
