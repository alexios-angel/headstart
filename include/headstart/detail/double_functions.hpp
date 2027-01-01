#ifndef HEADSTART_DETAIL_DOUBLE_FUNCTIONS_HPP
#define HEADSTART_DETAIL_DOUBLE_FUNCTIONS_HPP

#include "quick_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The first and fastest way for some functions of <cmath>, at run time only.
/// It calculates with doubles, and knows how far off the result can be at most.
/// If that isn't enough to say which number is the nearest, it returns false,
/// and quick_functions.hpp has to find out.
///
/// The errors below are for the usual rounding, to the nearest. If a program
/// sets another direction, a result can be one of the neighbours.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether doubles are calculated here just as they are written.
constexpr bool has_plain_doubles() noexcept {
#if !defined(__FAST_MATH__) && !defined(__ASSOCIATIVE_MATH__) &&               \
    !defined(_M_FP_FAST) &&                                                    \
    ((defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ >= 0 &&              \
      __FLT_EVAL_METHOD__ < 2) ||                                              \
     defined(_M_X64) || defined(_M_ARM64))
  return !__builtin_is_constant_evaluated();
#else
  return false;
#endif
}

/// x. On its own clang calculates two such numbers in one register, and moving
/// them there and back takes longer than what that saves.
HEADSTART_ALWAYS_INLINE double alone(double x) noexcept {
#if defined(__x86_64__) && HEADSTART_HAS_BUILTIN(__arithmetic_fence)
  return __arithmetic_fence(x);
#else
  return x;
#endif
}

/// high + low, where low is far smaller.
struct double_sum {
  double high;
  double low;
};
/// The same, and what takes longest to calculate.
struct triple_sum {
  double high;
  double low;
  double last;
};

/// Rounds to the nearest T a number that is between two others. That fails if
/// they are nearest to different ones.
///
/// Both were rounded to a double already. A second time, to a float, can go the
/// wrong way: the first one may have brought them right to the middle between
/// two floats. So each takes a step back, by more than it was rounded before.
template <class T>
HEADSTART_ALWAYS_INLINE bool round_both(double lower, double upper,
                                        T &result) noexcept {
  if constexpr (mantissa_bits<T> < 53) {
    const double step = detail::absolute(upper) * 0x1p-52;
    lower -= step;
    upper += step;
  }
  result = static_cast<T>(upper);
  return result == static_cast<T>(lower);
}

/// e^r - 1 - r, where r is at most ln(2) / 512. It is off by 1 / 2^69.
HEADSTART_ALWAYS_INLINE double exp_curve(double r) noexcept {
  const double square = r * r;
  return square * ((0x1.ffffffffffff5p-2 + (r * 0x1.5555555555552p-3)) +
                   (square * (0x1.555556b496e11p-5 +
                              detail::alone(r * 0x1.111111d9c8ce9p-7))));
}

/// e^x, where the first part of x is less than 512, or 64 for a float, and the
/// others less than 1 / 2^13. `guess` is nearly x. `error` is 1.25 / 2^61 and
/// that of x.
///
/// It is 2^(k / 256) * e^r, where r is at most ln(2) / 512 and the others. The
/// first part comes from a table. As parts of the result, both sums at the end
/// are off by 1 / 2^63. Their product with the first part is off by 0.37 /
/// 2^61, and what is missing in the table times r is as much.
template <class T>
HEADSTART_ALWAYS_INLINE bool raise_e(double guess, triple_sum x, double error,
                                     T &result) noexcept {
  const double shifted = (guess * 0x1.71547652b82fep+8) + 0x1.8p52;
  const auto parts = detail::raw_bits<uint64>(shifted);
  const double whole = shifted - 0x1.8p52;
  const char *row = quick_powers<void_t<T>> + (16 * (parts & 255U));
  const auto power =
      detail::raw_bits<double>(detail::load_word(row + 8) + (parts << 44U));
  // This is exact: the constant has 34 bits.
  const double high = x.high - (whole * 0x1.62e42fef80000p-9);
  const double less = detail::alone(whole * 0x1.1cf79abc9e3b4p-44);
  const double more = x.low + x.last;
  const double rest = detail::exp_curve((high - less) + more) +
                      ((detail::load_double(row) - less) + more);
  return detail::round_both<T>(power + (power * ((high - error) + rest)),
                               power + (power * ((high + error) + rest)),
                               result);
}

template <class T>
HEADSTART_ALWAYS_INLINE bool exp_in_doubles(T x, T &result) noexcept {
  const auto number = static_cast<double>(x);
  const uint64 size = detail::raw_bits<uint64>(number) << 1U;
  // From 1 / 2^54 on.
  constexpr unsigned lowest = 1023 - 54;
  constexpr unsigned count = 54 + (mantissa_bits<T> == 53 ? 9 : 6);
  if (static_cast<unsigned>(size >> 53U) - lowest >= count) {
    return false;
  }
  return detail::raise_e<T>(number, {number, -0.0, -0.0}, 0x1.34p-61, result);
}

/// v * inverse - 1 for the bits of v. The larger half of v and the inverse are
/// so short that both parts are exact.
HEADSTART_ALWAYS_INLINE double_sum miss_one(uint64 v, double inverse) noexcept {
  const auto high = detail::raw_bits<double>(v & (~uint64{0} << 27U));
  return {
      (high * inverse) - 1,
      (detail::raw_bits<double>(v) - high) * inverse,
  };
}

/// (ln(1 + z) - z + z^2 / 2) / z^3, where z is at most 1 / 2^9. Times z^3 it is
/// off by 1 / 2^68.8.
HEADSTART_ALWAYS_INLINE double log_curve(double z, double square) noexcept {
  return (0x1.555555555430ap-2 - (z * 0x1.fffffffffdffdp-3)) +
         (square *
          (0x1.9999e2c1f714cp-3 - detail::alone(z * 0x1.55559558a770dp-3)));
}

/// ln(x) for the bits of a normal number, off by less than 1 / 2^68.
///
/// x is v * 2^e with v from 0.69 to 1.37, and a table has an inverse r of v, so
/// that ln(x) = e ln(2) - ln(r) + ln(1 + z) with z = v * r - 1. The larger
/// parts of the logarithms are short, so that their sum is exact. The rest is
/// less than 1 / 2^18.
template <class T>
HEADSTART_ALWAYS_INLINE triple_sum log_sum(uint64 bits) noexcept {
  // The upper 12 bits are e + 1088, the next 8 the row of the table.
  const uint64 moved = bits + 0x041a080000000000;
  const uint64 power = moved & (~uint64{0} << 52U);
  const char *row =
      quick_logarithms<void_t<T>> + (24 * ((moved >> 44U) & 255U));
  const double_sum z = detail::miss_one(bits - power + (uint64{1088} << 52U),
                                        detail::load_double(row));
  // 1 + (e + 1088) / 4096. The table has 5184 ln(2) less.
  const auto scale =
      detail::raw_bits<double>((power >> 12U) | (uint64{1023} << 52U));
  const double sum = z.high + z.low;
  const double square = sum * sum;
  return {
      (detail::alone(scale * 0x1.62e42fefa4000p+11) +
       detail::load_double(row + 8)) +
          z.high,
      ((detail::load_double(row + 16) -
        detail::alone(scale * 0x1.8432a1b0e2634p-31)) +
       z.low) -
          detail::alone(square * 0.5),
      (square * sum) * detail::log_curve(sum, square),
  };
}
/// Whether log_sum() can take a number.
constexpr bool is_normal_and_positive(uint64 bits) noexcept {
  return (bits >> 52U) - 1 < 2046;
}

/// ln(x), which fails if x is very close to 1.
template <class T>
HEADSTART_ALWAYS_INLINE bool log_in_doubles(T x, T &result) noexcept {
  const auto bits = detail::raw_bits<uint64>(static_cast<double>(x));
  if (!detail::is_normal_and_positive(bits)) {
    return false;
  }
  const triple_sum log = detail::log_sum<T>(bits);
  const double low = log.low + log.last;
  return detail::round_both<T>(log.high + (low - 0x1p-67),
                               log.high + (low + 0x1p-67), result);
}

/// The larger half of a number, with 26 bits.
HEADSTART_ALWAYS_INLINE double upper_half(double x) noexcept {
  return detail::raw_bits<double>(detail::raw_bits<uint64>(x) &
                                  (~uint64{0} << 27U));
}

/// x^y = e^(y ln(x)) for a normal x above 0, where y_half is the upper_half()
/// of y. The product of the larger halves is exact, and the others are a small
/// part of it. If y is `Large`, the logarithm gets a new larger half, so that
/// they stay below 1 / 2^12.
template <bool Large, class T>
HEADSTART_ALWAYS_INLINE bool pow_in_doubles(double x, double y, double y_half,
                                            T &result) noexcept {
  const auto bits = detail::raw_bits<uint64>(x);
  if (!detail::is_normal_and_positive(bits)) {
    return false;
  }
  triple_sum log = detail::log_sum<T>(bits);
  if constexpr (Large) {
    const double sum = log.high + log.low;
    log = {sum, (log.high - sum) + log.low, log.last};
  }
  const double half = detail::upper_half(log.high);
  const double first = y_half * half;
  // This is false for a NaN, too.
  if (!(detail::absolute(first) < (mantissa_bits<T> == 53 ? 512 : 64))) {
    return false;
  }
  return detail::raise_e<T>(y * log.high,
                            {
                                first,
                                (y - y_half) * half,
                                y * (((log.high - half) + log.low) + log.last),
                            },
                            Large ? 0x1.44p-61 + (detail::absolute(y) * 0x1p-68)
                                  : 0x1.62p-61,
                            result);
}

/// sin(r) - r, where r is at most pi / 1024. It is off by 1 / 2^73.
HEADSTART_ALWAYS_INLINE double sin_curve(double r, double square) noexcept {
  return (square * r) *
         (-0x1.5555555555506p-3 + (square * 0x1.11110d0a44333p-7));
}
/// 1 - cos(r) from r^2, off by 1 / 2^86.
HEADSTART_ALWAYS_INLINE double cos_curve(double square) noexcept {
  return square *
         (0.5 + (square * (-0x1.55555555554a2p-5 +
                           detail::alone(square * 0x1.6c16bb61e374fp-10))));
}

/// sin(a + r) = sin(a) cos(r) + cos(a) sin(r), where a is i / 256 of a quarter
/// turn, and r is at most pi / 1024. If `back` is 1, it is sin(a - r).
///
/// cos(a) * r and the sum with the rest are off by 1 / 2^62 each, and what is
/// missing of cos(a) in the table times r is 1 / 2^62.3.
template <class T>
HEADSTART_ALWAYS_INLINE bool turn_further(uint64 i, uint64 back, double_sum r,
                                          T &result) noexcept {
  const char *row = quick_sines<void_t<T>> + (16 * i);
  const double sine = detail::load_double(row);
  const auto cosine = detail::raw_bits<double>(
      detail::load_word(quick_sines<void_t<T>> + (16 * (256 - i))) ^
      (back << 63U));
  const double angle = r.high + r.low;
  const double square = angle * angle;
  const double rest = (detail::load_double(row + 8) +
                       (cosine * (r.low + detail::sin_curve(angle, square)))) -
                      (sine * detail::cos_curve(square));
  const double most = cosine * r.high;
  return detail::round_both<T>(sine + (most + (rest - 0x1.6cp-61)),
                               sine + (most + (rest + 0x1.6cp-61)), result);
}

/// The sine of x and some more quarter turns, of which there are 0 or 1. It
/// fails from 1024 on, and if the result is very small.
template <class T>
HEADSTART_ALWAYS_INLINE bool sin_in_doubles(T x, uint64 more,
                                            T &result) noexcept {
  const auto number = static_cast<double>(x);
  if (!(detail::absolute(number) < 1024)) {
    return false;
  }
  const double shifted = (number * 0x1.45f306dc9c883p+7) + 0x1.8p52;
  const uint64 parts = detail::raw_bits<uint64>(shifted) + (more << 8U);
  const double whole = shifted - 0x1.8p52;
  // Every other quarter goes back.
  const uint64 back = (parts >> 8U) & 1U;
  // The first product is exact: the constant has 35 bits.
  const bool is_known = detail::turn_further<T>(
      ((parts ^ (0 - back)) & 255U) + back, back,
      {number - (whole * 0x1.921fb54440000p-8), whole * -0x1.68c234c4c6629p-47},
      result);
  result = static_cast<T>(detail::raw_bits<double>(
      detail::raw_bits<uint64>(static_cast<double>(result)) ^
      ((parts & 512U) << 54U)));
  return is_known;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
