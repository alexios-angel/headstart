<h1 align="center">
  <img src=".github/banner.svg" width="100%" alt="Headstart: a C++ standard library whose work is done before your program runs">
</h1>

**Vectors, strings, maps, sorting, even sines: your compiler can do all of it, so your program doesn't have to.**

That is where the name comes from. Work that is done while a program is built doesn't have to be done
again each time somebody starts it. So the program has a head start.

Headstart has the names and the behaviour of `std`, in the namespace `headstart`. It works in C++17
and later, it is quick to compile, and it needs nothing below it: no other C++ library, and no libc.

```cpp
// C++17
#include <cstdio>
#include <headstart/array.hpp>
#include <headstart/cmath.hpp>

namespace hs = headstart;

constexpr hs::array<double, 91> make_sines() {
  hs::array<double, 91> table{};
  for (unsigned degree = 0; degree <= 90; ++degree) {
    table[degree] = hs::sin(degree * 3.14159265358979323846 / 180);
  }
  return table;
}
constexpr auto sines = make_sines(); // the compiler works all of them out
static_assert(sines[90] == 1);

int main() {
  std::printf("sin(30) = %.3f\n", sines[30]);
}
```

```text
sin(30) = 0.500
```

There is no sine in this program when it is finished, only a table. That is plain C++17, with every
compiler. For `std::sin` the standard promises it only since C++26. GCC does it all the same, and
clang refuses it to this day.

## Start in a minute

There is nothing to build. Get the files, and tell your compiler where they are:

```sh
git clone https://github.com/alexios-angel/headstart
c++ -std=c++17 -I headstart/include main.cpp
```

With CMake it is `add_subdirectory(headstart)` and then
`target_link_libraries(my_program PRIVATE headstart::headstart)`.

Then write `headstart` where you would write `std`:

```cpp
#include <cstdio>
#include <headstart/map.hpp>
#include <headstart/string.hpp>

namespace hs = headstart;

int main() {
  hs::map<hs::string, int> ages = {{"Ada", 36}, {"Grace", 85}};
  ages["Linus"] = 21;
  for (const auto &[name, age] : ages) {
    std::printf("%s is %d\n", name.c_str(), age);
  }
}
```

```text
Ada is 36
Grace is 85
Linus is 21
```

Both libraries can be used in one file, so you can begin with a single header. The
[tour](docs/tour.md) shows the rest in small programs, from `optional` to threads.

## Why would I want this?

**Mistakes show up while you compile.** A `static_assert` can test a function that uses maps and
strings, and an index behind the end is an error of the compiler there, not a crash next week:

```cpp
#include <headstart/algorithm.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

constexpr hs::string longest(hs::vector<hs::string> words) {
  hs::sort(words.begin(), words.end(),
           [](const hs::string &a, const hs::string &b) { return a.size() > b.size(); });
  return words.at(0);
}
constexpr bool works() { return longest({"a", "head", "start"}) == "start"; }
static_assert(works()); // C++20, for the memory
```

**You wait less.** Each header reads only what it needs. This is what one `#include` costs GCC 16 as
C++20, in millions of instructions:

| | std | Headstart |
|---|---|---|
| `<string>` | 1110 | 273 |
| `<vector>` | 754 | 129 |
| `<map>` | 722 | 189 |
| `<algorithm>` | 753 | 358 |
| `<functional>` | 1058 | 155 |
| `<tuple>` | 473 | 52 |

Of the 48 headers that were compared, 34 cost a quarter of std's or less. Two small ones cost more:
`<compare>` and `<new>`.

**It goes where std can't.** A program can do without any library at all, see
[below](#a-program-without-any-library).

## A program without any library

```cpp
// c++ -std=c++17 -nostdlib -static -ffreestanding -fno-exceptions -fno-rtti
#include <headstart/start.hpp> // once, in the file with main()

#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

int main() {
  hs::vector<hs::string> words = {"no", "libc", "at", "all"};
  hs::string line;
  for (const hs::string &word : words) {
    line += word + " ";
  }
  hs::puts(line.c_str());
  return 0; // with -ffreestanding, clang doesn't add it
}
```

```text
no libc at all
```

Memory, output and the first instruction of the program come from Headstart, which asks the system
itself. That works on Linux for x86-64, i386, arm64, armv7, ppc64le, riscv64 and s390x, on Windows,
and on macOS with nothing but its libSystem. The [release notes](docs/release-notes.md) have the
flags for each.

## What it can't do yet

This is a first version, and it isn't released. [Which names exist](docs/status.md) is counted by a
program, header by header. The same page says which goals it misses and which faults are known. These
are missing altogether: streams, `format`, `print`, `chrono`, `future`, `complex`,
`filesystem`, `mdspan`, `regex` and `locale`. Of the special functions in `<cmath>`, such as `beta`
and `riemann_zeta`, only `hermite` is there.

## What is different from std

- **More works in a constant.** Nearly all functions do. The rest is on
  [one page](docs/not-constexpr.md), each with the rule or the fault of a compiler that is in the way.
- **What owns memory needs C++20 in a constant**, and GCC 11 or clang 11. At run time it works in
  C++17 everywhere.
- **Exceptions have types of their own.** `headstart::out_of_range` isn't a `std::out_of_range`, and
  `catch (const std::exception &)` doesn't catch it. Catch `const headstart::exception &`.
- **`vector<bool>` is a vector of `bool`.** Its elements have addresses, and one takes a byte.
- **`sin`, `exp`, `pow` and the others give the number that is nearest to the exact result**, so the
  last digit can differ from the one of your libc. In a program that sets another direction of
  rounding, [some of them](docs/release-notes.md) can give the number beside it.
- **`tan`, `cbrt`, `tgamma` and 19 other functions are slow at run time.** They need 0.7 to 14
  microseconds, your libc about 0.01. `exp`, `log`, `sin`, `cos` and `pow` are quick.
  [This table](docs/design/0007-mathematics.md) shows each of them.
- **On i386, armv7 and ppc64le Headstart can't ask Linux for anything yet.** A program needs its C
  library there, a thread that waits keeps a processor busy, and `wait_for()` ends when it likes.
- **The numbers of a distribution are the same everywhere**, with every compiler and in every later
  version. std leaves them open, so [some are other ones](docs/design/0008-random-numbers.md) than
  those of your library.
- **The order in an `unordered_map` is another one**, and so are the numbers that `hash` gives.
- **`-DHEADSTART_CHECKS=1`** ends the program at a broken promise, such as an index behind the end.
  Files that disagree about it don't link, instead of failing when they run.

## Where it was tried

| | Compilers | How |
|---|---|---|
| Linux, x86-64 | GCC 10 to 14 and 16, clang 11 to 18 and 23, C++17 to 26 | all tests, on a real processor |
| Linux, arm64, i386, armv7, ppc64le, riscv64, s390x | GCC 13 | all tests, in QEMU |
| Windows, x86-64 | clang | programs without a library, in wine |
| macOS, arm64 | clang | only linked |
| MSVC and Xcode | | not yet. The code is written for MSVC 14.28 and Xcode 12.3 as well |

## How it works

Every function is written twice only where that pays. In a constant the plain way runs, and at run
time `is_constant_evaluated()` chooses the fast one, with 16 bytes at a time or an instruction of
the processor. Tests run both ways and compare them with std.

The pages in [docs/design](docs/design) say why it is built as it is: how
[headers stay small](docs/design/0001-layers.md), how
[`sin` finds the nearest number](docs/design/0007-mathematics.md), how
[numbers become text](docs/design/0002-numbers.md), why
[random numbers stay the same](docs/design/0008-random-numbers.md), and what
[a constant does with a mutex](docs/design/0005-world.md).

## Take part

`./check bit` builds and runs the tests of one header, and `./check` does all that CI does.
[docs/development.md](docs/development.md) has the map, the rules, and the traps of compilers that
have cost others an hour. A new header is one file and one line.

## Licence

Apache License 2.0 with LLVM Exceptions, see [LICENSE](LICENSE). A program that is built with it
doesn't have to mention it. [NOTICE](NOTICE) names the few files that come from others.
