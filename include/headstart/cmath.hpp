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
/// rounding, a function that rounds can give the number beside that one at run
/// time. No function sets errno, and the flags of the processor say nothing.
///
/// Four of them are slow. erf, erfc, tgamma and lgamma work out the exact
/// result each time. That takes 7 to 22 microseconds at run time, where a C
/// library needs less than 0.1.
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

// HEADSTART_OF_ONE(sin, find_sin) makes sin, sinf and sinl from
// detail::find_sin(x), and HEADSTART_OF_TWO the same for x and y. The T of
// sinf is always float. It is only there so that a compiler waits with the
// function until somebody calls it.
#define HEADSTART_OF_ONE(name, find)                                           \
  template <class T, class Float = detail::float_for<T>, class... Never>       \
  [[nodiscard]] constexpr Float name(T x, detail::never<Never>...) noexcept {  \
    return detail::find(static_cast<Float>(x));                                \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr float name##f(float x) noexcept {                    \
    return detail::find(static_cast<T>(x));                                    \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr long double name##l(long double x) noexcept {        \
    return detail::find(static_cast<T>(x));                                    \
  }
#define HEADSTART_OF_TWO(name, find)                                           \
  template <class T, class U, class Float = detail::float_for_both<T, U>,      \
            class... Never>                                                    \
  [[nodiscard]] constexpr Float name(T x, U y,                                 \
                                     detail::never<Never>...) noexcept {       \
    return detail::find(static_cast<Float>(x), static_cast<Float>(y));         \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr float name##f(float x, float y) noexcept {           \
    return detail::find(static_cast<T>(x), static_cast<T>(y));                 \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr long double name##l(long double x,                   \
                                              long double y) noexcept {        \
    return detail::find(static_cast<T>(x), static_cast<T>(y));                 \
  }

// Powers and logarithms.

HEADSTART_OF_ONE(exp, find_exp);
HEADSTART_OF_ONE(exp2, find_exp2);
/// e^x - 1, which is exact for small numbers, too.
HEADSTART_OF_ONE(expm1, find_expm1);
HEADSTART_OF_ONE(log, find_log);
HEADSTART_OF_ONE(log2, find_log<2>);
HEADSTART_OF_ONE(log10, find_log<10>);
/// log(1 + x), which is exact for small numbers, too.
HEADSTART_OF_ONE(log1p, find_log1p);
HEADSTART_OF_TWO(pow, find_pow);
HEADSTART_OF_ONE(sqrt, find_sqrt);
HEADSTART_OF_ONE(cbrt, find_cbrt);
/// sqrt(x^2 + y^2), and nothing on the way is too large.
HEADSTART_OF_TWO(hypot, find_hypot);
/// How far (x, y, z) is from (0, 0, 0).
template <class T, class U, class V,
          class Float = detail::float_for_both<detail::float_for_both<T, U>, V>>
[[nodiscard]] constexpr Float hypot(T x, U y, V z) noexcept {
  return detail::find_hypot(static_cast<Float>(x), static_cast<Float>(y),
                            static_cast<Float>(z));
}

// Angles in radians, and the same for a hyperbola.

HEADSTART_OF_ONE(sin, find_sin);
HEADSTART_OF_ONE(cos, find_cos);
HEADSTART_OF_ONE(tan, find_tan);
HEADSTART_OF_ONE(asin, find_asin);
HEADSTART_OF_ONE(acos, find_acos);
HEADSTART_OF_ONE(atan, find_atan);
/// The angle of the point (y, x) from the x axis, -pi to pi.
HEADSTART_OF_TWO(atan2, find_atan2);
HEADSTART_OF_ONE(sinh, find_sinh);
HEADSTART_OF_ONE(cosh, find_cosh);
HEADSTART_OF_ONE(tanh, find_tanh);
HEADSTART_OF_ONE(asinh, find_asinh);
HEADSTART_OF_ONE(acosh, find_acosh);
HEADSTART_OF_ONE(atanh, find_atanh);

// The error function, and the factorial for all numbers.

HEADSTART_OF_ONE(erf, find_erf);
/// 1 - erf(x), which is exact for large numbers, too.
HEADSTART_OF_ONE(erfc, find_erfc);
/// (x - 1)! for a whole number.
HEADSTART_OF_ONE(tgamma, find_tgamma);
/// The logarithm of |tgamma(x)|.
HEADSTART_OF_ONE(lgamma, find_lgamma);

/// A polynomial of Hermite. The standard only asks for orders below 128. Larger
/// ones work, too, and take as many steps.
template <class T, class Float = detail::float_for<T>>
[[nodiscard]] constexpr Float hermite(unsigned order, T x) noexcept {
  return detail::find_hermite(order, static_cast<Float>(x));
}
template <class T = float>
[[nodiscard]] constexpr float hermitef(unsigned order, float x) noexcept {
  return detail::find_hermite(order, static_cast<T>(x));
}
template <class T = long double>
[[nodiscard]] constexpr long double hermitel(unsigned order,
                                             long double x) noexcept {
  return detail::find_hermite(order, static_cast<T>(x));
}

// Whole numbers next to a number.

HEADSTART_OF_ONE(floor, round_down);
HEADSTART_OF_ONE(ceil, round_up);
HEADSTART_OF_ONE(trunc, cut_off);
/// Halves go away from 0.
HEADSTART_OF_ONE(round, round_away);
/// Rounds the way that is set at the moment. That is to the nearest one, and
/// halves to the even one, unless a program has changed it.
HEADSTART_OF_ONE(rint, round_as_set);
HEADSTART_OF_ONE(nearbyint, round_as_set);

// Rests, which are always exact.

/// The rest of x / y, with the sign of x.
HEADSTART_OF_TWO(fmod, find_fmod);
/// What x is away from the nearest multiple of y.
HEADSTART_OF_TWO(remainder, find_remainder);
/// The same, and the last three bits and the sign of x / y.
template <class T, class U, class Float = detail::float_for_both<T, U>>
constexpr Float remquo(T x, U y, int *last_bits) noexcept {
  return detail::find_remainder(static_cast<Float>(x), static_cast<Float>(y),
                                last_bits);
}
template <class T = float>
constexpr float remquof(float x, float y, int *last_bits) noexcept {
  return detail::find_remainder(static_cast<T>(x), static_cast<T>(y),
                                last_bits);
}
template <class T = long double>
constexpr long double remquol(long double x, long double y,
                              int *last_bits) noexcept {
  return detail::find_remainder(static_cast<T>(x), static_cast<T>(y),
                                last_bits);
}

// Small things: signs, larger ones, neighbours and bits.

HEADSTART_OF_ONE(fabs, absolute);
HEADSTART_OF_TWO(copysign, with_sign_of);
/// The larger one. If one of them is a NaN, it is the other one.
HEADSTART_OF_TWO(fmax, find_max);
HEADSTART_OF_TWO(fmin, find_min);
/// x - y, but at least 0.
HEADSTART_OF_TWO(fdim, find_difference);
/// The next number after x on the way to y.
HEADSTART_OF_TWO(nextafter, step_towards);
template <class T, class Float = detail::float_for<T>>
[[nodiscard]] constexpr Float nexttoward(T x, long double y) noexcept {
  return detail::step_towards(static_cast<Float>(x), y);
}
template <class T = float>
[[nodiscard]] constexpr float nexttowardf(float x, long double y) noexcept {
  return detail::step_towards(static_cast<T>(x), y);
}
template <class T = long double>
[[nodiscard]] constexpr long double nexttowardl(long double x,
                                                long double y) noexcept {
  return detail::step_towards(static_cast<T>(x), y);
}
/// The exponent for a mantissa from 1 to 2.
HEADSTART_OF_ONE(logb, find_logb);

/// number = result * 2^exponent, where the result is from 1/2 to 1.
template <class T, class Float = detail::float_for<T>>
constexpr Float frexp(T number, int *exponent) noexcept {
  return detail::find_frexp(static_cast<Float>(number), exponent);
}
template <class T = float>
constexpr float frexpf(float number, int *exponent) noexcept {
  return detail::find_frexp(static_cast<T>(number), exponent);
}
template <class T = long double>
constexpr long double frexpl(long double number, int *exponent) noexcept {
  return detail::find_frexp(static_cast<T>(number), exponent);
}
/// Returns what is behind the point, and stores the rest. Both have the sign of
/// the number.
template <class T, class Float, enable_if_t<detail::is_float<Float>, int> = 0>
constexpr Float modf(T number, Float *whole) noexcept {
  return detail::find_modf(static_cast<Float>(number), whole);
}
template <class T = float>
constexpr float modff(float number, float *whole) noexcept {
  return detail::find_modf(static_cast<T>(number), whole);
}
template <class T = long double>
constexpr long double modfl(long double number, long double *whole) noexcept {
  return detail::find_modf(static_cast<T>(number), whole);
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
  [[nodiscard]] constexpr float name##f(float number,                          \
                                        Integer exponent) noexcept {           \
    return detail::scale(static_cast<T>(number), exponent);                    \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr long double name##l(long double number,              \
                                              Integer exponent) noexcept {     \
    return detail::scale(static_cast<T>(number), exponent);                    \
  }
#define HEADSTART_TO_INTEGER(name, Integer, ...)                               \
  template <class T, class Float = detail::float_for<T>, class... Never>       \
  [[nodiscard]] constexpr Integer name(T number,                               \
                                       detail::never<Never>...) noexcept {     \
    const Float x = static_cast<Float>(number);                                \
    return __VA_ARGS__;                                                        \
  }                                                                            \
  template <class T = float>                                                   \
  [[nodiscard]] constexpr Integer name##f(float number) noexcept {             \
    return headstart::name(static_cast<T>(number));                            \
  }                                                                            \
  template <class T = long double>                                             \
  [[nodiscard]] constexpr Integer name##l(long double number) noexcept {       \
    return headstart::name(static_cast<T>(number));                            \
  }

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
  }
#define HEADSTART_ASK_TWO(name, ...)                                           \
  template <class T, class U, class Float = detail::float_for_both<T, U>,      \
            class... Never>                                                    \
  [[nodiscard]] constexpr bool name(T first, U second,                         \
                                    detail::never<Never>...) noexcept {        \
    const Float x = static_cast<Float>(first);                                 \
    const Float y = static_cast<Float>(second);                                \
    return __VA_ARGS__;                                                        \
  }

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
[[nodiscard]] constexpr float fmaf(float x, float y, float z) noexcept {
  return detail::multiply_and_add(static_cast<T>(x), static_cast<T>(y),
                                  static_cast<T>(z));
}
template <class T = long double>
[[nodiscard]] constexpr long double fmal(long double x, long double y,
                                         long double z) noexcept {
  return detail::multiply_and_add(static_cast<T>(x), static_cast<T>(y),
                                  static_cast<T>(z));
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
