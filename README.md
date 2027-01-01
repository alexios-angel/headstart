<h1 align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset=".github/banner.png">
    <img src=".github/banner.gif" width="100%" alt="Headstart: a C++ standard library whose work is done before your program runs. Two runners have to work out 91 sines. One does it while the program compiles, and is at the finish when main() begins. The other one only starts then.">
  </picture>
</h1>

<p align="center">
  <a href="LICENSE"><img alt="Licence: Apache-2.0 WITH LLVM-exception" src="https://img.shields.io/badge/licence-Apache--2.0%20WITH%20LLVM--exception-ff6b4a"></a>
  <img alt="C++17 or later" src="https://img.shields.io/badge/C%2B%2B-17%20to%2026-ffb03a">
  <img alt="Only headers" src="https://img.shields.io/badge/only-headers-0b3a53">
  <img alt="Needs no other library" src="https://img.shields.io/badge/needs-nothing-14143a">
</p>

<p align="center">
  <a href="#where-did-the-sine-go">Where did the sine go?</a> ·
  <a href="#start-in-a-minute">Start in a minute</a> ·
  <a href="#take-a-tour">Take a tour</a> ·
  <a href="#under-the-hood">Under the hood</a> ·
  <a href="#why-believe-it">Why believe it?</a> ·
  <a href="#how-it-compares">How it compares</a> ·
  <a href="#not-yet">Not yet</a> ·
  <a href="#hack-on-it">Hack on it</a>
</p>

Headstart is a C++ standard library: vectors, strings, maps, sorting, threads and mathematics, with the
names and the behaviour of `std`. Your compiler can run nearly all of it. What it has done already, your
program doesn't have to do again each time somebody starts it, so it has a head start.

## Where did the sine go?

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

There is no sine in this program when it is finished, only a table. And it is no estimate: each of
its 91 numbers is the `double` that is nearest to the exact sine of the number in the brackets.

That is plain C++17, with every compiler below. For `std::sin` the standard promises it only since
C++26. GCC does it all the same, and clang refuses it to this day.

## Start in a minute

There is nothing to build. Take `headstart.hpp` from the
[latest release](https://github.com/alexios-angel/headstart/releases/latest), which is all of it in one
file, or get the single headers and tell your compiler where they are:

```sh
git clone --branch v0.2.0 https://github.com/alexios-angel/headstart
c++ -std=c++17 -I headstart/include main.cpp
```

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

Both libraries can be used in one file, so you can begin with a single header.

<details>
<summary><b>With CMake, pkg-config or a package for Debian and Ubuntu</b></summary>

CMake can fetch it for you:

```cmake
include(FetchContent)
FetchContent_Declare(headstart
  GIT_REPOSITORY https://github.com/alexios-angel/headstart
  GIT_TAG v0.2.0)
FetchContent_MakeAvailable(headstart)
target_link_libraries(my_program PRIVATE headstart::headstart)
```

The `.deb` and the archives of a release also work with `find_package(headstart 0.2 REQUIRED)` and with
`pkg-config --cflags headstart`.
</details>

## Take a tour

Open what you like. CI compiles and runs each program on this page, and compares what it prints with what
stands below it. The [long tour](docs/tour.md) has many more, and [one page](docs/format.md) shows all that
`format` can do.

<details>
<summary><b>Tests that run while you compile</b></summary>

A `static_assert` can test a function that uses vectors and strings. An index behind the end is an error
of the compiler there, not a crash next week:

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
</details>

<details>
<summary><b>Threads in a constant</b></summary>

This has a mutex, a condition variable and a second thread, and a `static_assert` runs it. A constant has
only one thread, so a new one does all of its work at once there. In `main` it is a real one:

```cpp
#include <cstdio>
#include <headstart/condition_variable.hpp>
#include <headstart/deque.hpp>
#include <headstart/mutex.hpp>
#include <headstart/thread.hpp>

namespace hs = headstart;

class mailbox {
public:
  constexpr void post(int letter) {
    const hs::lock_guard<hs::mutex> lock(mutex_); // unlocks at the end of the function
    letters_.push_back(letter);
    came_.notify_one();
  }
  constexpr int take() {
    hs::unique_lock<hs::mutex> lock(mutex_);
    came_.wait(lock, [this] { return !letters_.empty(); }); // unlocks while it sleeps
    const int letter = letters_.front();
    letters_.pop_front();
    return letter;
  }

private:
  hs::mutex mutex_;
  hs::condition_variable came_;
  hs::deque<int> letters_;
};

constexpr int send(int letters) {
  mailbox box;
  hs::thread writer([&box, letters] {
    for (int letter = 1; letter <= letters; ++letter) {
      box.post(letter);
    }
  });
  int sum = 0;
  for (int i = 0; i < letters; ++i) {
    sum += box.take();
  }
  writer.join();
  return sum;
}
static_assert(send(3) == 6); // with its locks, while compiling

int main() { std::printf("%d\n", send(100)); }
```

```text
5050
```
</details>

<details>
<summary><b>A value, or the reason why there is none</b></summary>

```cpp
#include <cstdio>
#include <headstart/charconv.hpp>
#include <headstart/expected.hpp>
#include <headstart/optional.hpp>
#include <headstart/string_view.hpp>
#include <headstart/variant.hpp>

namespace hs = headstart;

constexpr hs::expected<int, const char *> number_in(hs::string_view text) {
  int number = 0;
  const auto end = text.data() + text.size();
  if (hs::from_chars(text.data(), end, number).ec != hs::errc()) {
    return hs::unexpected("this isn't a number");
  }
  return number;
}
static_assert(number_in("42") == 42); // read while compiling

constexpr hs::optional<char> first_letter(hs::string_view text) {
  if (text.empty()) {
    return hs::nullopt;
  }
  return text.front();
}

int main() {
  std::printf("%d\n", number_in("17").value_or(0));
  std::printf("%s\n", number_in("many").error());
  std::printf("%c\n", first_letter("Headstart").value_or('?'));

  const hs::variant<int, double> half = 0.5;
  if (hs::holds_alternative<double>(half)) {
    std::printf("%.1f\n", hs::visit([](auto x) { return x * 3.0; }, half));
  }
}
```

```text
17
this isn't a number
H
1.5
```
</details>

<details>
<summary><b>A program without any library, not even libc</b></summary>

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
itself. The [release notes](docs/release-notes.md) have the flags for Linux on seven processors, Windows
and macOS, and say where such a program ran for real and where only in an emulator.
</details>

## Under the hood

- **One function, two ways.** In a constant the plain way runs. At run time `is_constant_evaluated()`
  chooses the fast one, with 16 bytes at a time or an instruction of the processor. A function has two
  ways only where that pays.
- **Mathematics in three steps.** `exp`, `log`, `sin`, `cos` and `pow` first try doubles, and know how far
  off they can be. If that could change the last digit, whole numbers with more bits decide, and then the
  exact way. In 29 of 30 cases a `sin` is done after the first step.
- **Small headers.** Each one reads only what it needs. A new one should cost a quarter of std's, and half
  at most.

The pages in [docs/design](docs/design) say why it is built as it is: how
[headers stay small](docs/design/0001-layers.md), how
[numbers become text](docs/design/0002-numbers.md), how
[`sin` finds the nearest number](docs/design/0007-mathematics.md), why
[random numbers stay the same](docs/design/0008-random-numbers.md), and what
[a constant does with a mutex](docs/design/0005-world.md).

## Why believe it?

- **Every `float` there is.** `exp`, `log`, `sin` and `cos` were called with all 4,294,967,296 of them,
  with GCC and with clang. Each quick result is the same as the exact one.
- **A second opinion.** GNU MPFR worked out 2,340,000 results of 30 functions. None is different.
- **Tests run twice**, in a constant and in the program, and many thousands of random calls are compared
  with `std`.
- **After each push** GCC 10 to 14 and 16, clang 11 to 18 and 23 and Apple's clang 17 and 21 run all tests,
  on these systems:

| | Compilers | How |
|---|---|---|
| Linux, x86-64 | all but Apple's, C++17 to C++26 | on a real processor |
| Linux, arm64 | GCC 13 | on a real processor |
| Linux, i386, armv7, ppc64le, riscv64, s390x | GCC 13 | in QEMU |
| macOS 15 and 26, arm64 | Apple's clang | on a real processor |

## How it compares

**You wait less.** This is what one `#include` costs GCC 16 as C++20, in millions of instructions:

| | std | Headstart |
|---|---|---|
| `<string>` | 1110 | 273 |
| `<vector>` | 754 | 129 |
| `<map>` | 722 | 189 |
| `<algorithm>` | 753 | 358 |
| `<functional>` | 1058 | 155 |
| `<tuple>` | 473 | 52 |

Of the 48 headers that were compared, 34 cost a quarter of std's or less. Two small ones cost more:
`<compare>` and `<new>`. Eight whole programs took about half of the time without optimization, and two
thirds with `-O2`.

**It runs about as fast, or faster.** Copying, comparing, searching, sorting, hashing and reading numbers
were 1.35 times as fast on average as with the faster one of libstdc++ and libc++, on 30 December 2026. Some things are slower, such
as `push_back` and `resize`, and four functions of `<cmath>` are, see below.

**It isn't the same in everything:**

- **More works in a constant.** The few functions that don't are on [one page](docs/not-constexpr.md),
  each with the rule or the fault of a compiler that is in the way. What owns memory needs C++20 there,
  and GCC 11 or clang 11. At run time it works in C++17 everywhere.
- **Exceptions have types of their own.** `headstart::out_of_range` isn't a `std::out_of_range`, and
  `catch (const std::exception &)` doesn't catch it. Catch `const headstart::exception &`.
- **`vector<bool>` is a vector of `bool`.** Its elements have addresses, and one takes a byte.
- **The last digit of `sin`, `exp`, `pow` and the others can differ** from the one of your libc, which
  isn't always the nearest. In a program that sets another direction of rounding,
  [some of them](docs/release-notes.md) can give the number beside it.
- **The numbers of a distribution are the same everywhere**, with every compiler and in every later
  version. std leaves them open, so [some are other ones](docs/design/0008-random-numbers.md) than those of
  your library.
- **The order in an `unordered_map` is another one**, and so are the numbers that `hash` gives.
- **`-DHEADSTART_CHECKS=1`** ends the program at a broken promise, such as an index behind the end. Files
  that disagree about it don't link, instead of failing when they run.

## Not yet

This is version 0.2.0. [New in it](docs/release-notes.md) are `<format>`, 18 quick functions in `<cmath>` and
Visual Studio, as far as it goes. It also has ten mistakes less, some of which matter for security. So update
if you have an older one.

- **Visual Studio isn't ready.** It compiles every header but `start.hpp`. But 34 of the 392 files that are
  compiled for the tests fail with Visual Studio 2022 in C++17, and 56 of 460 in C++20. Threads can't begin
  there, and [more is missing](docs/status.md). With clang on Windows only programs that have no library
  were tried, and they ran in wine.
- **These are missing:** streams, `print`, `chrono`, `future`, `complex`, `filesystem`, `mdspan`, `regex`
  and `locale`. Of the special functions in `<cmath>`, such as `beta` and `riemann_zeta`, only `hermite`
  is there. A program counts [which names exist](docs/status.md), header by header.
- **`erf`, `erfc`, `tgamma` and `lgamma` are slow at run time.** They need 10 to 14 microseconds, your libc
  less than 0.1. Every function of a `long double` is slow, too. 23 others, from `cbrt` to `atan2`, are quick
  for a `float` and a `double`. [This table](docs/design/0007-mathematics.md) shows each of them.
- **Before 1.0, a new second number in the version may break your code.**

The [status page](docs/status.md) also has the goals that it misses, with figures, and the faults that are
known.

## Hack on it

`./check bit` builds and runs the tests of one header, and `./check` does all that CI does on your system.
A new header begins with one command, which writes the file and its first test:

```sh
tools/new_header.py stack containers "A stack on top of another container."
```

A new processor is one file, and [its page](docs/new-processor.md) says what goes in.
[docs/development.md](docs/development.md) has the map, the rules, and the traps of compilers that have
cost others an hour.

You found a mistake that could harm somebody? [Report it in private](SECURITY.md).

## Licence

Apache License 2.0 with LLVM Exceptions, see [LICENSE](LICENSE). A program that is built with it doesn't
have to mention it. [NOTICE](NOTICE) names the few files that come from others.
