# 5. Systems, and programs that run in a constant

## The problem

Files, clocks, threads and random numbers come from outside of the program, so the usual libraries
have no constexpr function for any of them. A test of such code needs real files, and a constant
can't use it at all. A freestanding library has a second problem: there is no C library that would
hide how Linux, Windows and macOS differ.

Both have the same answer. Everything from outside comes through one small interface. One
implementation of it asks the system. Another one is made of strings and vectors, and works in a
constant.

## Layers

| Layer | What it knows | Size |
|---|---|---|
| `arch/NAME.hpp` | one processor: how Linux is called and by which numbers, how to wait a moment | 60 lines at most |
| `arch/msvc.hpp` | Visual Studio, which has no `__atomic` and no `asm`: atomics, and how to wait a moment | 230 lines |
| `system/NAME.hpp` | one system: the functions below, and nothing of std | 150 lines at most |
| `world.hpp` | `world`, `real_world`, `pretend_world` | |
| `cstdio.hpp`, `print.hpp`, `filesystem.hpp`, `chrono.hpp`, … | names and behaviour of std | |

`detail/processor.hpp` lists the files of the first layer, and `detail/target.hpp` those of the
second. Each of them is empty in a program for another target. No other header asks which system or
processor it is for, so a new one is one new file and one line.

A system has a second file, such as `system/linux_start.hpp`, for programs without a C library. It
says where they begin and end. Only `start.hpp` reads it.

Where Headstart knows neither, `system/unknown.hpp` steps in: threads wait by looking again, and
there are no files. So atomics and locks compile everywhere, for example in firmware.

## What a system offers

These functions are in `detail::system`, the same for each system, and none of them is constexpr:

| Function | Linux | Windows | macOS |
|---|---|---|---|
| `end_program` | `exit` | `exit` | `exit` |
| `read_some`, `write_some`, `open_file`, `close_file`, `move_to` | `read`, `write`, `openat`, … | `ReadFile`, … | libSystem |
| `facts_of`, `remove_name`, `rename_file`, `make_folder`, `next_name` | `statx`, `getdents64`, … | `GetFileInformationByHandle`, … | libSystem |
| `get_pages`, `give_pages_back` | `mmap` | `VirtualAlloc` | libSystem |
| `time_now` | `clock_gettime` | `QueryPerformanceCounter`, … | libSystem |
| `random_bytes` | `getrandom` | `ProcessPrng` | `getentropy` |
| `wait_while`, `wake` | `futex` | `WaitOnAddress`, … | `__ulock_wait`, … |
| `give_way`, `count_processors` | `sched_yield`, … | `SwitchToThread`, … | libSystem |

A thread that only sleeps waits at a place that nobody else knows, until its time is over. Threads
themselves are in `system/unix_threads.hpp` and `system/windows_threads.hpp`, because every Unix
begins and joins them in the same way.

What can fail gives an `answer`: a number that isn't negative, or an error. It is no `expected`,
because each lock would have to read that header, too. Names of files are UTF-8 everywhere, and the
file for Windows turns them into UTF-16. A program that finds a mistake of its own stops with
`HEADSTART_ABORT`, which needs no system.

**With a C library or without:** on Linux a call goes to the kernel directly in both cases, but for
four things that belong to the C library:

- **the end of the program**, because the library has to write what is left in its buffers;
- **the standard output**, because what `printf` of the library has written before has to come out
  first;
- **threads**, because one that the library doesn't know can't use it;
- **the clock**, because the library reads it without a call of the kernel: 23 ns and not 520.

These are called by their symbols, such as `exit`, `puts`, `pthread_create` and `clock_gettime`,
under names of ours, because the program may have included the headers of the library. `start.hpp`
defines the same symbols for a program without a C library. So no code asks which kind of program it
is in, and files that were compiled with and without `-ffreestanding` can be linked together.

## The world of a program

`world` is an abstract class. Its functions are virtual, and constexpr from C++20 on. A program that
takes everything from it can run while it compiles:

```text
constexpr int greet(hs::world &w) {
  hs::println(w.output(), "Hello {}!", w.argument(1));
  return 0;
}

int main(int count, char **values) { return hs::run(greet, count, values); }

static_assert([] {
  hs::pretend_world w({"greet", "Ada"});
  return greet(w) == 0 && w.written() == "Hello Ada!\n";
}());
```

- **`w.output()`, `w.input()` and `w.errors()`** are of the type `FILE`, which knows its world. So
  every function of std that takes a `FILE *` works with each world, and needs no new form.
- **Functions of std without such a parameter** get a second form that takes a world first:
  `fopen(w, name, mode)`, `filesystem::exists(w, path)`, `w.now<steady_clock>()`.
- **The usual form** of these, such as `filesystem::exists(path)` or `print("x")`, uses the real
  world and isn't constexpr. An empty world for constants would be wrong there in two ways. A global
  variable would begin with the answer of that world, because a compiler makes a constant of all
  that can be one. And in `good ? print("yes") : print("no")` clang calls both when both could run
  in a constant. `print(stdout, "x")` can be constexpr: `stdout` isn't a constant, so clang calls
  only the right one.
- **A `pretend_world`** has files in memory, a clock that only `sleep_for` moves, and random numbers
  from a seed, so a test gives the same result each time. It also works when the program runs.

## Threads in a constant

A constant has one thread. Everything that a thread does with others keeps its state in the object
itself, and that is enough to run most programs:

- **`thread(f, args...)`** runs `f` at once, and `join()` finds it done.
- **`atomic`** is a plain value, and each `mutex`, `semaphore`, `latch` and `barrier` is a counter,
  as it is when the program runs. There it also asks the system when it has to wait.
- **To wait for something that hasn't happened** is an error of the compiler, which says who waits
  for what. No other thread could end that wait. So a producer has to start before its consumer, and
  a program that needs two threads at the same time doesn't work in a constant.

## Text that stays

What a constant has allocated must be gone at its end. `keep(function)` calls a function twice, for
the length and for the content of a string or vector, and gives an array that stays:

```text
constexpr auto table = hs::keep([] { return hs::format("{:>8}", 42); });
```

## How it is tested

- Each function of the upper layers runs with a `pretend_world`, in a constant and when the program
  runs, through the same test.
- `real_world` and `pretend_world` get the same sequence of random calls, and have to give the same
  answers, but for times and random numbers.
- A mock of `world` checks what happens when a call fails in the middle.
- Programs without a C library run on each system. One of their files includes `start.hpp`, and
  they are linked with `-nostdlib -static`.
- Waits are tested by many threads that count together, with ThreadSanitizer, too.
