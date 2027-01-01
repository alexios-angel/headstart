#ifndef HEADSTART_DETAIL_QUICK_FUNCTIONS_HPP
#define HEADSTART_DETAIL_QUICK_FUNCTIONS_HPP

#include "quarter_turns.hpp"
#include "quick_number.hpp"
#include "quick_tables.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The functions of wide_functions.hpp for the numbers of quick_number.hpp,
/// with tables and short polynomials. They take two to ten nanoseconds each,
/// and their results have 66 right bits or more.
///
/// The errors below are sums. Each time that a double is calculated, 1 / 2^53
/// of it can be rounded away. What counts is the largest double that isn't
/// exact.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A double of a table.
constexpr double load_double(const char *from) noexcept {
  return detail::raw_bits<double>(detail::load_word(from));
}
/// A row of a table that has 12 bytes for each number. The second double begins
/// with the last four bytes of the first one, which don't matter there: it is
/// what is missing, and 20 right bits of that are enough. If the first bit of
/// `sign` is set, the number gets the other sign.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
load_number(const char *table, uint64 row, uint64 sign) noexcept {
  const char *from = table + (12 * row);
  return {
      detail::raw_bits<double>(detail::load_word(from) ^ sign),
      detail::raw_bits<double>(detail::load_word(from + 4) ^ sign),
      -0.0,
  };
}
/// A number as some steps of a table and what is left of it.
template <class Double> struct counted_steps {
  uint64 steps;
  quick_number<Double> rest;
};

/// 2^(n / 256) from a table, and how much is missing, as a part of it.
template <class Double> struct known_power {
  Double power;
  Double missing;
};
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr known_power<Double>
load_power(uint64 n) noexcept {
  const char *row = quick_powers<void_t<Double>> + (12 * (n & 255U));
  return {
      detail::raw_bits<double>(detail::load_word(row) + (n << 44U)),
      detail::load_double(row + 4),
  };
}
/// e^r - 1 - r, where r is at most ln(2) / 512. It is off by 1 / 2^69.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr Double exp_curve(Double r) noexcept {
  const Double square = r * r;
  return square * ((0x1.ffffffffffff5p-2 + (r * 0x1.5555555555552p-3)) +
                   (square * (0x1.555556b496e11p-5 +
                              detail::finish(r * 0x1.111111d9c8ce9p-7))));
}
/// 2^(steps / 256) * e^(high + low), where the sum is at most ln(2) / 512, and
/// low less than 1 / 2^25.
///
/// The product of the larger halves is exact. The rest is at most 1 / 2^20, and
/// is rounded eight times: 1 / 2^70. The polynomial is off by 1 / 2^69.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
raise(const counted_steps<Double> &x) noexcept {
  const auto known = detail::load_power<Double>(x.steps);
  const Double r = x.rest.high + x.rest.low;
  const Double part = detail::upper_half(r);
  const Double half = detail::upper_half(known.power);
  const auto sum = detail::add_less(known.power, half * part);
  const Double rest = (detail::exp_curve(r) +
                       (detail::finish(x.rest.high - part) + x.rest.low)) +
                      (known.missing + (known.missing * r));
  return {
      sum.high,
      sum.low + (((known.power - half) * part) + (known.power * rest)),
      known.power * 0x1.9p-69,
  };
}
/// The same with half of the operations. It is off by less than `error`, which
/// is at least 1.3 / 2^61 and a part of the result.
///
/// The sum and the product are less than 1 / 2^9.4 of the result. Each is
/// rounded once, and the product once more when its error is added: 0.25 / 2^61
/// and twice 0.36. What is missing in the table times r is another 0.36.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
fast_raise(uint64 n, Double high, Double low, Double error) noexcept {
  const auto known = detail::load_power<Double>(n);
  const Double rest = detail::exp_curve(high + low) + (known.missing + low);
  return {
      known.power,
      known.power * (high + rest),
      known.power * error,
  };
}

/// x as steps * ln(2) / 256 and a rest, for raise(). The first product is
/// exact: its constant has 34 bits. The larger part of the rest is exact, too.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr counted_steps<Double>
count_powers(const quick_number<Double> &x) noexcept {
  const Double shifted =
      detail::finish((x.high * 0x1.71547652b82fep+8) + 0x1.8p52);
  const Double whole = shifted - 0x1.8p52;
  return {
      detail::raw_bits<uint64>(shifted),
      {
          detail::finish(x.high - (whole * 0x1.62e42fef80000p-9)),
          x.low - detail::finish(whole * 0x1.1cf79abc9e3b4p-44),
          x.error,
      },
  };
}
/// Whether e^x and e^-x are so far from the smallest normal number that a low
/// part keeps all of its bits: whether |x| < 664. This is false for a NaN, too.
///
/// It compares whole numbers, because the units of a processor that calculate
/// with doubles have enough to do here.
template <class Double> constexpr bool has_power(Double x) noexcept {
  return detail::raw_bits<uint64>(x) << 1U < 0x8109800000000000;
}
/// e^x
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
exponential(const quick_number<Double> &x) noexcept {
  if (!detail::has_power(x.high)) {
    return hopeless<Double>;
  }
  auto result = detail::raise(detail::count_powers(x));
  result.error += result.high * x.error;
  return detail::tidy(result);
}
/// The same with fast_raise().
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
fast_exponential(const quick_number<Double> &x) noexcept {
  if (!detail::has_power(x.high)) {
    return hopeless<Double>;
  }
  const auto count = detail::count_powers(x);
  return detail::fast_raise<Double>(count.steps, count.rest.high,
                                    count.rest.low, x.error + 0x1.5p-61);
}
/// x + half * x^2 + x^3 * curve, where x is at most 1 / 2^5. The first two are
/// exact. The last one is rounded seven times.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
add_powers(const quick_number<Double> &x, Double half, Double curve) noexcept {
  const Double all = x.high + x.low;
  const Double part = detail::upper_half(all);
  const Double rest = detail::finish(x.high - part) + x.low;
  const Double cube = ((all * all) * all) * curve;
  const auto sum = detail::add_less(part, (part * part) * half);
  auto result = detail::add_less(
      sum.high, (sum.low + (rest + ((rest * (all + part)) * half))) + cube);
  result.error =
      ((detail::absolute(cube) * 0x1p-50) + (detail::absolute(all) * 0x1p-75)) +
      (x.error * 1.0625);
  return result;
}
/// e^x - 1
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
exponential_less_one(const quick_number<Double> &x) noexcept {
  if (detail::absolute(x.high) < 0x1p-5) {
    const Double r = x.high + x.low;
    const Double square = r * r;
    return detail::add_powers<Double>(
        x, 0.5,
        ((0x1.5555555555555p-3 + (r * 0x1.5555555555559p-5)) +
         (square * (0x1.1111111111113p-7 + (r * 0x1.6c16c16b13d84p-10)))) +
            ((square * square) *
             ((0x1.a01a019f5db54p-13 + (r * 0x1.a01c07720be72p-16)) +
              (square * 0x1.71dfb2edf942dp-19))));
  }
  // The result is at least 1 / 2^6, and the last sum rounds away 1 / 2^105.
  const auto power = detail::exponential(x);
  const auto less = detail::add_exactly<Double>(power.high, -1);
  return {less.high, less.low + power.low, power.error + 0x1p-100};
}

/// ln(1 + x) for x below 1 / 2^7.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
log_near_1(const quick_number<Double> &x) noexcept {
  const Double r = x.high + x.low;
  const Double square = r * r;
  return detail::add_powers<Double>(
      x, -0.5,
      ((0x1.5555555555555p-2 - (r * 0x1.000000000002dp-2)) +
       (square * (0x1.99999999999ebp-3 - (r * 0x1.5555554a21e57p-3)))) +
          ((square * square) *
           ((0x1.2492491a63858p-3 - (r * 0x1.000599b0ef46fp-3)) +
            (square * 0x1.c726a07dd3b00p-4))));
}
/// The logarithm of a number in two parts, as high + low and ln(1 + rest).
template <class Double> struct log_parts {
  Double high;
  Double low;
  quick_number<Double> rest;
};
/// Whether take_logarithm() can take a number. If it isn't exact, the largest
/// ones have an inverse that isn't normal.
template <bool Exact, class Double>
constexpr bool has_logarithm(Double x) noexcept {
  return (detail::raw_bits<uint64>(x) >> 52U) - 1 < (Exact ? 2046 : 2000);
}
/// x is v * 2^e with v from 0.69 to 1.37, and a table has an inverse r of v, so
/// that ln(x) = e ln(2) - ln(r) + ln(1 + z) with z = v * r - 1. That is at most
/// 1 / 2^9. It is exact if x is: the larger half of v and r are short. Else the
/// rest of it is less than 1 / 2^25, and off by 1 / 2^78. high is a sum of
/// short numbers, too. low is at most 1 / 2^30, and off by 1 / 2^82.
///
/// `less` is how much smaller the exponent of the exact x is.
template <bool Exact, class Double>
HEADSTART_ALWAYS_INLINE constexpr log_parts<Double>
take_logarithm(const quick_number<Double> &x, uint64 less = 0) noexcept {
  // The upper 12 bits are e + 1088, the next 8 the row of the table.
  const uint64 moved = detail::raw_bits<uint64>(x.high) + 0x041a080000000000;
  const uint64 power = moved & (~uint64{0} << 52U);
  const char *row =
      quick_logarithms<void_t<Double>> + (24 * ((moved >> 44U) & 255U));
  const Double inverse = detail::load_double(row);
  const auto v = detail::raw_bits<double>(moved - power + 0x3fe5f80000000000);
  const Double part = detail::upper_half(v);
  Double rest = (v - part) * inverse;
  Double error = -0.0;
  if constexpr (!Exact) {
    // r / 2^e
    const Double factor =
        inverse * detail::raw_bits<double>((uint64{2111} << 52U) - power);
    rest += x.low * factor;
    error = (x.error * factor) + 0x1p-78;
  }
  // 1 + (e + 1088) / 4096. The table has 5184 ln(2) less.
  const auto scale = detail::raw_bits<double>(((power - (less << 52U)) >> 12U) |
                                              (uint64{1023} << 52U));
  return {
      detail::finish(detail::finish(scale * 0x1.62e42fefa4000p+11) +
                     detail::load_double(row + 8)),
      detail::load_double(row + 16) -
          detail::finish(scale * 0x1.8432a1b0e2634p-31),
      {detail::finish((part * inverse) - 1), rest, error},
  };
}
/// ln(x), off by less than 1 / 2^68 and a 30th of that for each further
/// rounding. This is for a result that isn't close to 0.
///
/// The polynomial is (ln(1 + z) - z + z^2 / 2) / z^3 and off by 1 / 2^68.8. The
/// square is at most 1 / 2^19 and is rounded three times.
template <bool Exact = false, class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
fast_logarithm(const quick_number<Double> &x) noexcept {
  if (!detail::has_logarithm<Exact>(x.high)) {
    return hopeless<Double>;
  }
  const auto parts = detail::take_logarithm<Exact>(x);
  const Double z = parts.rest.high + parts.rest.low;
  const Double square = z * z;
  const Double curve = (0x1.555555555430ap-2 - (z * 0x1.fffffffffdffdp-3)) +
                       (square * (0x1.9999e2c1f714cp-3 -
                                  detail::finish(z * 0x1.55559558a770dp-3)));
  return {
      parts.high + parts.rest.high,
      ((parts.low + parts.rest.low) - detail::finish(square * 0.5)) +
          ((square * z) * curve),
      0x1p-67,
  };
}
/// ln(x), where the error is a small part of the result, too.
template <bool Exact = true, class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
logarithm(const quick_number<Double> &x) noexcept {
  if (detail::absolute(x.high - 1) < 0x1p-7) {
    return detail::log_near_1<Double>({x.high - 1, x.low, x.error});
  }
  const bool is_normal = detail::has_logarithm<Exact>(x.high);
  if constexpr (!Exact) {
    if (!is_normal) {
      return hopeless<Double>;
    }
  }
  // An exact x is above 0. If it isn't normal, it gets 52 more bits.
  const auto parts = detail::take_logarithm<Exact, Double>(
      {is_normal ? x.high : x.high * 0x1p+52, x.low, x.error},
      is_normal ? 0 : 52);
  const auto less = detail::log_near_1(parts.rest);
  const auto sum = detail::add_less(parts.high, less.high);
  return detail::tidy<Double>({
      sum.high,
      sum.low + (parts.low + less.low),
      less.error + 0x1p-81,
  });
}
/// ln(1 + x)
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
logarithm_of_one_plus(const quick_number<Double> &x) noexcept {
  if (detail::absolute(x.high) < 0x1p-7) {
    return detail::log_near_1(x);
  }
  const auto sum = detail::add_exactly<Double>(1, x.high);
  return detail::logarithm<false, Double>({sum.high, sum.low + x.low, x.error});
}

/// 23 bits of x^(1/3) for a normal x > 0. A third of its bits is a third of the
/// exponent, and gives 4 right bits of the root. A polynomial makes more.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr Double
rough_cube_root(Double x, Double inverse) noexcept {
  const auto start = detail::raw_bits<double>(
      (detail::raw_bits<uint64>(x) / 3) + 0x2a9f710000000000);
  const Double r = ((start * start) * start) * inverse;
  return start *
         ((0x1.e00c2eb8e626ap+0 - (r * 0x1.e1cefe815c3aap+0)) +
          ((r * r) * ((0x1.9e06973a4450ep+0 - (r * 0x1.82f79b6ef7dabp-1)) +
                      ((r * r) * 0x1.29c0323e7352cp-3))));
}
/// x^(1/3) for an exact x, from a rough root t that is cut off after 26 bits.
/// Then x - t^3 is nearly exact, and x^(1/3) = t * (1 - d)^(-1/3), where
/// d = 1 - t^3 / x is at most 1 / 2^21.7. A third of that is rounded six times.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
cube_root(const quick_number<Double> &x) noexcept {
  // From 1 / 2^1000 to 2^1000.
  if ((detail::raw_bits<uint64>(x.high) >> 52U) - 23 > 2000) {
    return hopeless<Double>;
  }
  const Double inverse = 1 / x.high;
  const Double t = detail::upper_half(detail::rough_cube_root(x.high, inverse));
  const Double square = t * t;
  const Double part = detail::upper_half(square);
  const Double d =
      (detail::finish(x.high - (part * t)) - ((square - part) * t)) * inverse;
  auto root = detail::add_less(
      t, (t * d) * (1.0 / 3 + (d * (2.0 / 9 + (d * (14.0 / 81))))));
  root.error = t * 0x1p-73;
  return root;
}

/// The functions that quick_series has.
enum small_function : unsigned char {
  small_sin,
  small_tan,
  small_asin,
  small_atan,
  small_atanh,
};
/// f(x) for |x| < 1 / 8 as x and x^3 times a polynomial of x^2.
///
/// What is added is at most 1 / 2^7.5 of x. It is rounded five times, and the
/// polynomial lacks 1 / 2^53.3 of it: less than 6 / 2^53.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
find_small(small_function f, Double x) noexcept {
  const char *p = quick_series<void_t<Double>> + (ptrdiff_t{56} * f);
  const Double square = x * x;
  const Double fourth = square * square;
  Double sum = detail::load_double(p + 48);
  for (int i = 32; i >= 0; i -= 16) {
    sum = (sum * fourth) + (detail::load_double(p + i) +
                            (square * detail::load_double(p + i + 8)));
  }
  const Double more = (x * square) * sum;
  return {x, more, detail::absolute(more) * 0x1.8p-51};
}

/// An exact x below 1024 as steps of 1 / 256 of a quarter turn, and a rest.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr counted_steps<Double>
count_few_steps(Double x) noexcept {
  const Double shifted = detail::finish((x * 0x1.45f306dc9c883p+7) + 0x1.8p52);
  const Double whole = shifted - 0x1.8p52;
  const Double less = whole * -0x1.68c234c4c6629p-47;
  // The first product is exact: the constant has 35 bits.
  return {
      detail::raw_bits<uint64>(shifted),
      {
          detail::finish(x - (whole * 0x1.921fb54440000p-8)),
          less,
          detail::absolute(less) * 0x1p-52,
      },
  };
}
/// 64 bits of 2 / pi, from a place on.
template <class Double> constexpr uint64 load_inverse(int place) noexcept {
  const char *from =
      two_over_pi<void_t<Double>> + (ptrdiff_t{8} * (place / 64));
  const uint64 words[2] = {
      detail::load_word(from),
      detail::load_word(from + 8),
  };
  return detail::bits_from(words, place % 64);
}
/// The steps in an angle that is a number of quarter turns, with its point
/// behind `point` bits. Only the last two bits of the quarters count.
template <class Double>
constexpr counted_steps<Double> finish_steps(const uint64 (&angle)[3],
                                             int point) noexcept {
  // What is behind the nearest step, as a number with a sign: its first 53
  // bits, and the next 63.
  const uint64 part = detail::bits_from(angle, point + 8);
  const Double next = static_cast<double>(static_cast<long long>(
                          detail::bits_from(angle, point + 61) >> 1U)) *
                      0x1p-116;
  auto rest = detail::add_less<Double>(
      static_cast<double>(static_cast<long long>(part & (~uint64{0} << 11U))) *
          0x1p-64,
      next);
  rest.error = (next * 0x1p-53) + 0x1p-115;
  return {
      (detail::bits_from(angle, point - 2) >> 54U) + (part >> 63U),
      rest *
          quick_number<Double>{
              0x1.921fb54442d18p-8,
              0x1.1a62633145c07p-62,
              0x1p-114,
          },
  };
}
/// The steps of any finite x from 1 on, as take_quarters() counts them. It
/// multiplies the bits of x with those of 2 / pi that matter.
template <class Double>
constexpr counted_steps<Double> count_steps(Double x) noexcept {
  const auto bits = detail::raw_bits<uint64>(x);
  const uint64 size = ((bits << 11U) | (uint64{1} << 63U)) >> 1U;
  const int exponent = static_cast<int>(bits >> 52U) - 1023;
  const int skipped = exponent > 62 ? exponent - 62 : 0;
  const auto low = detail::multiply_add(
      size, detail::load_inverse<Double>(skipped + 64),
      detail::multiply_wide(size, detail::load_inverse<Double>(skipped + 128))
          .high,
      0);
  const auto high = detail::multiply_add(
      size, detail::load_inverse<Double>(skipped), low.high, 0);
  return detail::finish_steps<Double>({high.high, high.low, low.low},
                                      exponent - skipped + 2);
}
/// sin(a + r) = sin(a) cos(r) + cos(a) sin(r) for a small r.
///
/// The product of the larger halves of cos(a) and r is exact. The next one is
/// sin(a) r^2 / 2, at most 1 / 2^17.7 of sin(a) and rounded six times. r^3 / 6
/// is smaller still.
///
/// The `Fast` way has two thirds of the operations. There the product cos(a) r
/// is rounded, which is less than 1 / 2^8 and loses 1 / 2^62. All else loses
/// less than 1 / 2^67: the six roundings 1 / 2^68.1, two sums 1 / 2^70, and the
/// r^7 / 5040 that it leaves out 1 / 2^70.7.
template <bool Fast, class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
turn_on(const quick_number<Double> &sine, const quick_number<Double> &cosine,
        const quick_number<Double> &rest) noexcept {
  const Double r = rest.high + rest.low;
  const Double square = r * r;
  // For the fast way, r^7 / 5040 is too small to count.
  const Double seventh =
      Fast ? 0 : detail::finish(square * 0x1.a019fc41b382dp-13);
  const Double cube =
      (square * r) *
      (-0x1.5555555555555p-3 + (square * (0x1.11111111110c1p-7 - seventh)));
  const Double loss =
      square *
      (0.5 + (square * (-0x1.55555555554a2p-5 +
                        detail::finish(square * 0x1.6c16bb61e374fp-10))));
  if constexpr (Fast) {
    const auto sum = detail::add_less(sine.high, cosine.high * rest.high);
    return {
        sum.high,
        sum.low + (((sine.low + (cosine.low * r)) +
                    (cosine.high * (rest.low + cube))) -
                   (sine.high * loss)),
        0x1.08p-62,
    };
  } else {
    const Double part = detail::upper_half(r);
    const Double half = detail::upper_half(cosine.high);
    const Double curve = (detail::finish(rest.high - part) + rest.low) + cube;
    const auto sum = detail::add_less(sine.high, half * part);
    return detail::tidy<Double>({
        sum.high,
        (sum.low + ((sine.low + (cosine.low * r)) +
                    (((cosine.high - half) * part) + (cosine.high * curve)))) -
            (sine.high * loss),
        ((detail::absolute(sine.high) + detail::absolute(r)) * 0x1p-68) +
            rest.error,
    });
  }
}
/// The sine of some steps and some more quarter turns. A table has the sine and
/// the cosine of the steps.
///
/// For the first three rows, the `Fast` way claims twice its error. So it
/// leaves each result below 1 / 2^7 to the next way. While a program rounds
/// upward, the steps can be one too many, and such a result would be two
/// numbers off.
template <bool Fast = false, class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
sine_of(const counted_steps<Double> &x, int quarters) noexcept {
  const uint64 turned = x.steps + (static_cast<uint64>(quarters) << 8U);
  // Every other quarter goes back.
  const uint64 back = (turned >> 8U) & 1U;
  const uint64 i = ((turned ^ (0 - back)) & 255U) + back;
  const uint64 sign = (turned & 512U) << 54U;
  const char *table = quick_sines<void_t<Double>>;
  auto result = detail::turn_on<Fast>(
      detail::load_number<Double>(table, i, sign),
      detail::load_number<Double>(table, 256 - i, sign ^ (back << 63U)),
      x.rest);
  if constexpr (Fast) {
    if (i < 3) {
      result.error = 0x1.04p-61;
    }
  }
  return result;
}
/// The sine of an exact x > 0 and some more quarter turns. A larger one can be
/// next to a multiple of them, as pi is when it is a double. What is left then
/// is so small that count_few_steps() knows too little of it.
template <class Double>
constexpr quick_number<Double> sine_of(const quick_number<Double> &x,
                                       int quarters) noexcept {
  return detail::sine_of(x.high < 1.5 ? detail::count_few_steps(x.high)
                                      : detail::count_steps(x.high),
                         quarters);
}

/// (a - c b) / (b + c a), where c is so short that a - c b is exact.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
turn_back(const quick_number<Double> &a, const quick_number<Double> &b,
          Double c) noexcept {
  const Double x = detail::upper_half(a.high);
  const Double y = detail::upper_half(b.high);
  const auto sum = detail::add_less(b.high, c * x);
  return detail::tidy<Double>({
             detail::finish(detail::finish(a.high - (c * y)) -
                            (c * (b.high - y))),
             a.low - (c * b.low),
             a.error + (c * b.error),
         }) /
         detail::tidy<Double>({
             sum.high,
             sum.low + ((c * (a.high - x)) + (b.low + (c * a.low))),
             a.error + b.error,
         });
}
/// The i / 128 next to a slope from 0 to 1, and its angle from a table.
template <class Double> struct known_slope {
  Double slope;
  quick_number<Double> angle;
};
/// Half a step is added, and what is behind a step is cut off. A rounding would
/// follow the direction that a program has set, and then a small slope could
/// get the angle of a larger one, which hides its last bits.
///
/// The half lacks 1 / 2^50, which is more than the sum and the slope are off.
/// So a slope below half a step never gets the first one. There a - c b would
/// need one bit more than a double has.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr known_slope<Double>
slope_near(Double x) noexcept {
  const auto bits = detail::raw_bits<uint64>(x + 0x1.007fffffffffep+1);
  return {
      detail::raw_bits<double>(bits & (~uint64{0} << 44U)) - 2,
      detail::load_number<Double>(quick_angles<void_t<Double>>,
                                  (bits >> 44U) & 255U, 0),
  };
}
/// atan(up / along) for two numbers from 0 on, of which one isn't 0.
///
/// A table has atan(c), where c = i / 128 is next to the quotient. Seen from
/// there the angle is atan(q) = q - q^3 / 3 + ... with the q of turn_back(),
/// which is at most 1 / 2^8. The third power is at most 1 / 2^17.5 of q and
/// rounded up to eight times. With what the polynomial lacks that is 1.4 / 2^68
/// of q. The table lacks 1 / 2^75 of its angle.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
angle(const quick_number<Double> &up,
      const quick_number<Double> &along) noexcept {
  const bool is_steep = along.high < up.high;
  const quick_number<Double> a = is_steep ? along : up;
  const quick_number<Double> b = is_steep ? up : along;
  // The products of other numbers aren't exact, or not finite.
  if (!(b.high > 0x1p-450 && b.high < 0x1p+450)) {
    return hopeless<Double>;
  }
  const Double slope = a.high / b.high;
  if (slope < 0x1p-450 && a.high != 0) {
    return hopeless<Double>;
  }
  const auto known = detail::slope_near(slope);
  const auto q = detail::turn_back(a, b, known.slope);
  const Double square = q.high * q.high;
  auto result = known.angle + q;
  result.low +=
      (q.high * square) *
      (-0x1.5555555555555p-2 +
       (square * (0x1.9999999918934p-3 - (square * 0x1.2490f27299affp-3))));
  result.error +=
      (detail::absolute(q.high) * 0x1.8p-68) + (known.angle.high * 0x1p-75);
  // pi / 2 lacks less than 1 / 2^108 here. The two last sums are less than 1 /
  // 2^53 and 1 / 2^52, and round away 1.5 / 2^106.
  const quick_number<Double> quarter = {
      0x1.921fb54442d18p+0,
      0x1.1a62633145c07p-54,
      0x1p-105,
  };
  return is_steep ? quarter - result : result;
}

/// The smaller angle beside the longer side of a right triangle. `is_steep`
/// says that it isn't the one between `along` and the longest side.
template <class Double> struct small_angle {
  quick_number<Double> angle;
  unsigned is_steep;
};
/// That of angle() with a quotient q that is only rounded: its divisor by 1.5 /
/// 2^53 of it, q itself, the sum with the rest, that in add_quarters() and that
/// with the error by 1 / 2^53 each. The sides have to be from 1 / 2^900 to
/// 2^900. If they aren't `Exact`, `low` belongs to `along`, which is off by
/// less than 1 / 2^69 of the longer side. Then the dividend is rounded once,
/// too, and the divisor lacks that part, which is less than 1.5 / 2^53 of it.
///
/// There are no branches, because nobody can guess which side is the longer
/// one.
template <bool Exact, class Double>
HEADSTART_ALWAYS_INLINE small_angle<Double>
fast_angle(Double up, Double along, [[maybe_unused]] Double low) noexcept {
  const Double a = along < up ? along : up;
  const Double b = along < up ? up : along;
  const unsigned is_steep = along < up ? 1 : 0;
  const auto known = detail::slope_near(a / b);
  const Double c = known.slope;
  const Double y = detail::upper_half(b);
  Double rest = detail::finish(a - (c * y)) - (c * (b - y));
  if constexpr (!Exact) {
    // a has the low part, or b.
    rest += (detail::raw_bits<double>(detail::raw_bits<uint64>(low) &
                                      (uint64{0} - is_steep)) *
             (1 + c)) -
            (low * c);
  }
  const Double q = rest / (b + (c * a));
  const Double square = q * q;
  return {
      {
          known.angle.high,
          q + (known.angle.low +
               ((q * square) *
                (-1.0 / 3 + (square * (1.0 / 5 - (square * (1.0 / 7))))))),
          (detail::absolute(q) * (Exact ? 0x1.6p-51 : 0x1p-50)) + 0x1p-68,
      },
      is_steep,
  };
}
/// Some quarter turns and an angle, or without it.
template <class Double>
HEADSTART_ALWAYS_INLINE quick_number<Double>
add_quarters(unsigned quarters, bool is_less,
             const quick_number<Double> &angle) noexcept {
  const auto whole = static_cast<Double>(static_cast<int>(quarters));
  const auto sign = static_cast<Double>(is_less ? -1 : 1);
  const auto sum =
      detail::add_less(whole * 0x1.921fb54442d18p+0, sign * angle.high);
  return {
      sum.high,
      (sum.low + (whole * 0x1.1a62633145c07p-54)) + (sign * angle.low),
      angle.error,
  };
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
