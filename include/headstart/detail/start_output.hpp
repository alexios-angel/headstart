#ifndef HEADSTART_DETAIL_START_OUTPUT_HPP
#define HEADSTART_DETAIL_START_OUTPUT_HPP

#include "start_blocks.hpp"
#include "target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a program without a C library writes. Nothing waits in a buffer, so
/// nothing is lost if the program ends early.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// Writes all of it, with as many calls as the system needs. Says whether it
/// did.
inline bool write_all(system::file to, const char *text, size_t size) {
  while (size != 0) {
    const system::answer done = system::write_some(to, text, size);
    if (done.value <= 0) {
      return false;
    }
    text += done.value;
    size -= static_cast<size_t>(done.value);
  }
  return true;
}
/// Writes a text and a new line. If it isn't long that is one call, so the
/// lines of two threads don't mix.
inline bool write_line(system::file to, const char *text) {
  const size_t size = start::length(text);
  char line[512];
  if (size >= sizeof(line)) {
    return start::write_all(to, text, size) && start::write_all(to, "\n", 1);
  }
  start::copy(line, text, size);
  line[size] = '\n';
  return start::write_all(to, line, size + 1);
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
