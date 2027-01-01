#ifndef HEADSTART_DETAIL_POWER_FUNCTIONS_HPP
#define HEADSTART_DETAIL_POWER_FUNCTIONS_HPP

#include "../arch/arm64_math.hpp"
#include "../arch/x86_64_math.hpp"
#include "nearest_number.hpp"
#include "whole_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// exp, log, pow, roots and the hyperbolic functions of <cmath>. Each returns
/// the number that is nearest to the exact result.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

inline constexpr uint64 inverse_ln_2_words[6] = {
    0xb8aa3b295c17f0bb, 0xbe87fed0691d3e88, 0xeb577aa8dd695a58,
    0x8b25166cd1a13247, 0xde1c43f755176cd6, 0x24d92f75c16be0b3,
};
inline constexpr uint64 inverse_ln_10_words[6] = {
    0xde5bd8a937287195, 0x355baaafad33dc32, 0x3ee3460245c9a202,
    0x3a3f2d44f78ea53c, 0x75424efa1402f3f2, 0x92235592c6464a15,
};

/// A number that is too large for any type, or too small.
template <class T> constexpr T overflow(bool large, bool negative) noexcept {
  const T size = large ? infinity<T> : T(0);
  return negative ? -size : size;
}

/// A formula that is e^x, or for a large x nearest to that.
struct same_exponent {
  template <class Number>
  constexpr Number exponent(const Number &x) const noexcept {
    return x;
  }
};
struct exp_formula : same_exponent {
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    return detail::exponential(number);
  }
};
struct exp2_formula {
  template <class Number>
  constexpr Number exponent(const Number &number) const noexcept {
    return number * detail::constant_like(number, ln_2_words, 0);
  }
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    return detail::without_noise(detail::exponential(exponent(number)));
  }
};
/// formula(x) for exp and exp2.
template <class Formula, class T>
HEADSTART_COLD constexpr T find_rare_power(Formula formula, T x) noexcept {
  if (detail::is_nan(x)) {
    return x;
  }
  return detail::is_finite(x) ? detail::find_power(formula, x)
                              : detail::overflow<T>(x > 0, false);
}
template <class T> constexpr T find_exp(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_exponential(detail::make_quick(x)), result)
             ? result
             : detail::find_rare_power(exp_formula(), x);
}
/// The steps are what x has before its 8th bit behind the point. ln(2) and its
/// product with the rest are rounded: 0.1 / 2^61 and 0.25 / 2^61 more.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_exp2(Double x) noexcept {
  if (!(detail::absolute(x) < 958)) {
    return hopeless<Double>;
  }
  const Double shifted = detail::finish(x + 0x1.8p44);
  return detail::fast_raise<Double>(
      detail::raw_bits<uint64>(shifted),
      (x - (shifted - 0x1.8p44)) * 0x1.62e42fefa39efp-1, -0.0, 0x1.bp-61);
}
template <class T> constexpr T find_exp2(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(detail::fast_exp2(detail::as_double(x)),
                                       result)
             ? result
             : detail::find_rare_power(exp2_formula(), x);
}

struct expm1_formula : same_exponent {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &number) const noexcept {
    return detail::exponential_less_one(number);
  }
};
template <class T> constexpr T find_expm1(T x) noexcept {
  T result{};
  if (detail::has_first_way<T>() &&
      detail::round_quickly(expm1_formula()(detail::make_quick(x)), result)) {
    return detail::with_sign_of(result, x);
  }
  if (x == 0 || detail::is_nan(x) || detail::is_tiny(x, 0x1p-55) ||
      x == infinity<T>) {
    return x;
  }
  // e^-80 is too small to change a 1 of any type.
  if (detail::absolute(x) > 80) {
    return x < 0 ? T(-1) : detail::find_power(expm1_formula(), x);
  }
  return detail::find_nearest(expm1_formula(), x);
}

/// formula(x) for a logarithm that begins at `least`.
template <class Formula, class T>
HEADSTART_COLD constexpr T find_logarithm(Formula formula, T x,
                                          T least) noexcept {
  if (x == least) {
    return -infinity<T>;
  }
  if (detail::is_less(x, least)) {
    return not_a_number<T>;
  }
  if (x == least + 1) {
    return 0;
  }
  return detail::is_finite(x) ? detail::find_nearest(formula, x) : x;
}
/// The logarithm for base 2 or 10, and for e if it is 0.
template <int Base> struct log_formula {
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    const Number result = detail::logarithm(number);
    if constexpr (Base == 2) {
      return result * detail::constant_like(number, inverse_ln_2_words, 1);
    } else if constexpr (Base == 10) {
      return result * detail::constant_like(number, inverse_ln_10_words, -1);
    } else {
      return result;
    }
  }
};
/// 1 / ln(Base) is first + rest, where `first` has 27 bits, so that the product
/// with the larger half of a logarithm is exact.
template <int Base, class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_log(Double x) noexcept {
  const auto log = detail::fast_logarithm<true>(detail::make_quick(x));
  if constexpr (Base == 0) {
    return log;
  } else {
    constexpr bool is_2 = Base == 2;
    constexpr Double first = is_2 ? 0x1.7154764p+0 : 0x1.bcb7b14p-2;
    constexpr Double rest =
        is_2 ? 0x1.2b82fe1777d10p-28 : 0x1.26e50e32a6ab7p-30;
    const Double part = detail::upper_half(log.high);
    return {
        part * first,
        (((log.high - part) * first) + (log.high * rest)) +
            (log.low * (first + rest)),
        log.error * (first + rest) * 1.0625,
    };
  }
}
template <int Base = 0, class T> constexpr T find_log(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_log<Base>(detail::as_double(x)), result)
             ? result
             : detail::find_logarithm(log_formula<Base>(), x, T(0));
}
struct log1p_formula {
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    return detail::logarithm_of_one_plus(number);
  }
};
template <class T> constexpr T find_log1p(T x) noexcept {
  T result{};
  if (detail::has_first_way<T>() &&
      detail::round_quickly(detail::fast_logarithm(detail::add_exactly<double>(
                                1, detail::as_double(x))),
                            result)) {
    return result;
  }
  return x == 0 || detail::is_tiny(x, 0x1p-55)
             ? x
             : detail::find_logarithm(log1p_formula(), x, T(-1));
}

struct pow_formula {
  template <class Number>
  constexpr Number exponent(const Number &x, const Number &y) const noexcept {
    return detail::logarithm(x) * y;
  }
  template <class Number>
  constexpr Number operator()(const Number &x, const Number &y) const noexcept {
    return detail::without_noise(detail::exponential(exponent(x, y)));
  }
};
/// The product of the larger halves is exact. The rest of it is less than 1 /
/// 2^14, and off by 1 / 2^64 with what that changes in fast_raise(). For a y
/// from 16 on, the logarithm needs a new larger half first.
template <bool Large, class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_pow(Double x,
                                                      Double y) noexcept {
  if (!detail::has_logarithm<true>(x)) {
    return hopeless<Double>;
  }
  auto log = detail::fast_logarithm<true>(detail::make_quick(x));
  if constexpr (Large) {
    log = detail::tidy(log);
  }
  const Double part = detail::upper_half(log.high);
  const Double half = detail::upper_half(y);
  return detail::fast_exponential<Double>({
      part * half,
      (part * (y - half)) + (((log.high - part) + log.low) * y),
      (detail::absolute(y) * log.error) + 0x1p-64,
  });
}
template <class T> HEADSTART_COLD constexpr T find_rare_pow(T x, T y) noexcept {
  if (y == 0 || x == 1) {
    return 1;
  }
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return detail::is_nan(x) ? x : y;
  }
  const T size = detail::absolute(x);
  const bool negative = detail::is_negative(x) && detail::is_odd(y);
  // With such a y the power of any number but 1 is too large or too small.
  if (size == 0 || !detail::is_finite(x) ||
      (size != 1 && !(detail::absolute(y) < T(0x1p+127)))) {
    return detail::overflow<T>((size > 1) == (y > 0), negative);
  }
  if (x < 0 && detail::cut_off(y) != y) {
    return not_a_number<T>;
  }
  const T result =
      size == 1 ? T(1) : detail::find_power(pow_formula(), size, y);
  return negative ? -result : result;
}
template <class T> constexpr T find_pow(T x, T y) noexcept {
  if (detail::has_first_way<T>()) {
    T result{};
    const auto a = detail::as_double(x);
    const auto b = detail::as_double(y);
    if (detail::round_quickly(detail::absolute(b) < 16
                                  ? detail::fast_pow<false>(a, b)
                                  : detail::fast_pow<true>(a, b),
                              result)) {
      return result;
    }
  }
  return detail::find_rare_pow(x, y);
}

template <class T> constexpr T find_sqrt(T x) noexcept {
  if (detail::is_less(x, T(0))) {
    return not_a_number<T>;
  }
#ifdef HEADSTART_ARCH_MATH
  if constexpr (mantissa_bits<T> == 24 || mantissa_bits<T> == 53) {
    if (!__builtin_is_constant_evaluated()) {
      return arch::square_root(processor_float<T>(x));
    }
  }
#endif
  if (x == 0 || !detail::is_finite(x)) {
    return x;
  }
  return detail::nearest<T>(
      detail::square_root(detail::widen<words_for<T>>(x)));
}
struct cbrt_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    return detail::cube_root(size);
  }
};
template <class T> constexpr T find_cbrt(T x) noexcept {
  const T size = detail::absolute(x);
  T result{};
  if (!detail::has_first_way<T>() ||
      !detail::round_quickly(cbrt_formula()(detail::make_quick(size)),
                             result)) {
    if (x == 0 || !detail::is_finite(x)) {
      return x;
    }
    result = detail::find_nearest(cbrt_formula(), size);
  }
  return detail::with_sign_of(result, x);
}

/// sqrt(x^2 + high + low) for an exact x, from a double that is next to it. A
/// processor finds that one while it calculates the exact sum. The square of
/// the larger half of x is exact. The rest is less than 1 / 2^24 of the sum,
/// and rounded twice.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
root_of_sum(Double x, Double high, Double low, Double root) noexcept {
  const Double part = detail::upper_half(x);
  const auto sum = detail::add_exactly(part * part, high);
  return detail::mend_root<Double>(
      {
          sum.high,
          sum.low + (((x - part) * (x + part)) + low),
          -0.0,
      },
      root);
}
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_hypot(Double x,
                                                        Double y) noexcept {
  const Double part = detail::upper_half(y);
  const Double root = detail::rough_root((x * x) + (y * y));
  // Larger squares don't fit, and smaller ones aren't exact.
  return root > 0x1p-450 && root < 0x1p+500
             ? detail::root_of_sum(x, part * part, (y - part) * (y + part),
                                   root)
             : hopeless<Double>;
}
struct hypot_formula {
  template <class Number>
  constexpr Number operator()(const Number &x, const Number &y,
                              const Number &z) const noexcept {
    return detail::without_noise(
        detail::square_root((x * x) + (y * y) + (z * z)));
  }
};
template <class T>
HEADSTART_COLD constexpr T find_hypot(T x, T y, T z) noexcept {
  if (!detail::is_finite(x) || !detail::is_finite(y) || !detail::is_finite(z)) {
    const bool is_infinite = detail::absolute(x) == infinity<T> ||
                             detail::absolute(y) == infinity<T> ||
                             detail::absolute(z) == infinity<T>;
    return is_infinite ? infinity<T> : not_a_number<T>;
  }
  return detail::find_exactly(hypot_formula(), x, y, z);
}
template <class T> constexpr T find_hypot(T x, T y) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(detail::fast_hypot(detail::as_double(x),
                                                          detail::as_double(y)),
                                       result)
             ? result
             : detail::find_hypot(x, y, T(0));
}

/// A formula that is nearest to e^x / 2 for a large x.
struct half_of_power {
  template <class Number>
  constexpr Number exponent(const Number &x) const noexcept {
    return x + -detail::constant_like(x, ln_2_words, 0);
  }
};
/// (e^x - e^-x) / 2, from e^x - 1, which is exact for small numbers, too.
struct sinh_formula : half_of_power {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    const auto power = detail::exponential_less_one(size);
    return detail::halve(power + (power / (power + 1)));
  }
};
/// From 80 on, e^-x is too small to count for any type.
template <class T> constexpr T find_sinh(T x) noexcept {
  const T size = detail::absolute(x);
  return detail::is_less(T(80), size) && detail::is_finite(x)
             ? detail::with_sign_of(detail::find_power(sinh_formula(), size), x)
             : detail::find_odd(sinh_formula(), x);
}
struct cosh_formula : half_of_power {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    const auto power = detail::exponential(size);
    return detail::halve(power + (1 / power));
  }
};
/// (p + m) cosh(r) + (p - m) sinh(r), where p and m are the powers of a table
/// for some steps forth and back, and r is the rest of x.
///
/// The last product is less than 1 / 2^9.5 of the result. Six numbers of its
/// size are rounded or missing, 0.36 / 2^61 each: p - m, the product, the two
/// sums behind it, that with the error, and what the table lacks times r. The
/// sum that is nearly r adds 0.25 / 2^61.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_cosh(Double x) noexcept {
  if (!detail::has_power(x)) {
    return hopeless<Double>;
  }
  const auto count = detail::count_powers(detail::make_quick(x));
  // One power of two less is the half.
  const uint64 forth = count.steps - 256;
  const uint64 back = 0 - count.steps - 256;
  const auto p = detail::load_power<Double>(forth);
  const auto m = detail::load_power<Double>(back);
  const Double r = count.rest.high + count.rest.low;
  const Double square = r * r;
  const Double sine =
      count.rest.high +
      (count.rest.low + ((square * r) * (1.0 / 6 + (square * (1.0 / 120)))));
  const Double more = square * (0.5 + (square * (1.0 / 24)));
  const auto sum = detail::add_less(p.power, m.power);
  return {
      sum.high,
      (sum.low + ((p.power * p.missing) + (m.power * m.missing))) +
          ((sum.high * more) + ((p.power - m.power) * sine)),
      sum.high * 0x1.4p-60,
  };
}
template <class T> constexpr T find_cosh(T x) noexcept {
  const T size = detail::absolute(x);
  T result{};
  if (detail::has_first_way<T>() &&
      detail::round_quickly(detail::fast_cosh(detail::as_double(size)),
                            result)) {
    return result;
  }
  if (!detail::is_finite(x)) {
    return size;
  }
  return size > 80 ? detail::find_power(cosh_formula(), size)
                   : detail::find_nearest(cosh_formula(), size);
}
struct tanh_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    const auto power = detail::exponential_less_one(size + size);
    return power / (power + 2);
  }
};
/// From 60 on it is nearest to 1 for any type.
template <class T> constexpr T find_tanh(T x) noexcept {
  return detail::is_less(T(60), detail::absolute(x))
             ? detail::with_sign_of(T(1), x)
             : detail::find_odd(tanh_formula(), x);
}

/// ln(more + less), where less.low isn't known that early, and needs no more
/// than a few bits.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
fast_logarithm_of_sum(Double more, Double less, Double low) noexcept {
  const auto sum = detail::add_less(more, less);
  const auto log = detail::fast_logarithm<true>(detail::make_quick(sum.high));
  return {log.high, log.low + ((sum.low + low) / sum.high), log.error};
}
/// ln(x + sqrt(x^2 + 1)), written so that small numbers stay exact.
struct asinh_formula {
  template <class Number>
  constexpr Number operator()(const Number &size) const noexcept {
    const auto square = size * size;
    return detail::logarithm_of_one_plus(
        size + (square / (detail::square_root(square + 1) + 1)));
  }
};
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_asinh(Double size) noexcept {
  if (!(size < 0x1p+500)) {
    return hopeless<Double>;
  }
  const auto root = detail::root_of_sum<Double>(
      size, 1, -0.0, detail::rough_root((size * size) + 1));
  return detail::fast_logarithm_of_sum(root.high, size, root.low);
}
template <class T> constexpr T find_asinh(T x) noexcept {
  T result{};
  return detail::has_first_way<T>() &&
                 detail::round_quickly(
                     detail::fast_asinh(detail::as_double(detail::absolute(x))),
                     result)
             ? detail::with_sign_of(result, x)
             : detail::find_rare_odd(asinh_formula(), x);
}
struct acosh_formula {
  template <class Number>
  constexpr Number operator()(const Number &number) const noexcept {
    const auto more = number + -1;
    return detail::logarithm_of_one_plus(
        more + detail::square_root(more * (more + 2)));
  }
};
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double> fast_acosh(Double x) noexcept {
  // Closer to 1 the root has less right bits.
  if (!(x > 0x1.004p+0 && x < 0x1p+500)) {
    return hopeless<Double>;
  }
  const auto root =
      detail::root_of_sum<Double>(x, -1, -0.0, detail::rough_root((x * x) - 1));
  return detail::fast_logarithm_of_sum(x, root.high, root.low);
}
template <class T> constexpr T find_acosh(T x) noexcept {
  T result{};
  if (detail::has_first_way<T>() &&
      detail::round_quickly(detail::fast_acosh(detail::as_double(x)), result)) {
    return result;
  }
  if (detail::is_less(x, T(1))) {
    return not_a_number<T>;
  }
  if (x == 1) {
    return 0;
  }
  return detail::is_finite(x) ? detail::find_nearest(acosh_formula(), x) : x;
}
struct atanh_formula {
  template <class Number>
  HEADSTART_ALWAYS_INLINE constexpr Number
  operator()(const Number &size) const noexcept {
    return detail::halve(
        detail::logarithm_of_one_plus((size + size) / (-size + 1)));
  }
};
template <class T> constexpr T find_atanh(T x) noexcept {
  const T size = detail::absolute(x);
  T result{};
  if (detail::round_small(small_atanh, x, result)) {
    return result;
  }
  if (size == 1) {
    return detail::overflow<T>(true, x < 0);
  }
  return detail::is_less(T(1), size) ? not_a_number<T>
                                     : detail::find_odd(atanh_formula(), x);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
