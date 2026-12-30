# 7. Mathematics

## The problem

The functions of `<cmath>` are in a library that is built before the program. So a constant can't
use them before C++26, a program without a C library doesn't have them, and every C library gives
some results that another one doesn't. Reading the header of the usual libraries takes 275 to 818
million instructions of the compiler. Ours takes 103 to 113 million.

## What "right" means here

**Each function returns the number that is nearest to the exact result**, and in the middle between
two the even one. So no result is off by more than half a unit in its last place. That holds for
`float`, `double` and `long double`, in a constant and at run time, with every compiler, on every
processor and with every option for floating point. One number can't have two sines.

| Functions | The promise |
|---|---|
| `floor` `ceil` `trunc` `round` `rint` `nearbyint` `lrint` `lround` and relatives, `fmod` `remainder` `remquo`, `fabs` `copysign` `fmax` `fmin`, `frexp` `modf` `logb` `ilogb` `nextafter` | exact, there is nothing to round |
| `sqrt` `fma` `fdim` `ldexp` `scalbn` and all others | rounded once, to the nearest number |
| `lerp` | what the standard asks for: exact at both ends, never backwards, never outside. It isn't the nearest number |

- `rint`, `nearbyint`, `lrint` and `llrint` round the way that the program has set. No other function
  looks at that.
- A result that doesn't exist, such as `sqrt(-1)`, is a NaN, also in a constant, where `std` refuses
  it. No function sets `errno`. Nothing is said about the flags of the processor.
- A `long double` of PowerPC is two doubles. It counts as a number of 106 bits, as the compiler does.
- An exact result can be so close to the middle between two numbers that the 200 bits which are right
  don't tell on which side it is. Nobody has proven that this never happens. If the digits behind the last one are as
  good as random, the chance is below 2^-100 for each call.

## How

The numbers are taken apart into whole ones, and `detail/wide_float.hpp` calculates with those: 256
bits, or 384 for a `long double` with 113. Processors agree about whole numbers. Contracting `a * b +
c`, the 80 bits of an i386 and the rounding mode change nothing.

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

## How we know that it is right

GNU MPFR rounds every function to the nearest number, too. No result of `float`, `double` and the
`long double` of x86 differs from it:

| What | How many | Different |
|---|---|---|
| 30 functions in three types, random numbers of all sizes | 2,340,000 | 0 |
| exact functions against `std` of GCC 16, random bits and special numbers | 54,555,086 | 2 |

The two are `fmin` of 0 and -0, which may give either. The C library itself isn't always at the
nearest number: its `cbrt`, `sinh`, `tanh`, `lgamma` and others are off by one unit or more at times.
