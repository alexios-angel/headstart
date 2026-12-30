#ifndef HEADSTART_TUPLE_HPP
#define HEADSTART_TUPLE_HPP

#include "detail/arithmetic.hpp"
#include "detail/decay.hpp"
#include "detail/invoke.hpp"
#include "detail/relations.hpp"
#include "detail/swap.hpp"
#include "detail/tuple_protocol.hpp"
#include "detail/uses_allocator.hpp"
#include <initializer_list>

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Any number of values of any types in one object.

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

template <class Indices, class... T> struct tuple_parts;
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

/// Any number of values of any types. get<0>(t) is the first one, and
/// `auto [a, b] = t;` gives each a name.
template <class... T>
class tuple : public detail::tuple_parts<index_sequence_for<T...>, T...> {
  using parts = detail::tuple_parts<index_sequence_for<T...>, T...>;
  template <class Other, class Like>
  using fit =
      detail::parts_fit<detail::types<T...>, detail::parts_of<Other, Like>>;

public:
  tuple(const tuple &) = default;
  tuple(tuple &&) = default;

  template <bool Yes = (__is_constructible(T) && ...),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!(detail::is_implicit<void, T> && ...))
      tuple() noexcept((is_nothrow_constructible_v<T> && ...)) {}

  template <bool Yes = (detail::can_copy<T>::value && ...),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!(is_convertible_v<const T &, T> && ...))
      tuple(const T &...values) noexcept(
          (is_nothrow_constructible_v<T, const T &> && ...))
      : parts(detail::from_values{}, values...) {}

  template <
      class... U,
      enable_if_t<sizeof...(U) == sizeof...(T) &&
                      !detail::is_one_tuple<tuple, U...> &&
                      (!detail::begins_with_allocator<U...> ||
                       detail::begins_with_allocator<T...>),
                  int> = 0,
      class Fit = detail::parts_fit<detail::types<T...>, detail::types<U...>>,
      enable_if_t<Fit::can, int> = 0>
  constexpr explicit(!Fit::implicit) tuple(U &&...values) noexcept(Fit::nothrow)
      : parts(detail::from_values{}, static_cast<U &&>(values)...) {}

  /// From another tuple, a pair or an array with as many parts.
  template <
      class Other, class Like = detail::tuple_of<Other>,
      enable_if_t<!is_same_v<Like, void> && !is_same_v<Like, tuple>, int> = 0,
      class Fit = fit<Other, Like>,
      enable_if_t<Fit::can &&
                      !detail::takes_whole<detail::types<T...>, Other, Like>,
                  int> = 0>
  constexpr explicit(!Fit::implicit) tuple(Other &&other) noexcept(Fit::nothrow)
      : parts(detail::from_tuple{}, static_cast<Other &&>(other)) {}

  /// The same as each of the constructors above, and every part that wants an
  /// allocator gets this one.
  template <class Alloc, class... U,
            enable_if_t<__is_constructible(tuple, U...), int> = 0>
  constexpr explicit(!detail::is_implicit<void, tuple, U...>)
      tuple(allocator_arg_t, const Alloc &alloc, U &&...values)
      : parts(typename detail::tuple_source<tuple, U...>::type{},
              detail::with_allocator{}, alloc, static_cast<U &&>(values)...) {}
  template <class Alloc, bool Yes = (detail::can_copy<T>::value && ...),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!(is_convertible_v<const T &, T> && ...))
      tuple(allocator_arg_t, const Alloc &alloc, const T &...values)
      : parts(detail::from_values{}, detail::with_allocator{}, alloc,
              values...) {}
  template <class Alloc, bool Yes = (__is_constructible(T) && ...),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!(detail::is_implicit<void, T> && ...))
      tuple(allocator_arg_t, const Alloc &alloc)
      : parts(detail::with_allocator{}, alloc) {}

  constexpr tuple &operator=(
      const conditional_t<(detail::copies<T> && ...), tuple, detail::no_tuple>
          &other) noexcept((detail::assigns_quietly<T &, const T &> && ...)) {
    this->assign(other);
    return *this;
  }
  constexpr tuple &operator=(
      conditional_t<(detail::assigns<T &, T> && ...), tuple, detail::no_tuple>
          &&other) noexcept((detail::assigns_quietly<T &, T> && ...)) {
    this->assign(static_cast<tuple &&>(other));
    return *this;
  }
  template <
      class Other, class Like = detail::tuple_of<Other>,
      enable_if_t<!is_same_v<Like, void> && !is_same_v<Like, tuple>, int> = 0,
      class Fit = fit<Other, Like>, enable_if_t<Fit::assigns, int> = 0>
  constexpr tuple &operator=(Other &&other) noexcept(Fit::assigns_quietly) {
    this->assign(static_cast<Other &&>(other));
    return *this;
  }

  // A tuple of references that is const itself: the references are assigned to.
  constexpr const tuple &
  operator=(const conditional_t<(detail::assigns<const T &, const T &> && ...),
                                tuple, detail::no_tuple> &other) const {
    this->assign(other);
    return *this;
  }
  constexpr const tuple &
  operator=(conditional_t<(detail::assigns<const T &, T> && ...), tuple,
                          detail::no_tuple> &&other) const {
    this->assign(static_cast<tuple &&>(other));
    return *this;
  }
  template <
      class Other, class Like = detail::tuple_of<Other>,
      enable_if_t<!is_same_v<Like, void> && !is_same_v<Like, tuple>, int> = 0,
      class Fit = fit<Other, Like>, enable_if_t<Fit::assigns_const, int> = 0>
  constexpr const tuple &operator=(Other &&other) const {
    this->assign(static_cast<Other &&>(other));
    return *this;
  }

  constexpr void swap(tuple &other) noexcept((is_nothrow_swappable_v<T> &&
                                              ...)) {
    this->swap_parts(other);
  }
  constexpr void swap(const tuple &other) const
      noexcept((is_nothrow_swappable_v<const T> && ...)) {
    this->swap_parts(other);
  }
};

/// A tuple without parts.
template <> class tuple<> {
public:
  constexpr tuple() noexcept = default;
  template <class Alloc>
  constexpr tuple(allocator_arg_t, const Alloc &) noexcept {}
  template <class Alloc>
  constexpr tuple(allocator_arg_t, const Alloc &, const tuple &) noexcept {}
  template <class T,
            enable_if_t<is_same_v<remove_cvref_t<T>, array<int, 0>>, int> = 0>
  constexpr tuple(T &&) noexcept {}
  constexpr void swap(tuple &) noexcept {}
  constexpr void swap(const tuple &) const noexcept {}
};

template <class... T> tuple(T...) -> tuple<T...>;
template <class T, class U> tuple(pair<T, U>) -> tuple<T, U>;
template <class Alloc, class... T>
tuple(allocator_arg_t, Alloc, T...) -> tuple<T...>;
template <class Alloc, class T, class U>
tuple(allocator_arg_t, Alloc, pair<T, U>) -> tuple<T, U>;
template <class Alloc, class... T>
tuple(allocator_arg_t, Alloc, tuple<T...>) -> tuple<T...>;

template <class... T, class Alloc>
struct uses_allocator<tuple<T...>, Alloc> : true_type {};

/// Part number Index.
template <size_t Index, class... T>
constexpr detail::nth_type_t<Index, T...> &get(tuple<T...> &t) noexcept {
  return static_cast<
             detail::tuple_leaf<Index, detail::nth_type_t<Index, T...>> &>(t)
      .value;
}
template <size_t Index, class... T>
constexpr const detail::nth_type_t<Index, T...> &
get(const tuple<T...> &t) noexcept {
  return static_cast<const detail::tuple_leaf<
      Index, detail::nth_type_t<Index, T...>> &>(t)
      .value;
}
template <size_t Index, class... T>
constexpr detail::nth_type_t<Index, T...> &&get(tuple<T...> &&t) noexcept {
  return static_cast<detail::nth_type_t<Index, T...> &&>(
      headstart::get<Index>(t));
}
template <size_t Index, class... T>
constexpr const detail::nth_type_t<Index, T...> &&
get(const tuple<T...> &&t) noexcept {
  return static_cast<const detail::nth_type_t<Index, T...> &&>(
      headstart::get<Index>(t));
}

namespace detail {
/// The place of a T in a list, where it has to be exactly once.
template <class T, class... List> constexpr size_t find_type() noexcept {
  constexpr bool same[] = {is_same_v<T, List>...};
  constexpr size_t count = (size_t(is_same_v<T, List>) + ...);
  static_assert(count == 1, "this type has to be in the list exactly once");
  size_t i = 0;
  while (!same[i]) {
    ++i;
  }
  return i;
}
} // namespace detail

/// The part of this type. It has to be the only one.
template <class T, class... List>
[[nodiscard]] constexpr T &get(tuple<List...> &t) noexcept {
  return headstart::get<detail::find_type<T, List...>()>(t);
}
template <class T, class... List>
[[nodiscard]] constexpr const T &get(const tuple<List...> &t) noexcept {
  return headstart::get<detail::find_type<T, List...>()>(t);
}
template <class T, class... List>
[[nodiscard]] constexpr T &&get(tuple<List...> &&t) noexcept {
  return static_cast<T &&>(headstart::get<detail::find_type<T, List...>()>(t));
}
template <class T, class... List>
[[nodiscard]] constexpr const T &&get(const tuple<List...> &&t) noexcept {
  return static_cast<const T &&>(
      headstart::get<detail::find_type<T, List...>()>(t));
}

template <class... T>
constexpr auto swap(tuple<T...> &a,
                    tuple<T...> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<(is_swappable_v<T> && ...)> {
  a.swap(b);
}
template <class... T>
constexpr auto swap(const tuple<T...> &a,
                    const tuple<T...> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<(is_swappable_v<const T> && ...)> {
  a.swap(b);
}

namespace detail {
// These take the parts from the base class, side by side. With get<I>() a
// compiler looks at the types of all parts again for each of them.
template <size_t... I, class... T, class... U>
constexpr bool equal_parts(const tuple_parts<index_sequence<I...>, T...> &a,
                           const tuple_parts<index_sequence<I...>, U...> &b) {
  return (static_cast<bool>(static_cast<const tuple_leaf<I, T> &>(a).value ==
                            static_cast<const tuple_leaf<I, U> &>(b).value) &&
          ...);
}
/// Looks at one part of each and says whether the order is known now.
template <class T, class U>
constexpr bool decides(const T &a, const U &b, bool &is_less) {
  is_less = static_cast<bool>(a < b);
  return is_less || static_cast<bool>(b < a);
}
template <size_t... I, class... T, class... U>
constexpr bool less_parts(const tuple_parts<index_sequence<I...>, T...> &a,
                          const tuple_parts<index_sequence<I...>, U...> &b) {
  bool is_less = false;
  static_cast<void>(
      (detail::decides(static_cast<const tuple_leaf<I, T> &>(a).value,
                       static_cast<const tuple_leaf<I, U> &>(b).value,
                       is_less) ||
       ...));
  return is_less;
}
} // namespace detail

template <class... T, class... U,
          enable_if_t<sizeof...(T) == sizeof...(U), int> = 0>
[[nodiscard]] constexpr auto operator==([[maybe_unused]] const tuple<T...> &a,
                                        [[maybe_unused]] const tuple<U...> &b)
    -> decltype((static_cast<bool>(declval<const T &>() ==
                                   declval<const U &>()) &&
                 ... && true)) {
  if constexpr (sizeof...(T) == 0) {
    return true;
  } else {
    return detail::equal_parts(a, b);
  }
}
/// The first parts that differ decide.
template <class... T, class... U,
          enable_if_t<sizeof...(T) == sizeof...(U), int> = 0>
[[nodiscard]] constexpr bool operator<([[maybe_unused]] const tuple<T...> &a,
                                       [[maybe_unused]] const tuple<U...> &b) {
  if constexpr (sizeof...(T) == 0) {
    return false;
  } else {
    return detail::less_parts(a, b);
  }
}
HEADSTART_MIXED_RELATIONS(tuple);
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
namespace detail {
template <class Order, size_t... I, class... T, class... U>
constexpr Order
compare_parts(const tuple_parts<index_sequence<I...>, T...> &a,
              const tuple_parts<index_sequence<I...>, U...> &b) {
  Order order = Order::equivalent;
  static_cast<void>(
      (((order = detail::compare(static_cast<const tuple_leaf<I, T> &>(a).value,
                                 static_cast<const tuple_leaf<I, U> &>(b).value,
                                 0)) != 0) ||
       ...));
  return order;
}
} // namespace detail
template <class... T, class... U>
  requires(sizeof...(T) == sizeof...(U) && sizeof...(T) != 0)
[[nodiscard]] constexpr auto operator<=>(const tuple<T...> &a,
                                         const tuple<U...> &b)
    -> detail::common_order<detail::order_of<T, U>...> {
  return detail::compare_parts<detail::common_order<detail::order_of<T, U>...>>(
      a, b);
}
template <class... None>
  requires(sizeof...(None) == 0)
[[nodiscard]] constexpr auto operator<=>(const tuple<None...> &,
                                         const tuple<None...> &) noexcept
    -> detail::known<std::strong_ordering, None...> {
  return detail::later<std::strong_ordering, None...>::type::equal;
}

namespace detail {
/// A pair or an array, or what is derived from one of them.
template <class T> inline constexpr bool is_tuple = false;
template <class... T> inline constexpr bool is_tuple<tuple<T...>> = true;
template <class T>
concept other_tuple = !is_same_v<tuple_of<T>, void> && !is_tuple<tuple_of<T>>;
template <class Tuple, class Indices> struct compare_with;
template <class T, class U, size_t... I>
constexpr bool equal_to_other(const T &a, const U &b, index_sequence<I...>) {
  return (static_cast<bool>(get<I>(a) == get<I>(b)) && ...);
}
template <class... T, size_t... I>
struct compare_with<tuple<T...>, index_sequence<I...>> {
  template <class Other>
  using as_tuple = tuple<decltype(get<I>(declval<const Other &>()))...>;
};
} // namespace detail
/// Since C++23 a pair or an array can stand on the other side.
template <class... T, detail::other_tuple Other>
  requires(tuple_size_v<detail::tuple_of<Other>> == sizeof...(T))
[[nodiscard]] constexpr bool operator==(const tuple<T...> &a, const Other &b) {
  return detail::equal_to_other(a, b, index_sequence_for<T...>());
}
template <class... T, detail::other_tuple Other>
  requires(tuple_size_v<detail::tuple_of<Other>> == sizeof...(T))
[[nodiscard]] constexpr auto operator<=>(const tuple<T...> &a, const Other &b) {
  using as_tuple = typename detail::compare_with<
      tuple<T...>, index_sequence_for<T...>>::template as_tuple<Other>;
  return a <=> as_tuple(b);
}
#endif

/// A tuple of these values. A reference_wrapper becomes a reference.
template <class... T>
[[nodiscard]] constexpr tuple<unwrap_ref_decay_t<T>...>
make_tuple(T &&...values) {
  return tuple<unwrap_ref_decay_t<T>...>(static_cast<T &&>(values)...);
}
/// A tuple of references, to assign another tuple to several variables.
template <class... T>
[[nodiscard]] constexpr tuple<T &...> tie(T &...values) noexcept {
  return tuple<T &...>(values...);
}
/// A tuple of references to arguments, to pass them on.
template <class... T>
[[nodiscard]] constexpr tuple<T &&...>
forward_as_tuple(T &&...values) noexcept {
  return tuple<T &&...>(static_cast<T &&>(values)...);
}

namespace detail {
struct ignored {
  template <class T>
  constexpr const ignored &operator=(const T &) const noexcept {
    return *this;
  }
};
} // namespace detail
/// Takes any value and forgets it, as in `tie(a, ignore) = t;`.
inline constexpr detail::ignored ignore{};

namespace detail {
template <class F, class Tuple, size_t... I>
constexpr decltype(auto)
apply_parts(F &&function, Tuple &&t, index_sequence<I...>) noexcept(
    noexcept(detail::invoke(static_cast<F &&>(function),
                            get<I>(static_cast<Tuple &&>(t))...))) {
  return detail::invoke(static_cast<F &&>(function),
                        get<I>(static_cast<Tuple &&>(t))...);
}
template <class T, class Tuple, size_t... I>
constexpr T make_of_parts(Tuple &&t, index_sequence<I...>) noexcept(
    is_nothrow_constructible_v<T,
                               decltype(get<I>(static_cast<Tuple &&>(t)))...>) {
  return T(get<I>(static_cast<Tuple &&>(t))...);
}
template <class Tuple>
using parts_sequence = make_index_sequence<tuple_size_v<remove_cvref_t<Tuple>>>;
} // namespace detail

/// Calls a function with the parts of a tuple as its arguments.
template <class F, class Tuple>
constexpr decltype(auto) apply(F &&function, Tuple &&t) noexcept(noexcept(
    detail::apply_parts(static_cast<F &&>(function), static_cast<Tuple &&>(t),
                        detail::parts_sequence<Tuple>()))) {
  return detail::apply_parts(static_cast<F &&>(function),
                             static_cast<Tuple &&>(t),
                             detail::parts_sequence<Tuple>());
}
/// Makes a T with the parts of a tuple as arguments.
template <class T, class Tuple>
[[nodiscard]] constexpr T make_from_tuple(Tuple &&t) noexcept(
    noexcept(detail::make_of_parts<T>(static_cast<Tuple &&>(t),
                                      detail::parts_sequence<Tuple>()))) {
  return detail::make_of_parts<T>(static_cast<Tuple &&>(t),
                                  detail::parts_sequence<Tuple>());
}

namespace detail {
/// For each part of the result of tuple_cat: which tuple has it, and where.
template <size_t Total> struct cat_plan {
  size_t outer[Total];
  size_t inner[Total];
};
template <size_t Total, size_t... Sizes>
constexpr cat_plan<Total> plan_cat() noexcept {
  cat_plan<Total> plan{};
  size_t outer = 0;
  size_t next = 0;
  for (size_t size : {Sizes...}) {
    for (size_t inner = 0; inner < size; ++inner, ++next) {
      plan.outer[next] = outer;
      plan.inner[next] = inner;
    }
    ++outer;
  }
  return plan;
}
template <class Indices, class... Tuples> struct cat_tuples;
template <size_t... I, class... Tuples>
struct cat_tuples<index_sequence<I...>, Tuples...> {
  static constexpr auto plan =
      detail::plan_cat<sizeof...(I), tuple_size_v<remove_cvref_t<Tuples>>...>();
  using type = tuple<tuple_element_t<
      plan.inner[I], remove_cvref_t<nth_type_t<plan.outer[I], Tuples...>>>...>;
  static constexpr type make(tuple<Tuples &&...> all) {
    return type(get<plan.inner[I]>(
        get<plan.outer[I]>(static_cast<decltype(all) &&>(all)))...);
  }
};
} // namespace detail

/// One tuple with the parts of all of these.
[[nodiscard]] constexpr tuple<> tuple_cat() noexcept { return {}; }
template <class... Tuples>
[[nodiscard]] constexpr auto tuple_cat(Tuples &&...tuples) {
  constexpr size_t total = (tuple_size_v<remove_cvref_t<Tuples>> + ...);
  if constexpr (total == 0) {
    return tuple<>();
  } else {
    return detail::cat_tuples<make_index_sequence<total>, Tuples...>::make(
        tuple<Tuples &&...>(static_cast<Tuples &&>(tuples)...));
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart
HEADSTART_TUPLE_SIZE(sizeof...(T), (headstart::tuple<T...>), class... T);
HEADSTART_BEGIN_STD
template <decltype(sizeof(0)) Index, class... T>
struct tuple_element<Index, headstart::tuple<T...>> {
  static_assert(Index < sizeof...(T), "this tuple has fewer parts");
  using type = headstart::detail::nth_type_t<Index, T...>;
};
template <decltype(sizeof(0)) Index, class... T>
struct tuple_element<Index, const headstart::tuple<T...>> {
  static_assert(Index < sizeof...(T), "this tuple has fewer parts");
  using type = const headstart::detail::nth_type_t<Index, T...>;
};
HEADSTART_END_STD
HEADSTART_EXTENSIONS_OFF

#endif
