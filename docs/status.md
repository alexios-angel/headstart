# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
| `<algorithm>` | 86 of 86 | 125 of 125 | 19 of 19 |  |  |
| `<any>` | 5 of 5 |  |  |  |  |
| `<array>` | 5 of 5 | 1 of 1 |  |  |  |
| `<atomic>` | 85 of 85 | 12 of 12 |  |  |  |
| `<barrier>` |  | 1 of 1 |  |  |  |
| `<bit>` |  | 13 of 13 | 1 of 1 |  |  |
| `<bitset>` | 2 of 2 |  |  |  |  |
| `<cctype>` | 14 of 14 |  |  |  |  |
| `<charconv>` | 5 of 5 |  |  |  |  |
| `<cmath>` | 189 of 249 | 1 of 1 |  |  | `assoc_laguerre`, `assoc_laguerref`, `assoc_laguerrel`, `assoc_legendre`, `assoc_legendref`, `assoc_legendrel`, `beta`, `betaf`, `betal`, `comp_ellint_1`, `comp_ellint_1f`, `comp_ellint_1l`, `comp_ellint_2`, `comp_ellint_2f`, `comp_ellint_2l`, `comp_ellint_3`, `comp_ellint_3f`, `comp_ellint_3l`, `cyl_bessel_i`, `cyl_bessel_if`, `cyl_bessel_il`, `cyl_bessel_j`, `cyl_bessel_jf`, `cyl_bessel_jl`, `cyl_bessel_k`, `cyl_bessel_kf`, `cyl_bessel_kl`, `cyl_neumann`, `cyl_neumannf`, `cyl_neumannl`, `ellint_1`, `ellint_1f`, `ellint_1l`, `ellint_2`, `ellint_2f`, `ellint_2l`, `ellint_3`, `ellint_3f`, `ellint_3l`, `expint`, `expintf`, `expintl`, `laguerre`, `laguerref`, `laguerrel`, `legendre`, `legendref`, `legendrel`, `riemann_zeta`, `riemann_zetaf`, `riemann_zetal`, `sph_bessel`, `sph_besself`, `sph_bessell`, `sph_legendre`, `sph_legendref`, `sph_legendrel`, `sph_neumann`, `sph_neumannf`, `sph_neumannl` |
| `<compare>` |  | 16 of 16 |  |  |  |
| `<concepts>` |  | 31 of 31 |  |  |  |
| `<condition_variable>` | 4 of 4 |  |  |  |  |
| `<cstddef>` | 6 of 6 |  |  |  |  |
| `<cstdint>` | 28 of 28 |  |  |  |  |
| `<cstdio>` | 2 of 48 |  |  |  | `FILE`, `clearerr`, `fclose`, `feof`, `ferror`, `fflush`, `fgetc`, `fgetpos`, `fgets`, `fopen`, `fpos_t`, `fprintf`, `fputc`, `fputs`, `fread`, `freopen`, `fscanf`, `fseek`, `fsetpos`, `ftell`, `fwrite`, `getc`, `getchar`, `perror`, `printf`, `putc`, `putchar`, `remove`, `rename`, `rewind`, `scanf`, `setbuf`, `setvbuf`, `snprintf`, `sprintf`, `sscanf`, `tmpfile`, `tmpnam`, `ungetc`, `vfprintf`, `vfscanf`, `vprintf`, `vscanf`, `vsnprintf`, `vsprintf`, `vsscanf` |
| `<cstring>` | 23 of 23 |  |  |  |  |
| `<deque>` | 3 of 3 | 2 of 2 |  |  |  |
| `<exception>` | 15 of 15 |  |  |  |  |
| `<expected>` |  |  | 5 of 5 |  |  |
| `<flat_map>` |  |  | 8 of 8 |  |  |
| `<flat_set>` |  |  | 8 of 8 |  |  |
| `<format>` |  | 25 of 25 | 5 of 5 | 1 of 1 |  |
| `<forward_list>` | 3 of 3 | 2 of 2 |  |  |  |
| `<functional>` | 47 of 47 | 9 of 10 | 2 of 2 |  | `compare_three_way` |
| `<initializer_list>` | 3 of 3 |  |  |  |  |
| `<iterator>` | 32 of 36 | 51 of 51 |  |  | `istream_iterator`, `istreambuf_iterator`, `ostream_iterator`, `ostreambuf_iterator` |
| `<latch>` |  | 1 of 1 |  |  |  |
| `<limits>` | 3 of 3 |  |  |  |  |
| `<list>` | 3 of 3 | 2 of 2 |  |  |  |
| `<map>` | 5 of 5 | 1 of 1 |  |  |  |
| `<memory>` | 50 of 50 | 27 of 27 | 5 of 5 | 1 of 1 |  |
| `<memory_resource>` | 7 of 10 |  |  |  | `pmr::pool_options`, `pmr::synchronized_pool_resource`, `pmr::unsynchronized_pool_resource` |
| `<mutex>` | 18 of 18 |  |  |  |  |
| `<new>` | 11 of 11 | 2 of 2 |  |  |  |
| `<numbers>` |  | 26 of 26 |  |  |  |
| `<numeric>` | 13 of 13 | 1 of 1 | 2 of 2 | 5 of 5 |  |
| `<optional>` | 7 of 7 |  |  | 0 of 3 | `format_kind`, `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<print>` |  |  | 4 of 4 |  |  |
| `<queue>` | 4 of 4 |  |  |  |  |
| `<random>` | 38 of 39 | 1 of 1 |  |  | `random_device` |
| `<ranges>` | 2 of 2 | 70 of 74 | 34 of 35 | 1 of 3 | `ranges::basic_istream_view`, `ranges::concat_view`, `ranges::elements_of`, `ranges::istream_view`, `ranges::views::concat`, `ranges::views::istream`, `ranges::wistream_view` |
| `<ratio>` | 33 of 33 |  |  |  |  |
| `<semaphore>` |  | 2 of 2 |  |  |  |
| `<set>` | 5 of 5 | 1 of 1 |  |  |  |
| `<shared_mutex>` | 4 of 4 |  |  |  |  |
| `<source_location>` |  | 1 of 1 |  |  |  |
| `<span>` |  | 4 of 6 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<stack>` | 3 of 3 |  |  |  |  |
| `<stdexcept>` | 9 of 9 |  |  |  |  |
| `<stop_token>` |  | 5 of 5 |  |  |  |
| `<string>` | 22 of 24 | 4 of 4 |  |  | `getline`, `stold` |
| `<string_view>` | 6 of 6 | 1 of 3 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<system_error>` | 14 of 14 |  |  |  |  |
| `<thread>` | 7 of 7 | 1 of 1 | 1 of 1 |  |  |
| `<tuple>` | 15 of 16 | 0 of 1 |  |  | `basic_common_reference`, `common_type` |
| `<type_traits>` | 205 of 205 | 18 of 18 | 8 of 8 | 2 of 3 | `is_within_lifetime` |
| `<typeindex>` | 2 of 2 |  |  |  |  |
| `<unordered_map>` | 5 of 5 | 1 of 1 |  |  |  |
| `<unordered_set>` | 5 of 5 | 1 of 1 |  |  |  |
| `<utility>` | 25 of 26 | 7 of 8 | 3 of 3 | 0 of 2 | `basic_common_reference`, `common_type`, `constant_wrapper`, `cw` |
| `<variant>` | 14 of 14 |  |  |  |  |
| `<vector>` | 3 of 4 | 2 of 2 | 0 of 1 |  | `formatter`, `hash` |

Not begun yet: `<cfenv>`, `<cinttypes>`, `<complex>`, `<coroutine>`, `<cstdlib>`, `<ctime>`, `<cuchar>`, `<cwchar>`, `<cwctype>`, `<filesystem>`, `<fstream>`, `<future>`, `<iomanip>`, `<ios>`, `<iosfwd>`, `<iostream>`, `<istream>`, `<mdspan>`, `<ostream>`, `<regex>`, `<scoped_allocator>`, `<sstream>`, `<streambuf>`, `<text_encoding>`, `<typeinfo>`, `<valarray>`.

## What it doesn't reach yet

**Visual Studio isn't ready yet.** It compiles every header but `start.hpp`, and most of the tests. On
1 January 2027 these files failed, of all that are compiled for the tests:

| | C++17 | C++20 | C++23 |
|---|---|---|---|
| Visual Studio 2022, MSVC 14.4 | 34 of 392 | 56 of 460 | 56 of 462 |
| Visual Studio 2019, MSVC 14.29 | 36 of 392 | 187 of 460 | |

- 30 of them test threads or the files of a system. Headstart doesn't know Windows there: a thread
  can't begin, and whoever waits looks again and again. With clang it does.
- In a constant, a container in an array can only change, compare or say that it is empty if it is
  the first one. `rows[1].push_back(x)` is an error since C++20, where a constant can have memory.
- In a constant, Visual Studio 2019 can't make anything in memory that it has got. So `vector`,
  `format` and all others with memory work there only while the program runs.
- The others are single places, in the tests as well as in the headers.

Whoever wants to help can start CI's two jobs for it by hand, see [AGENTS.md](../AGENTS.md).

**A console of Windows shows all letters but those of ASCII wrong.** `print` and `puts` write UTF-8, and
a console takes that for its old set of letters: `println("{}", "grün")` shows `gr├╝n`. It shows `grün`
after `chcp 65001`, or if the program calls `SetConsoleOutputCP(CP_UTF8)` first. Files and pipes get UTF-8
in any case. Compile with `/utf-8`, so that Visual Studio keeps the texts of your program in UTF-8, too.

Each goal got a limit before the first line was written, and a program outside of this repository
measures them on Linux. On 30 December 2026 it said that 17 of 28 limits are kept. That was before
the views of C++23, the flat containers, the distributions of `<random>` and `<thread>` came in.
These are the others:

| goal | measured | limit | why |
|---|---|---|---|
| the header that costs most, as a share of std's | 0.85 | 0.5 | `<cstring>`. std's has only declarations there, ours has the code that works in a constant. |
| ten programs: time to compile, as a share of std's | 4.76 | 0.5 | Two need `<chrono>` and `<format>` and count ten times. The other eight take about half without optimization and two thirds with `-O2`. |
| operations that are slower than with std | 98 | 0 | Nearly all of them were missing then: they need `<random>` or `<format>`, and count as slower. The rest are `push_back`, `resize`, copies of small vectors and clang's `find` in numbers. |
| groups of fast operations: times as fast as std | 1.35 | 1.5 | |
| constexpr functions in C++17 | 89.6 % | 90 % | Most of the others need memory or a destructor in a constant. |
| tests of libc++ that fail without a reason that is written down | 553 of 4,128 | 0 | More than half were about views that are there now. |
| random programs that agree with std | 8 of 10 | 10 | `<format>` is missing. In `<cmath>` one result in 700 differs. MPFR says for each of them that ours is the nearest number. |
| tasks in constants that keep to the usual limits | 76 of 80 | 80 | `<format>` |
| big inputs: longest time to compile | 120 s | 30 s | `<format>` counts as 120 s. |
| big inputs: most memory | 6.2 GB | 1 GB | GCC needs it for a map made of 5,000 pairs. It needs as much for std's. |
| the weakest part of the score for maintenance | 0.47 | 0.5 | The program sees fewer comments above declarations than there are. |

## Known faults

- **GCC 13 can't let the strings and vectors of an array grow in a constant** if the array began
  empty. [The list of what isn't constexpr](not-constexpr.md) shows a way around it.
- **`tan`, `cbrt`, `tgamma` and 19 other functions of `<cmath>` are slow at run time.** They need 0.7
  to 14 microseconds, 60 times as long as in a C library and more. [This
  table](design/0007-mathematics.md) shows each of them.
