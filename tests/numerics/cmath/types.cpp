#include "same_number.hpp"

#include <headstart/cmath.hpp>

namespace {

template <class T, class Result>
inline constexpr bool gives = hs::is_same_v<T, Result>;

} // namespace

// A whole number counts as a double, and of two types the larger one counts.
// The names with f and l take only one type.
#define CHECK_ONE(name)                                                        \
  static_assert(gives<decltype(hs::name(1.0F)), float>);                       \
  static_assert(gives<decltype(hs::name(1.0)), double>);                       \
  static_assert(gives<decltype(hs::name(1.0L)), long double>);                 \
  static_assert(gives<decltype(hs::name(1)), double>);                         \
  static_assert(gives<decltype(hs::name('1')), double>);                       \
  static_assert(gives<decltype(hs::name##f(1.0)), float>);                     \
  static_assert(gives<decltype(hs::name##l(1)), long double>);                 \
  static_assert(noexcept(hs::name(1.0)) && noexcept(hs::name##f(1.0F)))
#define CHECK_TWO(name)                                                        \
  static_assert(gives<decltype(hs::name(1.0F, 1.0F)), float>);                 \
  static_assert(gives<decltype(hs::name(1.0F, 1.0)), double>);                 \
  static_assert(gives<decltype(hs::name(1.0L, 1.0F)), long double>);           \
  static_assert(gives<decltype(hs::name(1.0F, 1)), double>);                   \
  static_assert(gives<decltype(hs::name(1ULL, true)), double>);                \
  static_assert(gives<decltype(hs::name##f(1.0, 1)), float>);                  \
  static_assert(gives<decltype(hs::name##l(1, 1.0F)), long double>);           \
  static_assert(noexcept(hs::name(1.0, 1.0)) && noexcept(hs::name##f(1, 1)))

CHECK_ONE(exp);
CHECK_ONE(exp2);
CHECK_ONE(expm1);
CHECK_ONE(log);
CHECK_ONE(log2);
CHECK_ONE(log10);
CHECK_ONE(log1p);
CHECK_ONE(sqrt);
CHECK_ONE(cbrt);
CHECK_ONE(sin);
CHECK_ONE(cos);
CHECK_ONE(tan);
CHECK_ONE(asin);
CHECK_ONE(acos);
CHECK_ONE(atan);
CHECK_ONE(sinh);
CHECK_ONE(cosh);
CHECK_ONE(tanh);
CHECK_ONE(asinh);
CHECK_ONE(acosh);
CHECK_ONE(atanh);
CHECK_ONE(erf);
CHECK_ONE(erfc);
static_assert(gives<decltype(hs::hermite(3, 1.0F)), float>);
static_assert(gives<decltype(hs::hermite(3, 1)), double>);
CHECK_ONE(tgamma);
CHECK_ONE(lgamma);
CHECK_ONE(floor);
CHECK_ONE(ceil);
CHECK_ONE(trunc);
CHECK_ONE(round);
CHECK_ONE(rint);
CHECK_ONE(nearbyint);
CHECK_ONE(fabs);
CHECK_ONE(logb);
CHECK_TWO(pow);
CHECK_TWO(hypot);
CHECK_TWO(atan2);
CHECK_TWO(fmod);
CHECK_TWO(remainder);
CHECK_TWO(copysign);
CHECK_TWO(nextafter);
CHECK_TWO(fdim);
CHECK_TWO(fmax);
CHECK_TWO(fmin);
static_assert(gives<decltype(hs::hypot(1.0F, 1.0F, 1.0F)), float>);
static_assert(gives<decltype(hs::hypot(1.0F, 1, 1.0F)), double>);
static_assert(gives<decltype(hs::hypot(1.0F, 1, 1.0L)), long double>);
static_assert(gives<decltype(hs::fma(1.0F, 1.0F, 1.0F)), float>);
static_assert(gives<decltype(hs::fma(1, 1.0F, 1.0F)), double>);
static_assert(gives<decltype(hs::lerp(1.0F, 1.0F, 1.0F)), float>);
static_assert(gives<decltype(hs::lerp(1, 1, 1.0L)), long double>);
static_assert(gives<decltype(hs::nexttoward(1.0F, 1.0L)), float>);
static_assert(gives<decltype(hs::nexttoward(1, 1.0L)), double>);
static_assert(gives<decltype(hs::ldexp(1, 1)), double>);
static_assert(gives<decltype(hs::ldexp(1.0F, 1)), float>);
static_assert(gives<decltype(hs::scalbln(1.0L, 1)), long double>);
static_assert(gives<decltype(hs::lrint(1.0F)), long>);
static_assert(gives<decltype(hs::llround(1)), long long>);
static_assert(gives<decltype(hs::ilogb(1.0F)), int>);
static_assert(gives<decltype(hs::abs(-1.0F)), float>);
static_assert(gives<decltype(hs::abs(static_cast<signed char>(1))), int>);

// These are numbers with as many bits as the processor calculates with.
static_assert(sizeof(hs::float_t) >= sizeof(float));
static_assert(sizeof(hs::double_t) >= sizeof(hs::float_t));

// A class that can become a number isn't one.
struct like_a_double {
  constexpr operator double() const { return 4; }
};
CONSTEXPR_TEST(cmath, class_that_becomes_double) {
  CHECK_EQ(hs::sqrt(like_a_double{}), 2.0);
  CHECK_EQ(hs::floor(like_a_double{}), 4.0);
}
