#ifndef HEADSTART_DETAIL_PREDICATES_HPP
#define HEADSTART_DETAIL_PREDICATES_HPP

#include "arithmetic.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an algorithm compares with when its caller doesn't say it.

namespace headstart {
inline namespace HEADSTART_ABI {

// Only their names are needed here. <functional> has all of them.
template <class T> struct less;
template <class T> struct greater;

namespace detail {

struct by_equality {
  template <class T, class U> constexpr bool operator()(T &&a, U &&b) const {
    return detail::truth(a == b);
  }
};
struct by_less {
  template <class T, class U> constexpr bool operator()(T &&a, U &&b) const {
    return detail::truth(a < b);
  }
};

/// Whether a function does nothing but compare two numbers with <. Then nobody
/// can tell how often it is asked, or whether it is asked at all.
template <class Compare, class T> inline constexpr bool is_plain_less = false;
template <class T>
inline constexpr bool is_plain_less<by_less, T> = is_integer<T> || is_float<T>;
template <class T>
inline constexpr bool is_plain_less<less<T>, T> = is_plain_less<by_less, T>;
template <class T>
inline constexpr bool is_plain_less<less<void>, T> = is_plain_less<by_less, T>;
/// Whether it does nothing but compare them with < or with >.
template <class Compare, class T>
inline constexpr bool is_plain_order = is_plain_less<Compare, T>;
template <class T>
inline constexpr bool is_plain_order<greater<T>, T> = is_plain_less<by_less, T>;
template <class T>
inline constexpr bool is_plain_order<greater<void>, T> =
    is_plain_less<by_less, T>;

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
