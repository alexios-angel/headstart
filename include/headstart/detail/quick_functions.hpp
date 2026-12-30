#ifndef HEADSTART_DETAIL_QUICK_FUNCTIONS_HPP
#define HEADSTART_DETAIL_QUICK_FUNCTIONS_HPP

#include "characters.hpp"
#include "float_parts.hpp"
#include "quarter_turns.hpp"
#include "quick_tables.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Quick ways for some functions of <cmath>. They calculate about 70 bits with
/// whole numbers, and know how far off the result can be at most. Nearly always
/// that is enough to say which number is the nearest. If it isn't, they return
/// false, and the exact way has to find out (Ziv).

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The number 0.high low * 2^exponent, whose first bit is a 1. The exact one is
/// less than error / 2^88 * 2^exponent away.
struct quick_number {
  uint64 high;
  uint64 low;
  int exponent;
  uint64 error;
};

/// A double of a table.
constexpr double load_double(const char *from) noexcept {
  return detail::raw_bits<double>(detail::load_word(from));
}
/// A number of a table without what is behind the point, modulo 2^64.
constexpr uint64 whole_word(double x) noexcept {
  return static_cast<uint64>(static_cast<long long>(x));
}
/// high * 2^64 + low * 2^left.
constexpr wide_number join_words(uint64 high, double low,
                                 unsigned left) noexcept {
  const uint64 rest = detail::whole_word(low);
  return {
      high + (rest >> (64 - left)) - ((rest >> 63U) << left),
      rest << left,
  };
}

/// The upper 64 bits of a product.
constexpr uint64 multiply_high(uint64 a, uint64 b) noexcept {
  return detail::multiply_wide(a, b).high;
}
constexpr long long multiply_high(long long a, long long b) noexcept {
#ifdef __SIZEOF_INT128__
  const auto product = static_cast<uint128>(static_cast<int128>(a) * b);
  return static_cast<long long>(static_cast<uint64>(product >> 64U));
#else
  const auto x = static_cast<uint64>(a), y = static_cast<uint64>(b);
  return static_cast<long long>(detail::multiply_high(x, y) - (a < 0 ? y : 0) -
                                (b < 0 ? x : 0));
#endif
}

/// c0 - x * (c1 - x * c2), where x is from 0 to 1, times 2^64.
constexpr uint64 alternate(uint64 x, uint64 c0, uint64 c1, uint64 c2) noexcept {
  return c0 - detail::multiply_high(x, c1 - detail::multiply_high(x, c2));
}

/// How many zeros a number from 2^11 on begins with. Its exponent as a double
/// says it faster than the old instruction of x86.
constexpr unsigned count_zeros(uint64 value) noexcept {
#if defined(__x86_64__) && !defined(__LZCNT__) && HEADSTART_GCC != 10
  const auto number = static_cast<double>(static_cast<long long>(value >> 11U));
  return static_cast<unsigned>(1075 -
                               (detail::raw_bits<uint64>(number) >> 52U));
#else
  return static_cast<unsigned>(detail::leading_zeros(value));
#endif
}

/// Whether the bits of a number can't be looked at here: GCC 10 has no
/// __builtin_bit_cast for a constant.
constexpr bool hides_bits() noexcept {
#if HEADSTART_GCC == 10
  return __builtin_is_constant_evaluated();
#else
  return false;
#endif
}
/// The bits of a number as a double, without its sign.
template <class T> constexpr uint64 double_bits(T x) noexcept {
  return detail::raw_bits<uint64>(static_cast<double>(x)) & (~uint64{0} >> 1U);
}
/// The mantissa of a double, which begins with a 1, and its exponent. It is
/// first_bits(bits) / 2^63 * 2^exponent_of(bits).
constexpr uint64 first_bits(uint64 bits) noexcept {
  return (bits << 11U) | (uint64{1} << 63U);
}
constexpr int exponent_of(uint64 bits) noexcept {
  return static_cast<int>(bits >> 52U) - 1023;
}

/// round_quickly() for a number that is too large or too small for a normal T.
template <class T>
HEADSTART_COLD constexpr bool round_rarely(quick_number value, bool negative,
                                           T &result) noexcept {
  // How many bits there is room for.
  const int bits = value.exponent - lowest_exponent<T>;
  if (value.high == 0 || bits == 0 || bits == -1) {
    return false;
  }
  float_parts<T> parts{0, lowest_exponent<T>};
  if (bits >= mantissa_bits<T>) {
    parts.exponent = infinite_exponent<T>;
  } else if (bits > 0) {
    const auto size = static_cast<unsigned>(bits);
    const uint64 rest = (value.high << size) | (value.low >> (64 - size));
    const uint64 bound = size < 24 ? value.error : value.error << (size - 24);
    if (rest - ((uint64{1} << 63U) - bound) < 2 * bound) {
      return false;
    }
    parts.mantissa = (value.high >> (64 - size)) + (rest >> 63U);
  }
  result = parts.exponent == infinite_exponent<T>
               ? static_cast<T>(__builtin_huge_val())
               : detail::put_together(parts, false);
  result = negative ? -result : result;
  return true;
}

/// Rounds to the nearest T. That fails if the exact number could be on the
/// other side of the middle between two of them.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr bool
round_quickly(const quick_number &value, bool negative, T &result) noexcept {
  constexpr unsigned bits = mantissa_bits<T>;
  constexpr uint64 middle = uint64{1} << 63U;
  const uint64 rest = (value.high << bits) | (value.low >> (64 - bits));
  const uint64 bound = value.error << (bits < 24 ? 0 : bits - 24);
  const int exponent = value.exponent - static_cast<int>(bits);
  if (static_cast<unsigned>(exponent - lowest_exponent<T>) >=
      static_cast<unsigned>(exponent_count<T> - 2)) {
    return detail::round_rarely(value, negative, result);
  }
  if (rest - (middle - bound) < 2 * bound) {
    return false;
  }
  result = detail::put_together<T>(
      {(value.high >> (64 - bits)) + (rest >> 63U), exponent}, negative);
  return true;
}

/// 2^(y / 256), where y is 0.high low * 2^shift, and shift is from -63 to 20.
/// It is off by less than 9 / 2^72: the polynomial by 3, each of the products
/// below by 1, and the last one by 2.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number
raise_two(uint64 high, uint64 low, int shift, bool negative) noexcept {
  const auto left = static_cast<unsigned>(shift);
  uint64 whole = 0;
  uint64 part = high >> (0U - left) % 64;
  if (shift > 0) {
    whole = high >> (64 - left);
    part = (high << left) | (low >> (64 - left));
  }
  if (negative) {
    // -y - 1 and 1 - part, so that part is from 0 to 1 again.
    whole = ~whole;
    part = ~part;
  }
  // (2^(part / 256) - 1) * 2^72
  uint64 more = detail::multiply_high(part, 0x000000000057804e);
  more = detail::multiply_high(part, 0x0000000276554bdd + more);
  more = detail::multiply_high(part, 0x00000e35846b9400 + more);
  more = detail::multiply_high(part, 0x003d7f7bff0586f8 + more);
  more = detail::multiply_high(part, 0xb17217f7d1cf7a07 + more);
  const char *row = quick_powers<void_t<T>> + (16 * (whole & 255U));
  const uint64 bits = detail::load_word(row + 8) + ((whole & 255U) << 44U);
  const wide_number power = detail::join_words(
      detail::first_bits(bits),
      detail::raw_bits<double>(bits) * 0x1p115 * detail::load_double(row), 12);
  more = detail::multiply_high(power.high, more);
  const uint64 last = power.low + (more << 56U);
  const uint64 carry = last < (more << 56U) ? 1 : 0;
  return {
      power.high + (more >> 8U) + carry,
      last,
      static_cast<int>((whole + (4096U << 8U)) >> 8U) - 4095,
      uint64{9} << 16U,
  };
}

template <class T> constexpr bool exp_quickly(T x, T &result) noexcept {
  if (detail::hides_bits()) {
    return false;
  }
  const uint64 bits = detail::double_bits(x);
  const int exponent = detail::exponent_of(bits);
  if (exponent < -54) {
    result = 1;
    return true;
  }
  if (exponent > 9) {
    result = x < 0 ? T(0) : static_cast<T>(__builtin_huge_val());
    return bits <= uint64{2047} << 52U;
  }
  // x * 256 / ln(2) / 2^9 / 2^exponent / 2
  const uint64 size = detail::first_bits(bits);
  const wide_number product =
      detail::multiply_add(size, 0xb8aa3b295c17f0bb,
                           detail::multiply_high(size, 0xbe87fed0691d3e88), 0);
  return detail::round_quickly(
      detail::raise_two<T>(product.high, product.low, exponent + 10, x < 0),
      false, result);
}

/// |more + z + 2^-9 - less| for log_of(), where the first number is times
/// 2^117, z + 2^-9 times 2^72, and less times 2^80. All of it is times
/// 2^spread.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number
add_logarithm(wide_number more, uint64 z, uint64 less, int spread) noexcept {
  const uint64 low = more.low + (z << 45U);
  uint64 high = more.high + (z >> 19U) + (low < more.low ? 1 : 0);
  const uint64 rest = low - (less << 37U);
  high -= (less >> 27U) + (low < rest ? 1 : 0);
  // A number below 0 with all bits turned around is its size, less the last
  // bit.
  const uint64 flip = 0 - (high >> 63U);
  high ^= flip;
  const unsigned left = detail::count_zeros(high);
  return {
      (high << left) | ((rest ^ flip) >> 1U >> (63 - left)),
      (rest ^ flip) << left,
      11 - static_cast<int>(left) - spread,
      uint64{1} << left,
  };
}

/// The bits of a number that is more than 0 as if it were a normal one. If it
/// isn't, its exponent is less than 0, and goes around.
constexpr uint64 normal_bits(uint64 bits) noexcept {
  if (bits >> 52U != 0) {
    return bits;
  }
  const auto left = static_cast<unsigned>(detail::leading_zeros(bits) - 11);
  return (bits << left) - (uint64{left} << 52U);
}

/// (z - ln(1 + z)) / z^2 = 1 / 2 - z / 3 + ..., times 2^64, from z * 2^72.
constexpr uint64 log_factor(long long z) noexcept {
  long long sum = detail::multiply_high(z, -0x000000000012492aLL);
  sum = detail::multiply_high(z, 0x0000000015555b55LL + sum);
  sum = detail::multiply_high(z, -0x0000001999999999LL + sum);
  sum = detail::multiply_high(z, 0x00001fffffffff70LL + sum);
  sum = detail::multiply_high(z, -0x002aaaaaaaaaaaabLL + sum);
  return 2 * static_cast<uint64>(0x4000000000000002LL + sum);
}

/// (e ln(2) - ln(r) - 2^-9) * 2^117 for e + 5184 and a row of the table.
constexpr wide_number add_powers(uint64 power, const char *row) noexcept {
  const wide_number inverse = detail::join_words(
      detail::whole_word(detail::load_double(row + 8) * 0x1p40) << 13U,
      detail::load_double(row + 16) * 0x1p92, 25);
  wide_number sum =
      detail::multiply_add(power, 0x35793c7673007e5f, inverse.low, 0);
  sum.high += (power * 0x00162e42fefa39ef) + inverse.high - (uint64{1} << 44U);
  return sum;
}

/// The size of ln(x) for the normal_bits() of a number that isn't 1.
///
/// x is v * 2^e with v from 0.69 to 1.37, and a table has an inverse r of v, so
/// that ln(x) = e ln(2) - ln(r) + ln(1 + z). z = v * r - 1 is exact, and at
/// most 2^-9. The result is off by less than 8 / 2^80: the polynomial by 1, its
/// products by 2, the last one by 1, and the logarithm of the table by 1.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number log_of(uint64 bits) noexcept {
  constexpr uint64 fraction = (uint64{1} << 52U) - 1;
  const uint64 moved = bits - 0x3fe5f80000000000;
  const uint64 v = bits - (moved & ~fraction);
  const char *row =
      quick_logarithms<void_t<T>> + (24 * ((moved >> 44U) & 255U));
  // z * 2^72. The product is 2^72 more, which is outside of its 64 bits.
  const auto z = static_cast<long long>(
      (((v & fraction) | (fraction + 1)) << (1U + ((v >> 52U) & 1U))) *
      detail::whole_word(detail::load_double(row) * 0x1p18));
  // Where e is 0 and r is 1, z is all there is, and gets as many bits as fit.
  const bool near = moved >> 44U == 160;
  const int spread =
      near ? detail::leading_zeros(static_cast<uint64>(z < 0 ? -z : z)) - 1 : 0;
  const auto wide = static_cast<long long>(static_cast<uint64>(z)
                                           << static_cast<unsigned>(spread));
  const wide_number more =
      near ? wide_number{~uint64{0} << 44U, 0}
           : detail::add_powers((((moved >> 52U) + 1088) & 4095U) + 4096, row);
  return detail::add_logarithm<T>(
      more, static_cast<uint64>(wide) + (uint64{1} << 63U),
      detail::multiply_high(static_cast<uint64>(detail::multiply_high(wide, z)),
                            detail::log_factor(z)),
      spread);
}

template <class T> constexpr bool log_quickly(T x, T &result) noexcept {
  constexpr uint64 one = uint64{1023} << 52U;
  if (detail::hides_bits()) {
    return false;
  }
  const auto bits = detail::raw_bits<uint64>(static_cast<double>(x));
  if (bits == one) {
    result = 0;
    return true;
  }
  if (bits - 1 >= (uint64{2047} << 52U) - 1) {
    return false; // It isn't finite, or not above 0.
  }
  return detail::round_quickly(detail::log_of<T>(detail::normal_bits(bits)),
                               bits < one, result);
}

/// x^y for finite numbers above 0, where x isn't 1. If `negative` it is below
/// 0.
template <class T>
constexpr bool pow_quickly(T x, T y, bool negative, T &result) noexcept {
  constexpr uint64 one = uint64{1023} << 52U;
  if (detail::hides_bits()) {
    return false;
  }
  const uint64 bits = detail::double_bits(x);
  const uint64 power = detail::double_bits(y);
  const bool below = (bits < one) != (y < 0);
  const quick_number log = detail::log_of<T>(detail::normal_bits(bits));
  const int shift = log.exponent + detail::exponent_of(power) + 10;
  if (shift < -60 || shift > 20) {
    // Nearly 1, or far too large or small.
    const int exponent = shift < 0 ? 1 : 0x10000;
    return detail::round_quickly(
        {uint64{1} << 63U, 0, below && shift > 0 ? -exponent : exponent, 0},
        negative, result);
  }
  // ln(x) * y, and then as in exp_quickly().
  const uint64 factor = detail::first_bits(power);
  wide_number product = detail::multiply_add(
      log.high, factor, detail::multiply_high(log.low, factor), 0);
  product = detail::multiply_add(
      product.high, 0xb8aa3b295c17f0bb,
      detail::multiply_high(product.high, 0xbe87fed0691d3e88),
      detail::multiply_high(product.low, 0xb8aa3b295c17f0bb));
  quick_number value =
      detail::raise_two<T>(product.high, product.low, shift, below);
  // The error of the exponent is the size of that of the result.
  value.error += log.error << static_cast<unsigned>(shift > 9 ? shift - 9 : 0);
  return detail::round_quickly(value, negative, result);
}

/// How many quarter turns an angle has, and what is behind the point.
struct quick_angle {
  uint64 quarters;
  uint64 high;
  uint64 low;
};

/// x / (pi / 2) for the bits of a normal number from 2^-28 on, as
/// take_quarters() does it.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_angle
count_quarters(uint64 bits) noexcept {
  uint64 inverse[3] = {
      0xa2f9836e4e441529,
      0xfc2757d1f534ddc0,
      0xdb6295993c439041,
  };
  uint64 size = detail::first_bits(bits);
  int exponent = detail::exponent_of(bits);
  if (exponent > 62) {
    const char *from =
        two_over_pi<void_t<T>> + (ptrdiff_t{8} * ((exponent - 62) / 64));
    const auto skipped = static_cast<unsigned>((exponent - 62) % 64);
    for (uint64 &word : inverse) {
      word = (detail::load_word(from) << skipped) |
             (detail::load_word(from + 8) >> 1U >> (63 - skipped));
      from += 8;
    }
    exponent = 62;
  }
  if (exponent < -1) {
    size >>= static_cast<unsigned>(-1 - exponent);
    exponent = -1;
  }
  const wide_number low = detail::multiply_add(
      size, inverse[1], detail::multiply_high(size, inverse[2]), 0);
  const wide_number high = detail::multiply_add(size, inverse[0], low.high, 0);
  const auto left = static_cast<unsigned>(exponent + 1);
  return {
      high.high >> 1U >> (63 - left),
      (high.high << left) | (high.low >> 1U >> (63 - left)),
      (high.low << left) | (low.low >> 1U >> (63 - left)),
  };
}

/// A result that nobody can round.
inline constexpr quick_number too_far_off = {0, 0, 0x10000, 0};

/// The sine of a part of a quarter turn that is less than 1 / 256, from
/// sin(part) / part * 2^71.
template <class T>
constexpr quick_number small_sine(quick_angle part, uint64 factor) noexcept {
  if (part.high == 0) {
    return too_far_off;
  }
  const auto left = static_cast<unsigned>(detail::leading_zeros(part.high));
  const wide_number product = detail::multiply_wide(
      (part.high << left) | (part.low >> 1U >> (63 - left)), factor);
  const auto more = static_cast<unsigned>(~product.high >> 63U);
  return {
      (product.high << more) | (product.low >> 1U >> (63 - more)),
      product.low << more,
      1 - static_cast<int>(left + more),
      uint64{1} << 28U,
  };
}

/// (1 - cos(a)) * 2^79 for sine_of(), from a^2.
constexpr uint64 cosine_loss(uint64 square) noexcept {
  return detail::multiply_high(
      square, detail::alternate(square, 0x9de9e64df22ef2d1, 0x000020783e1036a5,
                                0x02aba763));
}

/// sin(i / 256 of a quarter turn) * 2^128, where i is from 1 to 255.
template <class T> constexpr wide_number load_sine(uint64 i) noexcept {
  const char *row = quick_sines<void_t<T>> + (16 * i);
  return detail::join_words(
      detail::whole_word(detail::load_double(row) * 0x1p62) << 2U,
      detail::load_double(row + 8) * 0x1p116, 12);
}

/// The sine of a part of a quarter turn: sin(i + a) with the sines of i / 256
/// and of its other side from a table, and with a polynomial for a. It is off
/// by less than 6 / 2^71: sin(a) by 4, and each product by 1.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number
sine_of(const quick_angle &part) noexcept {
  const uint64 a = (part.high << 8U) | (part.low >> 56U);
  const uint64 square = detail::multiply_high(a, a);
  // sin(a) / a * 2^71
  const uint64 up = 0xc90fdaa22168c235 -
                    detail::multiply_high(
                        square, detail::alternate(square, 0x000052aef39896f9,
                                                  0x0a335e34, 0x99));
  const uint64 i = part.high >> 56U;
  if (i == 0) {
    return detail::small_sine<T>(part, up);
  }
  const wide_number sine = detail::load_sine<T>(i);
  const uint64 more =
      detail::multiply_high(detail::load_sine<T>(256 - i).high,
                            detail::multiply_high(a, up)) -
      (detail::multiply_high(sine.high, detail::cosine_loss(square)) >> 8U);
  const uint64 low = sine.low + (more << 57U);
  const uint64 high = sine.high + (more >> 7U) + (low < more << 57U ? 1 : 0);
  // It can go beyond 1, and be a very small number then.
  const unsigned left = detail::count_zeros(high | (uint64{1} << 11U));
  return left > 8 ? too_far_off
                  : quick_number{
                        (high << left) | (low >> 1U >> (63 - left)),
                        low << left,
                        -static_cast<int>(left),
                        uint64{6} << (17 + left),
                    };
}

/// sin(x) for the bits of a number from 2^-30 to 2^-7: x - x^3 / 6 + ...
/// It is off by less than 8 / 2^80 of x.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number
sine_near_0(uint64 bits) noexcept {
  const uint64 size = detail::first_bits(bits);
  const int exponent = detail::exponent_of(bits);
  // x * 2^71, x^2 * 2^78, and (1 - sin(x) / x) * 2^80
  const uint64 x = size >> static_cast<unsigned>(-8 - exponent);
  const uint64 square = detail::multiply_high(x, x);
  const uint64 factor = detail::multiply_high(
      square, detail::alternate(square, 0xaaaaaaaaaaaaaaa9, 0x0000222222222208,
                                0x034033be));
  const uint64 less = detail::multiply_high(size, factor);
  const uint64 low = 0 - (less << 48U);
  const uint64 high = size - (less >> 16U) - (low != 0 ? 1 : 0);
  const auto left = static_cast<unsigned>(~high >> 63U);
  return {
      (high << left) | (low >> 1U >> (63 - left)),
      low << left,
      exponent + 1 - static_cast<int>(left),
      uint64{8} << 8U,
  };
}

/// The sine of x and some more quarter turns, of which there are 0 or 1.
template <class T>
constexpr bool sin_quickly(T x, uint64 more, T &result) noexcept {
  if (detail::hides_bits()) {
    return false;
  }
  const uint64 bits = detail::double_bits(x);
  const int exponent = detail::exponent_of(bits);
  if (exponent > 1023) {
    return false;
  }
  const bool negative = more == 0 && x < 0;
  if (exponent < -30) {
    result = more == 0 ? x : T(1);
    return true;
  }
  if (exponent < -7 && more == 0) {
    return detail::round_quickly(detail::sine_near_0<T>(bits), negative,
                                 result);
  }
  quick_angle angle = detail::count_quarters<T>(bits);
  angle.quarters += more;
  // Every other quarter goes back.
  const uint64 flip = 0 - (angle.quarters & 1U);
  angle.high ^= flip;
  angle.low ^= flip;
  const bool below = (angle.quarters & 2U) != 0;
  return detail::round_quickly(detail::sine_of<T>(angle), below != negative,
                               result);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
