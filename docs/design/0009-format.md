# 9. Format

## The problem

`format` is what most programs write text with. In the usual libraries its header is one of the
dearest, each call makes more code, and none of it works in a constant before C++26. Headstart's
works in a constant from C++20 on, `format_to` into an array from C++17 on, and one more call adds
little more than the call.

## The boxes

A call doesn't write anything. It puts each argument into a box of 16 bytes and calls one function
that isn't made for its types:

| In the box | For |
|---|---|
| a number of 64 bits | whole numbers, `bool`, characters |
| a pointer, and a length | texts, `const void *` |
| a `double`, and the function that writes it | floating point |
| a pointer to an object in the caller's stack | types with a `formatter` of their own |

What is in which box is known while compiling: 4 bits for each argument, so 16 of them fit into one
number. A call with more points to a row of such numbers.

Only a box with a floating-point number names the function that writes one. A program without such
numbers never compiles it, nor the tables that it needs.

An object is a class that knows the type, behind a base class that doesn't. A constant may go from
the base back to the class since C++11. Before C++26 it may not do that with a `const void *`.

## The sink

All text goes into a `text_sink`: a piece of memory, and a function that is called when it is full.
What writes a number needs to know nothing about the place where the text will end:

| Function | The memory | When it is full |
|---|---|---|
| `format`, `print` | a buffer on the stack | goes to the end of a `string` |
| `format_to` with a pointer or an iterator of an array | that memory | never |
| `format_to` with any other iterator | a buffer | goes out through the iterator |
| `format_to_n` | the same, up to the limit | the rest is only counted |
| `formatted_size` | a buffer | is only counted |

The iterator of the context that a user's `formatter` gets writes to the sink. `format_to()` with that
iterator finds the sink again, and needs no buffer of its own.

## The streams of `print`

`print` reads no header of C. For the standard output it knows which name each C library has for the stream
and for `fwrite`. Every other stream comes from the program, which has read `<cstdio>` for it. There `stderr`
is a macro with another meaning on each system, so no name in `headstart` could stand for it. The type of the
stream is a parameter of a template, and the call of `fwrite` in it finds the function that stands beside
that type. A `FILE` of this library, for [a pretend world](0005-world.md), will fit in there, too.

The whole text goes out with one `fwrite`, which locks the stream. So the lines of two threads don't mix.
What else may happen then:

| What | With a C library | With `start.hpp` |
|---|---|---|
| the system takes a part of the text | the library writes the rest | the same |
| a signal comes while the system waits | the library may give up: `errc::interrupted` | it goes on |
| a pipe is full, and its writer doesn't want to wait | `errc::resource_unavailable_try_again` | it asks again until there is room |
| anything else, such as a full disk | its number in a `system_error` | the same |

## What has parts

The formatter of a range holds one formatter for all of its parts, and that of a tuple holds one for
each. They write the brackets and the commas, and call the formatters of the parts with a context that
writes to the same sink.

A width is for the whole text. So with a width, and for `"{:?s}"`, the text goes into a string first and
from there to the sink. That needs memory, so in C++17 it can't be in a constant.

A range is what a loop can walk over. Its elements don't need to be there twice, and the range may
change while somebody walks over it. `<ranges>` isn't needed for that, nor is `<tuple>`.

## Where a mistake is found

`basic_format_string` reads the text while the program compiles, with the same functions that read it
again when it runs. What a field may say depends on the kind of its argument only, so all types but
those of users need no code for it. Each mistake has a name and a place, and both are in the
compiler's message.

Before C++20 no constructor can be made to run while compiling. There a wrong text throws a
`format_error`, unless the call is in a constant.

## What is a template

| Made for | What |
|---|---|
| each type of character | reading, writing, and everything else that takes time |
| each list of types | the boxes, and the kinds |
| each type of a user | one function that calls `parse` and `format` |
| `float`, `double` and `long double`, if used | the function that finds their digits |

## What is different

- There are no locales here. `"{:L}"` is allowed and stands for the locale "C", which has no marks
  between the digits. The functions that take a `std::locale` aren't there.
- `print` doesn't ask whether it writes to a console. That of Windows has to be set to UTF-8.
- Nothing on the way of a character is `noexcept`, because the iterator of a user may throw.
- A `long double` is written with the digits that a `double` has. `<charconv>` can't write more yet.
- `"{:+c}"`, `"{:#c}"` and `"{:03c}"` are right for a whole number, as the standard has it, and mean the
  same as without the sign, the `#` and the `0`. libc++ refuses them.

## How we know that it is right

| What | How many | Result |
|---|---|---|
| random values and fields, against the `<format>` of GCC 16 | 448,326 | the same |
| the tests of libc++ | 95 | 81 pass. [known.txt](../../tests/libcxx/known.txt) has a reason for each of the others |
