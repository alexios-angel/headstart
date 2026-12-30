#ifndef HEADSTART_SOURCE_LOCATION_HPP
#define HEADSTART_SOURCE_LOCATION_HPP

#include "detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// A place in the source code. `source_location::current()` as the default
/// argument of a function is the place of the call.
struct source_location {
  constexpr source_location() noexcept = default;

#if HEADSTART_HAS_BUILTIN(__builtin_COLUMN) || HEADSTART_MSVC >= 1926
  [[nodiscard]] static constexpr source_location
  current(unsigned line = __builtin_LINE(),
          unsigned column = __builtin_COLUMN(),
          const char *file = __builtin_FILE(),
          const char *function = __builtin_FUNCTION()) noexcept {
    return {line, column, file, function};
  }
#else
  [[nodiscard]] static constexpr source_location
  current(unsigned line = __builtin_LINE(), unsigned column = 0,
          const char *file = __builtin_FILE(),
          const char *function = __builtin_FUNCTION()) noexcept {
    return {line, column, file, function};
  }
#endif

  [[nodiscard]] constexpr unsigned line() const noexcept { return line_; }
  [[nodiscard]] constexpr unsigned column() const noexcept { return column_; }
  [[nodiscard]] constexpr const char *file_name() const noexcept {
    return file_;
  }
  [[nodiscard]] constexpr const char *function_name() const noexcept {
    return function_;
  }

private:
  constexpr source_location(unsigned line, unsigned column, const char *file,
                            const char *function) noexcept
      : file_(file), function_(function), line_(line), column_(column) {}
  const char *file_ = "";
  const char *function_ = "";
  unsigned line_ = 0;
  unsigned column_ = 0;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
