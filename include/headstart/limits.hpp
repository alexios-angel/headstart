#ifndef HEADSTART_LIMITS_HPP
#define HEADSTART_LIMITS_HPP

#include "detail/arithmetic.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What each type of numbers can hold, as in <limits>.

namespace headstart {
inline namespace HEADSTART_ABI {

enum float_round_style {
  round_indeterminate = -1,
  round_toward_zero = 0,
  round_to_nearest = 1,
  round_toward_infinity = 2,
  round_toward_neg_infinity = 3,
};
enum float_denorm_style {
  denorm_indeterminate = -1,
  denorm_absent = 0,
  denorm_present = 1,
};

namespace detail {

/// For types that aren't numbers: everything is 0, false or T().
template <class T, bool = is_integer<T>, bool = is_float<T>> struct limits_of {
  static constexpr bool is_specialized = false;
  static constexpr bool is_signed = false;
  static constexpr bool is_integer = false;
  static constexpr bool is_exact = false;
  static constexpr bool has_infinity = false;
  static constexpr bool has_quiet_NaN = false;
  static constexpr bool has_signaling_NaN = false;
  static constexpr float_denorm_style has_denorm = denorm_absent;
  static constexpr bool has_denorm_loss = false;
  static constexpr float_round_style round_style = round_toward_zero;
  static constexpr bool is_iec559 = false;
  static constexpr bool is_bounded = false;
  static constexpr bool is_modulo = false;
  static constexpr int digits = 0;
  static constexpr int digits10 = 0;
  static constexpr int max_digits10 = 0;
  static constexpr int radix = 0;
  static constexpr int min_exponent = 0;
  static constexpr int min_exponent10 = 0;
  static constexpr int max_exponent = 0;
  static constexpr int max_exponent10 = 0;
  static constexpr bool traps = false;
  static constexpr bool tinyness_before = false;
  [[nodiscard]] static constexpr T(min)() noexcept { return T(); }
  [[nodiscard]] static constexpr T(max)() noexcept { return T(); }
  [[nodiscard]] static constexpr T lowest() noexcept { return T(); }
  [[nodiscard]] static constexpr T epsilon() noexcept { return T(); }
  [[nodiscard]] static constexpr T round_error() noexcept { return T(); }
  [[nodiscard]] static constexpr T infinity() noexcept { return T(); }
  [[nodiscard]] static constexpr T quiet_NaN() noexcept { return T(); }
  [[nodiscard]] static constexpr T signaling_NaN() noexcept { return T(); }
  [[nodiscard]] static constexpr T denorm_min() noexcept { return T(); }
};

template <class T>
struct limits_of<T, true, false> : limits_of<T, false, false> {
  static constexpr bool is_specialized = true;
  static constexpr bool is_signed = static_cast<T>(-1) < static_cast<T>(0);
  static constexpr bool is_integer = true;
  static constexpr bool is_exact = true;
  static constexpr bool is_bounded = true;
  static constexpr bool is_modulo = !is_signed && !is_same_v<T, bool>;
  static constexpr int digits =
      is_same_v<T, bool>
          ? 1
          : (static_cast<int>(sizeof(T)) * 8) - (is_signed ? 1 : 0);
  static constexpr int digits10 = digits * 643 / 2136; // log10(2)
  static constexpr int radix = 2;
#if defined(__i386__) || defined(__x86_64__) || defined(_M_IX86) ||            \
    defined(_M_X64)
  static constexpr bool traps = !is_same_v<T, bool>;
#endif
  [[nodiscard]] static constexpr T(max)() noexcept {
    if constexpr (is_same_v<T, bool>) {
      return true;
    } else {
      return static_cast<T>(static_cast<unsigned_of<T>>(-1) >>
                            (is_signed ? 1 : 0));
    }
  }
  [[nodiscard]] static constexpr T(min)() noexcept {
    if constexpr (is_signed) {
      return static_cast<T>(-(max)() - 1);
    } else {
      return static_cast<T>(0);
    }
  }
  [[nodiscard]] static constexpr T lowest() noexcept { return (min)(); }
};

/// What the compiler says about a floating-point type.
template <class T> struct float_facts;
#define HEADSTART_FLOAT(type, prefix)                                          \
  template <> struct float_facts<type> {                                       \
    static constexpr int digits = __##prefix##_MANT_DIG__;                     \
    static constexpr int digits10 = __##prefix##_DIG__;                        \
    static constexpr int max_digits10 = __##prefix##_DECIMAL_DIG__;            \
    static constexpr int min_exponent = __##prefix##_MIN_EXP__;                \
    static constexpr int min_exponent10 = __##prefix##_MIN_10_EXP__;           \
    static constexpr int max_exponent = __##prefix##_MAX_EXP__;                \
    static constexpr int max_exponent10 = __##prefix##_MAX_10_EXP__;           \
    static constexpr type min = __##prefix##_MIN__;                            \
    static constexpr type max = __##prefix##_MAX__;                            \
    static constexpr type epsilon = __##prefix##_EPSILON__;                    \
    static constexpr type denorm_min = __##prefix##_DENORM_MIN__;              \
  }
#if HEADSTART_MSVC
#define __FLT_MANT_DIG__ 24
#define __FLT_DIG__ 6
#define __FLT_DECIMAL_DIG__ 9
#define __FLT_MIN_EXP__ (-125)
#define __FLT_MIN_10_EXP__ (-37)
#define __FLT_MAX_EXP__ 128
#define __FLT_MAX_10_EXP__ 38
#define __FLT_MIN__ 1.17549435082228750797e-38F
#define __FLT_MAX__ 3.40282346638528859812e+38F
#define __FLT_EPSILON__ 1.19209289550781250000e-7F
#define __FLT_DENORM_MIN__ 1.40129846432481707092e-45F
#define __DBL_MANT_DIG__ 53
#define __DBL_DIG__ 15
#define __DBL_DECIMAL_DIG__ 17
#define __DBL_MIN_EXP__ (-1021)
#define __DBL_MIN_10_EXP__ (-307)
#define __DBL_MAX_EXP__ 1024
#define __DBL_MAX_10_EXP__ 308
#define __DBL_MIN__ 2.22507385850720138309e-308
#define __DBL_MAX__ 1.79769313486231570815e+308
#define __DBL_EPSILON__ 2.22044604925031308085e-16
#define __DBL_DENORM_MIN__ 4.94065645841246544177e-324
#endif
HEADSTART_FLOAT(float, FLT);
HEADSTART_FLOAT(double, DBL);
#if HEADSTART_MSVC
template <> struct float_facts<long double> : float_facts<double> {};
#else
HEADSTART_FLOAT(long double, LDBL);
#endif
#ifdef __STDCPP_FLOAT16_T__
HEADSTART_FLOAT(_Float16, FLT16);
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT32_T__)
HEADSTART_FLOAT(_Float32, FLT32);
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT64_T__)
HEADSTART_FLOAT(_Float64, FLT64);
#endif
#if HEADSTART_GCC && defined(__STDCPP_FLOAT128_T__)
HEADSTART_FLOAT(_Float128, FLT128);
#endif
#if HEADSTART_GCC && defined(__STDCPP_BFLOAT16_T__)
HEADSTART_FLOAT(decltype(0.0bf16), BFLT16);
#endif
#undef HEADSTART_FLOAT

template <class T>
struct limits_of<T, false, true> : limits_of<T, false, false> {
  using facts = float_facts<T>;
  static constexpr bool is_specialized = true;
  static constexpr bool is_signed = true;
  static constexpr bool has_infinity = true;
  static constexpr bool has_quiet_NaN = true;
  static constexpr bool has_signaling_NaN = true;
  static constexpr float_denorm_style has_denorm = denorm_present;
  static constexpr float_round_style round_style = round_to_nearest;
  static constexpr int digits = facts::digits;
  static constexpr bool is_iec559 = digits != 106; // two doubles on PowerPC
  static constexpr bool is_bounded = true;
  static constexpr int digits10 = facts::digits10;
  static constexpr int max_digits10 = facts::max_digits10;
  static constexpr int radix = 2;
  static constexpr int min_exponent = facts::min_exponent;
  static constexpr int min_exponent10 = facts::min_exponent10;
  static constexpr int max_exponent = facts::max_exponent;
  static constexpr int max_exponent10 = facts::max_exponent10;
  [[nodiscard]] static constexpr T(min)() noexcept { return facts::min; }
  [[nodiscard]] static constexpr T(max)() noexcept { return facts::max; }
  [[nodiscard]] static constexpr T lowest() noexcept { return -facts::max; }
  [[nodiscard]] static constexpr T epsilon() noexcept { return facts::epsilon; }
  [[nodiscard]] static constexpr T round_error() noexcept {
    return static_cast<T>(0.5);
  }
  [[nodiscard]] static constexpr T infinity() noexcept {
    return static_cast<T>(__builtin_huge_valf());
  }
  [[nodiscard]] static constexpr T quiet_NaN() noexcept {
    return static_cast<T>(__builtin_nanf(""));
  }
  [[nodiscard]] static constexpr T signaling_NaN() noexcept {
    if constexpr (is_same_v<T, float>) {
      return __builtin_nansf("");
    } else if constexpr (is_same_v<T, double>) {
      return __builtin_nans("");
    }
#if !HEADSTART_MSVC
    else if constexpr (is_same_v<T, long double>) {
      return __builtin_nansl("");
    }
#endif
    else {
      return static_cast<T>(__builtin_nans(""));
    }
  }
  [[nodiscard]] static constexpr T denorm_min() noexcept {
    return facts::denorm_min;
  }
};

} // namespace detail

/// What a type of numbers can hold. Specialise it for your own ones.
template <class T> class numeric_limits : public detail::limits_of<T> {};
template <class T> class numeric_limits<const T> : public numeric_limits<T> {};
template <class T>
class numeric_limits<volatile T> : public numeric_limits<T> {};
template <class T>
class numeric_limits<const volatile T> : public numeric_limits<T> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
