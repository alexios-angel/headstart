#ifndef HEADSTART_DETAIL_WHOLE_PARTS_HPP
#define HEADSTART_DETAIL_WHOLE_PARTS_HPP

#include "characters.hpp"
#include "number_kinds.hpp"
#include "wide_float.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// floor, round and others: the whole numbers next to a number. And the signs,
/// exponents and neighbours of numbers.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// x < y, where both may be a NaN. In a constant
/// GCC 10 and 11 refuse the operator.
template <class T> constexpr bool is_less(T x, T y) noexcept {
#if HEADSTART_GCC == 10 || HEADSTART_GCC == 11
  return __builtin_isless(x, y);
#else
  return x < y;
#endif
}

template <class T> constexpr T absolute(T value) noexcept {
#if !HEADSTART_MSVC
  if constexpr (is_same_v<T, double>) {
    return __builtin_fabs(value);
  } else if constexpr (is_same_v<T, float>) {
    return __builtin_fabsf(value);
  } else if constexpr (is_same_v<T, long double>) {
    return __builtin_fabsl(value);
  } else
#endif
  {
    return detail::is_negative(value) ? -value : value;
  }
}
/// The first number with the sign of the second.
template <class T> constexpr T with_sign_of(T value, T sign) noexcept {
#if !HEADSTART_MSVC
  if constexpr (is_same_v<T, double>) {
    return __builtin_copysign(value, sign);
  } else if constexpr (is_same_v<T, float>) {
    return __builtin_copysignf(value, sign);
  } else if constexpr (is_same_v<T, long double>) {
    return __builtin_copysignl(value, sign);
  } else
#endif
  {
    return detail::is_negative(value) == detail::is_negative(sign) ? value
                                                                   : -value;
  }
}
template <class T> constexpr bool is_finite(T value) noexcept {
  return detail::is_less(detail::absolute(value), infinity<T>);
}

/// From here on every number is a whole one: 2^52 for double.
template <class T>
inline constexpr T first_without_fraction =
    static_cast<T>(uint64{1} << ((mantissa_bits<T> - 1U) % 64)) *
    (mantissa_bits<T> > 64 ? static_cast<T>(uint64{1} << 63U) * 2 : T(1));

/// A type of whole numbers with all bits of a mantissa.
template <class T, bool = (mantissa_bits<T> > 64)> struct whole_for {
  using type = long long;
};
#ifdef __SIZEOF_INT128__
template <class T> struct whole_for<T, true> {
  using type = int128;
};
#endif

/// trunc(), and floor(), ceil() and round() made from it. All keep the sign of
/// a result that is 0.
template <class T> constexpr T cut_off(T value) noexcept {
  if (!detail::is_less(detail::absolute(value), first_without_fraction<T>)) {
    return value;
  }
  using whole = typename whole_for<T>::type;
  return detail::with_sign_of(static_cast<T>(static_cast<whole>(value)), value);
}
template <class T> constexpr T round_down(T value) noexcept {
  if (!detail::is_less(detail::absolute(value), first_without_fraction<T>)) {
    return value;
  }
  using whole = typename whole_for<T>::type;
  const T result = static_cast<T>(static_cast<whole>(value));
  return detail::with_sign_of(result - (result > value ? T(1) : T(0)), value);
}
template <class T> constexpr T round_up(T value) noexcept {
  return -detail::round_down(-value);
}
template <class T> constexpr T round_away(T value) noexcept {
  if (!detail::is_less(detail::absolute(value), first_without_fraction<T>)) {
    return value;
  }
  const T result = detail::cut_off(value);
  return detail::absolute(value - result) < T(0.5)
             ? result
             : result + detail::with_sign_of(T(1), value);
}

/// rint(). The sum has no bits for a fraction, so the processor rounds it the
/// way that is set at the moment, in a constant to the nearest even one.
template <class T> constexpr T round_as_set(T value) noexcept {
  if (!detail::is_less(detail::absolute(value), first_without_fraction<T>)) {
    return value;
  }
  if constexpr (is_pair<T>) {
    // GCC refuses this sum in a constant.
    const T below = detail::round_down(value);
    const T rest = value - below;
    const bool odd = detail::cut_off(below / 2) * 2 != below;
    return detail::with_sign_of(
        rest > T(0.5) || (rest == T(0.5) && odd) ? below + 1 : below, value);
  } else {
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ != 0
    // The processor calculates with more bits than a T has, as i386 does.
    using sum_type = conditional_t<(__FLT_EVAL_METHOD__ == 1 && sizeof(T) < 9),
                                   double, long double>;
#else
    using sum_type = T;
#endif
    const sum_type large = detail::with_sign_of(
        first_without_fraction<sum_type>, static_cast<sum_type>(value));
    const sum_type sum = value + large;
    return detail::with_sign_of(static_cast<T>(sum - large), value);
  }
}

/// Whether a finite number is whole and odd.
template <class T> constexpr bool is_odd(T value) noexcept {
  return detail::is_finite(value) && detail::cut_off(value) == value &&
         detail::cut_off(value / 2) * 2 != value;
}

/// A whole number as an Integer. If it doesn't fit, the smallest one comes back
/// at run time, and a constant is refused.
template <class Integer, class T>
constexpr Integer to_integer(T value) noexcept {
  constexpr auto largest =
      static_cast<Integer>(static_cast<unsigned_of<Integer>>(-1) >> 1U);
  constexpr Integer smallest = -largest - 1;
  constexpr T limit = -static_cast<T>(smallest);
  if (!__builtin_is_constant_evaluated() &&
      !(value >= -limit && value < limit)) {
    return smallest;
  }
  return static_cast<Integer>(value);
}

/// The largest number that isn't infinite. All of its bits are 1.
template <class T> constexpr T find_largest() noexcept {
  wide_float<short_words<T>> value =
      wide_one<short_words<T>> -
      detail::make_wide<short_words<T>>(0, 1, -mantissa_bits<T>);
  value.exponent = infinite_exponent<T> + mantissa_bits<T> - 1;
  return detail::nearest<T>(value);
}

/// The next number in a direction, and the smallest one from 0.
template <class T> constexpr T next_number(T value, bool up) noexcept {
  wide_float<short_words<T>> wide = detail::widen<short_words<T>>(value);
  wide_float<short_words<T>> step = wide_one<short_words<T>>;
  if (value == 0) {
    step.exponent = lowest_exponent<T> + 1;
    step.negative = !up;
    return detail::nearest<T>(step);
  }
  // Below a power of two the numbers are twice as close.
  const bool closer = wide.negative == up && wide.word[0] == uint64{1} << 63U &&
                      wide.word[1] == 0;
  const int last = wide.exponent - mantissa_bits<T> - (closer ? 1 : 0);
  step.exponent = (last < lowest_exponent<T> ? lowest_exponent<T> : last) + 1;
  step.negative = !up;
  const T result = detail::nearest<T>(wide + step);
  return result == 0 ? detail::with_sign_of(result, value) : result;
}

/// nextafter() and nexttoward().
template <class T, class U> constexpr T step_towards(T from, U to) noexcept {
  if (detail::is_nan(from) || detail::is_nan(to)) {
    return not_a_number<T>;
  }
  if (from == to) {
    return static_cast<T>(to);
  }
  if (!detail::is_finite(from)) {
    return detail::with_sign_of(detail::find_largest<T>(), from);
  }
  return detail::next_number(from, from < to);
}

/// value * 2^power
template <class T> constexpr T scale(T value, long power) noexcept {
  if (value == 0 || !detail::is_finite(value)) {
    return value;
  }
  auto wide = detail::widen<short_words<T>>(value);
  constexpr long most = 70000;
  wide.exponent += static_cast<int>(power > most    ? most
                                    : power < -most ? -most
                                                    : power);
  return detail::nearest<T>(wide);
}

/// x - y, but at least 0.
template <class T> constexpr T find_difference(T x, T y) noexcept {
  if (detail::is_nan(x) || detail::is_nan(y)) {
    return not_a_number<T>;
  }
  return x <= y ? T(0) : x - y;
}

/// x * y + z, if one of them is 0, infinite or a NaN.
template <class T> constexpr T add_special_product(T x, T y, T z) noexcept {
  const bool is_zero = x == 0 || y == 0;
  const bool is_infinite = !detail::is_finite(x) || !detail::is_finite(y);
  if (detail::is_nan(x) || detail::is_nan(y) || detail::is_nan(z) ||
      (is_zero && is_infinite)) {
    return not_a_number<T>;
  }
  const bool negative = detail::is_negative(x) != detail::is_negative(y);
  const T size = is_infinite ? infinity<T> : T(0);
  const T product = negative ? -size : size;
  if (is_infinite) {
    return z == -product ? not_a_number<T> : product;
  }
  return is_zero ? product + z : z;
}

#if defined(__FMA__) || defined(__FP_FAST_FMA)
/// x * y + z as one instruction.
inline double fuse(double x, double y, double z) noexcept {
  return __builtin_fma(x, y, z);
}
inline float fuse(float x, float y, float z) noexcept {
  return __builtin_fmaf(x, y, z);
}
#endif

/// x * y + z, rounded once.
template <class T> constexpr T multiply_and_add(T x, T y, T z) noexcept {
#if defined(__FMA__) || defined(__FP_FAST_FMA)
  if constexpr (mantissa_bits<T> == 24 || mantissa_bits<T> == 53) {
    // What a NaN looks like differs between processors.
    T result = not_a_number<T>;
    if (!__builtin_is_constant_evaluated()) {
      using own = processor_float<T>;
      result = detail::fuse(own(x), own(y), own(z));
    }
    if (!detail::is_nan(result)) {
      return result;
    }
  }
#endif
  if (x == 0 || y == 0 || !detail::is_finite(x) || !detail::is_finite(y) ||
      !detail::is_finite(z)) {
    return detail::add_special_product(x, y, z);
  }
  constexpr int words = mantissa_bits<T> > 64 ? 6 : 4;
  auto product = detail::widen<words>(x) * detail::widen<words>(y);
  auto more = detail::widen<words>(z);
  // The smaller one may be so far to the right that only its sign counts.
  auto &smaller = detail::is_smaller(product, more) ? product : more;
  const int lowest =
      product.exponent + more.exponent - smaller.exponent - (50 * words);
  if (z != 0 && smaller.exponent < lowest) {
    smaller.exponent = lowest;
  }
  return detail::nearest<T>(product + more);
}

/// The exponent for a mantissa from 1 to 2, or what the C library says for
/// numbers that have none.
template <class T> constexpr int find_ilogb(T value) noexcept {
  if (value == 0) {
    return no_exponent.zero;
  }
  if (detail::is_nan(value)) {
    return no_exponent.nan;
  }
  return detail::is_finite(value)
             ? detail::widen<short_words<T>>(value).exponent - 1
             : most_int;
}
template <class T> constexpr T find_logb(T value) noexcept {
  if (value == 0) {
    return -infinity<T>;
  }
  return detail::is_finite(value) ? static_cast<T>(detail::find_ilogb(value))
                                  : detail::absolute(value);
}

/// value = result * 2^exponent, where the result is from 1/2 to 1.
template <class T> constexpr T find_frexp(T value, int *exponent) noexcept {
  *exponent = 0;
  if (value == 0 || !detail::is_finite(value)) {
    return value;
  }
  auto wide = detail::widen<short_words<T>>(value);
  *exponent = wide.exponent;
  wide.exponent = 0;
  return detail::nearest<T>(wide);
}

/// The whole part goes to `whole`, the rest comes back. Both keep the sign.
template <class T> constexpr T find_modf(T value, T *whole) noexcept {
  *whole = detail::cut_off(value);
  const T rest = detail::is_finite(value) ? value - *whole : T(0);
  return detail::is_nan(value) ? value : detail::with_sign_of(rest, value);
}

/// Whether a NaN is one that a calculation has to notice. Its first bit behind
/// the hidden one is 0.
template <class T> constexpr bool is_loud_nan(T value) noexcept {
  if constexpr (mantissa_bits<T> > 53) {
    return false;
  } else {
    return detail::is_nan(value) &&
           (detail::take_apart(value).mantissa >>
            static_cast<unsigned>(mantissa_bits<T> - 2)) %
                   2 ==
               0;
  }
}
/// The larger number. A NaN counts as missing, but not a loud one.
template <class T> constexpr T find_max(T x, T y) noexcept {
  if (detail::is_loud_nan(x) || detail::is_loud_nan(y)) {
    return not_a_number<T>;
  }
  return detail::is_less(y, x) || detail::is_nan(y) ? x : y;
}
template <class T> constexpr T find_min(T x, T y) noexcept {
  return -detail::find_max(-x, -y);
}

template <class T> constexpr int find_kind(T value) noexcept {
  if (detail::is_nan(value)) {
    return kinds.nan;
  }
  if (!detail::is_finite(value) || value == 0) {
    return value == 0 ? kinds.zero : kinds.infinite;
  }
  // The smallest number with all of its bits.
  constexpr T smallest = detail::nearest<T>(detail::make_wide<short_words<T>>(
      0, 1, lowest_exponent<T> + mantissa_bits<T> - 1));
  return detail::absolute(value) < smallest ? kinds.subnormal : kinds.normal;
}

/// lerp(). Between numbers of opposite signs no step can get too large, and
/// otherwise the last step holds the result inside.
template <class T> constexpr T find_between(T a, T b, T part) noexcept {
  if ((a <= 0 && b >= 0) || (a >= 0 && b <= 0)) {
    return (part * b) + ((1 - part) * a);
  }
  if (part == 1) {
    return b;
  }
  const T result = a + (part * (b - a));
  if ((part > 1) == (b > a)) {
    return b < result ? result : b;
  }
  return result < b ? result : b;
}

/// The digits of a text as a number: decimal, with 0x hexadecimal, and with 0
/// octal. It is 0 if there is anything else.
constexpr uint64 read_payload(const char *text) noexcept {
  const bool hexadecimal = text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
  const unsigned base = hexadecimal ? 16 : text[0] == '0' ? 8 : 10;
  uint64 result = 0;
  for (text += hexadecimal ? 2 : 0; *text != 0; ++text) {
    const unsigned digit = detail::digit_value(*text);
    if (digit >= base) {
      return 0;
    }
    result = (result * base) + digit;
  }
  return result;
}
/// A NaN with a number in its lowest bits, where they can be reached. In a
/// constant GCC 10 can't reach them.
template <class T> constexpr T make_nan(const char *text) noexcept {
  if constexpr (mantissa_bits<T> <= 53) {
    if (HEADSTART_GCC != 10 || !__builtin_is_constant_evaluated()) {
      constexpr uint64 quiet = uint64{1} << (mantissa_bits<T> - 2U);
      const uint64 bits = detail::read_payload(text) & (quiet - 1);
      return detail::put_together<T>({bits + (3 * quiet), infinite_exponent<T>},
                                     false);
    }
  }
  return not_a_number<T>;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
