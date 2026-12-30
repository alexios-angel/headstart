#ifndef HEADSTART_DETAIL_CHARS_FORMAT_HPP
#define HEADSTART_DETAIL_CHARS_FORMAT_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The forms that the text of a floating-point number can have.

namespace headstart {
inline namespace HEADSTART_ABI {

/// How to_chars() writes a floating-point number, and what from_chars() takes:
/// 1.5e+01, 15, 1.ep+3 without its "0x", or one of the first two.
enum class chars_format {
  scientific = 1,
  fixed = 2,
  hex = 4,
  general = 3, // both of the first two
};

[[nodiscard]] constexpr chars_format operator|(chars_format a,
                                               chars_format b) noexcept {
  return static_cast<chars_format>(static_cast<unsigned>(a) |
                                   static_cast<unsigned>(b));
}
[[nodiscard]] constexpr chars_format operator&(chars_format a,
                                               chars_format b) noexcept {
  return static_cast<chars_format>(static_cast<unsigned>(a) &
                                   static_cast<unsigned>(b));
}
[[nodiscard]] constexpr chars_format operator^(chars_format a,
                                               chars_format b) noexcept {
  return static_cast<chars_format>(static_cast<unsigned>(a) ^
                                   static_cast<unsigned>(b));
}
[[nodiscard]] constexpr chars_format operator~(chars_format a) noexcept {
  return static_cast<chars_format>(~static_cast<unsigned>(a));
}
// An assignment to an enum makes clang look at all built-in operators. As
// templates these make it do so only where they are used.
template <class T, enable_if_t<is_same_v<T, chars_format>, int> = 0>
constexpr T &operator|=(T &a, type_identity_t<T> b) noexcept {
  return a = a | b;
}
template <class T, enable_if_t<is_same_v<T, chars_format>, int> = 0>
constexpr T &operator&=(T &a, type_identity_t<T> b) noexcept {
  return a = a & b;
}
template <class T, enable_if_t<is_same_v<T, chars_format>, int> = 0>
constexpr T &operator^=(T &a, type_identity_t<T> b) noexcept {
  return a = a ^ b;
}

namespace detail {
/// That of a to_chars() that was told none: the shorter one of the first two.
inline constexpr auto no_format = static_cast<chars_format>(0);
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
