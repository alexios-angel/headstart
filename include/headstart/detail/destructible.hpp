#ifndef HEADSTART_DETAIL_DESTRUCTIBLE_HPP
#define HEADSTART_DETAIL_DESTRUCTIBLE_HPP

#include "decay.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

#if HEADSTART_HAS_BUILTIN(__is_nothrow_destructible) || HEADSTART_MSVC
template <class T>
inline constexpr bool is_destructible_v = __is_destructible(T);
template <class T>
inline constexpr bool is_nothrow_destructible_v = __is_nothrow_destructible(T);
#else
namespace detail {
template <class T, class = void> struct destroys {
  static constexpr bool can = false;
  static constexpr bool nothrow = false;
};
template <class T> struct destroys<T, decltype(declval<T &>().~T())> {
  static constexpr bool can = true;
  static constexpr bool nothrow = noexcept(declval<T &>().~T());
};

template <class T> struct destroys<T[], void> {
  static constexpr bool can = false;
  static constexpr bool nothrow = false;
};
template <class T, size_t N> struct destroys<T[N], void> : destroys<T> {};
} // namespace detail
template <class T>
inline constexpr bool is_destructible_v =
    is_reference_v<T> || detail::destroys<remove_reference_t<T>>::can;
template <class T>
inline constexpr bool is_nothrow_destructible_v =
    is_reference_v<T> || detail::destroys<remove_reference_t<T>>::nothrow;
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
