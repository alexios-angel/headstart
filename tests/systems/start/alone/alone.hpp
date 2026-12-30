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
/// The same value, but the compiler knows nothing about it.
template <class T> T hidden(T value) {
  __asm__ volatile("" : "+r"(value) : : "memory");
  return value;
}

} // namespace alone

#define CHECK(...) alone::check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)

#endif
