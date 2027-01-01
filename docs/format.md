# Text with values in it

`format` takes a text with braces and puts a value into each pair. `print` and `println` do the same and
write the text to the standard output. They know the types of the values, so unlike `printf` they can't be
told a wrong one, and since C++20 a text that doesn't fit its values is an error while compiling. The names
and the rules are those of `<format>` and `<print>` in C++23. The programs below are compiled and run by
`./check`, as all in these docs.

- [The first list](#the-first-list)
- [What a field can say](#what-a-field-can-say)
- [A type of your own](#a-type-of-your-own)
- [Where the text goes](#where-the-text-goes)
- [A text from outside](#a-text-from-outside)

## The first list

```cpp
#include <headstart/map.hpp>
#include <headstart/print.hpp>
#include <headstart/string.hpp>

namespace hs = headstart;

int main() {
  const hs::map<hs::string, double> prices = {
      {"apples", 1.2}, {"bread", 2.75}, {"coffee", 11}};
  double sum = 0;
  for (const auto &[what, price] : prices) {
    hs::println("{:<10}{:>6.2f}", what, price);
    sum += price;
  }
  hs::println("{} things for {:.2f}", prices.size(), sum);
}
```

```text
apples      1.20
bread       2.75
coffee     11.00
3 things for 14.95
```

A pair of braces is a field. `{}` writes the next value as you would expect it. Behind a colon a field
says more:

- `{:<10}` is ten columns wide, and the value stands at the left.
- `{:>6.2f}` is six columns wide, the value stands at the right, and it has two digits behind its point.

Take a value away, and the program doesn't compile any more: the compiler says that
`an_argument_is_missing`. Write `{:d}` for a price, and it says `this_letter_is_for_other_arguments`.

## What a field can say

Each line is checked while the program compiles, so you can copy it as it is.

```cpp
#include <headstart/format.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

// Which value, counted from 0, if they don't go in order.
static_assert(hs::format("{1} {0} {1}", "a", "b") == "b a b");

// A width. Numbers stand at the right, all others at the left.
static_assert(hs::format("{:5}|{:5}|", 42, "ab") == "   42|ab   |");
static_assert(hs::format("{:<5}|{:^5}|{:>5}", 42, 42, "ab") == "42   | 42  |   ab");

// What fills the rest, in front of the < ^ or >. Zeros go behind the sign.
static_assert(hs::format("{:*^9} {:05}", "hey", -42) == "***hey*** -0042");

// A sign for every number, or a place for it.
static_assert(hs::format("{:+} {: }", 42, 42) == "+42  42");

// Base 16, 2 and 8. A # shows which one it is.
static_assert(hs::format("{:x} {:X} {:b} {:o}", 255, 255, 5, 8) == "ff FF 101 10");
static_assert(hs::format("{:#x} {:#b} {:#06x}", 255, 5, 255) == "0xff 0b101 0x00ff");

// Digits behind the point, an exponent, and how many digits in all.
static_assert(hs::format("{:.2f} {:.2e} {:.2g}", 3.14159, 3.14159, 3.14159) ==
              "3.14 3.14e+00 3.1");
// Without that, the fewest digits that give the same number again.
static_assert(hs::format("{} {} {}", 0.1, 1e100, 2.0) == "0.1 1e+100 2");

// The first letters of a text, and a text as a program would write it.
static_assert(hs::format("{:.4} {:?}", "Headstart", "a\tb") == "Head \"a\\tb\"");

// A width or a precision that is a value, too.
static_assert(hs::format("{:{}} {:.{}f}", 42, 6, 3.14159, 1) == "    42 3.1");

// Braces that are only braces.
static_assert(hs::format("{{{}}}", 42) == "{42}");

// Ranges, pairs and tuples. Behind a second colon stands what each part gets.
static_assert(hs::format("{}", hs::vector{1, 2, 3}) == "[1, 2, 3]");
static_assert(hs::format("{::02}", hs::vector{1, 2, 3}) == "[01, 02, 03]");
static_assert(hs::format("{:n}", hs::vector{1, 2, 3}) == "1, 2, 3");
static_assert(hs::format("{}", hs::pair{"a", 1}) == "(\"a\", 1)");
```

A width counts columns and not bytes. An `ä` is one wide, 中 is two, and a family of emoji that looks
like one picture is two.

## A type of your own

A type gets its braces from a `formatter`. It has two functions: `parse` reads what stands behind the
colon, and `format` writes the value.

```cpp
#include <headstart/format.hpp>
#include <headstart/print.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

struct color {
  unsigned char red;
  unsigned char green;
  unsigned char blue;
};

template <> struct headstart::formatter<color> {
  bool as_hex = false;

  /// Reads an x or nothing, and returns where the field ends.
  constexpr auto parse(hs::format_parse_context &from) {
    auto at = from.begin();
    if (at != from.end() && *at == 'x') {
      as_hex = true;
      ++at;
    }
    if (at != from.end() && *at != '}') {
      throw hs::format_error("a color takes an x or nothing");
    }
    return at;
  }

  /// Writes to to.out(), and returns where the text ends.
  constexpr auto format(color c, hs::format_context &to) const {
    if (as_hex) {
      return hs::format_to(to.out(), "#{:02x}{:02x}{:02x}", c.red, c.green,
                           c.blue);
    }
    return hs::format_to(to.out(), "rgb({}, {}, {})", c.red, c.green, c.blue);
  }
};

static_assert(hs::format("{:x}", color{255, 128, 0}) == "#ff8000");

int main() {
  const color orange{255, 128, 0};
  hs::println("{} is {:x}", orange, orange);

  // A range of them needs nothing more.
  const hs::vector<color> flag = {{0, 0, 0}, {221, 0, 0}, {255, 204, 0}};
  hs::println("{::x}", flag);
}
```

```text
rgb(255, 128, 0) is #ff8000
[#000000, #dd0000, #ffcc00]
```

What makes it work:

- `parse` gets the text from behind the colon. It stops at the `}` and leaves it there. A field without
  a colon gets there at once.
- `parse` is `constexpr`, because the compiler runs it, too. So `{:y}` for a color is an error while
  compiling, and the compiler points to the `throw`.
- `format` is `const`. What `parse` has found is in the members of the formatter.
- The members are for `char` here. For `wchar_t`, too, write a `formatter<color, Char>` that is a
  template for `Char`, and take `basic_format_parse_context<Char>`.

Often a type only needs the formatter of another one. Then `parse` is there already, and the fields can
say all that they can say for the other type, such as a width:

```cpp
#include <headstart/format.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

enum class suit { clubs, hearts };

template <>
struct headstart::formatter<suit> : headstart::formatter<hs::string_view> {
  constexpr auto format(suit s, hs::format_context &to) const {
    return hs::formatter<hs::string_view>::format(
        s == suit::clubs ? "clubs" : "hearts", to);
  }
};
static_assert(hs::format("{:*>8} {:.1}", suit::clubs, suit::hearts) ==
              "***clubs h");
```

## Where the text goes

| Function | What it does with the text |
|---|---|
| `format` | makes a `string` of it |
| `format_to` | writes it to a pointer or any other iterator, and returns where it ends |
| `format_to_n` | the same, but no more characters than you say. It also tells how many there would be |
| `formatted_size` | only counts the characters |
| `print`, `println` | write it to the standard output, or to a stream such as `stderr`. `println` ends the line, too |

The three in the middle need no memory from the heap, except for a range with a width. So they work in a
constant of C++17, too:

```cpp
// C++17
#include <headstart/array.hpp>
#include <headstart/format.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

constexpr hs::array<char, 16> make_label(int number, int version) {
  hs::array<char, 16> label{}; // ends with a zero, whatever the numbers are
  hs::format_to_n(label.data(), 15, "{:03}-{:x}", number, version);
  return label;
}
constexpr auto label = make_label(7, 255);
static_assert(hs::string_view(label.data()) == "007-ff");
```

`format_to` doesn't know how much room there is behind a pointer. If the values come from outside, take
`format_to_n`, or write through `hs::back_inserter(text)`.

`print` has the whole text before it writes any of it, so nothing that another thread prints comes between
its parts. It goes through the buffer of the C library, as `printf` does, and the two can take turns.

A stream is what the `<cstdio>` of your program calls a `FILE *`. Your program reads that header, and
Headstart doesn't:

```cpp
#include <cstdio>
#include <headstart/print.hpp>

int main() {
  headstart::println(stderr, "{} is missing", "the key");
  headstart::println(stdout, "{} is here", "the door");
}
```

```text
the door is here
```

If the text can't be written, `print` throws a `system_error` with the number that the system gives, such as
`errc::no_space_on_device`. A text may wait in the buffer first. Then a later `print` finds the error, as it
is with `printf`. If nobody reads a pipe any more, Linux and macOS end the program. One that ignores
`SIGPIPE` gets `errc::broken_pipe`.

[A program without any library](../README.md#take-a-tour) has all that `print` needs in `start.hpp`. On
Windows a console shows other letters than those of ASCII only if it is set to UTF-8, because `print` doesn't
ask whether it writes to a console.

## A text from outside

A text that only the running program knows goes through `dynamic_format`, as in C++26. Nobody can check
it before, so a wrong one throws a `format_error`:

```cpp
#include <headstart/format.hpp>
#include <headstart/print.hpp>
#include <headstart/string.hpp>

namespace hs = headstart;

// The text comes from a file with translations, for example.
hs::string greet(const hs::string &text, const hs::string &name) {
  try {
    return hs::format(hs::dynamic_format(text), name);
  } catch (const hs::format_error &error) {
    return hs::format("{:?} is wrong: {}", text, error.what());
  }
}

int main() {
  hs::println("{}", greet("Guten Morgen, {}!", "Ada"));
  hs::println("{}", greet("Bonjour, {!", "Ada"));
}
```

```text
Guten Morgen, Ada!
"Bonjour, {!" is wrong: a { has no }
```

Before C++20 nothing can make a constructor run while compiling. There every text is checked when the
program runs, unless the call is in a constant.

## What is different from std

There are no locales, a `long double` has the digits of a `double`, `print` leaves the console of Windows as
it is, and a constant can't have a pointer that isn't null. The [page about its design](design/0009-format.md) says
why, and how `format` stays small. What else a constant can't do is [on a page of its
own](not-constexpr.md).
