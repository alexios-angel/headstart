#ifndef HEADSTART_DETAIL_SYSTEM_TYPES_HPP
#define HEADSTART_DETAIL_SYSTEM_TYPES_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What all systems say in the same words.

namespace headstart {
inline namespace HEADSTART_ABI {

enum class errc : int;

namespace detail::system {

/// What a system answers: a number that isn't negative, or an error. It is no
/// `expected`, because each lock would have to read that header.
struct answer {
  constexpr answer(long long number) noexcept : value(number) {}
  [[nodiscard]] constexpr bool failed() const noexcept { return value < 0; }
  [[nodiscard]] constexpr errc error() const noexcept {
    return static_cast<errc>(failed() ? -value : 0);
  }
  long long value;
};

using path = const char *; // in UTF-8

/// What a file is opened for,
enum purpose : unsigned { to_read, to_write, to_change };
/// and how it is then: as it was, empty, or with its end as the place to write.
/// The last two make a file if there is none, and `as_new` has to make it.
enum opened : unsigned { as_it_was, as_empty, at_its_end, as_new };

/// What is known about a file. The mode has the bits of POSIX: what kind of
/// file it is, and who may use it. Two names with the same number and device
/// are one file. The time is in nanoseconds since 1970.
struct file_facts {
  unsigned mode;
  unsigned links;
  unsigned long long number;
  long long device;
  long long size;
  long long changed;
};

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
