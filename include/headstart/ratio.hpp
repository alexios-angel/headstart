#ifndef HEADSTART_RATIO_HPP
#define HEADSTART_RATIO_HPP

#include "detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Fractions that are known when a program is compiled.
///
///     using third = hs::ratio_add<hs::ratio<1, 4>, hs::ratio<1, 12>>;
///     static_assert(third::num == 1 && third::den == 3);
///
/// All results are exact and in lowest terms. One that is too large for that
/// is an error.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_MSVC
using largest_int = long long; // intmax_t
#else
using largest_int = __INTMAX_TYPE__;
#endif
#ifdef __SIZEOF_INT128__
using sum_int = int128;
#else
using sum_int = largest_int; // two numbers that cancel have to fit, too
#endif

/// The largest intmax_t, whose negative counterpart is the smallest number that
/// a ratio takes.
inline constexpr largest_int largest_ratio = ~0ULL >> 1U;

/// The largest number that divides both.
constexpr largest_int common_divisor(largest_int a, largest_int b) noexcept {
  if (b != 0) {
    return detail::common_divisor(b, a % b);
  }
  return a < 0 ? -a : a;
}

/// Whether a / b < c / d, without a product that could be too large. If the
/// whole parts are equal the rests tell it: x < y when 1 / y < 1 / x.
constexpr bool is_less_fraction(largest_int a, largest_int b, largest_int c,
                                largest_int d) noexcept {
  const bool below = a % b < 0;
  const bool other_below = c % d < 0;
  const largest_int whole = (a / b) - (below ? 1 : 0);
  const largest_int other_whole = (c / d) - (other_below ? 1 : 0);
  const largest_int rest = (a % b) + (below ? b : 0);
  const largest_int other_rest = (c % d) + (other_below ? d : 0);
  if (whole != other_whole || other_rest == 0) {
    return whole < other_whole;
  }
  return rest == 0 || detail::is_less_fraction(d, other_rest, b, rest);
}

} // namespace detail

/// N / D in lowest terms. Only the numerator can be negative.
template <detail::largest_int N, detail::largest_int D = 1> class ratio {
  static_assert(D != 0, "a denominator can't be 0");
  static_assert(N >= -detail::largest_ratio && D >= -detail::largest_ratio,
                "the most negative number has no counterpart");
  static constexpr detail::largest_int divisor =
      detail::common_divisor(N, D) * (D < 0 ? -1 : 1);

public:
  static constexpr detail::largest_int num = N / divisor;
  static constexpr detail::largest_int den = D / divisor;
  using type = ratio<num, den>;
};

namespace detail {

template <class> inline constexpr bool is_ratio = false;
template <largest_int N, largest_int D>
inline constexpr bool is_ratio<ratio<N, D>> = true;

template <class R1, class R2> struct ratio_product {
  static_assert(is_ratio<R1> && is_ratio<R2>, "only ratios can be multiplied");
  static constexpr largest_int first = common_divisor(R1::num, R2::den);
  static constexpr largest_int second = common_divisor(R2::num, R1::den);
  using type = ratio<(R1::num / first) * (R2::num / second),
                     (R1::den / second) * (R2::den / first)>;
};

template <class R1, class R2> struct ratio_sum {
  static_assert(is_ratio<R1> && is_ratio<R2>, "only ratios can be added");
  static constexpr largest_int shared = common_divisor(R1::den, R2::den);
  static constexpr sum_int sum = (sum_int{R1::num} * (R2::den / shared)) +
                                 (sum_int{R2::num} * (R1::den / shared));
  static constexpr largest_int divisor = common_divisor(shared, sum % shared);
  static constexpr sum_int num = sum / divisor;
  static_assert(num <= largest_ratio && num >= -largest_ratio,
                "this sum is too large");
  using type = ratio<static_cast<largest_int>(num),
                     (R1::den / divisor) * (R2::den / shared)>;
};

} // namespace detail

template <class R1, class R2>
using ratio_add = typename detail::ratio_sum<R1, R2>::type;
template <class R1, class R2>
using ratio_subtract =
    typename detail::ratio_sum<R1, ratio<-R2::num, R2::den>>::type;
template <class R1, class R2>
using ratio_multiply = typename detail::ratio_product<R1, R2>::type;
template <class R1, class R2>
using ratio_divide =
    typename detail::ratio_product<R1, ratio<R2::den, R2::num>>::type;

template <class R1, class R2>
struct ratio_equal : bool_constant<R1::num == R2::num && R1::den == R2::den> {
  static_assert(detail::is_ratio<R1> && detail::is_ratio<R2>,
                "only ratios can be compared");
};
template <class R1, class R2>
struct ratio_less : bool_constant<detail::is_less_fraction(R1::num, R1::den,
                                                           R2::num, R2::den)> {
  static_assert(detail::is_ratio<R1> && detail::is_ratio<R2>,
                "only ratios can be compared");
};
template <class R1, class R2>
struct ratio_not_equal : bool_constant<!ratio_equal<R1, R2>::value> {};
template <class R1, class R2>
struct ratio_less_equal : bool_constant<!ratio_less<R2, R1>::value> {};
template <class R1, class R2>
struct ratio_greater : bool_constant<ratio_less<R2, R1>::value> {};
template <class R1, class R2>
struct ratio_greater_equal : bool_constant<!ratio_less<R1, R2>::value> {};

template <class R1, class R2>
inline constexpr bool ratio_equal_v = ratio_equal<R1, R2>::value;
template <class R1, class R2>
inline constexpr bool ratio_not_equal_v = ratio_not_equal<R1, R2>::value;
template <class R1, class R2>
inline constexpr bool ratio_less_v = ratio_less<R1, R2>::value;
template <class R1, class R2>
inline constexpr bool ratio_less_equal_v = ratio_less_equal<R1, R2>::value;
template <class R1, class R2>
inline constexpr bool ratio_greater_v = ratio_greater<R1, R2>::value;
template <class R1, class R2>
inline constexpr bool ratio_greater_equal_v =
    ratio_greater_equal<R1, R2>::value;

// zepto and zetta, and what lies beyond them, need an intmax_t with more than
// 64 bits. No compiler has one.
using atto = ratio<1, 1'000'000'000'000'000'000>;
using femto = ratio<1, 1'000'000'000'000'000>;
using pico = ratio<1, 1'000'000'000'000>;
using nano = ratio<1, 1'000'000'000>;
using micro = ratio<1, 1'000'000>;
using milli = ratio<1, 1'000>;
using centi = ratio<1, 100>;
using deci = ratio<1, 10>;
using deca = ratio<10>;
using hecto = ratio<100>;
using kilo = ratio<1'000>;
using mega = ratio<1'000'000>;
using giga = ratio<1'000'000'000>;
using tera = ratio<1'000'000'000'000>;
using peta = ratio<1'000'000'000'000'000>;
using exa = ratio<1'000'000'000'000'000'000>;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
