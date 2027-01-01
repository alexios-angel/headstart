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
#if defined(_MSC_VER)
// The library of Visual Studio says struct, and a compiler warns of a type that
// has both words.
struct strong_ordering;
struct weak_ordering;
struct partial_ordering;
#else
class strong_ordering;
class weak_ordering;
class partial_ordering;
#endif
HEADSTART_END_STD

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// T, but looked at only when the types behind it are known.
template <class T, class...> struct later {
  using type = T;
};

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
// Nothing here is a concept, because a compiler remembers whether a concept
// holds. A program may include <compare> only after its first comparison, and
// then the answer changes.

/// The type of a <=> b, if b <=> a works as well.
template <class T, class U>
using three_way_of =
    decltype(static_cast<void>(declval<const U &>() <=> declval<const T &>()),
             declval<const T &>() <=> declval<const U &>());
/// An ordering of std, if the program has read <compare>. Without it no type of
/// ours has a <=>, and the other comparisons are there all the same.
template <class Order, class... T>
using known = remove_cv_t<decltype(later<Order, T...>::type::less)>;
/// std::weak_ordering, if two values can be compared with <.
template <class T, class U>
using order_by_less = known<
    conditional_t<is_same_v<decltype(static_cast<bool>(declval<const T &>() <
                                                       declval<const U &>()) &&
                                     static_cast<bool>(declval<const U &>() <
                                                       declval<const T &>())),
                            bool>,
                  std::weak_ordering, void>,
    T, U>;

/// compare(a, b, 0) is a <=> b, or the same made of two uses of < for types
/// that have no more. The last argument prefers the first way.
template <class T, class U>
constexpr auto compare(const T &a, const U &b, int /*preferred*/)
    -> three_way_of<T, U> {
  return a <=> b;
}
template <class T, class U>
constexpr auto compare(const T &a, const U &b, long /*otherwise*/)
    -> order_by_less<T, U> {
  using order = order_by_less<T, U>;
  return a < b ? order::less : b < a ? order::greater : order::equivalent;
}
template <class T, class U>
using order_of =
    decltype(detail::compare(declval<const T &>(), declval<const U &>(), 0));
/// The same as an object, for algorithms.
struct by_order {
  template <class T, class U>
  constexpr auto operator()(const T &a, const U &b) const {
    return detail::compare(a, b, 0);
  }
};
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

/// The pointer in a class that owns one.
template <class Owner>
using pointer_of = decltype(declval<const Owner &>().get());
} // namespace detail

/// HEADSTART_RELATIONS(name) defines !=, >, <= and >= for a class template that
/// has == and <. HEADSTART_RELATIONS_OF((template <...>), (type)) does it for a
/// template whose parameters aren't all types.
// NOLINTBEGIN(bugprone-macro-parentheses): it is a type.
#define HEADSTART_UNPACK(...) __VA_ARGS__
#define HEADSTART_RELATIONS_OF(head, type)                                     \
  HEADSTART_UNPACK head [[nodiscard]] constexpr bool operator!=(               \
      const HEADSTART_UNPACK type &a, const HEADSTART_UNPACK type &b) {        \
    return !(a == b);                                                          \
  }                                                                            \
  HEADSTART_UNPACK head [[nodiscard]] constexpr bool operator>(                \
      const HEADSTART_UNPACK type &a, const HEADSTART_UNPACK type &b) {        \
    return b < a;                                                              \
  }                                                                            \
  HEADSTART_UNPACK head [[nodiscard]] constexpr bool operator<=(               \
      const HEADSTART_UNPACK type &a, const HEADSTART_UNPACK type &b) {        \
    return !(b < a);                                                           \
  }                                                                            \
  HEADSTART_UNPACK head [[nodiscard]] constexpr bool operator>=(               \
      const HEADSTART_UNPACK type &a, const HEADSTART_UNPACK type &b) {        \
    return !(a < b);                                                           \
  }                                                                            \
  static_assert(true)
#define HEADSTART_RELATIONS(name)                                              \
  HEADSTART_RELATIONS_OF((template <class... T>), (name<T...>))
// NOLINTEND(bugprone-macro-parentheses)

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

/// HEADSTART_POINTER_RELATIONS(name) defines every comparison for a class
/// template that owns a pointer, which its get() gives, also with nullptr.
// NOLINTBEGIN(bugprone-macro-parentheses): the sign is an operator.
#define HEADSTART_POINTER_RELATION(name, sign)                                 \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr bool operator sign(const name<T...> &a,              \
                                             const name<U...> &b) noexcept {   \
    return a.get() sign b.get();                                               \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator sign(const name<T...> &a,              \
                                             nullptr_t) noexcept {             \
    return a.get() sign static_cast<decltype(a.get())>(nullptr);               \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr bool operator sign(nullptr_t,                        \
                                             const name<T...> &b) noexcept {   \
    return static_cast<decltype(b.get())>(nullptr) sign b.get();               \
  }                                                                            \
  static_assert(true)
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
#define HEADSTART_POINTER_ORDER(name)                                          \
  template <class... T, class... U>                                            \
  [[nodiscard]] constexpr auto operator<=>(const name<T...> &a,                \
                                           const name<U...> &b) noexcept       \
      -> detail::three_way_of<detail::pointer_of<name<T...>>,                  \
                              detail::pointer_of<name<U...>>> {                \
    return a.get() <=> b.get();                                                \
  }                                                                            \
  template <class... T>                                                        \
  [[nodiscard]] constexpr auto operator<=>(const name<T...> &a,                \
                                           nullptr_t) noexcept                 \
      -> detail::three_way_of<detail::pointer_of<name<T...>>,                  \
                              detail::pointer_of<name<T...>>> {                \
    return a.get() <=> static_cast<decltype(a.get())>(nullptr);                \
  }                                                                            \
  static_assert(true)
#else
#define HEADSTART_POINTER_ORDER(name) static_assert(true)
#endif
#define HEADSTART_POINTER_RELATIONS(name)                                      \
  HEADSTART_POINTER_RELATION(name, ==);                                        \
  HEADSTART_POINTER_RELATION(name, !=);                                        \
  HEADSTART_POINTER_RELATION(name, <);                                         \
  HEADSTART_POINTER_RELATION(name, >);                                         \
  HEADSTART_POINTER_RELATION(name, <=);                                        \
  HEADSTART_POINTER_RELATION(name, >=);                                        \
  HEADSTART_POINTER_ORDER(name)
// NOLINTEND(bugprone-macro-parentheses)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
