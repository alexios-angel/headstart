#ifndef HEADSTART_DETAIL_TUPLE_PARTS_HPP
#define HEADSTART_DETAIL_TUPLE_PARTS_HPP

#include "arithmetic.hpp"
#include "decay.hpp"
#include "initializer_list.hpp"
#include "swap.hpp"
#include "tuple_protocol.hpp"
#include "uses_allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a tuple is made of, and what can be done with its parts.

HEADSTART_EXTENSIONS_ON
namespace headstart {
inline namespace HEADSTART_ABI {

template <size_t Index, class... T>
[[nodiscard]] constexpr detail::nth_type_t<Index, T...> &
get(tuple<T...> &t) noexcept;
template <size_t Index, class... T>
[[nodiscard]] constexpr const detail::nth_type_t<Index, T...> &
get(const tuple<T...> &t) noexcept;
template <size_t Index, class... T>
[[nodiscard]] constexpr detail::nth_type_t<Index, T...> &&
get(tuple<T...> &&t) noexcept;
template <size_t Index, class... T>
[[nodiscard]] constexpr const detail::nth_type_t<Index, T...> &&
get(const tuple<T...> &&t) noexcept;

namespace detail {
// What a tuple is made of.
struct from_values {};
struct from_tuple {};
struct with_allocator {};

/// One part of a tuple. An empty one takes no room. The number keeps two parts
/// of the same type apart.
template <size_t Index, class T> struct tuple_leaf {
  HEADSTART_NO_UNIQUE_ADDRESS T value;

  constexpr tuple_leaf() : value() {}
  template <class U>
  constexpr tuple_leaf(from_values, U &&from)
      : value(static_cast<U &&>(from)) {}
  template <class Alloc, class... U>
  constexpr tuple_leaf(integral_constant<int, 0>, const Alloc &, U &&...from)
      : value(static_cast<U &&>(from)...) {}
  template <class Alloc, class... U>
  constexpr tuple_leaf(integral_constant<int, 1>, const Alloc &alloc,
                       U &&...from)
      : value(allocator_arg, alloc, static_cast<U &&>(from)...) {}
  template <class Alloc, class... U>
  constexpr tuple_leaf(integral_constant<int, 2>, const Alloc &alloc,
                       U &&...from)
      : value(static_cast<U &&>(from)..., alloc) {}
};

// Visual Studio looks for that word here, and not at the specialisation.
template <class Indices, class... T> struct HEADSTART_EMPTY_BASES tuple_parts;
template <size_t... I, class... T>
struct tuple_parts<index_sequence<I...>, T...> : tuple_leaf<I, T>... {
  tuple_parts() = default;
  template <class... U>
  constexpr explicit tuple_parts(from_values, U &&...values)
      : tuple_leaf<I, T>(from_values{}, static_cast<U &&>(values))... {}
  template <class Other>
  constexpr tuple_parts(from_tuple, Other &&other)
      : tuple_leaf<I, T>(from_values{},
                         get<I>(static_cast<Other &&>(other)))... {}
  template <class Alloc>
  constexpr tuple_parts(with_allocator, const Alloc &alloc)
      : tuple_leaf<I, T>(allocator_place<T, Alloc>{}, alloc)... {}
  template <class Alloc, class... U>
  constexpr tuple_parts(from_values, with_allocator, const Alloc &alloc,
                        U &&...values)
      : tuple_leaf<I, T>(allocator_place<T, Alloc, U>{}, alloc,
                         static_cast<U &&>(values))... {}
  template <class Alloc, class Other>
  constexpr tuple_parts(from_tuple, with_allocator, const Alloc &alloc,
                        Other &&other)
      : tuple_leaf<I, T>(
            allocator_place<T, Alloc, decltype(get<I>(declval<Other>()))>{},
            alloc, get<I>(static_cast<Other &&>(other)))... {}

  template <class Other> constexpr void assign(Other &&other) {
    (static_cast<void>(static_cast<tuple_leaf<I, T> &>(*this).value =
                           get<I>(static_cast<Other &&>(other))),
     ...);
  }
  template <class Other> constexpr void assign(Other &&other) const {
    (static_cast<void>(static_cast<const tuple_leaf<I, T> &>(*this).value =
                           get<I>(static_cast<Other &&>(other))),
     ...);
  }
  constexpr void swap_parts(tuple_parts &other) {
    (detail::swap_values(static_cast<tuple_leaf<I, T> &>(*this).value,
                         static_cast<tuple_leaf<I, T> &>(other).value),
     ...);
  }
  constexpr void swap_parts(const tuple_parts &other) const {
    (detail::swap_values(static_cast<const tuple_leaf<I, T> &>(*this).value,
                         static_cast<const tuple_leaf<I, T> &>(other).value),
     ...);
  }
};

template <class... T> struct types {
  static constexpr size_t count = sizeof...(T);
};
/// What can be done with the parts of one list and those at the same place of
/// another.
template <class To, class From, bool = To::count == From::count>
struct parts_fit {
  static constexpr bool can = false;
  static constexpr bool assigns = false;
  static constexpr bool assigns_const = false;
};
/// A class, because one that asks for itself while it is asked for is no error
/// but the answer no.
template <class T>
struct can_copy : bool_constant<__is_constructible(T, const T &)> {};
template <class... T, class... U>
struct parts_fit<types<T...>, types<U...>, true> {
  static constexpr bool can = (__is_constructible(T, U) && ...);
  static constexpr bool implicit = (is_convertible_v<U, T> && ...);
  static constexpr bool nothrow = (is_nothrow_constructible_v<T, U> && ...);
  static constexpr bool assigns = (__is_assignable(T &, U) && ...);
  static constexpr bool assigns_quietly =
      (detail::assigns_quietly<T &, U> && ...);
  static constexpr bool assigns_const = (__is_assignable(const T &, U) && ...);
};

template <class... T>
type_identity<tuple<T...>> find_tuple(const volatile tuple<T...> *);
template <class T, class U>
type_identity<pair<T, U>> find_tuple(const volatile pair<T, U> *);
template <class T, size_t N>
type_identity<array<T, N>> find_tuple(const volatile array<T, N> *);
type_identity<void> find_tuple(...);
/// The tuple, pair or array that a type is, or that it is derived from, or
/// void.
template <class T>
using tuple_of = typename decltype(detail::find_tuple(
    static_cast<remove_reference_t<T> *>(nullptr)))::type;

/// What get gives for each part.
template <class Tuple, class Indices> struct parts_of_tuple;
template <class Tuple, size_t... I>
struct parts_of_tuple<Tuple, index_sequence<I...>> {
  using type = types<decltype(get<I>(declval<Tuple>()))...>;
};
template <class Tuple, class Like>
using parts_of =
    typename parts_of_tuple<Tuple,
                            make_index_sequence<tuple_size_v<Like>>>::type;

/// Whether a tuple of one part takes another tuple as that part.
template <class To, class Other, class Like>
inline constexpr bool takes_whole = is_same_v<Like, void>;
template <class T, class Other, class U>
inline constexpr bool takes_whole<types<T>, Other, tuple<U>> =
    is_convertible_v<Other, T> || __is_constructible(T, Other) ||
    is_same_v<T, U>;
template <class T, class Other, class U>
inline constexpr bool takes_whole<types<T>, Other, array<U, 1>> =
    takes_whole<types<T>, Other, tuple<U>>;

template <class Tuple, class... U> inline constexpr bool is_one_tuple = false;
template <class Tuple, class U>
inline constexpr bool is_one_tuple<Tuple, U> =
    is_same_v<Tuple, remove_cvref_t<U>>;
template <class... U> inline constexpr bool begins_with_allocator = false;
template <class First, class Second, class... Rest>
inline constexpr bool begins_with_allocator<First, Second, Rest...> =
    is_same_v<remove_cvref_t<First>, allocator_arg_t>;

/// Whether `T value = {args...};` works.
template <class T> void take_implicitly(const T &) noexcept;
template <class, class T, class... Args>
inline constexpr bool is_implicit = false;
template <class T, class... Args>
inline constexpr bool is_implicit<
    decltype(detail::take_implicitly<T>({declval<Args>()...})), T, Args...> =
    true;

/// What the arguments behind an allocator are.
template <class Tuple, class... U> struct tuple_source {
  using type = from_values;
};
template <class... T, class U> struct tuple_source<tuple<T...>, U> {
  using type = conditional_t<is_same_v<remove_cvref_t<U>, tuple<T...>> ||
                                 !takes_whole<types<T...>, U, tuple_of<U>>,
                             from_tuple, from_values>;
};

/// Stands for the argument of an assignment that must not exist.
struct no_tuple {};

#if HEADSTART_GCC == 10
template <class T, class U>
inline constexpr bool swaps_quietly = is_nothrow_swappable_with_v<T, U>;
#endif
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart
HEADSTART_EXTENSIONS_OFF

#endif
