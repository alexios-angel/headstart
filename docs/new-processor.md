# A new processor

Headstart's general code runs on every processor that GCC or clang can build for. One file of about
50 lines teaches it the rest, if the processor runs Linux. This page goes through that file piece by
piece, and there is a test for each. You don't need such a machine, only a compiler for it and QEMU.

| | Without the file | With it |
|---|---|---|
| A thread that waits for another one | looks again and again, and keeps a processor busy | sleeps |
| A wait with an end, as in `try_lock_for()` | lasts for a time that has nothing to do with a clock | ends in time |
| A program without a C library | isn't possible | includes `headstart/start.hpp` |

The examples are for 64-bit RISC-V. Write the names of your processor instead. This shows the whole
commits for RISC-V, IBM Z, PowerPC, and for x86 and ARM with 32 bits:

```sh
git log -p --grep 'arch: ask Linux on'
```

## Before you begin

A few processors need more than this file: see [what doesn't work yet](#what-doesnt-work-yet).

`sudo apt install g++-riscv64-linux-gnu qemu-user` gets the compiler and QEMU on Ubuntu. Four
documents have everything that you will look up. Don't write a number or a register from memory: a
wrong one often works for a while.

- `man 2 syscall` says how a program asks Linux for something on each processor.
- The ABI of the processor for ELF, or psABI, says what is on the stack when a program begins, and
  what a function may expect when it is called.
- Its chapter about thread-local storage says where such variables are. For older processors that is
  in [ELF Handling For Thread-Local Storage](https://www.akkadia.org/drepper/tls.pdf).
- The manual of GCC has the [letters](https://gcc.gnu.org/onlinedocs/gcc/Machine-Constraints.html)
  that choose a register for a line of assembler.

## 1. Two files

Copy `include/headstart/arch/riscv64.hpp`, the plainest one, and give it the name of your processor.
Change the name in its first two lines, the comment that says where the numbers are from, and the
condition `#if defined(__riscv) && __riscv_xlen == 64`. This shows what a compiler defines:

```sh
riscv64-linux-gnu-g++ -dM -E -xc++ /dev/null | sort
```

Then add your file to the list in `include/headstart/detail/processor.hpp`. No other header changes.
If yours seems to need it, open an issue first: then something is wrong with the shared part.

## 2. How to ask Linux

**`calls`** begins with the numbers of 21 calls, always in this order. Your compiler's headers know
them:

```sh
for call in read write openat close lseek statx getdents64 mkdirat unlinkat renameat2 \
    mmap mprotect munmap clock_gettime getrandom futex clone exit exit_group sched_yield \
    sched_getaffinity; do
  printf '#include <asm/unistd.h>\n__NR_%s, // %s\n' $call $call
done | riscv64-linux-gnu-g++ -E -P -C -xc++ - | grep '^[0-9(]'
```

A processor with 32 bits has other calls for large files and for times after 2038. There take
`_llseek`, `mmap2`, `clock_gettime64` and `futex_time64`.

The last number is no call but the flag `O_LARGEFILE` from `<asm/fcntl.h>`, or 0 with 64 bits.

**`system_call`** puts the number and six arguments into registers, and gives back what Linux
answers. The two tables under "Architecture calling conventions" in `man 2 syscall` have the
instruction and the registers.

- Linux answers with -4095 to -1 if something went wrong. On PowerPC and some others it gives a
  positive number and says in another register that it is an error. Give back the negative number
  there, as `arch/ppc64le.hpp` does.
- The last line names what else changes. `"memory"` is always among it, because Linux reads and
  writes what the arguments point to. A register with an argument can't be named there. If Linux
  changes it, write `"+r"` where the others have `"r"`.
- The documentation of Linux says for some processors which registers it changes, such as
  [PowerPC](https://docs.kernel.org/arch/powerpc/syscall64-abi.html). If you find nothing, name all
  that a function may change.

**`relax`** runs in a loop that waits for another thread. The processor's manual may have an
instruction for that, with a name like `pause` or `yield`. If it has none, an empty line of
assembler is enough: `__asm__ volatile("")`.

**Try it.** Replace all from `thread_gap` to the end of `HEADSTART_CLONE` with this line for now:

```c++
#define HEADSTART_ENTRY(function) ""
```

These tests have a C library, so they don't need the rest yet. They compare each number with the one
in the headers of that library, and let threads sleep and wake each other:

```sh
for area in systems/system threads/latch; do
  riscv64-linux-gnu-g++ -std=c++17 -static -pthread -DHEADSTART_GOOGLETEST=0 -Iinclude -Itests \
    $(grep -L '^// refused' tests/$area/*.cpp) tests/main.cpp -o program
  timeout 60 qemu-riscv64 ./program; echo "$area: $?"
done
```

## 3. How a program and a thread begin

Put the four things back that you have just taken out.

**`thread_gap`** says where thread-local variables are, seen from the register that points to them.

| The variables are | `thread_gap` | For example |
|---|---|---|
| below the pointer | -1 | x86-64, IBM Z |
| above it, with nothing in between | 0 | RISC-V |
| above it, with a gap | the bytes in between | 16 on arm64 |

**`set_thread_pointer`** writes an address into that register. Some ABIs want the pointer some way
behind the start of the variables, such as PowerPC with 0x7000 bytes. Add that here, and
`thread_gap` is 0.

**`HEADSTART_ENTRY`** has the first instructions of a program. Linux jumps to them, and the stack
pointer points to the number of arguments. There is no caller, so nothing is as a function expects
it. The instructions have to

1. put the stack pointer, as it is now, into the register of a first argument,
2. make the stack as the ABI wants it for a call: with the right alignment, and with the bytes that
   the called function may use, 160 on IBM Z and 32 on PowerPC,
3. write 0 where the address of the caller would be, so that a debugger knows where to stop,
4. set the registers that the ABI gives a meaning in the whole program, such as `gp` on RISC-V and
   `r2` on PowerPC, and
5. go to `function`, which never comes back.

**`HEADSTART_CLONE`** begins a thread. It is the body of a function that calls `clone`, and only in
the old thread it goes back to its caller. The new one runs on into `HEADSTART_ENTRY`, like a
program that has just begun: it has a stack of its own and no caller. The five arguments are where
the ABI has those of any function: the flags, the stack, the number of the call, and twice the same
address. The instructions have to

1. put the number and the arguments where Linux wants them. That is where most of them are already.
   `man 2 clone` has the order for each processor, under "C library/kernel differences". What it
   calls `parent_tid` isn't looked at here, and `child_tid` and `tls` are the address that comes
   twice, so it doesn't matter which one is first,
2. ask Linux, and make the number of an error negative as above, and
3. go back if the answer isn't 0.

**Try it.** Small programs without any library show whether that is right:

```sh
for file in tests/systems/start/alone/*.cpp; do
  riscv64-linux-gnu-g++ -std=c++17 -O2 -ffreestanding -nostdinc -nostdinc++ -fno-exceptions \
    -fno-rtti -nostdlib -static -Iinclude -Itests $file -o program
  timeout 60 qemu-riscv64 ./program; echo "$file: $?"
done
```

A processor with 32 bits has no instruction that divides numbers of 64 bits. Compilers call a
function for that, which is in a library of their own. So add `-lgcc` behind `$file` there, as GCC's
manual recommends for `-nostdlib`.

Does the linker still miss a function? Then compilers for your processor expect more of a C library
than others do. Write it into a second file, which `start.hpp` includes, as `arch/i386_start.hpp`
and `arch/armv7_start.hpp` do.

## When something fails

Each of these mistakes was made on purpose in the file for RISC-V.

| What was wrong | What the tests said |
|---|---|
| a number in `calls` | `systems/system` names it: `calls.statx, __NR_statx doesn't hold`. The small programs notice most of them, too |
| an argument in the wrong register | all small programs end with 133 |
| no `"memory"` | `systems/system` finds old values, such as `open.size, 4 doesn't hold`, or doesn't end |
| `relax` with an instruction that doesn't exist | only `threads/latch` and the other locks notice: 132 |
| the wrong `thread_gap` | only `wide_variables.cpp` notices, and says which values are wrong |
| `set_thread_pointer` does nothing | only `wide_variables.cpp` notices: 139 |
| `HEADSTART_ENTRY` hands over no stack pointer, or doesn't set `gp` | nearly all small programs end with 139 |

A number above 128 is 128 and the signal that ended the program: 132 for an instruction that doesn't
exist, 133 for an error that Headstart has found itself, and 139 for an address that isn't the
program's. 124 comes from `timeout`.

To look closer, start `qemu-riscv64 -g 1234 ./program` and connect `gdb-multiarch` to it with
`target remote :1234`.

## 4. The whole library

`./check --list` may have a job for your processor already. If not, add one in `check`: its name,
how the name of the compiler begins, and how the name of QEMU ends.

```python
    cross("riscv64", "riscv64-linux-gnu", "riscv64"),
```

`./check --job riscv64` then builds and runs all tests, the small programs too. On a busy machine
with 8 processors that took twelve minutes. Try the small programs with `-O0`, `-O1`, `-O3` and
`-Os`, too, and with `clang++ --target=riscv64-linux-gnu -fuse-ld=lld`: each compiler reads the
lines of assembler in its own way.

## 5. Hand it in

- One commit has the new file, its line in `detail/processor.hpp`, the job, and a row in the table
  of [the release notes](release-notes.md).
- The row says how it was tried, in one of these words: *ran for real* on such a processor, *ran in
  QEMU*, or *only linked*. QEMU doesn't show every mistake in the order of what threads see.
- The file has at most 60 lines.

## What doesn't work yet

- **Alpha, MIPS, PA-RISC, SPARC and Xtensa.** Linux gives some errors and flags other numbers there
  than everywhere else. On MIPS `ETIMEDOUT` is 145 and not 110, for example. `system/linux.hpp` has
  only one set of numbers, so it has to change first.
- **Another system than Linux.** It has a file in `system/` instead, and there is no page like this
  one for it yet.
