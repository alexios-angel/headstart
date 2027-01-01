#ifndef HEADSTART_TESTS_QUICK_WAYS_HPP
#define HEADSTART_TESTS_QUICK_WAYS_HPP

#include "same_number.hpp"

#include <headstart/bit.hpp>
#include <headstart/cmath.hpp>
#include <headstart/type_traits.hpp>

/// \file
/// A function of <cmath> has one or two quick ways, which know how far they can
/// be off, and an exact one. All have to give the same number, so a quick one
/// has to know when it can't say.

/// A compiler that knows the numbers may calculate the results itself, and in
/// another way.
template <class T> constexpr T unknown(T x) {
  if (__builtin_is_constant_evaluated()) {
    return x;
  }
  const volatile T hidden = x;
  return hidden;
}

/// What a quick way makes of some doubles. The shorter ones take them as they
/// are.
template <class Quick, class... T>
constexpr auto ask(const Quick &quick, T... x) {
  using number = hs::detail::quick_number<double>;
  if constexpr (hs::is_invocable_v<const Quick &,
                                   hs::conditional_t<true, number, T>...>) {
    return quick(hs::detail::make_quick(x)...);
  } else {
    return quick(x...);
  }
}
/// A function of hs::detail as an object. With -O1, GCC refuses to call one by
/// its address that has to become a part of its caller. And for the type of the
/// result, Visual Studio doesn't know which namespaces a test uses.
#define WAY(...)                                                               \
  [](const auto &...asked) -> decltype(hs::detail::__VA_ARGS__(asked...)) {    \
    return hs::detail::__VA_ARGS__(asked...);                                  \
  }
/// Whether a quick number is as close to the exact one as it says.
inline bool keeps_its_word(const hs::detail::quick_number<double> &quick,
                           const hs::detail::wide_float<4> &exact) {
  using hs::detail::widen;
  const auto rest = (exact - widen<4>(quick.high)) - widen<4>(quick.low);
  return hs::fabs(hs::detail::nearest<double>(rest)) <= quick.error;
}
/// The same for what a quick way makes of x, where `formula` is the exact way.
/// GCC 10 has no quick way in a constant, so this only runs, and only where a
/// double is calculated as one.
template <class Quick, class Formula, class... T>
bool knows_its_error(const Quick &quick, const Formula &formula, T... x) {
  using namespace hs::detail;
  return !has_plain_doubles() ||
         keeps_its_word(ask(quick, x...), formula(widen<4>(x)...));
}

/// Asks both ways for 1000 numbers, which have random bits and an exponent from
/// `low` on. The quick one may be unsure of a few.
template <int Least = 940, class Quick, class Formula, class... More>
void compare_ways(const Quick &quick, const Formula &formula, int low,
                  int exponents, More... more) {
  using namespace hs::detail;
  unsigned long long state = 1;
  int answers = 0;
  for (int i = 0; i < 1000 && has_plain_doubles(); ++i) {
    state = (state * 6364136223846793005U) + 1442695040888963407U;
    const auto exponent = static_cast<unsigned long long>(
        1023 + low + static_cast<int>((state >> 20U) % unsigned(exponents)));
    const auto x = hs::bit_cast<double>(((state ^ (state >> 30U)) >> 12U) |
                                        (exponent << 52U));
    const auto number = ask(quick, x, more...);
    const auto exact = formula(widen<4>(x), widen<4>(more)...);
    CHECK(keeps_its_word(number, exact));
    double large = 0;
    if (round_quickly(number, large)) {
      ++answers;
      CHECK_SAME(large, nearest<double>(exact));
    }
    float small = 0;
    if (round_quickly(number, small)) {
      CHECK_SAME(small, nearest<float>(exact));
    }
  }
  CHECK(answers > Least || !has_plain_doubles());
}

#endif
