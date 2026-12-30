#ifndef HEADSTART_DETAIL_EXCEPTION_HPP
#define HEADSTART_DETAIL_EXCEPTION_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The class from which all exceptions of Headstart are derived. Unlike the one
/// of std it can be used in a constant. The two aren't related, so a program
/// that catches `const std::exception &` needs another line for this one.

namespace headstart {
inline namespace HEADSTART_ABI {

class exception {
public:
  constexpr exception() noexcept = default;
  constexpr exception(const exception &) noexcept = default;
  exception &operator=(const exception &) noexcept = default;
  HEADSTART_CONSTEXPR20 virtual ~exception() = default;
  /// Says what went wrong.
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual const char *
  what() const noexcept {
    return "exception";
  }
};

class HEADSTART_ONE_PER_PROGRAM bad_exception : public exception {
public:
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_exception() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "bad_exception";
  }
};

#if HEADSTART_GCC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wterminate"
#elif defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexceptions"
#elif HEADSTART_MSVC
#pragma warning(push)
#pragma warning(disable : 4297)
#endif
/// Ends the program at once, or calls what std::set_terminate() was given. The
/// runtime of the compiler does this when an exception may not go on.
// NOLINTNEXTLINE(bugprone-exception-escape)
[[noreturn]] inline void terminate() noexcept {
#if HEADSTART_EXCEPTIONS
  throw 0; // NOLINT(bugprone-std-exception-baseclass)
#else
  HEADSTART_ABORT("terminate");
#endif
}
#if HEADSTART_GCC
#pragma GCC diagnostic pop
#elif defined(__clang__)
#pragma clang diagnostic pop
#elif HEADSTART_MSVC
#pragma warning(pop)
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
