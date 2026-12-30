#ifndef HEADSTART_DETAIL_ARRAY_TYPES_HPP
#define HEADSTART_DETAIL_ARRAY_TYPES_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// An array whose length is known, such as int[3].
template <class T> inline constexpr bool is_bounded_array_v = false;
template <class T, size_t N>
inline constexpr bool is_bounded_array_v<T[N]> = true;
/// An array of any length, such as int[].
template <class T> inline constexpr bool is_unbounded_array_v = false;
template <class T> inline constexpr bool is_unbounded_array_v<T[]> = true;
template <class T>
inline constexpr bool is_array_v =
    is_bounded_array_v<T> || is_unbounded_array_v<T>;

/// The type of the elements of an array. Any other type stays as it is.
template <class T> struct remove_extent {
  using type = T;
};
template <class T> struct remove_extent<T[]> {
  using type = T;
};
template <class T, size_t N> struct remove_extent<T[N]> {
  using type = T;
};
template <class T> using remove_extent_t = typename remove_extent<T>::type;
/// The type of a single element, also if the array has arrays in it.
template <class T> struct remove_all_extents {
  using type = T;
};
template <class T> struct remove_all_extents<T[]> : remove_all_extents<T> {};
template <class T, size_t N>
struct remove_all_extents<T[N]> : remove_all_extents<T> {};
template <class T>
using remove_all_extents_t = typename remove_all_extents<T>::type;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
