#ifndef HEADSTART_DETAIL_RELATIONS_HPP
#define HEADSTART_DETAIL_RELATIONS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The comparisons that follow from others. A <=> that nobody uses costs
/// nothing here: only its body needs <compare>, which is larger than most of
/// this library.

HEADSTART_BEGIN_STD
class strong_ordering;
class weak_ordering;
class partial_ordering;
HEADSTART_END_STD

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// T, but looked at only when the types behind it are known.
template <class T, class...> struct later {
  using type = T;
};

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class T, class U>
concept three_way = requires(const T &a, const U &b) {
  a <=> b;
  b <=> a;
};
/// Whether the program has read <compare>. Without it no type of ours has a
/// <=>, and the other comparisons are there all the same.
template <class... T>
concept knows_orders =
    requires { later<std::strong_ordering, T...>::type::less; };

/// a <=> b, or the same made of two uses of < for types that have no more.
template <class T, class U>
  requires three_way<T, U>
constexpr auto compare(const T &a, const U &b) {
  return a <=> b;
}
template <class T, class U>
  requires(!three_way<T, U>) && knows_orders<T, U>
constexpr auto compare(const T &a, const U &b) {
  using order = typename later<std::weak_ordering, T, U>::type;
  return a < b ? order::less : b < a ? order::greater : order::equivalent;
}
#endif

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class T, class U>
using order_of =
    decltype(detail::compare(declval<const T &>(), declval<const U &>()));
/// The weakest of several orderings.
template <class... Orders> struct weakest;
template <class Order> struct weakest<Order> {
  using type = Order;
};
template <class Order, class Other, class... Rest>
struct weakest<Order, Other, Rest...>
    : weakest<conditional_t<is_convertible_v<Order, Other>, Other,
                            conditional_t<is_convertible_v<Other, Order>, Order,
                                          std::partial_ordering>>,
              Rest...> {};
template <class... Orders>
using common_order = typename weakest<Orders...>::type;
#endif
} // namespace detail

/// HEADSTART_RELATIONS(name) defines !=, >, <= and >= for a class template that
/// has == and <.
#define HEADSTART_RELATIONS(name)                                              \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator!=(const name<T...> &a,                 \
                                          const name<T...> &b) {               \
    return !(a == b);                                                          \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator>(const name<T...> &a,                  \
                                         const name<T...> &b) {                \
    return b < a;                                                              \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator<=(const name<T...> &a,                 \
                                          const name<T...> &b) {               \
    return !(b < a);                                                           \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator>=(const name<T...> &a,                 \
                                          const name<T...> &b) {               \
    return !(a < b);                                                           \
  }                                                                            \
  static_assert(true)

/// The same for two objects that may have different types in them.
#define HEADSTART_MIXED_RELATIONS(name)                                        \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr auto operator!=(const name<T...> &a,                 \
                                          const name<U...> &b)                 \
      ->decltype(!(a == b)) {                                                  \
    return !(a == b);                                                          \
  }                                                                            \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr auto operator>(const name<T...> &a,                  \
                                         const name<U...> &b)                  \
      ->decltype(b < a) {                                                      \
    return b < a;                                                              \
  }                                                                            \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr auto operator<=(const name<T...> &a,                 \
                                          const name<U...> &b)                 \
      ->decltype(!(b < a)) {                                                   \
    return !(b < a);                                                           \
  }                                                                            \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr auto operator>=(const name<T...> &a,                 \
                                          const name<U...> &b)                 \
      ->decltype(!(a < b)) {                                                   \
    return !(a < b);                                                           \
  }                                                                            \
  static_assert(true)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
