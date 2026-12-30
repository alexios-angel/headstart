# 2. Numbers as text

## The problem

`to_chars` and `from_chars` are below everything that prints or reads: `to_string`, `format`,
streams. The usual libraries take 139 to 365 million instructions of the compiler for `<charconv>`,
keep floating point in a library that is built before the program, and can't use it in a constant.
Headstart gives the same digits, everywhere, and its header takes 72 to 80 million.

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

- **The shortest text that reads back as the same number.** All decimal numbers between the middles to
  both neighbours read back as it. From one middle to the other it is 0.1 to 1 of a power of ten. So
  one whole multiple of that power is between them, and is the answer, or none is: then the answer
  has one digit more, and is the nearest. One product with 128 bits of the power decides both.
- **A given number of digits.** The number times a power of ten, with 64 bits of the power, and with
  128 if that is too close to the middle between two digits. Both products say when they can't
  decide. Then, and for more than 17 digits, the exact way does.
- **Base 16.** The bits themselves.

The one product leaves out less than 2^-64 of a unit. That is only enough because no number comes
that close to a limit without lying on it. A search with exact whole numbers, through all exponents,
finds the 23,041 numbers of `double` that are within 8,192 times 2^-64 of a middle:

- The nearest middle to a neighbour is 2.157 times 2^-64 away. If a number lies exactly on one, both
  sides of the comparison are rounded down alike, and an even mantissa decides.
- For the last digit two numbers are closer to the middle between two digits than the product can
  see: 1.3588129002659584e-245 and 1.3076622631878654e+65. The code takes the even digit there, and
  that is right for both.

The tests have these numbers. `float` takes the same way, and there every number was compared.

A plain `to_chars(x)` takes the shorter one of `1e+20` and `100000000000000000000`, and the second
one if they are equally long. That is what all libraries do and what C++17 to C++26 ask for. A newer
draft of the standard decides by the size of the number instead. When the libraries follow it, so
will we.

## Reading

The first 19 digits make a number of 64 bits, which is multiplied by the power of ten from the table
(Eisel and Lemire). If the rest of the product is too close to the middle between two numbers, or if
there are more digits and they matter, the text is compared with the digits of that middle, one by
one. No step uses floating point, so the rounding mode doesn't matter.

At run time a quick way comes first. It takes eight characters at a time, and 64 bits of the power.
What it isn't sure about, it leaves to the way above: more than 19 digits, a product near a middle,
the smallest and the largest numbers, words and base 16.

## The exact way

A number is a whole part and a fraction in words of 64 bits. Dividing the one and multiplying the
other by 10^19 gives 19 digits at a time, all of them right. It is short, needs no table, and is what
everything else is tested against. `long double` isn't there yet, and will use it for all of its
digits.

## How we know that it is right

All of this was compared with `std` of GCC 16. Only two rare cases differ, in which libstdc++ doesn't
follow the standard: in base 16 it takes the `p+-76` of `9p+-76` as an exponent, and reads `-nan`
without its sign.

| What | How many |
|---|---|
| every `float`, written and read again | 4,294,967,296 |
| numbers with random bits, each written in 29 forms | 2,000,000 |
| hard numbers in 29 forms: powers of two and ten, the smallest and largest, ties, few digits | 6,000,000 |
| the numbers of `double` that are nearest to a middle | 23,041 |
| texts to read: the ones above, middles with all their digits, one digit more or less, any characters | 328,205,611 |
