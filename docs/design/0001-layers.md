# 1. Layers, constants and names

## The problem

A header of the usual standard libraries reads tens of thousands of lines, because each one builds
on many others. They need a libc, and much of what they do can't happen in a constant. Headstart
has to be quick to compile, free of anything below it, and usable in constants, with GCC 10,
clang 11, Xcode 16 and everything newer.

## Layers

`NAME.hpp` includes small parts from `detail/`, and another public header only if it needs all of
that, as `stack` needs `deque`. So `<optional>` doesn't bring all of `<type_traits>` along. `detail/core.hpp` has what everything needs: `size_t`,
`move`, `addressof`, `enable_if` and a few more, for 3 million instructions of the compiler. The
`<type_traits>` of others costs 67 to 75 million.

What differs between systems and processors is in `system/` and `arch/`. The general code works
everywhere, and one of their headers only replaces what it does better. No other header asks for
the system or the processor.

## One form of the code

The same source is for C++17 and later, so a type has the same layout and the same members in every
standard, and files of different standards can be linked. Templates are limited with `enable_if_t`,
which works everywhere. Measured with GCC 16 and clang 23, a function template with it costs 93 and
99 thousand instructions, and one with `requires` 65 and 61 thousand. That is too little to have
all of the code twice.

An option that changes code changes the name of the inline namespace, so files that disagree don't
link instead of failing when they run.

## Comparisons

Including `<compare>` costs 100 to 133 million instructions, more than most of our headers. So no
header includes it for its comparisons. All types have `==`, `<` and the other four, in every
standard. They have a `<=>`, too, when the program has included `<compare>` before it asks.

Our own `<compare>` can't be cheaper than the one of the compiler, because it includes that one: the
result of `1 <=> 2` is a type that the compiler looks up in std. Ours adds 38 to 43 million
instructions to it.

## Memory in constants

A constant may only get memory from `new` or from `std::allocator`, and may only build objects with
`std::construct_at`. Both are in `<memory>`, which costs 600 to 1700 million instructions.

The compilers look at the name of the function, not at where it comes from. So Headstart adds an
overload of `std::construct_at` whose first template argument is a number, as in
`std::construct_at<0>(place, 5)`. The one of std wants a type there, so the two are never mixed up.
That works with GCC 11 to 16 and with clang 14 to 23, with and without the real `<memory>` beside it.
Visual Studio 2019 doesn't read such a function: whatever its parameters are, it makes an object at
the first argument, and gives the others to the constructor. So the place comes first. In a constant
memory comes from `new T[n]` when T can be made from nothing, and from the real
`std::allocator` otherwise, which then has to be included. C++17 has no memory in constants at all.

## Errors

What can go wrong at run time is thrown, or handed to one function that a program can replace when
it is built without exceptions. The code for it is out of line, so that the usual way stays short.

The classes derive from `headstart::exception`, because the one of std can't be constexpr before
C++26. **They don't derive from `std::exception`**, so `catch (const std::exception &)` doesn't see
them. A program that uses both libraries needs a handler for each:

```cpp
#include <exception>
#include <headstart/exception.hpp>

void try_it(void (*work)(), void (*report)(const char *)) {
  try {
    work();
  } catch (const headstart::exception &problem) {
    report(problem.what());
  } catch (const std::exception &problem) {
    report(problem.what());
  }
}
```

Deriving from both would mean to include `<exception>`, for 13 to 33 million instructions in every
header that can throw.

A broken precondition is an error of the compiler in a constant. At run time nobody looks for it,
unless `HEADSTART_CHECKS=1` asks for that.

## The world outside

A program gets arguments, files, the time and random numbers from outside, and a constant has no
outside. `world` is a class with virtual functions for all of these, which constants allow since
C++20. The real one asks the system, and the pretend one keeps files, clock and output in memory. A
program that takes a `world &` can run in a constant, and its tests can take away its files.

Functions of std that have no place for a world, such as `print`, use the real one at run time and
an empty one in a constant.
