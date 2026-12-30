# 7. Mathematics

## The problem

The functions of `<cmath>` are in a library that is built before the program. So a constant can't
use them before C++26, a program without a C library doesn't have them, and every C library gives
some results that another one doesn't. Reading the header of the usual libraries takes 275 to 818
million instructions of the compiler. Ours takes 127 to 138 million.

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
  `fma` where they are an instruction of the processor, as `+` and `*` do. `exp`, `log`, `sin`, `cos`
  and `pow` calculate with doubles at run time, so in another direction than the usual one they can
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

The exact way takes 0.7 to 14 microseconds. So `exp`, `log`, `sin`, `cos` and `pow` of a `float` or
`double` have two quick ones in front of it. Each knows how far off it can be. If every number within
that distance rounds to the same result, that is the right one, and else the next way has to decide
(Ziv).

1. **With doubles**, in `detail/double_functions.hpp`, at run time. This takes about as long as the C
   library, which doesn't promise the nearest number.
2. **With whole numbers**, in `detail/quick_functions.hpp`, 8 to 28 nanoseconds. A constant begins
   here, and so do numbers that are very large or small, and processors with 80-bit registers.
3. **The exact way.**

How often a way passes a number from 0.01 to 100 on to the next one, out of 5,000,000 and 4,000,000:

| | `exp` | `log` | `sin` | `cos` | `pow` |
|---|---|---|---|---|---|
| doubles | 1 in 152 | 1 in 22,222 | 1 in 30 | 1 in 29 | 1 in 121 |
| whole numbers | 1 in 25,806 | none | 1 in 5,571 | 1 in 5,083 | 1 in 30,075 |

Both quick ways have the same idea and the same three tables:

- **exp.** x is n / 256 of ln(2) and a rest. The power of two for n comes from a table, that of the rest
  from a polynomial. Off by less than 1.21 / 2^61 of the result with doubles, and 9 / 2^72 with whole
  numbers.
- **log.** A table has an inverse of the first bits of x. The product of both is almost 1, and exact, so
  a short polynomial does the rest. Off by less than 1 / 2^68, or 8 / 2^80.
- **sin and cos.** x is n / 256 of a quarter turn and a rest. The sines of the parts come from a table.
  Off by less than 1.42 / 2^61, or 6 / 2^71. Below 2^-7 it is x - x^3 / 6 + ..., off by less than 2^-77 of
  x.
- **pow** is exp(y log(x)), where the logarithm and the product have two doubles, or 128 bits.

What makes doubles exact enough: a product of two short numbers has no error, and neither has the sum
of numbers with the same last place. So x = n / 256 * ln(2) + r is exact in its larger part, because
that constant has 34 bits. Only small numbers are rounded, and the comment of each function adds up
what they lose.

A result for a `float` must be rounded only once. The nearest double can be the middle between two
floats when the exact number isn't, and rounding that again can go the wrong way. Of all floats, five
have such a logarithm. So for a `float` both ends of the distance move out by what the first rounding
could have taken, and those five go to the next way.

### What has no quick way yet

22 functions work out the exact result each time, and so do `exp`, `log`, `sin`, `cos` and `pow` of
a `long double`. This is the time for one random `double`, with GCC 16 and clang 23 on an AMD EPYC
9R14, beside glibc 2.39:

| | ours | glibc |
|---|---|---|
| `cbrt` `hypot` | 0.7 to 0.9 µs | 0.006 to 0.011 µs |
| `exp2` `expm1` `sinh` `cosh` `tanh` | 2.0 to 3.0 µs | 0.004 to 0.014 µs |
| `log2` `log10` `log1p` | 2.7 to 3.1 µs | 0.004 to 0.007 µs |
| `asinh` `acosh` `atanh` | 3.2 to 4.4 µs | 0.007 to 0.010 µs |
| `tan` `asin` `acos` `atan` `atan2` | 4.3 to 7.0 µs | 0.006 to 0.013 µs |
| `erf` `erfc` | 9.6 to 11.4 µs | 0.012 to 0.013 µs |
| `tgamma` `lgamma` | 10.9 to 14.0 µs | 0.010 to 0.068 µs |

A `float` takes them as long. The five quick ones need 5 to 13 nanoseconds for a `double`, about as
long as in glibc, and 6 to 15 for a `float`, up to three times as long as there.

`sqrt` and `fma` are one instruction at run time where the processor has it (x86-64 and 64-bit ARM,
`fma` with FMA3).

## How we know that it is right

GNU MPFR rounds every function to the nearest number, too. No result of `float`, `double` and the
`long double` of x86 differs from it:

| What | How many | Different |
|---|---|---|
| 30 functions in three types, random numbers of all sizes | 2,340,000 | 0 |
| exact functions against `std` of GCC 16, random bits and special numbers | 54,555,086 | 2 |
| quick ways against the exact ones: `exp`, `log`, `sin`, `cos`, `pow`, random numbers of all sizes and those near a multiple of pi / 2, near 1, and below the normal ones | 86,922,836 | 0 |
| `exp`, `log`, `sin` and `cos` of every `float` there is, with GCC 16 and with clang 23 | 34,359,738,368 | 0 |

The two are `fmin` of 0 and -0, which may give either. The C library itself isn't always at the
nearest number: its `cbrt`, `sinh`, `tanh`, `lgamma` and others are off by one unit or more at times.
