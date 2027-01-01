#ifndef HEADSTART_TUPLE_HPP
#define HEADSTART_TUPLE_HPP

#include "detail/relations.hpp"
#include "detail/tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Any number of values of any types in one object.

HEADSTART_EXTENSIONS_ON
namespace headstart {
inline namespace HEADSTART_ABI {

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
constexpr bool decides(const T &a, const U &b, bool &is_first) {
  is_first = static_cast<bool>(a < b);
  return is_first || static_cast<bool>(b < a);
}
template <size_t... I, class... T, class... U>
constexpr bool less_parts(const tuple_parts<index_sequence<I...>, T...> &a,
                          const tuple_parts<index_sequence<I...>, U...> &b) {
  bool is_first = false;
  static_cast<void>(
      (detail::decides(static_cast<const tuple_leaf<I, T> &>(a).value,
                       static_cast<const tuple_leaf<I, U> &>(b).value,
                       is_first) ||
       ...));
  return is_first;
}
} // namespace detail

// What the parts have to be able to do stands in front of these two and not in
// the type of their result. Otherwise a lambda that is the first to compare two
// tuples doesn't find them, in C++17 with Visual Studio.
template <class... T, class... U,
          enable_if_t<sizeof...(T) == sizeof...(U), int> = 0,
          class Answer = decltype((static_cast<bool>(declval<const T &>() ==
                                                     declval<const U &>()) &&
                                   ... && true))>
[[nodiscard]] constexpr Answer
operator==([[maybe_unused]] const tuple<T...> &a,
           [[maybe_unused]] const tuple<U...> &b) {
  if constexpr (sizeof...(T) == 0) {
    return true;
  } else {
    return detail::equal_parts(a, b);
  }
}
/// The first parts that differ decide.
template <
    class... T, class... U, enable_if_t<sizeof...(T) == sizeof...(U), int> = 0,
    class Answer = decltype((
        (static_cast<bool>(declval<const T &>() < declval<const U &>()) &&
         static_cast<bool>(declval<const U &>() < declval<const T &>())) &&
        ... && true))>
[[nodiscard]] constexpr Answer
operator<([[maybe_unused]] const tuple<T...> &a,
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
  /// The type of part number N. Visual Studio can't expand both packs at once.
  template <size_t N>
  using part =
      tuple_element_t<plan.inner[N],
                      remove_cvref_t<nth_type_t<plan.outer[N], Tuples...>>>;
  using type = tuple<part<I>...>;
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
HEADSTART_EXTENSIONS_OFF

#endif
