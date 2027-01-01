// needs: googlemock
#include "same_number.hpp"

#include <cfenv>
#include <cmath>
#include <cstring>
#include <headstart/cmath.hpp>

// These only run: the functions of std aren't constexpr before C++23.

// An i386 calculates with 80 bits. So x - y is rounded twice there, and its C
// library gives more digits than a float or a double has.
#if __FLT_EVAL_METHOD__ == 2
#define HEADSTART_HAS_MORE_BITS 1
#endif
namespace {

/// Random bits, so that every exponent comes as often as any other.
template <class T> class random_numbers {
public:
  T next() {
    state_ = (state_ * 6364136223846793005U) + 1442695040888963407U;
    const auto bits = state_ ^ (state_ >> 32U);
    T number = 0;
    std::memcpy(&number, &bits, sizeof(number));
    return number;
  }
  /// One without a very large or very small exponent.
  T next_small() {
    const T number = next();
    int exponent = 0;
    const T part = std::frexp(number, &exponent);
    return std::isfinite(number) ? std::ldexp(part, exponent % 60) : T(1.5);
  }

private:
  unsigned long long state_ = 20261230;
};

template <class T, class Compare> void compare_all(const Compare &compare) {
  random_numbers<T> numbers;
  for (int i = 0; i < 20000; ++i) {
    compare(numbers.next(), numbers.next());
    const T x = numbers.next_small();
    compare(x, numbers.next_small());
    // Whole numbers, halves and equal ones.
    compare(std::round(x), std::round(x * 2) / 2);
    compare(std::round(x * 2) / 2, std::round(x));
    compare(x, -x);
  }
}

/// std's fmod, which is exact, so the one for long double gives the same. For a
/// static program on an i386, glibc 2.39 has no other.
template <class T> T fmod_of_std(T x, T y) {
#ifdef __i386__
  return static_cast<T>(std::fmod(static_cast<long double>(x), y));
#else
  return std::fmod(x, y);
#endif
}

#define CHECK_STD(name, ...)                                                   \
  EXPECT_TRUE(is_same_number(hs::name(__VA_ARGS__), std::name(__VA_ARGS__)))   \
      << #name << " of " << x << " and " << y

template <class T> void compare_whole(T x, T y) {
  CHECK_STD(floor, x);
  CHECK_STD(ceil, x);
  CHECK_STD(trunc, x);
  CHECK_STD(round, x);
  CHECK_STD(rint, x);
  CHECK_STD(nearbyint, x);
}
template <class T> void compare_exact(T x, T y) {
  CHECK_STD(sqrt, x);
  CHECK_STD(fma, x, y, x);
  EXPECT_TRUE(is_same_number(hs::fmod(x, y), fmod_of_std(x, y)))
      << "fmod of " << x << " and " << y;
  CHECK_STD(remainder, x, y);
  CHECK_STD(nextafter, x, y);
#ifndef HEADSTART_HAS_MORE_BITS
  CHECK_STD(fdim, x, y);
#endif
  CHECK_STD(logb, x);
  CHECK_STD(ldexp, x, static_cast<int>(sizeof(T)) * 7);
}

} // namespace

TEST(cmath, whole_like_std) {
  compare_all<float>(compare_whole<float>);
  compare_all<double>(compare_whole<double>);
}
TEST(cmath, exact_like_std) {
  compare_all<float>(compare_exact<float>);
  compare_all<double>(compare_exact<double>);
}

#ifndef HEADSTART_HAS_MORE_BITS
// The functions of std may be a few steps off, and ours are the nearest number.
// A long double knows more digits, unless it is only a double.
#define CHECK_NEARER(name, ...)                                                \
  EXPECT_LE(how_far(hs::name##l(__VA_ARGS__), hs::name(__VA_ARGS__)),          \
            how_far(hs::name##l(__VA_ARGS__), std::name(__VA_ARGS__)))         \
      << #name << " of " << x << " and " << y

namespace {

/// Where a long double has no larger numbers than a double, both can be
/// infinite.
long double how_far(long double exact, long double x) {
  return exact == x ? 0 : std::fabs(exact - x);
}

template <class T> void compare_small(T x, T y) {
  CHECK_NEARER(exp, x);
  CHECK_NEARER(expm1, x);
  CHECK_NEARER(log, y);
  CHECK_NEARER(log10, y);
  CHECK_NEARER(cbrt, x);
  CHECK_NEARER(pow, y, x);
  CHECK_NEARER(sin, x);
  CHECK_NEARER(cos, x);
  CHECK_NEARER(tan, x);
  CHECK_NEARER(atan, x);
  CHECK_NEARER(sinh, x);
  CHECK_NEARER(tanh, x);
  CHECK_NEARER(asinh, x);
  CHECK_NEARER(erf, x);
  CHECK_NEARER(hypot, x, y);
}

} // namespace

TEST(cmath, never_further_than_std) {
  random_numbers<double> numbers;
  for (int i = 0; i < 1000; ++i) {
    const double x = fmod_of_std(numbers.next_small(), 20.0);
    const double y = std::fabs(numbers.next_small()) + 1e-9;
    compare_small(x, y);
    compare_small(static_cast<float>(x), static_cast<float>(y));
  }
}
#endif

// The number in the text gets into the bits.
TEST(cmath, nan_like_std) {
  for (const char *text :
       {"", "1", "0x12aB", "010", "09", "zz", "8589934593"}) {
    const double x = hs::nan(text);
    const double y = std::nan(text);
    const float z = hs::nanf(text);
    const float w = std::nanf(text);
#ifdef _MSC_VER // Its std doesn't read the text, so the bits are other ones.
    EXPECT_TRUE(std::isnan(x) && std::signbit(x) == std::signbit(y)) << text;
    EXPECT_TRUE(std::isnan(z) && std::signbit(z) == std::signbit(w)) << text;
#else
    EXPECT_EQ(std::memcmp(&x, &y, sizeof(x)), 0) << text;
    EXPECT_EQ(std::memcmp(&z, &w, sizeof(z)), 0) << text;
#endif
  }
}

// Only rint and its relatives follow the direction that a program has set, and
// sqrt where it is an instruction of the processor. The functions that
// calculate with doubles are at most one number further.
TEST(cmath, other_directions) {
  // What GCC puts in place of a call only knows the usual direction.
  double (*const volatile std_rint)(double) = std::rint;
  long long (*const volatile std_llrint)(double) = std::llrint;
  const double sine = hs::sin(0.7);
  for (const int direction : {FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
    std::fesetround(direction);
    for (volatile double x : {2.5, -2.5, 0.25, -0.25, 4503599627370495.5}) {
      const double from_std = std_rint(x);
      EXPECT_TRUE(is_same_number(hs::rint(x), from_std)) << x;
      EXPECT_TRUE(is_same_number(hs::nearbyint(x), from_std)) << x;
      EXPECT_EQ(hs::llrint(x), std_llrint(x)) << x;
    }
    // Another direction can give the number beside the nearest one.
    volatile double angle = 0.7;
    EXPECT_NEAR(hs::sin(angle), sine, 0x1p-53);
#if defined(__x86_64__) || defined(__aarch64__)
    volatile float square = 3.0F;
    EXPECT_EQ(hs::sqrt(square), std::sqrt(square));
#endif
  }
  std::fesetround(FE_TONEAREST);
}
