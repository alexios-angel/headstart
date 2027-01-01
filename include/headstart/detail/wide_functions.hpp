#ifndef HEADSTART_DETAIL_WIDE_FUNCTIONS_HPP
#define HEADSTART_DETAIL_WIDE_FUNCTIONS_HPP

#include "wide_float.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Roots, powers, logarithms and angles with 256 bits or more. Each one starts
/// with a guess in double, which only decides how soon it is done.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// How many words are enough to round to a T: twice its bits, and some more.
template <class T>
inline constexpr int words_for = mantissa_bits<T> > 64 ? 6 : 4;

inline constexpr uint64 ln_2_words[6] = {
    0xb17217f7d1cf79ab, 0xc9e3b39803f2f6af, 0x40f343267298b62d,
    0x8a0d175b8baafa2b, 0xe7b876206debac98, 0x559552fb4afa1b10,
};
inline constexpr uint64 half_pi_words[6] = {
    0xc90fdaa22168c234, 0xc4c6628b80dc1cd1, 0x29024e088a67cc74,
    0x020bbea63b139b22, 0x514a08798e3404dd, 0xef9519b3cd3a431b,
};
template <int Words>
inline constexpr wide_float<Words> ln_2 =
    detail::normalize<Words>(ln_2_words, 0, false);
template <int Words>
inline constexpr wide_float<Words> half_pi =
    detail::normalize<Words>(half_pi_words, 1, false);

/// The number without its last 48 bits, rounded. What is exact stays so, and
/// what only missed it by the errors of the calculation becomes exact again.
/// Only then can a number in the middle between two others be recognized.
template <int Words>
constexpr wide_float<Words>
without_noise(const wide_float<Words> &value) noexcept {
  return detail::round_bits(value, (64 * Words) - 48);
}

/// The number as a double, cut off, for a guess.
template <int Words>
constexpr double rough(const wide_float<Words> &value) noexcept {
  if (value.word[0] == 0 || value.exponent < -1000) {
    return 0;
  }
  return detail::put_together<double>(
      {value.word[0] >> 11U, value.exponent - 53}, value.negative);
}

/// Whether one more part of a sum could still change it.
template <int Words>
constexpr bool matters(const wide_float<Words> &part,
                       const wide_float<Words> &sum) noexcept {
  return part.word[0] != 0 && part.exponent > sum.exponent - (64 * Words);
}

/// 1 / x^(1/n) for x > 0 and n up to 3, with Newton's method.
template <int Words>
constexpr wide_float<Words> inverse_root(wide_float<Words> x, int n) noexcept {
  const int power = (x.exponent - (x.exponent < 0 ? n - 1 : 0)) / n;
  x.exponent -= n * power;
  const double start = detail::rough(x);
  double guess = 0.4;
  for (int i = 0; i < 12; ++i) {
    const double product =
        start * guess * (n > 1 ? guess : 1) * (n > 2 ? guess : 1);
    guess += guess * (1 - product) / n;
  }
  wide_float<Words> result = detail::widen<Words>(guess);
  for (int bits = 50; bits < 64 * Words; bits *= 2) {
    wide_float<Words> product = x;
    for (int i = 0; i < n; ++i) {
      product = product * result;
    }
    result = result + result * (wide_one<Words> - product) / n;
  }
  result.exponent -= power;
  return result;
}

template <int Words>
constexpr wide_float<Words> operator/(const wide_float<Words> &a,
                                      const wide_float<Words> &b) noexcept {
  const wide_float<Words> size = b.negative ? -b : b;
  const wide_float<Words> result = a * detail::inverse_root(size, 1);
  return b.negative ? -result : result;
}
template <int Words>
constexpr wide_float<Words> square_root(const wide_float<Words> &x) noexcept {
  return x.word[0] == 0 ? x : x * detail::inverse_root(x, 2);
}

/// x + x * factor / (1 + step) + x * factor^2 / (1 + 2 * step) + ...
template <int Words>
constexpr wide_float<Words> sum_series(const wide_float<Words> &x,
                                       const wide_float<Words> &factor,
                                       int step) noexcept {
  wide_float<Words> sum = x;
  wide_float<Words> power = x;
  for (int n = 1 + step; detail::matters(power, sum); n += step) {
    power = power * factor;
    sum = sum + power / n;
  }
  return sum;
}

/// e^x - 1 for |x| < 1. It is as exact for the smallest x as for others.
template <int Words>
constexpr wide_float<Words> exp_less_one(wide_float<Words> x) noexcept {
  constexpr int halvings = 8;
  x.exponent -= halvings;
  wide_float<Words> sum = x;
  wide_float<Words> term = x;
  for (int n = 2; detail::matters(term, sum); ++n) {
    term = term * x / n;
    sum = sum + term;
  }
  for (int i = 0; i < halvings; ++i) {
    sum = sum * (sum + detail::make_wide<Words>(2));
  }
  return sum;
}

/// e^x. From 2^14 on it is only far more, or far less, than any type has.
template <int Words>
constexpr wide_float<Words> exponential(const wide_float<Words> &x) noexcept {
  if (x.exponent > 14) {
    wide_float<Words> extreme = wide_one<Words>;
    extreme.exponent = x.negative ? -0x10000 : 0x10000;
    return extreme;
  }
  const double halves = detail::rough(x) * 1.4426950408889634;
  const int power = static_cast<int>(halves + (x.negative ? -0.5 : 0.5));
  wide_float<Words> result =
      detail::exp_less_one(x - ln_2<Words> * power) + wide_one<Words>;
  result.exponent += power;
  return result;
}

/// e^x - 1.
template <int Words>
constexpr wide_float<Words>
exponential_less_one(const wide_float<Words> &x) noexcept {
  return x.exponent < 0 ? detail::exp_less_one(x)
                        : detail::exponential(x) - wide_one<Words>;
}

/// 23 bits of ln(1 + x) for -1/2 <= x <= 1.
constexpr double rough_logarithm(double x) noexcept {
  const double part = x / (2 + x);
  double sum = 0;
  for (int n = 11; n > 0; n -= 2) {
    sum = (sum * part * part) + (1.0 / n);
  }
  return 2 * part * sum;
}

/// ln(1 + x) for -1/2 <= x <= 1. It is as exact for the smallest x as for
/// others.
template <int Words>
constexpr wide_float<Words>
log_of_one_plus(const wide_float<Words> &x) noexcept {
  if (x.exponent < -20) {
    return detail::sum_series(x, -x, 1);
  }
  const wide_float<Words> guess =
      detail::widen<Words>(detail::rough_logarithm(detail::rough(x)));
  // What is missing is ln((1 + x) / e^guess), where the fraction is almost 1.
  const wide_float<Words> part = detail::exp_less_one(-guess);
  const wide_float<Words> rest = x + part + x * part;
  return guess + detail::sum_series(rest, -rest, 1);
}

/// ln(x) for x > 0.
template <int Words>
constexpr wide_float<Words> logarithm(wide_float<Words> x) noexcept {
  const bool below = x.word[0] < uint64{3} << 62U;
  const int power = x.exponent - (below ? 1 : 0);
  x.exponent = below ? 1 : 0;
  const wide_float<Words> result = detail::log_of_one_plus(x - wide_one<Words>);
  return power == 0 ? result : result + ln_2<Words> * power;
}

/// ln(1 + x) for x > -1.
template <int Words>
constexpr wide_float<Words>
logarithm_of_one_plus(const wide_float<Words> &x) noexcept {
  return x.exponent < 0 ? detail::log_of_one_plus(x)
                        : detail::logarithm(x + wide_one<Words>);
}

/// sin(x) or cos(x) for |x| < 2.
template <int Words>
constexpr wide_float<Words> sine(const wide_float<Words> &x,
                                 bool cosine) noexcept {
  const wide_float<Words> factor = -(x * x);
  wide_float<Words> term = cosine ? wide_one<Words> : x;
  wide_float<Words> sum = term;
  for (int n = cosine ? 1 : 2; detail::matters(term, sum); n += 2) {
    term = term * factor / (n * (n + 1));
    sum = sum + term;
  }
  return sum;
}

/// 20 bits of atan(x) for 0 <= x <= 1.
constexpr double rough_angle(double x) noexcept {
  const double part = x * x / (1 + (x * x));
  double sum = 1;
  for (int n = 20; n > 0; --n) {
    sum = 1 + (sum * part * (2 * n) / ((2 * n) + 1));
  }
  return x / (1 + (x * x)) * sum;
}

/// atan(y / x) for y >= 0 and x > 0, or the other way round.
template <int Words>
constexpr wide_float<Words> angle(const wide_float<Words> &y,
                                  const wide_float<Words> &x) noexcept {
  if (detail::is_smaller(x, y)) {
    return half_pi<Words> - detail::angle(x, y);
  }
  const wide_float<Words> slope = y / x;
  if (slope.exponent < -100) {
    // It is a little less than the slope. If that is in the middle between two
    // numbers, the lower one is nearer.
    wide_float<Words> less = detail::without_noise(slope);
    less.exponent -= 180;
    return detail::without_noise(slope) - less;
  }
  if (slope.exponent < -20) {
    return detail::sum_series(slope, -(slope * slope), 2);
  }
  const wide_float<Words> guess =
      detail::widen<Words>(detail::rough_angle(detail::rough(slope)));
  const wide_float<Words> sin = detail::sine(guess, false);
  const wide_float<Words> cos = detail::sine(guess, true);
  const wide_float<Words> rest = (slope * cos - sin) / (cos + slope * sin);
  return guess + detail::sum_series(rest, -(rest * rest), 2);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
