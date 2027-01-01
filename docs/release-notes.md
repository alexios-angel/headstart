# Release notes

## 0.2.0

**Update if your program gives a view a number that comes from outside**, such as the limit of
`views::take` or the end of `views::iota`, **or combines lists from outside** with
`views::cartesian_product`. 0.1.0 and 0.1.1 have ten mistakes, nearly all of them there, that can
damage the memory of a program or let it read outside of its own. Take the new headers and compile your
whole program again.

### New

- `<format>` is there. A text that doesn't fit its values is an error while compiling, from C++20 on.
  `format` works in a constant of C++20, and `format_to` in one of C++17.
  - It writes numbers, `bool`, characters, texts, pointers, and every type with a `formatter` of its
    own. Since C++23 the standard has ranges, pairs and tuples, too: `"{}"` writes a `vector` as
    `[1, 2]` and a `map` as `{1: 2}`. Here they work from C++17 on.
  - A `long double` is written with the digits of a `double`, because `to_chars` can't write more yet.
  - There are no locales. `"{:L}"` stands for the locale "C".
- `<print>` is there. `print` and `println` write such a text to the standard output or to a stream such as
  `stderr`, all at once and in order with `printf`. They throw a `system_error` if that fails. On Windows
  a console has to be set to UTF-8 for other letters than those of ASCII.
- A program without a C library has `fwrite`, `stdout`, `stderr` and `errno` now, all from `start.hpp`. There
  the lines of two threads don't mix any more, however long they are.
- 18 more functions of `<cmath>` are quick at run time: `cbrt`, `hypot`, `exp2`, `expm1`, `sinh`,
  `cosh`, `tanh`, `log2`, `log10`, `log1p`, `asinh`, `acosh`, `atanh`, `tan`, `asin`, `acos`, `atan`
  and `atan2`. For a random `double`, none of them takes twice as long as in glibc now. In 0.1.0 and
  0.1.1 they take 40 to 1,000 times as long. The results are the same.
  - In a program that sets another direction of rounding, they can give the number beside the
    nearest one.
  - `sin` and `cos` of a random `double` take up to a tenth longer than in 0.1.1, and next to a
    multiple of pi twice as long.
- `tgamma` and `lgamma` of a small number are right in a program that rounds up or down, too. In 0.1.0
  and 0.1.1 they can be wrong by any factor there. Rounding up, `tgamma(1e-300)` gives 9e15 instead of
  1e300.
- Visual Studio 2019 and 2022 compile every header but `start.hpp`. It isn't ready: some tests fail,
  and threads can't begin there. [status.md](status.md) says what is missing, and
  [not-constexpr.md](not-constexpr.md) what it can't do in a constant.
- A loop over `views::cartesian_product` needs nothing but `<headstart/ranges.hpp>`. In 0.1.1 it
  compiles only if the program includes `<headstart/tuple.hpp>` as well.
- `begin(list)` and `end(list)` without a namespace are the ones of std for a list of Headstart's types.
  In 0.1.1 they are ambiguous, and Visual Studio 2019 refuses a loop over `{a, b}` for the same reason.
- A container has no default constructor if its allocator has none, as the one of an arena. In 0.1.1
  it says that it has one, and `vector<vector<int, arena>>` doesn't compile in C++20.
- With Visual Studio, `<headstart/cstdio.hpp>` can stand in front of `<cstdio>` in a program that takes
  the library of C from a DLL, as most do.

### Mended

- **`views::take` can say a size that is too small.** You are hit only if all of this is true:
  - The range says its size in fewer than 64 bits. That is so for `views::iota` of `int` numbers with
    another view behind it, such as `views::iota(0, 10) | views::transform(f)`, and for a class of yours
    with a function such as `uint16_t size()`. Containers, `span` and texts are safe.
  - The number that you give to `views::take` can be larger than that type can hold, such as 2^32 + 5.
  - You make room for `size()` elements and then copy all of them. `ranges::to` and containers that are
    made from a range don't ask for that size.

  The loop is right and shows all 10 elements, but `size()` says 5, so the copy ends behind your memory.
  Until you update, limit the number first, as in `views::take(min(limit, 1000LL))`.
- `views::drop` says a size that is too large in the same case: 5, where no element is left.
- **On a system with 32 bits, a `vector` can take too little memory for a long row of numbers.** Systems
  with 64 bits are safe. You are hit if you make a `vector` from a range or from two iterators, as in
  `views::iota(0LL, count) | ranges::to<hs::vector>()`, if `count` has 64 bits and comes from outside,
  and if it can be 2^32 or more. Then the elements are written behind the memory of the `vector`. What
  has a `vector` inside, such as `flat_set` and `priority_queue`, is hit as well. A `deque` only gets too
  few elements. All of them throw a `length_error` now. Until you update, look first whether `count` is
  small enough.
- **`views::stride` and `views::chunk` can say a size that is too small for a very long row of numbers.**
  You are hit if something from outside can give a row of 64-bit numbers, or the combinations of many
  lists, 2^63 elements or more, and if the steps are so wide that only a few are left, as in
  `views::iota(0ULL, count) | views::stride(count / 16 + 1)`. The loop is right and shows all 16
  elements. But near 2^64 `size()` says 0, and a `vector` that is made from the view takes memory for 1
  element and is given 16. Until you update, refuse a `count` of 2^63 or more.
- **`mismatch`, `starts_with` and `ends_with` can read outside of a range that is compared with such a
  row.** You are hit if the row can have 2^63 numbers or more, as in
  `ranges::ends_with(ids, views::iota(0ULL, count))` with a `count` that comes from outside. Then
  `ends_with` begins to read in front of `ids`, at a place that `count` chooses, and the program most
  likely ends there. The other two read behind the end of `ids` if all of them are the same. Nothing is
  written. Until you update, refuse a `count` of 2^63 or more.
- **`views::cartesian_product` can step outside of its first range.** You are hit if a range behind it is
  such a row, as in `views::cartesian_product(names, views::iota(0ULL, count))` with a `count` that comes
  from outside. A loop is right. But with the largest `count`, `begin() + 1`, `[1]` and `views::drop(1)`
  go back in `names` instead of on in the numbers. Then a program reads in front of it, or writes there.
  With a `count` a little below 2^64 it takes longer steps. Until you update, refuse a `count` of 2^63 or
  more.
- **A `views::cartesian_product` of many ranges can say a size that is too small.** You are hit if the
  numbers of their elements, multiplied, can be 2^64 or more, for which 8 ranges with 256 elements are
  enough, or 2^32 or more on a system with 32 bits. Then `size()` is only what is left of the product,
  and a `vector` that is made from the view takes memory for so many elements and is given all of them.
  Now `size()` stops at the largest number, so that a container throws a `length_error`. Until you
  update, multiply the numbers yourself first. Keep doing so after it if you cut the combinations with
  `views::chunk` or `views::stride`. On a system with 32 bits this `size()` and the distance of two
  places have 64 bits now.
- **Views over a `views::cartesian_product` of many lists can step outside of its first list.** You are
  hit if it can have 2^63 combinations or more, for which 8 lists with 250 elements are enough, or 2^31
  on a system with 32 bits, and if a view goes far through them at once: `views::zip` of two such
  products, or `views::stride` and `views::chunk` with `[k]` or `views::drop(k)` behind them. A loop is
  right, but `views::zip(all, all).back()` reads in front of the first list. Until you update, multiply
  the numbers of elements yourself first, and refuse 2^63 or more.
- **`views::adjacent` over such a product can read in front of its first list.** You are hit in the same
  case if your program goes back from the end of the view, as `back()` and `views::reverse` do. Over a
  long row of numbers it only shows wrong ones. `views::pairwise` is the same view, and `ranges::prev`
  with a limit is what went wrong.
- **`views::slide` over such a product says that it is empty, and its `back()` reads in front of the
  first list.** You are hit in the same case. A loop over the view shows nothing. Over a long row of
  numbers it says the same, but can't read outside. Until you update, refuse what has 2^63 elements or
  more.
- On a system with 32 bits, `stable_sort`, `stable_partition` and `inplace_merge` can take too little
  memory while they work, and write behind it. You are hit only by an iterator of your own, if it goes
  over 2^32 elements or more, or if an element needs less room there than as a value, as single bits do.
  Pointers and the iterators of containers are safe.

## 0.1.1

**Update if your program uses 0.1.0, above all if it reads what other people send it.** Three mistakes
in 0.1.0 can damage the memory of a program while it runs. Most of the time it just ends then, but
attackers look for such mistakes, too. A fourth one empties elements that a program wants to keep. Take
the new headers and compile your whole program again. Your own code can stay as it is, because this
version only mends mistakes.

The four serious ones:

- **A search can read memory that was given back**, in an `unordered_multiset`. You are hit if you move
  one with strings, or with other keys that a move empties, to one with another allocator, such as
  `pmr` with two resources, and if equal keys are erased one by one later. With the usual allocator you
  are safe. An `unordered_multimap` is hit only if its keys can't be copied.
- **Memory can be given back twice**, by an `expected`. You are hit if you copy an `expected` whose value
  or error has several parts that need memory, such as a `pair` of two strings or a class with a
  `vector` and a name, and if the copy can fail halfway: there is no memory left, or your class throws.
  A single string or `vector` is safe, and so is an `expected` that is only moved, unless the move of
  your class throws.
- **`views::take` can give more elements than you allow.** You are hit if you put a limit on a row of
  64-bit numbers, as in `views::iota(0ULL, count) | views::take(1000)`, and `count` comes from outside.
  If it is 2^63 or more, the loop doesn't end after 1000 numbers. Smaller counts and the elements of a
  container are safe.
- **Erasing nothing can empty what should stay**, in an `inplace_vector`. You are hit if its elements
  are strings of `std`, vectors or classes with one inside, and if `erase(from, to)` gets the same place
  twice. Then all elements from there on are empty. Numbers are safe, and so is
  `erase(remove(...), end())`. Inserting nothing does the same, but only to a class that is empty after
  a move and has no destructor.

These can stop a program, or give it a wrong answer:

- An `unordered_map` with a NaN among its values is equal to no other one. In 0.1.0 `a == b` is true if
  `a` has a NaN where `b` has a number, because the values are only counted, and nothing is equal to a
  NaN. The same goes for the other unordered containers, and for a NaN as a key.
- `stod` and `stof` of wide text take only the letters of ASCII for those of a number. In 0.1.0 a
  letter like U+0165, which has an `e` in its lowest byte, counts as one: `L"1\u01655"` is 100000
  instead of 1.
- `stod("0xinf")` and `stod("0xnan")` are 0, because only the zero is a number there. In 0.1.0 they are
  infinity and NaN.
- A string that is made from two iterators or a range gives its memory back if one of them throws. In
  0.1.0 that memory is lost.
- If `compare_exchange_strong` or `_weak` of an `atomic<shared_ptr<T>>` exchanges nothing, the new object
  ends outside of the lock. In 0.1.0 it ends inside, and if its destructor uses the same `atomic`, the
  thread waits forever. The same goes for `atomic_compare_exchange_strong` and its relatives.
- A wait until a moment that is more than 2^63 nanoseconds ago, such as `time_point::min()`, ends at
  once. In 0.1.0 a `condition_variable`, the mutexes with a time and the semaphores can wait for
  centuries then.
- In a program without a C library on Linux, a thread doesn't begin if the system has no memory to
  close the place below its stack. In 0.1.0 it begins without that, and a stack that gets full runs
  into other memory.

And these need a rare program or another mistake first:

- `>>` of an engine refuses a text with numbers that the engine can't have, and sets `failbit`. In
  0.1.0 it takes them. Then `knuth_b` can read and write far behind its table, and a distribution can
  wait forever for another number than 0.
- `discrete_distribution` gives no number above `max()` if all weights are 0, and the two piecewise
  ones don't read behind their points then. `poisson_distribution` and the two binomial ones end if
  they get NaN. The standard forbids such parameters.
- With a comparison that is no order, such as `<=`, `equal_range(key)` and `erase(key)` of a
  `multiset`, a `multimap` and their flat relatives find fewer elements than there are, or none. In
  0.1.0 they can find a range that ends before it begins, and take away what is no element.
- In a program without a C library, the number that guards the stack begins with a zero byte, as with
  glibc. So a text that goes too far can neither show that number nor write it.
- Two iterators of a `cartesian_product` with more than 2^63 elements have the right order with `<=>`,
  too. In 0.1.0 it compares their distance, which doesn't fit into its type there.
- `views::take` asks a range for its size before it takes the first iterator. In 0.1.0 clang does it the
  other way round. If the iterators can't be copied, a `subrange` of them doesn't know its size any more
  then, and `take(9)` of four elements can go on behind the last one.

The packages and `headstart.hpp` have the licence of compile-time-containers with them now, because they
contain some of its headers. In 0.1.0 it is missing.

## 0.1.0

The first version. [status.md](status.md) lists what it has.

- It works on Linux and macOS. **Visual Studio can't compile it yet**, and on Windows only clang was
  tried, with programs that have no library.

- `sin`, `exp`, `pow` and all others of `<cmath>` work in a constant, and return the number that is
  nearest to the exact result. The C library's functions are off by one unit in the last place at
  times, so a program that changes from one to the other can see a different last digit.
  - In a program that sets another direction of rounding, `sqrt`, `fma`, `exp`, `log`, `sin`, `cos`
    and `pow` can give the number beside the nearest one.
- The engines of `<random>` give the same numbers as those of every other library. The numbers of a
  distribution are the same with every compiler and on every system, and stay the same in later
  versions. [8. Random numbers](design/0008-random-numbers.md) says which they are, and which other
  libraries have the same ones.
  - `default_random_engine` is `minstd_rand`. There is no `random_device`.
- A program can do without a C library: it includes `headstart/start.hpp` once, in the file with
  `main`, and is linked with these flags:

  | System | Processor | Flags of the linker | Tried |
  |---|---|---|---|
  | Linux | x86-64 | `-nostdlib -static` | ran for real |
  | Linux | arm64 | `-nostdlib -static` | ran for real |
  | Linux | ppc64le, riscv64, s390x | `-nostdlib -static` | ran in QEMU |
  | Linux | i386 | `-nostdlib -static`, and `-lgcc` behind the files | ran for real |
  | Linux | armv7 | the same | ran in QEMU |
  | Windows | x86-64 | `-nostdlib -Wl,/subsystem:console -lkernel32` | ran in wine |
  | Windows | arm64 | the same | only linked |
  | macOS | arm64 | `-nostdlib -lSystem` | only linked |

  - For Windows only clang was tried. There such a program has no variables of the environment yet.
    Its arguments and the names of its files are in UTF-8. Nobody has seen yet that a `thread_local`
    variable with a large `alignas` begins where it should: wine ignores what a program asks for.
  - It can begin threads, too. On Linux each has a stack of 8 MiB, of which only what it uses is
    really there. On Windows it has 1 MiB, or as many bytes as the linker is told with
    `-Wl,/stack:BYTES`. A thread that needs more ends the program.
  - End `main` with a `return`. With `-ffreestanding`, clang doesn't add one, and the program runs
    into a trap.
  - Compile all of its files with `-ffreestanding`. Without it a compiler may call functions of
    `<cstring>` that `start.hpp` doesn't have. For macOS leave it out: there libSystem has them, and
    looks for `main`, which has another name with this flag.
  - It needs no header of the compiler either: `-nostdinc -nostdinc++` work, too. Then `<=>` and
    `{1, 2, 3}` have the types that Headstart declares in `std`, `typeindex.hpp` is empty, and
    `new.hpp` has no `bad_alloc`.
  - `new` and `delete` get their memory straight from the system. All threads share one lock, a
    block has a size of a power of two, and the system gets nothing back before the program ends.
  - Exceptions and `typeid` don't work there. Compile with `-fno-exceptions -fno-rtti`, and what
    would throw an exception ends the program instead.
- `<cstdio>` has only `puts` so far. It is the function of the C library, so what both write comes
  out in the right order. In a program without that library it is one of `start.hpp`, which writes
  each line at once.
- `<atomic>` works for every type whose bytes can be copied, and no program has to be linked with
  libatomic.
  - Its tests ran on real processors of x86-64 and arm64. On all others they have only run in QEMU so
    far, which can't show every mistake in the order of what other threads see.
- An `exception_ptr` keeps the same exceptions as std's, so a handler may use either. A program
  without a C++ library doesn't have it.
- `pmr::vector` and all other containers of `pmr` work in a constant, too, as long as nobody names a
  resource. `<memory_resource>` doesn't have the two pools yet.
- An `atomic<shared_ptr<T>>` has a lock inside, which puts a thread to sleep if it takes long. So
  `is_lock_free()` is false, as it is with the standard libraries of all three compilers.
- `inplace_vector` is the one of compile-time-containers. Without room, `push_back()` ends the
  program where std's throws `bad_alloc`; `try_push_back()` gives a null pointer in both.
- `<mutex>`, `<shared_mutex>`, `<condition_variable>`, `<semaphore>`, `<latch>` and `<barrier>` work
  in a constant, too. There is only one thread there, so a wait that nobody can end is an error that
  names what it waits for.
  - A wait with an end takes any duration and point in time that has the members of those in
    `<chrono>`, so also those of `std`.
  - As with `<atomic>`, only x86-64 and arm64 were tried on a real processor.
  - Only on Linux, Windows and macOS with x86-64 or arm64, and on Linux with i386, armv7, ppc64le,
    riscv64 or s390x, does a thread sleep while it waits, and only there does a wait with an end
    last as long as it says. Elsewhere it looks again and again, for a time that has nothing to do
    with a clock.
  - What asks Windows was only built by clang and has only run in wine so far, for x86-64.
  - On macOS a thread falls asleep in `__ulock_wait()`, which Apple's manual doesn't describe. Apple
    may refuse a program for its store because of that.
  - `native_handle()` is missing. The locks are Headstart's own and not those of a C library.
- `<stop_token>` works in a constant since C++20. The function of a `stop_callback` may end that
  callback and the source that has asked. If another thread ends the callback meanwhile, it waits as
  the locks above do, with the same limits. A `condition_variable_any` can wait until somebody asks
  a token to stop.
- `<thread>` begins threads of the system. A constant has only one thread, so a new one does its
  work at once there. One that waits for something that comes later is an error.
  - Threads were tried for real on Linux with x86-64 and arm64, and on macOS with arm64. Linux's other
    processors ran in QEMU. On Windows threads have only run in wine, in a program without a C
    library. With 32 bits no thread can begin on Windows yet: the constructor throws a
    `system_error`.
  - The numbers of threads have no `formatter`, because there is no `<format>` yet.
- `<system_error>` works in a constant since C++20.
- `ranges::fold_left_first`, `fold_left_first_with_iter` and `fold_right_last` need C++23, as in
  std. In C++20 a compiler says that `ranges` has no member `fold_left_first`; for a range that
  isn't empty write `ranges::fold_left(ranges::next(first), last, sum(*first), f)`, where `sum` is
  the type that `f` gives.
