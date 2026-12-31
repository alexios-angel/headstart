#ifndef HEADSTART_CMATH_HPP
#define HEADSTART_CMATH_HPP

#include "detail/angle_functions.hpp"
#include "detail/float_division.hpp"
#include "detail/gamma_functions.hpp"
#include "detail/polynomials.hpp"
#include "detail/power_functions.hpp"
#include "detail/whole_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The functions of mathematics, as in <cmath>.
///
///     constexpr double height = hs::sqrt(3) / 2;
///     constexpr float slow = hs::exp(-0.5F);
///
/// All of them work in a constant, and give the same there as at run time: the
/// number that is nearest to the exact result, for float, double and long
/// double. docs/design/ says how. If a program sets another direction of
/// rounding, sqrt, fma, exp, log, sin, cos and pow can give the number beside
/// that one at run time. No function sets errno, and the flags of the processor
/// say nothing.
///
/// Not all of them are quick. tan, cbrt, hypot, tgamma and 18 others work out
/// the exact result each time. That takes 0.7 to 14 microseconds at run time,
/// where a C library needs about 0.01. docs/design/ has the list.
///
/// Each function has three names: `sin` for all types, where a whole number
/// counts as a double, `sinf` for float and `sinl` for long double.

// The macros of <math.h>, if it wasn't included before. Those with FP_ are only
// here if there is no <math.h>, because the one of glibc can't be read after
// them. That of Visual Studio can't be read after any of them without a
// warning.
#if !HEADSTART_MSVC || !__has_include(<math.h>)
#ifndef HUGE_VAL
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define HUGE_VALL __builtin_huge_vall()
#endif
#ifndef INFINITY
#define INFINITY __builtin_huge_valf()
#endif
#ifndef NAN
#define NAN __builtin_nanf("")
#endif
#endif
#if !defined(FP_NAN) && !__has_include(<math.h>)
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define FP_ILOGB0 (-0x7fffffff)
#define FP_ILOGBNAN 0x7fffffff
#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling 0
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Which type a function calculates with: that of a floating-point number, and
/// double for a whole one. A class is turned into what it can be turned into.
float as_float(float);
double as_float(double);
long double as_float(long double);
template <class T, enable_if_t<is_float<T>, int> = 0> T as_float(T);
template <class T, enable_if_t<is_integer<T>, int> = 0> double as_float(T);
template <class T> using float_for = decltype(detail::as_float(declval<T>()));
template <class T, class U>
using float_for_both = decltype(float_for<T>() + float_for<U>());

} // namespace detail

#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
using float_t = long double;
using double_t = long double;
#elif defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 1
using float_t = double;
using double_t = double;
#else
using float_t = float;
using double_t = double;
#endif

// HEADSTART_OF_ONE(sin, ...) makes sin, sinf and sinl, which return the number
// that follows, made from x. HEADSTART_OF_TWO makes it from x and y.
#define HEADSTART_OF_ONE(name, ...)                                            \
  template <class T, class Float = detail::float_for<T>, class... Never>       \
  [[nodiscard]] constexpr Float name(T number,                                 \
                                     detail::never<Never>...) noexcept {       \
    const Float x = static_cast<Float>(number);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr T name##f(type_identity_t<T> number) noexcept {      \
    return headstart::name(number);                                            \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr T name##l(type_identity_t<T> number) noexcept {      \
    return headstart::name(number);                                            \
  }                                                                            \
  static_assert(true)
#define HEADSTART_OF_TWO(name, ...)                                            \
  template <class T, class U, class Float = detail::float_for_both<T, U>,      \
            class... Never>                                                    \
  [[nodiscard]] constexpr Float name(T first, U second,                        \
                                     detail::never<Never>...) noexcept {       \
    const Float x = static_cast<Float>(first);                                 \
    const Float y = static_cast<Float>(second);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr T name##f(type_identity_t<T> first,                  \
                                    type_identity_t<T> second) noexcept {      \
    return headstart::name(first, second);                                     \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr T name##l(type_identity_t<T> first,                  \
                                    type_identity_t<T> second) noexcept {      \
    return headstart::name(first, second);                                     \
  }                                                                            \
  static_assert(true)

// Powers and logarithms.

HEADSTART_OF_ONE(exp, detail::find_exp(x));
HEADSTART_OF_ONE(exp2, detail::find_exp2(x));
/// e^x - 1, which is exact for small numbers, too.
HEADSTART_OF_ONE(expm1, detail::find_expm1(x));
HEADSTART_OF_ONE(log, detail::find_log(x));
HEADSTART_OF_ONE(log2, detail::find_log2(x));
HEADSTART_OF_ONE(log10, detail::find_log10(x));
/// log(1 + x), which is exact for small numbers, too.
HEADSTART_OF_ONE(log1p, detail::find_log1p(x));
HEADSTART_OF_TWO(pow, detail::find_pow(x, y));
HEADSTART_OF_ONE(sqrt, detail::find_sqrt(x));
HEADSTART_OF_ONE(cbrt, detail::find_cbrt(x));
/// sqrt(x^2 + y^2), and nothing on the way is too large.
HEADSTART_OF_TWO(hypot, detail::find_hypot(x, y, Float(0)));
/// How far (x, y, z) is from (0, 0, 0).
template <class T, class U, class V,
          class Float = detail::float_for_both<detail::float_for_both<T, U>, V>>
[[nodiscard]] constexpr Float hypot(T x, U y, V z) noexcept {
  return detail::find_hypot(static_cast<Float>(x), static_cast<Float>(y),
                            static_cast<Float>(z));
}

// Angles in radians, and the same for a hyperbola.

HEADSTART_OF_ONE(sin, detail::find_sin(x));
HEADSTART_OF_ONE(cos, detail::find_cos(x));
HEADSTART_OF_ONE(tan, detail::find_tan(x));
HEADSTART_OF_ONE(asin, detail::find_asin(x));
HEADSTART_OF_ONE(acos, detail::find_acos(x));
HEADSTART_OF_ONE(atan, detail::find_atan(x));
/// The angle of the point (y, x) from the x axis, -pi to pi.
HEADSTART_OF_TWO(atan2, detail::find_atan2(x, y));
HEADSTART_OF_ONE(sinh, detail::find_sinh(x));
HEADSTART_OF_ONE(cosh, detail::find_cosh(x));
HEADSTART_OF_ONE(tanh, detail::find_tanh(x));
HEADSTART_OF_ONE(asinh, detail::find_asinh(x));
HEADSTART_OF_ONE(acosh, detail::find_acosh(x));
HEADSTART_OF_ONE(atanh, detail::find_atanh(x));

// The error function, and the factorial for all numbers.

HEADSTART_OF_ONE(erf, detail::find_erf(x));
/// 1 - erf(x), which is exact for large numbers, too.
HEADSTART_OF_ONE(erfc, detail::find_erfc(x));
/// (x - 1)! for a whole number.
HEADSTART_OF_ONE(tgamma, detail::find_tgamma(x));
/// The logarithm of |tgamma(x)|.
HEADSTART_OF_ONE(lgamma, detail::find_lgamma(x));

/// A polynomial of Hermite. The standard only asks for orders below 128. Larger
/// ones work, too, and take as many steps.
template <class T, class Float = detail::float_for<T>>
[[nodiscard]] constexpr Float hermite(unsigned order, T x) noexcept {
  return detail::find_hermite(order, static_cast<Float>(x));
}
template <class T = float>
[[nodiscard]] constexpr T hermitef(unsigned order,
                                   type_identity_t<T> x) noexcept {
  return detail::find_hermite(order, x);
}
template <class T = long double>
[[nodiscard]] constexpr T hermitel(unsigned order,
                                   type_identity_t<T> x) noexcept {
  return detail::find_hermite(order, x);
}

// Whole numbers next to a number.

HEADSTART_OF_ONE(floor, detail::round_down(x));
HEADSTART_OF_ONE(ceil, detail::round_up(x));
HEADSTART_OF_ONE(trunc, detail::cut_off(x));
/// Halves go away from 0.
HEADSTART_OF_ONE(round, detail::round_away(x));
/// Rounds the way that is set at the moment. That is to the nearest one, and
/// halves to the even one, unless a program has changed it.
HEADSTART_OF_ONE(rint, detail::round_as_set(x));
HEADSTART_OF_ONE(nearbyint, detail::round_as_set(x));

// Rests, which are always exact.

/// The rest of x / y, with the sign of x.
HEADSTART_OF_TWO(fmod, detail::find_fmod(x, y));
/// What x is away from the nearest multiple of y.
HEADSTART_OF_TWO(remainder, detail::find_remainder(x, y));
/// The same, and the last three bits and the sign of x / y.
template <class T, class U, class Float = detail::float_for_both<T, U>>
constexpr Float remquo(T x, U y, int *last_bits) noexcept {
  return detail::find_remainder(static_cast<Float>(x), static_cast<Float>(y),
                                last_bits);
}
template <class T = float>
constexpr T remquof(type_identity_t<T> x, type_identity_t<T> y,
                    int *last_bits) noexcept {
  return headstart::remquo(x, y, last_bits);
}
template <class T = long double>
constexpr T remquol(type_identity_t<T> x, type_identity_t<T> y,
                    int *last_bits) noexcept {
  return headstart::remquo(x, y, last_bits);
}

// Small things: signs, larger ones, neighbours and bits.

HEADSTART_OF_ONE(fabs, detail::absolute(x));
HEADSTART_OF_TWO(copysign, detail::with_sign_of(x, y));
/// The larger one. If one of them is a NaN, it is the other one.
HEADSTART_OF_TWO(fmax, detail::find_max(x, y));
HEADSTART_OF_TWO(fmin, detail::find_min(x, y));
/// x - y, but at least 0.
HEADSTART_OF_TWO(fdim, detail::find_difference(x, y));
/// The next number after x on the way to y.
HEADSTART_OF_TWO(nextafter, detail::step_towards(x, y));
template <class T, class Float = detail::float_for<T>>
[[nodiscard]] constexpr Float nexttoward(T x, long double y) noexcept {
  return detail::step_towards(static_cast<Float>(x), y);
}
template <class T = float>
[[nodiscard]] constexpr T nexttowardf(type_identity_t<T> x,
                                      long double y) noexcept {
  return detail::step_towards(x, y);
}
template <class T = long double>
[[nodiscard]] constexpr T nexttowardl(type_identity_t<T> x,
                                      long double y) noexcept {
  return detail::step_towards(x, y);
}
/// The exponent for a mantissa from 1 to 2.
HEADSTART_OF_ONE(logb, detail::find_logb(x));

/// number = result * 2^exponent, where the result is from 1/2 to 1.
template <class T, class Float = detail::float_for<T>>
constexpr Float frexp(T number, int *exponent) noexcept {
  return detail::find_frexp(static_cast<Float>(number), exponent);
}
template <class T = float>
constexpr T frexpf(type_identity_t<T> number, int *exponent) noexcept {
  return detail::find_frexp(number, exponent);
}
template <class T = long double>
constexpr T frexpl(type_identity_t<T> number, int *exponent) noexcept {
  return detail::find_frexp(number, exponent);
}
/// Returns what is behind the point, and stores the rest. Both have the sign of
/// the number.
template <class T, class Float, enable_if_t<detail::is_float<Float>, int> = 0>
constexpr Float modf(T number, Float *whole) noexcept {
  return detail::find_modf(static_cast<Float>(number), whole);
}
template <class T = float>
constexpr T modff(type_identity_t<T> number, float *whole) noexcept {
  return detail::find_modf(number, whole);
}
template <class T = long double>
constexpr T modfl(type_identity_t<T> number, long double *whole) noexcept {
  return detail::find_modf(number, whole);
}

// HEADSTART_SCALE(ldexp, int) makes ldexp, ldexpf and ldexpl, which return
// number * 2^exponent. HEADSTART_TO_INTEGER(lrint, long, ...) makes lrint and
// its relatives, which return a whole number made from x.
#define HEADSTART_SCALE(name, Integer)                                         \
  template <class T, class Float = detail::float_for<T>>                       \
  [[nodiscard]] constexpr Float name(T number, Integer exponent) noexcept {    \
    return detail::scale(static_cast<Float>(number), exponent);                \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr T name##f(type_identity_t<T> number,                 \
                                    Integer exponent) noexcept {               \
    return detail::scale(number, exponent);                                    \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr T name##l(type_identity_t<T> number,                 \
                                    Integer exponent) noexcept {               \
    return detail::scale(number, exponent);                                    \
  }                                                                            \
  static_assert(true)
#define HEADSTART_TO_INTEGER(name, Integer, ...)                               \
  template <class T, class Float = detail::float_for<T>, class... Never>       \
  [[nodiscard]] constexpr Integer name(T number,                               \
                                       detail::never<Never>...) noexcept {     \
    const Float x = static_cast<Float>(number);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr Integer name##f(                                     \
      type_identity_t<T> number) noexcept {                                    \
    return headstart::name(number);                                            \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr Integer name##l(                                     \
      type_identity_t<T> number) noexcept {                                    \
    return headstart::name(number);                                            \
  }                                                                            \
  static_assert(true)

HEADSTART_SCALE(ldexp, int);
HEADSTART_SCALE(scalbn, int);
HEADSTART_SCALE(scalbln, long);
/// logb(x) as a whole number.
HEADSTART_TO_INTEGER(ilogb, int, detail::find_ilogb(x));
HEADSTART_TO_INTEGER(lrint, long,
                     detail::to_integer<long>(detail::round_as_set(x)));
HEADSTART_TO_INTEGER(llrint, long long,
                     detail::to_integer<long long>(detail::round_as_set(x)));
HEADSTART_TO_INTEGER(lround, long,
                     detail::to_integer<long>(detail::round_away(x)));
HEADSTART_TO_INTEGER(llround, long long,
                     detail::to_integer<long long>(detail::round_away(x)));

/// A quiet NaN. The text may have a number, which becomes a part of it.
template <class T = double>
[[nodiscard]] constexpr T nan(const char *text) noexcept {
  return detail::make_nan<T>(text);
}
template <class T = float>
[[nodiscard]] constexpr T nanf(const char *text) noexcept {
  return detail::make_nan<T>(text);
}
template <class T = long double>
[[nodiscard]] constexpr T nanl(const char *text) noexcept {
  return detail::make_nan<T>(text);
}

/// The size of a number. There is none for a type without a sign.
[[nodiscard]] constexpr int abs(int x) noexcept { return x < 0 ? -x : x; }
[[nodiscard]] constexpr long abs(long x) noexcept { return x < 0 ? -x : x; }
[[nodiscard]] constexpr long long abs(long long x) noexcept {
  return x < 0 ? -x : x;
}
[[nodiscard]] constexpr float abs(float x) noexcept {
  return detail::absolute(x);
}
[[nodiscard]] constexpr double abs(double x) noexcept {
  return detail::absolute(x);
}
[[nodiscard]] constexpr long double abs(long double x) noexcept {
  return detail::absolute(x);
}

/// The number that is the part t of the way from a to b. It is exactly a for 0
/// and b for 1, grows with t, and stays between a and b for the parts between.
template <class T, class U, class V,
          class Float = detail::float_for_both<detail::float_for_both<T, U>, V>>
[[nodiscard]] constexpr Float lerp(T a, U b, V t) noexcept {
  return detail::find_between(static_cast<Float>(a), static_cast<Float>(b),
                              static_cast<Float>(t));
}

// Questions about one number, and about the order of two. A NaN isn't an error
// here.

#define HEADSTART_ASK_ONE(name, Answer, ...)                                   \
  template <class T, class Float = detail::float_for<T>, class... Never>       \
  [[nodiscard]] constexpr Answer name(T number,                                \
                                      detail::never<Never>...) noexcept {      \
    const Float x = static_cast<Float>(number);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  static_assert(true)
#define HEADSTART_ASK_TWO(name, ...)                                           \
  template <class T, class U, class Float = detail::float_for_both<T, U>,      \
            class... Never>                                                    \
  [[nodiscard]] constexpr bool name(T first, U second,                         \
                                    detail::never<Never>...) noexcept {        \
    const Float x = static_cast<Float>(first);                                 \
    const Float y = static_cast<Float>(second);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  static_assert(true)

/// FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL or FP_NORMAL of <math.h>.
HEADSTART_ASK_ONE(fpclassify, int, detail::find_kind(x));
HEADSTART_ASK_ONE(isfinite, bool, detail::is_finite(x));
HEADSTART_ASK_ONE(isinf, bool, detail::absolute(x) == detail::infinity<Float>);
HEADSTART_ASK_ONE(isnan, bool, detail::is_nan(x));
HEADSTART_ASK_ONE(isnormal, bool, detail::find_kind(x) == detail::kinds.normal);
/// Whether there is a minus, which 0 and NaN can have, too.
HEADSTART_ASK_ONE(signbit, bool, detail::is_negative(x));
HEADSTART_ASK_TWO(isgreater, detail::is_less(y, x));
HEADSTART_ASK_TWO(isgreaterequal, x == y || detail::is_less(y, x));
HEADSTART_ASK_TWO(isless, detail::is_less(x, y));
HEADSTART_ASK_TWO(islessequal, x == y || detail::is_less(x, y));
HEADSTART_ASK_TWO(islessgreater,
                  detail::is_less(x, y) || detail::is_less(y, x));
HEADSTART_ASK_TWO(isunordered, detail::is_nan(x) || detail::is_nan(y));

/// x * y + z, rounded only once.
template <class T, class U, class V,
          class Float = detail::float_for_both<detail::float_for_both<T, U>, V>>
[[nodiscard]] constexpr Float fma(T x, U y, V z) noexcept {
  return detail::multiply_and_add(static_cast<Float>(x), static_cast<Float>(y),
                                  static_cast<Float>(z));
}
template <class T = float>
[[nodiscard]] constexpr T fmaf(type_identity_t<T> x, type_identity_t<T> y,
                               type_identity_t<T> z) noexcept {
  return detail::multiply_and_add(x, y, z);
}
template <class T = long double>
[[nodiscard]] constexpr T fmal(type_identity_t<T> x, type_identity_t<T> y,
                               type_identity_t<T> z) noexcept {
  return detail::multiply_and_add(x, y, z);
}

#undef HEADSTART_OF_ONE
#undef HEADSTART_OF_TWO
#undef HEADSTART_SCALE
#undef HEADSTART_TO_INTEGER
#undef HEADSTART_ASK_ONE
#undef HEADSTART_ASK_TWO

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
