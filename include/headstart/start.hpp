#ifndef HEADSTART_START_HPP
#define HEADSTART_START_HPP

#include "arch/arm64_atomics.hpp"
#include "arch/armv7_start.hpp"
#include "arch/i386_start.hpp"
#include "cstdio.hpp"
#include "detail/format_output.hpp"
#include "detail/scratch.hpp"
#include "detail/start_blocks.hpp"
#include "detail/start_memory.hpp"
#include "detail/start_output.hpp"
#include "detail/start_steps.hpp"
#include "system/linux_start.hpp"
#include "system/linux_threads.hpp"
#include "system/macos_start.hpp"
#include "system/windows_start.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// For a program without a C library: where it begins, and what compilers
/// expect such a library to have. One file of the program includes this, and
/// it is linked with `-nostdlib`. No other header includes it.
///
/// On macOS each program has the library of the system, and that one has most
/// of this.

/// One of each is enough for a program. If a compiler puts one into its caller,
/// it also warns about ways through it that are never taken there.
#define HEADSTART_ONCE HEADSTART_KEPT __attribute__((__noinline__))

#ifndef HEADSTART_SYSTEM_HAS_C
extern "C" {
HEADSTART_ONCE void *memcpy(void *to, const void *from,
                            headstart::size_t size) noexcept {
  headstart::detail::start::copy(static_cast<char *>(to),
                                 static_cast<const char *>(from), size);
  return to;
}
HEADSTART_ONCE void *memmove(void *to, const void *from,
                             headstart::size_t size) noexcept {
  return memcpy(to, from, size);
}
HEADSTART_ONCE void *memset(void *to, int value,
                            headstart::size_t size) noexcept {
  headstart::detail::start::fill(static_cast<char *>(to),
                                 static_cast<unsigned char>(value), size);
  return to;
}
HEADSTART_ONCE int memcmp(const void *a, const void *b,
                          headstart::size_t size) noexcept {
  return headstart::detail::start::compare(static_cast<const char *>(a),
                                           static_cast<const char *>(b), size);
}
// Without -ffreestanding compilers make calls of these two, too.
HEADSTART_ONCE int bcmp(const void *a, const void *b,
                        headstart::size_t size) noexcept {
  return memcmp(a, b, size);
}
HEADSTART_ONCE headstart::size_t strlen(const char *text) noexcept {
  return headstart::detail::start::length(text);
}

/// Has a function called at the end of the program, the last one first.
HEADSTART_KEPT int atexit(void (*run)()) noexcept {
  const auto call = [](void *with) { reinterpret_cast<void (*)()>(with)(); };
  return headstart::detail::start::at_the_end.add(
             {call, reinterpret_cast<void *>(run)})
             ? 0
             : -1;
}
[[noreturn]] HEADSTART_KEPT void abort() noexcept { HEADSTART_ABORT("abort"); }
}

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

// The names that compilers have for what follows. The first one is called for
// each variable with a destructor.
int add_ending(void (*)(void *), void *, void *) __asm__("__cxa_atexit");
HEADSTART_KEPT void *this_program __asm__("__dso_handle");
// <cstring> has two functions with this name.
const void *find_byte(const void *, int, size_t) __asm__("memchr");
int count_ones(unsigned long long bits) __asm__("__popcountdi2");
int count_zeros(unsigned long long bits) __asm__("__clzdi2");
int count_last_zeros(unsigned long long bits) __asm__("__ctzdi2");

HEADSTART_KEPT int add_ending(void (*run)(void *), void *with, void *) {
  return at_the_end.add({run, with}) ? 0 : -1;
}
HEADSTART_ONCE const void *find_byte(const void *from, int value, size_t size) {
  return start::find(static_cast<const char *>(from),
                     static_cast<unsigned char>(value), size);
}
HEADSTART_KEPT int count_ones(unsigned long long bits) {
  int ones = 0;
  for (; bits != 0; bits &= bits - 1) {
    ++ones;
  }
  return ones;
}
/// The zeros in front of the first one. There is at least one.
HEADSTART_KEPT int count_zeros(unsigned long long bits) {
  unsigned zeros = 63;
  for (unsigned half = 32; half != 0; half /= 2) {
    if (bits >> half != 0) {
      bits >>= half;
      zeros -= half;
    }
  }
  return static_cast<int>(zeros);
}
HEADSTART_KEPT int count_last_zeros(unsigned long long bits) {
  return 63 - start::count_zeros(bits & (0 - bits));
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

[[noreturn]] void broken_stack() HEADSTART_FROM_C(__stack_chk_fail);
[[noreturn]] void no_body() HEADSTART_FROM_C(__cxa_pure_virtual);
[[noreturn]] HEADSTART_KEPT void broken_stack() {
  HEADSTART_ABORT("something wrote behind an array on the stack");
}
[[noreturn]] HEADSTART_KEPT void no_body() {
  HEADSTART_ABORT("a function without a body was called");
}

#ifndef _MSC_VER // Compilers have other functions for that there.
/// What compilers put beside a variable in a function that is made when
/// somebody first comes by. The first of its bytes isn't 0 as soon as that is
/// done. 32-bit ARM has four bytes for it, and other processors have more.
enum late_variable : int {
  is_made = HEADSTART_BIG_ENDIAN != 0 ? 0x1000000 : 1,
  is_begun = 0x10000,
  is_awaited = 0x20000, // It is begun, and others wait for it.
};
int begin_variable(int &) HEADSTART_FROM_C(__cxa_guard_acquire);
void end_variable(int &) HEADSTART_FROM_C(__cxa_guard_release);

/// Puts a word there if the other one is there, or says which one it is.
inline bool replace(int &one, int &old, int by) {
  return __atomic_compare_exchange_n(&one, &old, by, false, __ATOMIC_ACQUIRE,
                                     __ATOMIC_ACQUIRE);
}
/// Says 1 if this thread has to make it. All others wait until it is there.
HEADSTART_KEPT int begin_variable(int &one) {
  for (int now = 0; !start::replace(one, now, is_begun); now = 0) {
    if (now == is_made) {
      return 0;
    }
    if (now == is_awaited || start::replace(one, now, is_awaited)) {
      system::wait_while(&one, is_awaited, -1);
    }
  }
  return 1;
}
HEADSTART_KEPT void end_variable(int &one) {
  if (__atomic_exchange_n(&one, is_made, __ATOMIC_RELEASE) == is_awaited) {
    system::wake(&one, true);
  }
}
#endif

} // namespace detail::start

HEADSTART_ONCE int puts(const char *text) {
  const detail::system::file output = detail::system::standard_file(1);
  detail::start::output_lock.lock();
  const bool good = detail::start::write_line(output, text);
  detail::start::output_lock.unlock();
  return good ? 0 : -1;
}

namespace detail {
namespace start {
/// A stream is the number of its file here, and a program that reads <stdio.h>
/// gets these two as stdout and stderr.
inline int file_numbers[] = {0, 1, 2};
#ifdef __APPLE__
extern void *error_stream HEADSTART_FROM_C(__stderrp);
#else
extern void *error_stream HEADSTART_FROM_C(stderr);
#endif
} // namespace start

/// Says how many elements were written whole.
HEADSTART_ONCE size_t fwrite(const void *from, size_t size, size_t count,
                             c_stream *to) {
  const int number = *reinterpret_cast<int *>(to);
  start::output_lock.lock();
  const size_t written =
      start::write_all(system::standard_file(number),
                       static_cast<const char *>(from), size * count);
  start::output_lock.unlock();
  return size == 0 ? 0 : written / size;
}
#ifdef _WIN32
HEADSTART_KEPT c_stream *find_stream(unsigned number) {
  return reinterpret_cast<c_stream *>(&start::file_numbers[number]);
}
#else
HEADSTART_KEPT void *output_stream = &start::file_numbers[1];
HEADSTART_KEPT void *start::error_stream = &start::file_numbers[2];
#endif
#ifndef HEADSTART_SYSTEM_HAS_C
/// Each thread has its own errno.
HEADSTART_KEPT int *c_error() {
  static thread_local int number = 0;
  return &number;
}
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart
#undef HEADSTART_ONCE
#undef HEADSTART_KEPT
#undef HEADSTART_UNGUARDED

// None of these may be inline. The compiler calls them for `new` and `delete`.
// GCC shouldn't put the last four into their callers, either: there it would
// warn of the place in front of a block, which only the heap knows.
namespace std {
struct nothrow_t;
enum class align_val_t : decltype(sizeof(0));
} // namespace std

#define HEADSTART_NEW_AND_DELETE(sign)                                         \
  void *operator new sign(decltype(sizeof(0)) size) {                          \
    return headstart::detail::start::need(                                     \
        headstart::detail::start::program_memory.get(size));                   \
  }                                                                            \
  void *operator new sign(decltype(sizeof(0)) size,                            \
                          const std::nothrow_t &) noexcept {                   \
    return headstart::detail::start::program_memory.get(size);                 \
  }                                                                            \
  void *operator new sign(decltype(sizeof(0)) size,                            \
                          std::align_val_t alignment) {                        \
    return headstart::detail::start::need(                                     \
        headstart::detail::start::program_memory.get_aligned(                  \
            size, static_cast<decltype(sizeof(0))>(alignment)));               \
  }                                                                            \
  void *operator new sign(decltype(sizeof(0)) size,                            \
                          std::align_val_t alignment,                          \
                          const std::nothrow_t &) noexcept {                   \
    return headstart::detail::start::program_memory.get_aligned(               \
        size, static_cast<decltype(sizeof(0))>(alignment));                    \
  }                                                                            \
  HEADSTART_NEVER_INLINE void operator delete sign(void *place) noexcept {     \
    headstart::detail::start::program_memory.give_back(place);                 \
  }                                                                            \
  HEADSTART_NEVER_INLINE void operator delete sign(                            \
      void *place, decltype(sizeof(0))) noexcept {                             \
    headstart::detail::start::program_memory.give_back(place);                 \
  }                                                                            \
  HEADSTART_NEVER_INLINE void operator delete sign(                            \
      void *place, std::align_val_t) noexcept {                                \
    headstart::detail::start::program_memory.give_back_aligned(place);         \
  }                                                                            \
  HEADSTART_NEVER_INLINE void operator delete sign(                            \
      void *place, decltype(sizeof(0)), std::align_val_t) noexcept {           \
    headstart::detail::start::program_memory.give_back_aligned(place);         \
  }
// NOLINTBEGIN(misc-definitions-in-headers): one file of a program has them.
HEADSTART_NEW_AND_DELETE()
HEADSTART_NEW_AND_DELETE([])
// NOLINTEND(misc-definitions-in-headers)
#undef HEADSTART_NEW_AND_DELETE

#endif
