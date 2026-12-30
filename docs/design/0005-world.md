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
| `system/NAME.hpp` | one system: the functions below, and nothing of std | 150 lines at most |
| `world.hpp` | `world`, `real_world`, `pretend_world` | |
| `cstdio.hpp`, `print.hpp`, `filesystem.hpp`, `chrono.hpp`, … | names and behaviour of std | |

Only `detail/target.hpp` chooses a file of the first two layers. No other header asks which system
or processor it is for, so a new system is one new file and one line.

## What a system offers

These functions are in `detail::system`, the same for each system, and none of them is constexpr:

| Function | Linux | Windows | macOS |
|---|---|---|---|
| `end_program`, `stop_now` | `exit_group`, a trap | `ExitProcess` | `exit`, `abort` |
| `read_some`, `write_some`, `open_file`, `close_file`, `move_to` | the calls of these names | `ReadFile`, … | libSystem |
| `facts_of`, `remove_name`, `rename_file`, `make_folder`, `next_name` | `newfstatat`, `getdents64`, … | `GetFileAttributesExW`, … | libSystem |
| `get_pages`, `give_pages_back` | `mmap` | `VirtualAlloc` | libSystem |
| `time_now`, `sleep_for` | `clock_gettime`, `clock_nanosleep` | `QueryPerformanceCounter`, … | libSystem |
| `random_bytes` | `getrandom` | `ProcessPrng` | `getentropy` |
| `wait_while`, `wake_one`, `wake_all` | `futex` | `WaitOnAddress`, … | `__ulock_wait`, … |
| `start_thread`, `join_thread`, `give_way`, `count_processors` | below | `CreateThread`, … | `pthread_create` |

What can fail gives an `expected<value, errc>`. Names of files are UTF-8 everywhere, and the file
for Windows turns them into UTF-16.

**With a C library or without:** on Linux a call goes to the kernel directly in both cases, but not
these two. `end_program` has to run what the C library wants to do at the end, and a thread that the
C library doesn't know can't use it. So a hosted program uses `exit` and `pthread_create`, and a
freestanding one the kernel. Such functions are declared under a name of ours that is bound to the
symbol, because the program may have included the header of the C library, too.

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
- **The usual form**, such as `filesystem::exists(path)` or `print("x")`, uses the real world when
  the program runs. In a constant it uses an empty one: no files, no arguments, time 0, and what is
  written goes nowhere. `detail::in_usual_world(act)` chooses, so each such function is one line.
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
- A program without a C library runs on each system, see `HEADSTART_START` in `start.hpp`.
- Waits are tested by many threads that count together, with ThreadSanitizer, too.
