#ifndef HEADSTART_DETAIL_SWAP_HPP
#define HEADSTART_DETAIL_SWAP_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class T>
inline constexpr bool moves =
    __is_constructible(T, T) &&
    __is_assignable(typename add_reference<T>::lvalue, T);
#if HEADSTART_GCC == 10
template <class T, class U> constexpr bool ask_quietly() {
  if constexpr (__is_assignable(T, U)) {
    return noexcept(declval<T>() = declval<U>());
  } else {
    return false;
  }
}
template <class T, class U>
inline constexpr bool assigns_quietly = detail::ask_quietly<T, U>();
#else
template <class T, class U>
inline constexpr bool assigns_quietly = __is_nothrow_assignable(T, U);
#endif
template <class T, class U>
inline constexpr bool assigns = __is_assignable(T, U);
template <class T>
inline constexpr bool copies = __is_assignable(
    typename add_reference<T>::lvalue, typename add_reference<const T>::lvalue);
} // namespace detail

/// Exchanges two values.
template <class T, class... Never, enable_if_t<detail::moves<T>, int> = 0>
constexpr void swap(T &a, T &b, detail::never<Never>...) noexcept(
    is_nothrow_constructible_v<T, T &&> && detail::assigns_quietly<T &, T &&>) {
  T old(static_cast<T &&>(a));
  a = static_cast<T &&>(b);
  b = static_cast<T &&>(old);
}

namespace detail {
template <class T> struct array_swaps;
} // namespace detail
/// Exchanges the elements of two arrays, one after the other.
template <class T, size_t N, class... Never,
          enable_if_t<detail::array_swaps<T>::can, int> = 0>
constexpr void
swap(T (&a)[N], T (&b)[N],
     detail::never<Never>...) noexcept(detail::array_swaps<T>::nothrow);

namespace detail {
// Here a swap that comes with a type is found by its arguments, and the one
// above if there is none.
namespace swapping {
using headstart::swap;
template <class T, class U, class = void> struct swaps {
  static constexpr bool can = false;
  static constexpr bool nothrow = false;
};
#if HEADSTART_MSVC
#pragma warning(push)
#pragma warning(disable : 4239) // T & takes a T && here, as in its own std.
#endif
template <class T, class U>
struct swaps<T, U, void_t<decltype(swap(declval<T>(), declval<U>()))>> {
  static constexpr bool can = true;
  static constexpr bool nothrow = noexcept(swap(declval<T>(), declval<U>()));
};
#if HEADSTART_MSVC
#pragma warning(pop)
#endif
template <class T, class U>
constexpr void call(T &&a, U &&b) noexcept(swaps<T, U>::nothrow) {
  swap(static_cast<T &&>(a), static_cast<U &&>(b));
}
} // namespace swapping

/// Exchanges two values with the swap of their type if it has one.
template <class T, class U>
constexpr void swap_values(T &&a,
                           U &&b) noexcept(swapping::swaps<T, U>::nothrow) {
  swapping::call(static_cast<T &&>(a), static_cast<U &&>(b));
}
} // namespace detail

/// Whether swap(a, b) works for these two types.
template <class T, class U>
inline constexpr bool is_swappable_with_v =
    detail::swapping::swaps<T, U>::can && detail::swapping::swaps<U, T>::can;
template <class T, class U>
inline constexpr bool is_nothrow_swappable_with_v =
    is_swappable_with_v<T, U> && detail::swapping::swaps<T, U>::nothrow &&
    detail::swapping::swaps<U, T>::nothrow;
template <class T>
inline constexpr bool is_swappable_v =
    is_swappable_with_v<typename detail::add_reference<T>::lvalue,
                        typename detail::add_reference<T>::lvalue>;
template <class T>
inline constexpr bool is_nothrow_swappable_v =
    is_nothrow_swappable_with_v<typename detail::add_reference<T>::lvalue,
                                typename detail::add_reference<T>::lvalue>;

namespace detail {
template <class T> struct array_swaps : swapping::swaps<T &, T &> {};
} // namespace detail

template <class T, size_t N, class... Never,
          enable_if_t<detail::array_swaps<T>::can, int>>
constexpr void
swap(T (&a)[N], T (&b)[N],
     detail::never<Never>...) noexcept(detail::array_swaps<T>::nothrow) {
  for (size_t i = 0; i < N; ++i) {
    detail::swap_values(a[i], b[i]);
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
