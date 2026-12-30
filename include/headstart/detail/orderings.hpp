#ifndef HEADSTART_DETAIL_ORDERINGS_HPP
#define HEADSTART_DETAIL_ORDERINGS_HPP

/// \file
/// The three types that a <=> b can have. Compilers look for them in std and
/// read their only member, so a program without any C++ library gets them from
/// here.

#if __has_include(<compare>)
#include <compare>
#else
#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Made from the 0 in `order < 0`.
struct only_zero {
  constexpr only_zero(only_zero *) noexcept {}
};

/// How an ordering is compared with 0, and with another one. Its value is -1, 0
/// or 1, or 2 where two things have no order.
template <class Order> class compared_with_zero {
  static constexpr int value_of(Order order) noexcept { return order.value_; }

  friend constexpr bool operator==(Order a, Order b) noexcept {
    return value_of(a) == value_of(b);
  }
  friend constexpr bool operator==(Order a, only_zero) noexcept {
    return value_of(a) == 0;
  }
  friend constexpr bool operator<(Order a, only_zero) noexcept {
    return value_of(a) == -1;
  }
  friend constexpr bool operator>(Order a, only_zero) noexcept {
    return value_of(a) == 1;
  }
  friend constexpr bool operator<=(Order a, only_zero) noexcept {
    return value_of(a) <= 0;
  }
  friend constexpr bool operator>=(Order a, only_zero) noexcept {
    return value_of(a) == 0 || value_of(a) == 1;
  }
  friend constexpr bool operator<(only_zero, Order b) noexcept { return b > 0; }
  friend constexpr bool operator>(only_zero, Order b) noexcept { return b < 0; }
  friend constexpr bool operator<=(only_zero, Order b) noexcept {
    return b >= 0;
  }
  friend constexpr bool operator>=(only_zero, Order b) noexcept {
    return b <= 0;
  }
  friend constexpr Order operator<=>(Order a, only_zero) noexcept { return a; }
  friend constexpr Order operator<=>(only_zero, Order b) noexcept {
    return b > 0 ? Order::less : b < 0 ? Order::greater : b;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

namespace std {
class partial_ordering
    : headstart::detail::compared_with_zero<partial_ordering> {
public:
  static const partial_ordering less;
  static const partial_ordering equivalent;
  static const partial_ordering greater;
  static const partial_ordering unordered;

private:
  friend headstart::detail::compared_with_zero<partial_ordering>;
  friend class weak_ordering;
  friend class strong_ordering;
  constexpr explicit partial_ordering(signed char value) noexcept
      : value_(value) {}

  signed char value_;
};
inline constexpr partial_ordering partial_ordering::less(-1);
inline constexpr partial_ordering partial_ordering::equivalent(0);
inline constexpr partial_ordering partial_ordering::greater(1);
inline constexpr partial_ordering partial_ordering::unordered(2);

class weak_ordering : headstart::detail::compared_with_zero<weak_ordering> {
public:
  static const weak_ordering less;
  static const weak_ordering equivalent;
  static const weak_ordering greater;

  constexpr operator partial_ordering() const noexcept {
    return partial_ordering(value_);
  }

private:
  friend headstart::detail::compared_with_zero<weak_ordering>;
  friend class strong_ordering;
  constexpr explicit weak_ordering(signed char value) noexcept
      : value_(value) {}

  signed char value_;
};
inline constexpr weak_ordering weak_ordering::less(-1);
inline constexpr weak_ordering weak_ordering::equivalent(0);
inline constexpr weak_ordering weak_ordering::greater(1);

class strong_ordering : headstart::detail::compared_with_zero<strong_ordering> {
public:
  static const strong_ordering less;
  static const strong_ordering equal;
  static const strong_ordering equivalent;
  static const strong_ordering greater;

  constexpr operator partial_ordering() const noexcept {
    return partial_ordering(value_);
  }
  constexpr operator weak_ordering() const noexcept {
    return weak_ordering(value_);
  }

private:
  friend headstart::detail::compared_with_zero<strong_ordering>;
  constexpr explicit strong_ordering(signed char value) noexcept
      : value_(value) {}

  signed char value_;
};
inline constexpr strong_ordering strong_ordering::less(-1);
inline constexpr strong_ordering strong_ordering::equal(0);
inline constexpr strong_ordering strong_ordering::equivalent(0);
inline constexpr strong_ordering strong_ordering::greater(1);
} // namespace std

#endif
#endif
