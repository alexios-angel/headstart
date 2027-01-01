#ifndef HEADSTART_CSTDDEF_HPP
#define HEADSTART_CSTDDEF_HPP

#include "detail/arithmetic.hpp"
#include "detail/byte.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Sizes, distances and bytes, as in <cstddef>.

// Visual Studio warns of a second offsetof when its <stddef.h> comes later. Its
// <initializer_list> reads that one, and is as short as a header can be there.
#if HEADSTART_MSVC
#include "detail/initializer_list.hpp"
#endif
#ifndef offsetof
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// A type with the largest alignment that ordinary memory has.
struct max_align_t {
  alignas(long long) long long whole;
  alignas(long double) long double fraction;
#ifdef __i386__
  __extension__ __float128 long_fraction; // as the compilers have it there
#endif
};

/// The byte as a number.
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
[[nodiscard]] constexpr T to_integer(byte value) noexcept {
  return static_cast<T>(value);
}
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
[[nodiscard]] constexpr byte operator<<(byte value, T places) noexcept {
  return static_cast<byte>(static_cast<unsigned>(value) << places);
}
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
[[nodiscard]] constexpr byte operator>>(byte value, T places) noexcept {
  return static_cast<byte>(static_cast<unsigned>(value) >> places);
}
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
constexpr byte &operator<<=(byte &value, T places) noexcept {
  return value = value << places;
}
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
constexpr byte &operator>>=(byte &value, T places) noexcept {
  return value = value >> places;
}
[[nodiscard]] constexpr byte operator|(byte a, byte b) noexcept {
  return static_cast<byte>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}
[[nodiscard]] constexpr byte operator&(byte a, byte b) noexcept {
  return static_cast<byte>(static_cast<unsigned>(a) & static_cast<unsigned>(b));
}
[[nodiscard]] constexpr byte operator^(byte a, byte b) noexcept {
  return static_cast<byte>(static_cast<unsigned>(a) ^ static_cast<unsigned>(b));
}
[[nodiscard]] constexpr byte operator~(byte value) noexcept {
  return static_cast<byte>(~static_cast<unsigned>(value));
}

// For the assignment of an enum clang looks at hundreds of built-in operators.
// As templates these make it do so only where they are used.
template <class T, enable_if_t<is_same_v<T, byte>, int> = 0>
constexpr T &operator|=(T &a, type_identity_t<T> b) noexcept {
  return a = a | b;
}
template <class T, enable_if_t<is_same_v<T, byte>, int> = 0>
constexpr T &operator&=(T &a, type_identity_t<T> b) noexcept {
  return a = a & b;
}
template <class T, enable_if_t<is_same_v<T, byte>, int> = 0>
constexpr T &operator^=(T &a, type_identity_t<T> b) noexcept {
  return a = a ^ b;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
