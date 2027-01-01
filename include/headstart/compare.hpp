#ifndef HEADSTART_COMPARE_HPP
#define HEADSTART_COMPARE_HPP

#include "detail/arithmetic.hpp"
#include "detail/concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The results of <=>, and what is made of them, as in <compare>. The orderings
/// themselves are the ones of std, because the compiler knows them by name. In
/// C++17 this header is empty.

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
#include "detail/orderings.hpp"

namespace headstart {
inline namespace HEADSTART_ABI {

using std::partial_ordering;
using std::strong_ordering;
using std::weak_ordering;

[[nodiscard]] constexpr bool is_eq(partial_ordering order) noexcept {
  return order == 0;
}
[[nodiscard]] constexpr bool is_neq(partial_ordering order) noexcept {
  return order != 0;
}
[[nodiscard]] constexpr bool is_lt(partial_ordering order) noexcept {
  return order < 0;
}
[[nodiscard]] constexpr bool is_lteq(partial_ordering order) noexcept {
  return order <= 0;
}
[[nodiscard]] constexpr bool is_gt(partial_ordering order) noexcept {
  return order > 0;
}
[[nodiscard]] constexpr bool is_gteq(partial_ordering order) noexcept {
  return order >= 0;
}

namespace detail {
/// 3 for strong_ordering, 2 and 1 for the weaker ones, 0 for other types.
template <class T>
inline constexpr int strength = is_same_v<T, strong_ordering>    ? 3
                                : is_same_v<T, weak_ordering>    ? 2
                                : is_same_v<T, partial_ordering> ? 1
                                                                 : 0;
template <int> struct ordering_of {
  using type = void;
};
template <> struct ordering_of<1> {
  using type = partial_ordering;
};
template <> struct ordering_of<2> {
  using type = weak_ordering;
};
template <> struct ordering_of<3> {
  using type = strong_ordering;
};
template <class... T> constexpr int least_strength() {
  int least = 3;
  ((least = strength<T> < least ? strength<T> : least), ...);
  return least;
}
} // namespace detail
/// The strongest ordering to which all of these can be converted, void if one
/// of them isn't an ordering.
template <class... T>
struct common_comparison_category
    : detail::ordering_of<detail::least_strength<T...>()> {};
template <class... T>
using common_comparison_category_t =
    typename common_comparison_category<T...>::type;

namespace detail {
template <class T, class Order>
concept compares_as = same_as<common_comparison_category_t<T, Order>, Order>;
} // namespace detail
/// Whether <=> works for the type and gives at least this ordering.
template <class T, class Order = partial_ordering>
concept three_way_comparable =
    detail::equality_comparable_both_ways<T, T> &&
    detail::ordered_both_ways<T, T> &&
    requires(detail::read_only<T> a, detail::read_only<T> b) {
      { a <=> b } -> detail::compares_as<Order>;
    };
template <class T, class U, class Order = partial_ordering>
concept three_way_comparable_with =
    three_way_comparable<T, Order> && three_way_comparable<U, Order> &&
    common_reference_with<detail::read_only<T>, detail::read_only<U>> &&
    three_way_comparable<
        common_reference_t<detail::read_only<T>, detail::read_only<U>>,
        Order> &&
    detail::equality_comparable_both_ways<T, U> &&
    detail::ordered_both_ways<T, U> &&
    requires(detail::read_only<T> a, detail::read_only<U> b) {
      { a <=> b } -> detail::compares_as<Order>;
      { b <=> a } -> detail::compares_as<Order>;
    };

template <class T, class U = T> struct compare_three_way_result {};
template <class T, class U>
  requires requires(detail::read_only<T> a, detail::read_only<U> b) { a <=> b; }
struct compare_three_way_result<T, U> {
  using type = decltype(declval<detail::read_only<T>>() <=>
                        declval<detail::read_only<U>>());
};
/// What a <=> b gives.
template <class T, class U = T>
using compare_three_way_result_t =
    typename compare_three_way_result<T, U>::type;

/// a <=> b as an object.
struct compare_three_way {
  using is_transparent = void;
  template <class T, class U>
    requires three_way_comparable_with<T, U>
  [[nodiscard]] constexpr auto operator()(T &&a, U &&b) const
      noexcept(noexcept(static_cast<T &&>(a) <=> static_cast<U &&>(b))) {
#if HEADSTART_MSVC
    // In a constant 1.0 <=> NaN is less for Visual Studio.
    if constexpr (detail::is_float<remove_cvref_t<T>> &&
                  detail::is_float<remove_cvref_t<U>>) {
      return a > b    ? partial_ordering::greater
             : b > a  ? partial_ordering::less
             : a == b ? partial_ordering::equivalent
                      : partial_ordering::unordered;
    } else
#endif
    {
      return static_cast<T &&>(a) <=> static_cast<U &&>(b);
    }
  }
};

namespace detail {
/// Whether the sign is a minus, also that of a zero or a NaN. The type stays,
/// because some processors take the sign from a NaN when they convert it.
template <class T> constexpr bool has_minus(T value) noexcept {
#if HEADSTART_MSVC
  return __builtin_bit_cast(typename sized_integer<sizeof(T)>::with_sign,
                            value) < 0;
#else
  if constexpr (sizeof(T) > 8) {
    return __builtin_copysignl(1.0L, value) < 0;
  } else if constexpr (sizeof(T) == 8) {
    return __builtin_copysign(1.0, static_cast<double>(value)) < 0;
  } else {
    return __builtin_copysignf(1.0F, static_cast<float>(value)) < 0;
  }
#endif
}
/// By value: a NaN is above or below all numbers, and zeros have a sign.
template <class T>
constexpr strong_ordering total_order_by_value(T a, T b) noexcept {
  // In a constant GCC 10 and 11 don't compare a NaN with <.
  if (!detail::is_nan(a) && !detail::is_nan(b) && a != b) {
    return a < b ? strong_ordering::less : strong_ordering::greater;
  }
  const auto place = [](T value) {
    const int size = detail::is_nan(value) ? 2 : (value == 0 ? 1 : 0);
    return detail::has_minus(value) ? -size : size;
  };
  return place(a) <=> place(b);
}
/// The order that the standard for floating point gives to all values: -NaN,
/// numbers, -0, +0, numbers, NaN.
template <class T> constexpr strong_ordering total_order(T a, T b) noexcept {
#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC
  if constexpr (sizeof(T) <= 8) {
    // As whole numbers they are in this order, but the negative ones the other
    // way round.
    using bits = typename sized_integer<sizeof(T)>::with_sign;
    constexpr auto largest =
        static_cast<bits>(static_cast<unsigned_of<bits>>(-1) >> 1);
    const bits x = __builtin_bit_cast(bits, a);
    const bits y = __builtin_bit_cast(bits, b);
    return static_cast<bits>(x < 0 ? x ^ largest : x) <=>
           static_cast<bits>(y < 0 ? y ^ largest : y);
  } else
#endif
  {
    return detail::total_order_by_value(a, b);
  }
}
/// The same, but equal numbers are equivalent, and so are all NaNs of a sign.
template <class T> constexpr weak_ordering weak_total_order(T a, T b) noexcept {
  if (a == b) {
    return weak_ordering::equivalent;
  }
  return detail::total_order_by_value(a, b);
}
} // namespace detail

namespace ordering_detail {
// These hide the objects with the same names, so that the arguments alone lead
// to a function of the user.
template <class T> void strong_order(T, T, T) = delete;
template <class T> void weak_order(T, T, T) = delete;
template <class T> void partial_order(T, T, T) = delete;

template <class T, class U>
concept alike = same_as<decay_t<T>, decay_t<U>>;

#define HEADSTART_FORWARD(call) call(static_cast<T &&>(a), static_cast<U &&>(b))
template <class T, class U>
concept own_strong = requires(T &&a, U &&b) {
  strong_ordering(HEADSTART_FORWARD(strong_order));
};
template <class T, class U>
concept own_weak =
    requires(T &&a, U &&b) { weak_ordering(HEADSTART_FORWARD(weak_order)); };
template <class T, class U>
concept own_partial = requires(T &&a, U &&b) {
  partial_ordering(HEADSTART_FORWARD(partial_order));
};
template <class T, class U, class Order>
concept three_way =
    requires(T &&a, U &&b) { Order(HEADSTART_FORWARD(compare_three_way{})); };

// Which way the operators below go: a function of the user, the order of
// floating point, <=>, or the next stronger order.
enum class way { none, own, number, three_way, stronger };

template <class T, class U> constexpr way strong_way() {
  if constexpr (!alike<T, U>) {
    return way::none;
  } else if constexpr (own_strong<T, U>) {
    return way::own;
  } else if constexpr (floating_point<decay_t<T>>) {
    return way::number;
  } else {
    return three_way<T, U, strong_ordering> ? way::three_way : way::none;
  }
}
template <class T, class U> constexpr way weak_way() {
  if constexpr (!alike<T, U>) {
    return way::none;
  } else if constexpr (own_weak<T, U>) {
    return way::own;
  } else if constexpr (floating_point<decay_t<T>>) {
    return way::number;
  } else if constexpr (three_way<T, U, weak_ordering>) {
    return way::three_way;
  } else {
    return strong_way<T, U>() != way::none ? way::stronger : way::none;
  }
}
template <class T, class U> constexpr way partial_way() {
  if constexpr (!alike<T, U>) {
    return way::none;
  } else if constexpr (own_partial<T, U>) {
    return way::own;
  } else if constexpr (three_way<T, U, partial_ordering>) {
    return way::three_way;
  } else {
    return weak_way<T, U>() != way::none ? way::stronger : way::none;
  }
}

struct strong {
  template <class T, class U>
    requires(strong_way<T, U>() == way::own)
  [[nodiscard]] constexpr strong_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(strong_ordering(HEADSTART_FORWARD(strong_order)))) {
    return strong_ordering(HEADSTART_FORWARD(strong_order));
  }
  template <class T, class U>
    requires(strong_way<T, U>() == way::number)
  [[nodiscard]] constexpr strong_ordering operator()(T &&a,
                                                     U &&b) const noexcept {
    return detail::total_order<decay_t<T>>(a, b);
  }
  template <class T, class U>
    requires(strong_way<T, U>() == way::three_way)
  [[nodiscard]] constexpr strong_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(compare_three_way{}))) {
    return strong_ordering(HEADSTART_FORWARD(compare_three_way{}));
  }
};
struct weak {
  template <class T, class U>
    requires(weak_way<T, U>() == way::own)
  [[nodiscard]] constexpr weak_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(weak_ordering(HEADSTART_FORWARD(weak_order)))) {
    return weak_ordering(HEADSTART_FORWARD(weak_order));
  }
  template <class T, class U>
    requires(weak_way<T, U>() == way::number)
  [[nodiscard]] constexpr weak_ordering operator()(T &&a,
                                                   U &&b) const noexcept {
    return detail::weak_total_order<decay_t<T>>(a, b);
  }
  template <class T, class U>
    requires(weak_way<T, U>() == way::three_way)
  [[nodiscard]] constexpr weak_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(compare_three_way{}))) {
    return weak_ordering(HEADSTART_FORWARD(compare_three_way{}));
  }
  template <class T, class U>
    requires(weak_way<T, U>() == way::stronger)
  [[nodiscard]] constexpr weak_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(strong{}))) {
    return HEADSTART_FORWARD(strong{});
  }
};
struct partial {
  template <class T, class U>
    requires(partial_way<T, U>() == way::own)
  [[nodiscard]] constexpr partial_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(partial_ordering(HEADSTART_FORWARD(partial_order)))) {
    return partial_ordering(HEADSTART_FORWARD(partial_order));
  }
  template <class T, class U>
    requires(partial_way<T, U>() == way::three_way)
  [[nodiscard]] constexpr partial_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(compare_three_way{}))) {
    return partial_ordering(HEADSTART_FORWARD(compare_three_way{}));
  }
  template <class T, class U>
    requires(partial_way<T, U>() == way::stronger)
  [[nodiscard]] constexpr partial_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(weak{}))) {
    return HEADSTART_FORWARD(weak{});
  }
};

template <class Best, class T, class U>
concept orders =
    requires(const Best &best, T &&a, U &&b) { HEADSTART_FORWARD(best); };
template <class T, class U>
concept has_equal_and_less = requires(T &&a, U &&b) {
  { a == b } -> convertible_to<bool>;
  { a < b } -> convertible_to<bool>;
};
/// An ordering that also takes types with nothing but == and <.
template <class Best, class Order> struct fallback {
  template <class T, class U>
    requires alike<T, U> && orders<Best, T, U>
  [[nodiscard]] constexpr Order operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(Best{}))) {
    return HEADSTART_FORWARD(Best{});
  }
  template <class T, class U>
    requires alike<T, U> && (!orders<Best, T, U>) && has_equal_and_less<T, U>
  [[nodiscard]] constexpr Order operator()(T &&a, U &&b) const
      noexcept(noexcept(static_cast<bool>(a == b), static_cast<bool>(a < b))) {
    if (a == b) {
      return Order::equivalent;
    }
    return a < b ? Order::less : Order::greater;
  }
};
/// Without a stronger order two objects can also have none at all.
template <> struct fallback<partial, partial_ordering> {
  template <class T, class U>
    requires alike<T, U> && orders<partial, T, U>
  [[nodiscard]] constexpr partial_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(HEADSTART_FORWARD(partial{}))) {
    return HEADSTART_FORWARD(partial{});
  }
  template <class T, class U>
    requires alike<T, U> && (!orders<partial, T, U>) &&
             has_equal_and_less<T, U> && requires(T &&a, U &&b) {
               { b < a } -> convertible_to<bool>;
             }
  [[nodiscard]] constexpr partial_ordering operator()(T &&a, U &&b) const
      noexcept(noexcept(static_cast<bool>(a == b), static_cast<bool>(a < b),
                        static_cast<bool>(b < a))) {
    if (a == b) {
      return partial_ordering::equivalent;
    }
    if (a < b) {
      return partial_ordering::less;
    }
    return b < a ? partial_ordering::greater : partial_ordering::unordered;
  }
};
#undef HEADSTART_FORWARD
} // namespace ordering_detail

inline namespace functions {
/// Compare two objects of one type with the function of that name that comes
/// with it, else with <=>. All floating-point values have a place in the strong
/// and in the weak order.
inline constexpr ordering_detail::strong strong_order{};
inline constexpr ordering_detail::weak weak_order{};
inline constexpr ordering_detail::partial partial_order{};
/// The same, and with == and < if there is nothing else.
inline constexpr ordering_detail::fallback<ordering_detail::strong,
                                           strong_ordering>
    compare_strong_order_fallback{};
inline constexpr ordering_detail::fallback<ordering_detail::weak, weak_ordering>
    compare_weak_order_fallback{};
inline constexpr ordering_detail::fallback<ordering_detail::partial,
                                           partial_ordering>
    compare_partial_order_fallback{};
} // namespace functions

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
