# 2. Numbers as text

## The problem

`to_chars` and `from_chars` are below everything that prints or reads: `to_string`, `format`,
streams. The usual libraries take 139 to 365 million instructions of the compiler for `<charconv>`,
keep floating point in a library that is built before the program, and can't use it in a constant.
Headstart gives the same digits, everywhere, for a small part of that.

## What is shared

| Part of `detail/` | What it does | Table |
|---|---|---|
| `wide_multiply.hpp` | 64 times 64 bits, all 128 of the product | none |
| `digits.hpp` | whole numbers to digits and back | 1,072 bytes |
| `powers_of_ten.hpp` | 10^-342 to 10^324, 128 bits of each, rounded up | 10,672 bytes |
| `exact_digits.hpp` | any digit of any number, slowly | none |

One table of powers serves both directions. It is a string, because that is cheap to compile: 2.6 to
4.4 million instructions, 1 to 2% of what the usual `<charconv>` takes. And it is a template, so only
programs that need it have it. A table with some of the powers would be smaller, but costs one more
long multiplication for each number, and is less exact.

## Writing

- **The shortest text that reads back as the same number:** Schubfach. It needs three products of 64
  and 128 bits, and is proven for all of `double`. `float` takes the same way with other limits.
- **A given number of digits:** the number times a power of ten. For 10^0 to 10^55 the table is
  exact, so ties are, too. Otherwise the product has an error that is known, and only when the
  digits depend on it, the exact way decides.
- **Base 16:** the bits themselves.

A plain `to_chars(x)` takes the shorter one of `1e+20` and `100000000000000000000`, and the second
one if they are equally long. That is what all libraries do and what C++17 to C++26 ask for. A newer
draft of the standard decides by the size of the number instead. When the libraries follow it, so
will we.

## Reading

The first 19 digits make a number of 64 bits, which is multiplied by the power of ten from the table
(Eisel and Lemire). If the rest of the product is too close to the middle between two numbers, or if
there are more digits and they matter, the text is compared with the digits of that middle, one by
one. No step uses floating point, so the rounding mode doesn't matter.

## The exact way

A number is a whole part and a fraction in words of 64 bits. Dividing the one and multiplying the
other by 10^19 gives 19 digits at a time, all of them right. It is short, needs no table, and is what
everything else is tested against. `long double` uses it for all of its digits.
