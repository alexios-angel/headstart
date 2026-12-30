#ifndef HEADSTART_DETAIL_SEQUENCE_HPP
#define HEADSTART_DETAIL_SEQUENCE_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// A list of numbers as a type, to unpack tuples and arrays with.
template <class T, T... Numbers> struct integer_sequence {
  using value_type = T;
  static constexpr size_t size() noexcept { return sizeof...(Numbers); }
};
/// The same for places, which are a size_t.
template <size_t... Numbers>
using index_sequence = integer_sequence<size_t, Numbers...>;

/// 0, 1, ... up to Count - 1.
#if HEADSTART_HAS_BUILTIN(__make_integer_seq) || HEADSTART_MSVC
template <class T, T Count>
using make_integer_sequence = __make_integer_seq<integer_sequence, T, Count>;
#else
template <class T, T Count>
using make_integer_sequence = integer_sequence<T, __integer_pack(Count)...>;
#endif
template <size_t Count>
using make_index_sequence = make_integer_sequence<size_t, Count>;
template <class... T>
using index_sequence_for = make_index_sequence<sizeof...(T)>;

// Says to a constructor which part of a type to make, and that its arguments
// come next.

struct in_place_t {
  explicit in_place_t() = default;
};
inline constexpr in_place_t in_place{};
template <class T> struct in_place_type_t {
  explicit in_place_type_t() = default;
};
template <class T> inline constexpr in_place_type_t<T> in_place_type{};
template <size_t Index> struct in_place_index_t {
  explicit in_place_index_t() = default;
};
template <size_t Index>
inline constexpr in_place_index_t<Index> in_place_index{};

namespace detail {
/// Whether an argument only says which type or part to make.
template <class T> inline constexpr bool is_in_place = false;
template <class T> inline constexpr bool is_in_place<in_place_type_t<T>> = true;
template <size_t Index>
inline constexpr bool is_in_place<in_place_index_t<Index>> = true;
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
