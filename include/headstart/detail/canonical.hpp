#ifndef HEADSTART_DETAIL_CANONICAL_HPP
#define HEADSTART_DETAIL_CANONICAL_HPP

#include "float_parts.hpp"
#include "pick_below.hpp"
#include "wide_divide.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Random numbers from 0 to 1, which most distributions of <random> begin with.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// 2^Power, where Power is 126 at most.
template <class T, size_t Power>
inline constexpr T power_of_2 = static_cast<T>(1ULL << (Power / 2)) *
                                static_cast<T>(1ULL << (Power - (Power / 2)));

/// How to make a number with some random bits from a generator with `base`
/// different numbers. `count` of them are the digits of a large number, and
/// that divided by `divisor` is the result, unless it has more bits.
struct canonical_plan {
  size_t count;
  unsigned long long divisor;
  /// Whether 64 bits are enough for the large number.
  bool is_short;
};
/// The lowest 64 bits of number / 2^places, where that is 1 to 63.
constexpr unsigned long long drop_places(wide_number number,
                                         size_t places) noexcept {
  return (number.high << (64 - places)) | (number.low >> places);
}
/// The plan of the standard for 1 to 127 bits. base^count is the first power
/// that has more, and what it has more is the divisor.
constexpr canonical_plan plan_canonical(unsigned long long base,
                                        size_t bits) noexcept {
  // The power is a number of three words. `upper` has the first two of them.
  wide_number upper{0, 0};
  unsigned long long last = 1;
  for (size_t count = 0;; ++count) {
    const unsigned long long quotient =
        bits < 64    ? detail::drop_places({upper.low, last}, bits)
        : bits == 64 ? upper.low
                     : detail::drop_places(upper, bits - 64);
    if (quotient != 0) {
      return {count, quotient, upper.high == 0 && upper.low == 0};
    }
    const wide_number product = detail::multiply_wide(last, base);
    upper = detail::append_digit({0, upper.low}, base, product.high);
    last = product.low;
  }
}

/// A number of `Bits` bits, divided by 2^Bits, from a generator of random bits.
/// The first bits that it gives are the last ones of the number, and some of
/// them may be too many. No sum is ever rounded.
template <class T, size_t Bits, class Random>
constexpr T canonical_from_bits(Random &random) {
  constexpr size_t each =
      64 - static_cast<size_t>(detail::leading_zeros(most_drawn<Random>));
  constexpr size_t count = (Bits + each - 1) / each;
  constexpr size_t unused = (count * each) - Bits;
  T number = static_cast<T>(detail::draw(random) >> unused);
  T place = power_of_2<T, each - unused>;
  for (size_t i = 1; i < count; ++i) {
    number += static_cast<T>(detail::draw(random)) * place;
    place *= power_of_2<T, each>;
  }
  return number * (1 / power_of_2<T, Bits>);
}

/// The next number of `Bits` bits from any other generator, or a larger one,
/// which is too large.
template <class Random, size_t Bits>
inline constexpr canonical_plan plan_for =
    detail::plan_canonical(most_drawn<Random> + 1, Bits);
template <size_t Bits, class Random>
constexpr wide_number divide_few_draws(Random &random) {
  unsigned long long sum = 0;
  unsigned long long place = 1;
  for (size_t i = 0; i < plan_for<Random, Bits>.count; ++i) {
    sum += detail::draw(random) * place;
    place *= most_drawn<Random> + 1;
  }
  return {0, sum / plan_for<Random, Bits>.divisor};
}
/// The same with a long division, which begins with the last number.
template <size_t Bits, class Random>
constexpr wide_number divide_many_draws(Random &random) {
  constexpr unsigned long long base = most_drawn<Random> + 1;
  constexpr canonical_plan plan = plan_for<Random, Bits>;
  unsigned long long digits[plan.count]{};
  for (unsigned long long &digit : digits) {
    digit = detail::draw(random);
  }
  wide_number quotient{0, 0};
  unsigned long long rest = 0;
  for (size_t i = plan.count; i-- > 0;) {
    const divided_number next = detail::divide_wide(
        detail::append_digit({0, rest}, base, digits[i]), plan.divisor);
    quotient = detail::append_digit(quotient, base, next.quotient);
    rest = next.rest;
  }
  return quotient;
}
template <size_t Bits, class Random>
constexpr wide_number divide_draws(Random &random) {
  if constexpr (plan_for<Random, Bits>.is_short) {
    return detail::divide_few_draws<Bits>(random);
  } else {
    return detail::divide_many_draws<Bits>(random);
  }
}
template <class T, size_t Bits, class Random>
constexpr T canonical_by_division(Random &random) {
  wide_number number = detail::divide_draws<Bits>(random);
  while ((Bits < 64 ? number.low : number.high) >> (Bits % 64) != 0) {
    number = detail::divide_draws<Bits>(random);
  }
  T result = static_cast<T>(number.low);
  if constexpr (Bits > 64) {
    result += static_cast<T>(number.high) * power_of_2<T, 64>;
  }
  return result * (1 / power_of_2<T, Bits>);
}

} // namespace detail

/// A number from 0 to 1, but never 1. It is a multiple of 1 / 2^Bits, or of the
/// last digit that a T can have there, and each of them is as likely as the
/// others. All libraries give the same one, if they follow C++26.
template <class T, size_t Bits, class Random>
constexpr T generate_canonical(Random &random) {
  static_assert(detail::is_float<T>, "T is float, double or long double");
  constexpr auto most = static_cast<size_t>(detail::mantissa_bits<T>);
  constexpr size_t bits = Bits < most ? Bits : most;
  if constexpr (bits == 0) {
    return T(0);
  } else if constexpr ((detail::most_drawn<Random> &
                        (detail::most_drawn<Random> + 1)) == 0) {
    return detail::canonical_from_bits<T, bits>(random);
  } else {
    return detail::canonical_by_division<T, bits>(random);
  }
}

namespace detail {

/// generate_canonical() with all digits of a T.
template <class T, class Random> constexpr T canonical(Random &random) {
  return headstart::generate_canonical<T, size_t{mantissa_bits<T>}>(random);
}
/// The same without 0.
template <class T, class Random>
constexpr T positive_canonical(Random &random) {
  T share = detail::canonical<T>(random);
  while (share == 0) {
    share = detail::canonical<T>(random);
  }
  return share;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
