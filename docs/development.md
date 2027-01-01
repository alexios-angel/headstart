# Working on Headstart

## The first ten minutes

You need a compiler for C++17, CMake 3.24, Ninja and [uv](https://docs.astral.sh/uv/), which runs
the scripts. Then, in a clone:

```sh
./check bit                # build and run the tests of one area
pre-commit install         # check each commit, with pre-commit from https://pre-commit.com
./check                    # everything that CI checks with one compiler
```

`CXX=g++-13 ./check bit --standard 17` takes another compiler and another C++. `./check --list`
names all areas and all jobs of CI, and `./check --job gcc-10` does what that job does.

All tools ask the compiler that `$CXX` names. If a computer is too small for that, `touch
.no-compiling` in the clone keeps each of them from trying.

## The map

| Where | What |
|---|---|
| `include/headstart/NAME.hpp` | one header for each header of the standard library |
| `include/headstart/config.hpp` | every option that a user has, and what is known about the compiler |
| `include/headstart/detail/` | what several headers share. A public header includes another one only if it needs all of it |
| `include/headstart/system/`, `arch/` | what one system or one processor does better than the general code |
| `tests/CHAPTER/AREA/` | the tests, in folders like the chapters of the standard |
| `MAINTAINERS` | for each area its headers, tests, docs, state, and who looks after it |
| `docs/status.md` | which names exist. A program writes it from the code |
| `docs/tour.md` | an example of everything that users call often. `./check` runs all of them |
| `docs/format.md` | what `format` and `print` can do, with programs that `./check` runs too |
| `docs/design/` | why it is built as it is, one page for each big choice |
| `docs/new-processor.md` | how to teach Headstart one more processor, step by step |

## Rules for a header

1. It includes no header of the standard library, but for the five that a compiler needs:
   `<new>`, `<initializer_list>`, `<compare>`, `<typeinfo>`, `<coroutine>`. It takes what it needs
   from `detail/`, because every other line costs each user time.
2. The code is the same in C++17 and later. A template is limited with
   `enable_if_t<condition, int> = 0`; `requires` is only for concepts and ranges.
3. Everything is constexpr. Use `HEADSTART_CONSTEXPR20` where C++17 can't, because it needs memory
   or a destructor. `is_constant_evaluated()` chooses when the fast way isn't possible in a
   constant.
4. Calls to our own functions are qualified, `headstart::swap(a, b)`, so that a user's functions
   aren't found by accident. `static_cast<T &&>(x)` stands for `move` and `forward`: a call would
   cost time in every program without optimization.
5. Windows has macros called `min` and `max`: write `(min)(a, b)`.
6. Every public name has a comment that begins with `///`, at least on the first of a group.
7. Names are those of the standard, in lower case. What isn't for users is in the namespace
   `detail`. Macros begin with `HEADSTART_`.

## Traps

Each of these has cost somebody an hour. `./check` finds most of them, but not what to do.

- `const bool now = is_constant_evaluated();` is true for ever, because a compiler works out the
  value of a `const` variable while it compiles. Ask inside of an `if`.
- A function that isn't a template makes everything that it calls as soon as the header is read. In
  front of a function with a loop, `template <int = 0>` halves what it costs.
- GCC refuses a builtin such as `__underlying_type(T)` in the type of a function. As the default of
  a template parameter it works.
- `member_()` for an empty member with `HEADSTART_NO_UNIQUE_ADDRESS` at the front of a class clears
  the whole object in a constant of GCC 12. Leave it out, or put the member last.
- Such a member at the front of a class whose base isn't empty makes Visual Studio 2022 put the next
  member over the base, without a warning. Begin with a member that has a size.
- In a constant, clang 11 ends a parameter that was handed over by value as it was at the start.
  Take a `T &&` if the function moves something out of it.
- clang 11 and GCC before 13 can't read a `mutable` member in a constant.
- clang 11 never ends a `const` local variable if a constant could work out its first value and has
  nothing to end there. That matters where a function says something else in a constant than at run
  time. `HEADSTART_CONSTEXPR_CAUGHT` in `detail/exception_ptr.hpp` is the way out.
- GCC 11 and 12 find a virtual destructor in a constant only if it has a body. `= default` isn't
  enough, and neither is the one that a class template gets without a word.
- GCC 14 ends the strings of a list twice in a constant if they are made from texts, those of std
  too. Write `{string("...")}`.
- A name that is only declared in a header, such as the default `less` of a class, breaks only the
  programs that include nothing else. Test each class with its defaults and its own header alone.
- In C++17, clang registers the end of each global whose destructor somebody has written, which
  needs a C++ library. `[[clang::no_destroy]]` keeps it from doing so.
- A placement `new` that says `noexcept` makes compilers test every result for null. Ours doesn't.
- `headstart::swap(a, b)` doesn't find a `swap` that is only a friend in a class. Declare it outside
  as well.
- Two headers with the same name in `detail` only break a file that includes both. So `./check` has
  one file that includes all of them.

## Tests

They are written with GoogleTest, and most run twice: in a constant, while they compile, and again
when the program runs.

```cpp
#include "check.hpp"

#include <headstart/bit.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(bit, popcount) {
  CHECK_EQ(hs::popcount(7U), 3);
}
```

One small file is for one function or property. `tests/check.hpp` explains the other macros. A file
whose first lines say `// refused: some words` must not compile, and the compiler has to say these
words. `// needs: c++20` leaves a file out in older standards.

Compare with `std` where you can. A test may include it, and no list of expected values is as good.

## A new header

```sh
tools/new_header.py stack containers "A stack on top of another container."
```

It writes the header, a first test, and the area in `MAINTAINERS`. When the names are there,
`tools/status.py` brings them into the table, and `tools/cost.py stack` says what the header costs
beside the one of the standard library. It should be a quarter, and half at most.

## Headers of compile-time-containers

`include/headstart/ctc` has headers of
[compile-time-containers](https://github.com/alexios-angel/compile-time-containers), a library for
containers that hold their elements inside themselves. They stay as they are there. What is wrong
in them is mended there, and then

```sh
tools/ctc.py ../compile-time-containers COMMIT
```

brings the new ones. `./check` notices if somebody has changed them here. That library needs
nothing from here either: a program that defines `CTC_STD_HEADER` as
`<headstart/detail/ctc_std.hpp>` uses it with Headstart in place of `std`.

## Commits

A commit is one complete change with its tests, and everything works after it. The subject is
`area: do x`, and the text says why before it says what. Moving code around is a commit of its
own. What breaks `main` is taken back first and discussed later. When a user would notice the
change, the same commit adds a line to [release-notes.md](release-notes.md).

Two changes can each be right alone and wrong together. So whoever brings in the work of others runs
the whole `./check` after each piece, before the next one.

Before a big change, write one page into `docs/design/`: the problem, the choice, what else you
tried, with figures.
