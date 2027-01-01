#ifndef HEADSTART_DETAIL_START_OUTPUT_HPP
#define HEADSTART_DETAIL_START_OUTPUT_HPP

#include "errc.hpp"
#include "format_output.hpp"
#include "start_blocks.hpp"
#include "start_steps.hpp"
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

/// While one thread writes, others wait: the system may take a long text in
/// parts.
inline busy_lock output_lock;

/// Writes all of it, with as many calls as the system needs. Says how much was
/// written. That is less if it fails, and then c_error() has the reason.
inline size_t write_all(system::file to, const char *text, size_t size) {
  constexpr auto try_again =
      static_cast<int>(errc::resource_unavailable_try_again);
  size_t written = 0;
  while (written != size) {
    const long long done =
        system::write_some(to, text + written, size - written).value;
    if (done > 0) {
      written += static_cast<size_t>(done);
    } else if (done == -try_again) {
      // ponytail: it asks again until somebody has read what is in the pipe.
      // poll() would sleep meanwhile.
      system::give_way();
    } else {
      *detail::c_error() = static_cast<int>(-done);
      break;
    }
  }
  return written;
}
/// Writes a text and a new line. If it isn't long that is one call, so the
/// lines of two threads don't mix.
inline bool write_line(system::file to, const char *text) {
  const size_t size = start::length(text);
  char line[512];
  if (size >= sizeof(line)) {
    return start::write_all(to, text, size) == size &&
           start::write_all(to, "\n", 1) == 1;
  }
  start::copy(line, text, size);
  line[size] = '\n';
  return start::write_all(to, line, size + 1) == size + 1;
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
