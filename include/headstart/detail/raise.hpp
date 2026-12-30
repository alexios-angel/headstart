#ifndef HEADSTART_DETAIL_RAISE_HPP
#define HEADSTART_DETAIL_RAISE_HPP

#include "../exception.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How Headstart reports what went wrong: with an exception, or by ending the
/// program where there are none.

/// HEADSTART_EXPECT(condition, text) looks at a precondition, but only in a
/// program with HEADSTART_CHECKS=1.
#if HEADSTART_CHECKS
#define HEADSTART_EXPECT(condition, text)                                      \
  ((condition) ? static_cast<void>(0) : headstart::detail::fail(text))
#else
#define HEADSTART_EXPECT(condition, text) static_cast<void>(0)
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

[[noreturn]] HEADSTART_COLD inline void
fail([[maybe_unused]] const char *text) noexcept {
  HEADSTART_ABORT(text);
}

/// Throws an E. A function of its own keeps the code around the call small. In
/// a constant the compiler names it, with its arguments, as the reason of the
/// error.
template <class E, class... Args>
[[noreturn]] HEADSTART_COLD HEADSTART_CONSTEXPR_THROW void
raise([[maybe_unused]] Args... args) {
#if HEADSTART_EXCEPTIONS
  throw E(static_cast<Args &&>(args)...);
#else
  detail::fail("an exception in a program without exceptions");
#endif
}

} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
