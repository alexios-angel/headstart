#ifndef HEADSTART_CCTYPE_HPP
#define HEADSTART_CCTYPE_HPP

#include "config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <cctype>: letters, digits and other kinds of ASCII characters.
///
/// Every other number is of no kind, also a negative one. In the C library a
/// `char` below 0 reads outside of a table. There are no locales here: 0xE4 is
/// never a letter.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// Whether a character is one of `count` that begin with `first`.
[[nodiscard]] constexpr bool is_in_row(int c, char first,
                                       unsigned count) noexcept {
  return static_cast<unsigned>(c) - static_cast<unsigned>(first) < count;
}
/// How far a small letter is behind the capital one.
inline constexpr int small_from_capital = 'a' - 'A';
} // namespace detail

[[nodiscard]] constexpr int isdigit(int c) noexcept {
  return detail::is_in_row(c, '0', 10) ? 1 : 0;
}
[[nodiscard]] constexpr int islower(int c) noexcept {
  return detail::is_in_row(c, 'a', 26) ? 1 : 0;
}
[[nodiscard]] constexpr int isupper(int c) noexcept {
  return detail::is_in_row(c, 'A', 26) ? 1 : 0;
}
[[nodiscard]] constexpr int tolower(int c) noexcept {
  return isupper(c) != 0 ? c + detail::small_from_capital : c;
}
[[nodiscard]] constexpr int toupper(int c) noexcept {
  return islower(c) != 0 ? c - detail::small_from_capital : c;
}
[[nodiscard]] constexpr int isalpha(int c) noexcept {
  return islower(tolower(c));
}
[[nodiscard]] constexpr int isalnum(int c) noexcept {
  return isalpha(c) != 0 ? 1 : isdigit(c);
}
/// Digits, and the letters from a to f.
[[nodiscard]] constexpr int isxdigit(int c) noexcept {
  return detail::is_in_row(tolower(c), 'a', 6) ? 1 : isdigit(c);
}
/// Everything that a printer can show, also a space.
[[nodiscard]] constexpr int isprint(int c) noexcept {
  return detail::is_in_row(c, ' ', 95) ? 1 : 0;
}
/// Everything that leaves a mark on paper.
[[nodiscard]] constexpr int isgraph(int c) noexcept {
  return detail::is_in_row(c, '!', 94) ? 1 : 0;
}
/// Marks that are neither letters nor digits.
[[nodiscard]] constexpr int ispunct(int c) noexcept {
  return isalnum(c) != 0 ? 0 : isgraph(c);
}
/// The signs that steer a printer, such as the end of a line.
[[nodiscard]] constexpr int iscntrl(int c) noexcept {
  return c == 127 || detail::is_in_row(c, '\0', 32) ? 1 : 0;
}
/// Spaces, tabs, and the ends of lines and pages.
[[nodiscard]] constexpr int isspace(int c) noexcept {
  return c == ' ' || detail::is_in_row(c, '\t', 5) ? 1 : 0;
}
/// A space or a tab.
[[nodiscard]] constexpr int isblank(int c) noexcept {
  return c == ' ' || c == '\t' ? 1 : 0;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
