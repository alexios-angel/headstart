#ifndef HEADSTART_TESTS_ALONE_HPP
#define HEADSTART_TESTS_ALONE_HPP

/// \file
/// Each file in this folder is a program without a C library. It says what is
/// wrong, and ends with 0 if nothing is.

#include <headstart/start.hpp>

namespace alone {

namespace sys = headstart::detail::system;
using headstart::size_t;

inline int wrong = 0;
inline void say(const char *text) {
  sys::write_some(sys::standard_file(2), text, strlen(text));
}
inline void check(bool good, const char *text) {
  if (!good) {
    alone::say(text);
    alone::say(" doesn't hold\n");
    ++wrong;
  }
}
/// Gives the same number, but needs 70000 bytes of the stack for each call.
/// That is more than a page, and Windows makes a stack larger page by page.
__attribute__((__noinline__)) inline int deep(int calls) {
  volatile char large[70000];
  large[0] = 1;
  large[69999] = 0;
  return calls == 0 ? large[69999] : alone::deep(calls - 1) + large[0];
}
/// The same value, but the compiler knows nothing about it.
template <class T> T hidden(T value) {
  __asm__ volatile("" : "+r"(value) : : "memory");
  return value;
}
/// Whether a variable of this thread begins at a multiple of a number. Windows
/// makes these variables itself, and Wine 9 doesn't look at what they need.
template <class T> bool begins_at(const T &variable, size_t multiple) {
#ifdef _WIN32
  static_cast<void>(variable);
  return multiple != 0;
#else
  return reinterpret_cast<size_t>(alone::hidden(&variable)) % multiple == 0;
#endif
}

/// Sleeps at a place that nobody else knows, so nobody wakes it.
inline void sleep_for(long long nanoseconds) {
  const int never = 0;
  while (sys::wait_while(&never, 0, nanoseconds)) {
  }
}

} // namespace alone

#define CHECK(...) alone::check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)

#endif
