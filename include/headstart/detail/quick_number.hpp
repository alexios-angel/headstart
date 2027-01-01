#ifndef HEADSTART_DETAIL_QUICK_NUMBER_HPP
#define HEADSTART_DETAIL_QUICK_NUMBER_HPP

#include "../arch/arm64_math.hpp"
#include "../arch/x86_64_math.hpp"
#include "characters.hpp"
#include "float_parts.hpp"
#include "whole_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Numbers of two doubles that know how far off they can be. A function of
/// <cmath> calculates with them first. If every number within that distance
/// rounds to the same result, it is the right one. Else the function does the
/// same with the numbers of wide_float.hpp.
///
/// Two things make that possible. What a sum of doubles rounds away is a double
/// again. And the product of two doubles with 26 bits is exact. That stays so
/// if a compiler makes one instruction of a product and a sum.
///
/// The errors are for the usual rounding, to the nearest. If a program sets
/// another direction, a result can be one of the neighbours.
///
/// `Double` is always double. A compiler reads a function with less effort if
/// it doesn't have to look at its types yet.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether doubles are calculated here just as they are written, and have bits.
/// The old instructions of x86 round to more bits than a double has, and GCC 10
/// has no __builtin_bit_cast for a constant.
constexpr bool has_plain_doubles() noexcept {
#if (defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2) ||              \
    (HEADSTART_MSVC && !defined(_M_X64) && !defined(_M_ARM64)) ||              \
    defined(_M_FP_FAST) ||                                                     \
    ((defined(__FAST_MATH__) || defined(__ASSOCIATIVE_MATH__)) &&              \
     !defined(__x86_64__) && !defined(__aarch64__))
  return false;
#elif HEADSTART_GCC == 10
  return !__builtin_is_constant_evaluated();
#else
  return true;
#endif
}

/// finish() for a number that isn't a constant.
HEADSTART_ALWAYS_INLINE double hide_from_others(double x) noexcept {
#if defined(__clang__) && defined(__x86_64__) &&                               \
    HEADSTART_HAS_BUILTIN(__arithmetic_fence)
  return __arithmetic_fence(x);
#else
#if defined(__FAST_MATH__) || defined(__ASSOCIATIVE_MATH__)
#if defined(__x86_64__)
  __asm__("" : "+x"(x));
#elif defined(__aarch64__)
  __asm__("" : "+w"(x));
#endif
#endif
  return x;
#endif
}
/// x, calculated as it is written before a compiler goes on with it. Under
/// -ffast-math it could change the order of a sum. And clang likes to calculate
/// two numbers in one register, where moving them there and back takes longer
/// than what that saves.
HEADSTART_ALWAYS_INLINE constexpr double finish(double x) noexcept {
  return __builtin_is_constant_evaluated() ? x : detail::hide_from_others(x);
}

/// as_double() for a float that isn't a constant.
HEADSTART_ALWAYS_INLINE double widen_at_once(float x) noexcept {
#if defined(__clang__) && defined(__x86_64__)
  // NOLINTNEXTLINE(misc-const-correctness): the instruction writes into it.
  double result = 0;
  __asm__("cvtss2sd %1, %0" : "+x"(result) : "x"(x));
  return result;
#else
  return x;
#endif
}
/// x as a double. The instruction for it on x86-64 keeps a part of what its
/// register had before. clang often takes one that has to wait for the number
/// before this one, and a loop takes up to three times as long then. So it gets
/// a register that is 0.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr double as_double(T x) noexcept {
  return static_cast<double>(x);
}
HEADSTART_ALWAYS_INLINE constexpr double as_double(float x) noexcept {
  return __builtin_is_constant_evaluated() ? double{x}
                                           : detail::widen_at_once(x);
}

/// The number high + low. The exact one is less than `error` away.
///
/// low is far smaller than high. Before a multiplication, a division or a root
/// it has to be less than 1 / 2^40 of it, which tidy() makes sure of. What they
/// return is so, too.
template <class Double> struct quick_number {
  Double high;
  Double low;
  Double error;
};
/// A number that is exact. A compiler leaves out what only adds -0.0.
template <class T>
HEADSTART_ALWAYS_INLINE constexpr quick_number<double>
make_quick(T x) noexcept {
  return {detail::as_double(x), -0.0, -0.0};
}
/// What nobody knows. It stays so, whatever is calculated with it. The error
/// isn't infinite: -ffast-math promises a compiler that no number is.
template <class Double>
inline constexpr quick_number<Double> hopeless = {2, 0, 0x1p+300};

/// Whether 36 right bits of a number say which T is the nearest. They don't if
/// the bits that a T doesn't have are next to 1000..., the middle of two of
/// them. And it has to be a normal T: a 0 could have lost its sign.
///
/// It looks at whole numbers, because -ffast-math promises a compiler that
/// there is no NaN.
template <class T> constexpr bool is_clear(uint64 bits) noexcept {
  constexpr uint64 middle = uint64{1} << unsigned{52 - mantissa_bits<T>};
  constexpr uint64 doubt = uint64{1} << 17U;
  constexpr int half = exponent_count<T> / 2;
  return ((bits - middle + doubt) & ((2 * middle) - 1)) > 2 * doubt &&
         ((bits >> 52U) & 2047U) - static_cast<unsigned>(1025 - half) <
             static_cast<unsigned>((2 * half) - 2);
}
/// Rounds to the nearest T. That fails if the exact number could be on the
/// other side of the middle between two of them.
template <class Double, class T>
HEADSTART_ALWAYS_INLINE constexpr bool
round_quickly(const quick_number<Double> &x, T &result) noexcept {
  if constexpr (mantissa_bits<T> < 53) {
    const Double number = x.high + x.low;
    if (!(x.error < detail::absolute(number) * 0x1p-37) ||
        !detail::is_clear<T>(detail::raw_bits<uint64>(number))) {
      return false;
    }
    result = static_cast<T>(number);
    return true;
  } else {
    result = detail::finish(x.high + detail::finish(x.low + x.error));
    return result == detail::finish(x.high + detail::finish(x.low - x.error));
  }
}
/// The larger half of a number, with 26 bits. The rest has 27.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr Double upper_half(Double x) noexcept {
  return detail::raw_bits<double>(detail::raw_bits<uint64>(x) &
                                  (~uint64{0} << 27U));
}

/// a + b, which is exact. a has to be the larger one, or 0.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
add_less(Double a, Double b) noexcept {
  const Double sum = detail::finish(a + b);
  return {sum, b - detail::finish(sum - a), -0.0};
}
/// The same number, where low is only what doesn't fit into high.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
tidy(const quick_number<Double> &x) noexcept {
  auto result = detail::add_less(x.high, x.low);
  result.error = x.error;
  return result;
}
/// a + b for any two numbers, which is exact, too.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
add_exactly(Double a, Double b) noexcept {
  const Double sum = detail::finish(a + b);
  const Double more = detail::finish(sum - a);
  return {
      sum,
      detail::finish(a - detail::finish(sum - more)) + detail::finish(b - more),
      -0.0,
  };
}

// Below, an error is that of the numbers and what the calculation itself adds
// to it. The smaller parts of a sum are so small that what they round away
// doesn't count. Each function of quick_functions.hpp adds far more.

template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator-(const quick_number<Double> &x) noexcept {
  return {-x.high, -x.low, x.error};
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator+(const quick_number<Double> &a,
          const quick_number<Double> &b) noexcept {
  const auto sum = detail::add_exactly(a.high, b.high);
  return {sum.high, sum.low + (a.low + b.low), a.error + b.error};
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator-(const quick_number<Double> &a,
          const quick_number<Double> &b) noexcept {
  return a + (-b);
}
/// The product of the larger halves is exact. What is left is at most 1 / 2^24
/// of it, and is rounded two and a half times: 2.5 / 2^77.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator*(const quick_number<Double> &a,
          const quick_number<Double> &b) noexcept {
  const Double x = detail::upper_half(a.high);
  const Double y = detail::upper_half(b.high);
  auto product =
      detail::add_less(x * y, ((x * (b.high - y)) + ((a.high - x) * b.high)) +
                                  ((a.high * b.low) + (a.low * b.high)));
  product.error = ((detail::absolute(a.high) * b.error) +
                   (detail::absolute(b.high) * a.error)) +
                  (detail::absolute(product.high) * 0x1p-75);
  return product;
}
/// The quotient has 26 bits at first. Its product with b leaves a rest of a
/// that is exact, apart from 2 / 2^78. The next 53 bits come from that and from
/// 1 / b, which has 53 right ones: 2 / 2^78 more.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
operator/(const quick_number<Double> &a,
          const quick_number<Double> &b) noexcept {
  const Double inverse = 1 / b.high;
  const Double x = detail::upper_half(a.high * inverse);
  const Double y = detail::upper_half(b.high);
  const Double rest = (detail::finish(a.high - (x * y)) - (x * (b.high - y))) +
                      (a.low - (x * b.low));
  auto quotient = detail::add_less(x, rest * inverse);
  const Double size = detail::absolute(quotient.high);
  quotient.error = ((a.error + (size * b.error)) * detail::absolute(inverse)) +
                   (size * 0x1p-75);
  return quotient;
}

/// The square root of a normal number. In a constant some of the last bits can
/// be wrong.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr Double rough_root(Double x) noexcept {
#ifdef HEADSTART_ARCH_MATH
  if (!__builtin_is_constant_evaluated()) {
    return arch::square_root(x);
  }
#endif
  // With half of the exponent it is off by 6 %, and each step squares that.
  auto root = detail::raw_bits<double>((detail::raw_bits<uint64>(x) >> 1U) +
                                       (uint64{1023} << 51U));
  for (int i = 0; i < 4; ++i) {
    root = (root + (x / root)) * 0.5;
  }
  return root;
}
/// The square root of x from one that is off by less than 1 / 2^44 of it. That
/// leaves 1 / 2^89. What the square of the first one leaves of x is exact,
/// apart from 2 / 2^77.
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
mend_root(const quick_number<Double> &x, Double root) noexcept {
  const Double part = detail::upper_half(root);
  const Double half = 0.5 / root;
  const Double rest = (detail::finish(x.high - (part * part)) -
                       ((root - part) * (root + part))) +
                      x.low;
  return {root, rest * half, (x.error * half) + (root * 0x1p-75)};
}
template <class Double>
HEADSTART_ALWAYS_INLINE constexpr quick_number<Double>
square_root(const quick_number<Double> &x) noexcept {
  return detail::mend_root(x, detail::rough_root(x.high + x.low));
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
