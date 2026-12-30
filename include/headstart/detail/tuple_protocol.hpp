#ifndef HEADSTART_DETAIL_TUPLE_PROTOCOL_HPP
#define HEADSTART_DETAIL_TUPLE_PROTOCOL_HPP

#include "sequence.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What makes `auto [a, b] = value;` work for types with private members. The
/// compiler asks std::tuple_size and std::tuple_element, so these are the names
/// here, too.

HEADSTART_BEGIN_STD
template <class T> struct tuple_size;
template <decltype(sizeof(0)) Index, class T> struct tuple_element;
HEADSTART_END_STD

namespace headstart {
inline namespace HEADSTART_ABI {

using std::tuple_element;
using std::tuple_size;

/// How many parts a pair, a tuple or an array has.
template <class T> inline constexpr size_t tuple_size_v = tuple_size<T>::value;
/// The type of one of these parts.
template <size_t Index, class T>
using tuple_element_t = typename tuple_element<Index, T>::type;

template <class First, class Second> struct pair;
template <class... T> class tuple;
template <class T, size_t N> struct array;

namespace detail {
/// Type number Index of a list. Without a builtin the compiler finds it by
/// choosing among base classes, which is quick, too.
#if HEADSTART_HAS_BUILTIN(__type_pack_element)
template <size_t Index, class... T> struct nth_type {
  using type = __type_pack_element<Index, T...>;
};
#else
template <size_t Index, class T> struct indexed_type {
  using type = T;
};
template <class Indices, class... T> struct indexed_types;
template <size_t... Indices, class... T>
struct indexed_types<index_sequence<Indices...>, T...>
    : indexed_type<Indices, T>... {};
template <size_t Index, class T>
indexed_type<Index, T> choose_type(const indexed_type<Index, T> &);
template <size_t Index, class... T> struct nth_type {
  using type = typename decltype(detail::choose_type<Index>(
      indexed_types<index_sequence_for<T...>, T...>()))::type;
};
#endif
template <size_t Index, class... T>
using nth_type_t = typename nth_type<Index, T...>::type;

/// How often a T is in a list.
template <class T, class... List>
inline constexpr size_t count_type = (size_t(is_same_v<T, List>) + ... + 0);
/// The place of a T in a list, where it has to be exactly once.
template <class T, class... List> constexpr size_t find_type() noexcept {
  static_assert(count_type<T, List...> == 1,
                "this type has to be in the list exactly once");
  const bool same[] = {is_same_v<T, List>..., true};
  size_t i = 0;
  while (!same[i]) {
    ++i;
  }
  return i;
}
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

/// HEADSTART_TUPLE_SIZE(count, (type), parameters...) says how many parts a
/// type has. The const forms are here because the general ones are only in the
/// larger headers of std.
#define HEADSTART_TYPE(...) __VA_ARGS__
#define HEADSTART_TUPLE_SIZE(count, type, ...)                                 \
  HEADSTART_BEGIN_STD                                                          \
  template <__VA_ARGS__>                                                       \
  struct tuple_size<HEADSTART_TYPE type>                                       \
      : headstart::integral_constant<headstart::size_t, count> {};             \
  template <__VA_ARGS__>                                                       \
  struct tuple_size<const HEADSTART_TYPE type>                                 \
      : headstart::integral_constant<headstart::size_t, count> {};             \
  HEADSTART_END_STD                                                            \
  static_assert(true)

HEADSTART_BEGIN_STD
template <decltype(sizeof(0)) Index, class T, class U>
struct tuple_element<Index, headstart::pair<T, U>>
    : headstart::detail::nth_type<Index, T, U> {
  static_assert(Index < 2, "a pair has only the parts 0 and 1");
};
template <decltype(sizeof(0)) Index, class T, class U>
struct tuple_element<Index, const headstart::pair<T, U>> {
  static_assert(Index < 2, "a pair has only the parts 0 and 1");
  using type = const headstart::detail::nth_type_t<Index, T, U>;
};
HEADSTART_END_STD

#endif
