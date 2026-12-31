#ifndef HEADSTART_DETAIL_PAIR_HPP
#define HEADSTART_DETAIL_PAIR_HPP

#include "decay.hpp"
#include "relations.hpp"
#include "swap.hpp"
#include "tuple_protocol.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

HEADSTART_EXTENSIONS_ON

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says that two tuples follow, one with the arguments of each part.
struct piecewise_construct_t {
  explicit piecewise_construct_t() = default;
};
inline constexpr piecewise_construct_t piecewise_construct{};

namespace detail {
/// Whether a type has two parts that get<0> and get<1> give.
template <class T> inline constexpr bool is_pair_like = false;
template <class T, class U>
inline constexpr bool is_pair_like<pair<T, U>> = true;
template <class T, class U>
inline constexpr bool is_pair_like<tuple<T, U>> = true;
template <class T> inline constexpr bool is_pair_like<array<T, 2>> = true;

template <class T> void make_from_nothing(const T &) noexcept;
/// Whether `T value = {};` works.
template <class T, class = void>
inline constexpr bool is_made_of_nothing = false;
template <class T>
inline constexpr bool
    is_made_of_nothing<T, decltype(detail::make_from_nothing<T>({}))> = true;

/// Stands for the argument of an assignment that must not exist.
struct nothing_fits {};
} // namespace detail

/// Part 0 or 1 of a pair.
template <size_t Index, class T, class U>
[[nodiscard]] constexpr detail::nth_type_t<Index, T, U> &
get(pair<T, U> &p) noexcept {
  if constexpr (Index == 0) {
    return p.first;
  } else {
    return p.second;
  }
}
template <size_t Index, class T, class U>
[[nodiscard]] constexpr const detail::nth_type_t<Index, T, U> &
get(const pair<T, U> &p) noexcept {
  if constexpr (Index == 0) {
    return p.first;
  } else {
    return p.second;
  }
}
template <size_t Index, class T, class U>
[[nodiscard]] constexpr detail::nth_type_t<Index, T, U> &&
get(pair<T, U> &&p) noexcept {
  return static_cast<detail::nth_type_t<Index, T, U> &&>(
      headstart::get<Index>(p));
}
template <size_t Index, class T, class U>
[[nodiscard]] constexpr const detail::nth_type_t<Index, T, U> &&
get(const pair<T, U> &&p) noexcept {
  return static_cast<const detail::nth_type_t<Index, T, U> &&>(
      headstart::get<Index>(p));
}

/// Two values of any types.
template <class First, class Second> struct pair {
  using first_type = First;
  using second_type = Second;
  First first;
  Second second;

  pair(const pair &) = default;
  pair(pair &&) = default;

  template <class T = First, class U = Second,
            bool Yes = __is_constructible(T) && __is_constructible(U),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!detail::is_made_of_nothing<T> ||
                     !detail::is_made_of_nothing<U>)
      pair() noexcept(is_nothrow_constructible_v<T> &&
                      is_nothrow_constructible_v<U>)
      : first(), second() {}

  template <class T = First, class U = Second,
            bool Yes = __is_constructible(T, const T &) &&
                       __is_constructible(U, const U &),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!is_convertible_v<const T &, T> ||
                     !is_convertible_v<const U &, U>)
      pair(const First &a, const Second &b) noexcept(
          is_nothrow_constructible_v<First, const First &> &&
          is_nothrow_constructible_v<Second, const Second &>)
      : first(a), second(b) {}

  template <class T = First, class U = Second,
            bool Yes = __is_constructible(First, T) &&
                       __is_constructible(Second, U),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!is_convertible_v<T, First> ||
                     !is_convertible_v<U, Second>)
      pair(T &&a, U &&b) noexcept(is_nothrow_constructible_v<First, T> &&
                                  is_nothrow_constructible_v<Second, U>)
      : first(static_cast<T &&>(a)), second(static_cast<U &&>(b)) {}

  /// From another pair, or from anything else that has two parts.
  template <class Other,
            enable_if_t<detail::is_pair_like<remove_cvref_t<Other>> &&
                            !is_same_v<remove_cvref_t<Other>, pair>,
                        int> = 0,
            class T = decltype(get<0>(declval<Other>())),
            class U = decltype(get<1>(declval<Other>())),
            bool Yes = __is_constructible(First, T) &&
                       __is_constructible(Second, U),
            enable_if_t<Yes, int> = 0>
  constexpr explicit(!is_convertible_v<T, First> ||
                     !is_convertible_v<U, Second>)
      pair(Other &&other) noexcept(is_nothrow_constructible_v<First, T> &&
                                   is_nothrow_constructible_v<Second, U>)
      : first(get<0>(static_cast<Other &&>(other))),
        second(get<1>(static_cast<Other &&>(other))) {}

  /// Each part is made in place of the arguments in one of the tuples.
  template <class... T, class... U>
  constexpr pair(piecewise_construct_t, tuple<T...> a, tuple<U...> b) noexcept(
      is_nothrow_constructible_v<First, T...> &&
      is_nothrow_constructible_v<Second, U...>)
      : pair(a, b, index_sequence_for<T...>(), index_sequence_for<U...>()) {}

  constexpr pair &operator=(
      const conditional_t<detail::copies<First> && detail::copies<Second>, pair,
                          detail::nothing_fits>
          &other) noexcept(detail::assigns_quietly<First &, const First &> &&
                           detail::assigns_quietly<Second &, const Second &>) {
    first = other.first;
    second = other.second;
    return *this;
  }
  constexpr pair &
  operator=(conditional_t<detail::assigns<First &, First> &&
                              detail::assigns<Second &, Second>,
                          pair, detail::nothing_fits>
                &&other) noexcept(detail::assigns_quietly<First &, First> &&
                                  detail::assigns_quietly<Second &, Second>) {
    first = static_cast<First &&>(other.first);
    second = static_cast<Second &&>(other.second);
    return *this;
  }
  template <
      class Other,
      enable_if_t<detail::is_pair_like<remove_cvref_t<Other>> &&
                      !is_same_v<remove_cvref_t<Other>, pair>,
                  int> = 0,
      bool Yes = __is_assignable(First &, decltype(get<0>(declval<Other>()))) &&
                 __is_assignable(Second &, decltype(get<1>(declval<Other>()))),
      enable_if_t<Yes, int> = 0>
  constexpr pair &operator=(Other &&other) {
    first = get<0>(static_cast<Other &&>(other));
    second = get<1>(static_cast<Other &&>(other));
    return *this;
  }

  // A pair of references that is const itself: the references are assigned to.
  constexpr const pair &operator=(
      const conditional_t<detail::assigns<const First &, const First &> &&
                              detail::assigns<const Second &, const Second &>,
                          pair, detail::nothing_fits> &other) const {
    first = other.first;
    second = other.second;
    return *this;
  }
  constexpr const pair &
  operator=(conditional_t<detail::assigns<const First &, First> &&
                              detail::assigns<const Second &, Second>,
                          pair, detail::nothing_fits> &&other) const {
    first = static_cast<First &&>(other.first);
    second = static_cast<Second &&>(other.second);
    return *this;
  }
  template <class Other,
            enable_if_t<detail::is_pair_like<remove_cvref_t<Other>> &&
                            !is_same_v<remove_cvref_t<Other>, pair>,
                        int> = 0,
            bool Yes = __is_assignable(const First &,
                                       decltype(get<0>(declval<Other>()))) &&
                       __is_assignable(const Second &,
                                       decltype(get<1>(declval<Other>()))),
            enable_if_t<Yes, int> = 0>
  constexpr const pair &operator=(Other &&other) const {
    first = get<0>(static_cast<Other &&>(other));
    second = get<1>(static_cast<Other &&>(other));
    return *this;
  }

  constexpr void swap(pair &other) noexcept(is_nothrow_swappable_v<First> &&
                                            is_nothrow_swappable_v<Second>) {
    detail::swap_values(first, other.first);
    detail::swap_values(second, other.second);
  }
  constexpr void swap(const pair &other) const
      noexcept(is_nothrow_swappable_v<const First> &&
               is_nothrow_swappable_v<const Second>) {
    detail::swap_values(first, other.first);
    detail::swap_values(second, other.second);
  }

private:
  template <class T, class U, size_t... I, size_t... J>
  constexpr pair(T &a, U &b, index_sequence<I...>, index_sequence<J...>)
      : first(static_cast<tuple_element_t<I, T> &&>(get<I>(a))...),
        second(static_cast<tuple_element_t<J, U> &&>(get<J>(b))...) {}
};
template <class T, class U> pair(T, U) -> pair<T, U>;

template <class T, class U>
constexpr auto swap(pair<T, U> &a, pair<T, U> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<is_swappable_v<T> && is_swappable_v<U>> {
  a.swap(b);
}
template <class T, class U>
constexpr auto swap(const pair<T, U> &a,
                    const pair<T, U> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<is_swappable_v<const T> && is_swappable_v<const U>> {
  a.swap(b);
}

/// A pair of these two values. A reference_wrapper becomes a reference.
template <class T, class U, class... Never>
[[nodiscard]] constexpr pair<unwrap_ref_decay_t<T>, unwrap_ref_decay_t<U>>
make_pair(T &&a, U &&b, detail::never<Never>...) {
  return pair<unwrap_ref_decay_t<T>, unwrap_ref_decay_t<U>>(
      static_cast<T &&>(a), static_cast<U &&>(b));
}

template <class T, class U, class V, class W>
[[nodiscard]] constexpr auto operator==(const pair<T, U> &a,
                                        const pair<V, W> &b)
    -> decltype(static_cast<bool>(a.first == b.first),
                static_cast<bool>(a.second == b.second)) {
  return a.first == b.first && a.second == b.second;
}
/// The first parts decide. Only if they are equal, the second ones do.
template <class T, class U, class V, class W>
[[nodiscard]] constexpr auto operator<(const pair<T, U> &a, const pair<V, W> &b)
    -> decltype(static_cast<bool>(a.first < b.first),
                static_cast<bool>(b.first < a.first),
                static_cast<bool>(a.second < b.second)) {
  if (a.first < b.first) {
    return true;
  }
  return !(b.first < a.first) && a.second < b.second;
}
HEADSTART_MIXED_RELATIONS(pair);
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class T, class U, class V, class W>
[[nodiscard]] constexpr auto operator<=>(const pair<T, U> &a,
                                         const pair<V, W> &b)
    -> detail::common_order<detail::order_of<T, V>, detail::order_of<U, W>> {
  if (auto first = detail::compare(a.first, b.first, 0); first != 0) {
    return first;
  }
  return detail::compare(a.second, b.second, 0);
}
#endif

/// The part of this type. It has to be the only one.
template <class T, class U>
[[nodiscard]] constexpr T &get(pair<T, U> &p) noexcept {
  return p.first;
}
template <class T, class U>
[[nodiscard]] constexpr const T &get(const pair<T, U> &p) noexcept {
  return p.first;
}
template <class T, class U>
[[nodiscard]] constexpr T &&get(pair<T, U> &&p) noexcept {
  return static_cast<T &&>(p.first);
}
template <class T, class U>
[[nodiscard]] constexpr const T &&get(const pair<T, U> &&p) noexcept {
  return static_cast<const T &&>(p.first);
}
template <class T, class U>
[[nodiscard]] constexpr T &get(pair<U, T> &p) noexcept {
  return p.second;
}
template <class T, class U>
[[nodiscard]] constexpr const T &get(const pair<U, T> &p) noexcept {
  return p.second;
}
template <class T, class U>
[[nodiscard]] constexpr T &&get(pair<U, T> &&p) noexcept {
  return static_cast<T &&>(p.second);
}
template <class T, class U>
[[nodiscard]] constexpr const T &&get(const pair<U, T> &&p) noexcept {
  return static_cast<const T &&>(p.second);
}

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_TUPLE_SIZE(2, (headstart::pair<T, U>), class T, class U);
HEADSTART_EXTENSIONS_OFF

#endif
