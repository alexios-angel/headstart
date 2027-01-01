#ifndef HEADSTART_DETAIL_TUPLE_HPP
#define HEADSTART_DETAIL_TUPLE_HPP

#include "invoke.hpp"
#include "tuple_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The class tuple, and the functions that other headers need of it.

HEADSTART_EXTENSIONS_ON
namespace headstart {
inline namespace HEADSTART_ABI {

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

  // Visual Studio can't expand T in explicit(...), so that asks for Implicit.
  template <bool Yes = (__is_constructible(T) && ...),
            enable_if_t<Yes, int> = 0,
            bool Implicit = (detail::is_implicit<void, T> && ...)>
  constexpr explicit(!Implicit)
      tuple() noexcept((is_nothrow_constructible_v<T> && ...)) {}

  template <bool Yes = (detail::can_copy<T>::value && ...),
            enable_if_t<Yes, int> = 0,
            bool Implicit = (is_convertible_v<const T &, T> && ...)>
  constexpr explicit(!Implicit) tuple(const T &...values) noexcept(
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
  template <class Alloc, class... U, bool Yes = __is_constructible(tuple, U...),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!detail::is_implicit<void, tuple, U...>)
      tuple(allocator_arg_t, const Alloc &alloc, U &&...values)
      : parts(typename detail::tuple_source<tuple, U...>::type{},
              detail::with_allocator{}, alloc, static_cast<U &&>(values)...) {}
  template <class Alloc, bool Yes = (detail::can_copy<T>::value && ...),
            enable_if_t<Yes, int> = 0,
            bool Implicit = (is_convertible_v<const T &, T> && ...)>
  constexpr explicit(!Implicit)
      tuple(allocator_arg_t, const Alloc &alloc, const T &...values)
      : parts(detail::from_values{}, detail::with_allocator{}, alloc,
              values...) {}
  template <class Alloc, bool Yes = (__is_constructible(T) && ...),
            enable_if_t<Yes, int> = 0,
            bool Implicit = (detail::is_implicit<void, T> && ...)>
  constexpr explicit(!Implicit) tuple(allocator_arg_t, const Alloc &alloc)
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
