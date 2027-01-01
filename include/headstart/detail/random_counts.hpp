#ifndef HEADSTART_DETAIL_RANDOM_COUNTS_HPP
#define HEADSTART_DETAIL_RANDOM_COUNTS_HPP

#include "canonical.hpp"
#include "distribution.hpp"
#include "power_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How often something happens: random numbers with the distributions of
/// Poisson and of Bernoulli's experiments. All of them are doubles, and T is
/// always double, so that a program without them doesn't pay for them.
///
/// Large ones are made as Hoermann has shown in "The Transformed Rejection
/// Method for Generating Poisson Random Variables", 1993, and in "The
/// Generation of Binomial Random Variates", 1993. A random point is a guess and
/// a height, and the guess is taken if the height is below its chance. The
/// first test is enough for most of them, and needs no logarithm.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The part of a number without its fraction, or the largest T.
template <class T> constexpr T to_whole(double number) noexcept {
  static_assert(is_integer<T> && sizeof(T) <= 8,
                "T is a type of whole numbers with 64 bits at most");
  constexpr T most = (numeric_limits<T>::max)();
  return number < static_cast<double>(most) ? static_cast<T>(number) : most;
}

/// log(1 - x), where x is less than 1. It is nearly exact for a small x, too:
/// what 1 - x was rounded by is in both factors, as Kahan has shown.
template <class T> constexpr T log_of_rest(T x) noexcept {
  const T rest = 1 - x;
  return rest == 1 ? -x : detail::find_log(rest) * (x / (1 - rest));
}

/// log(k!) is Stirling's formula for k + 1 and this number, which is off by
/// 1 / 2^34 at most: log(2 * pi) / 2 + (k + 1 / 2) * log(k + 1) - (k + 1).
template <class T> constexpr T stirling_rest(T k) noexcept {
  constexpr T first[] = {
      T(0.08106146679532725822),   T(0.041340695955409294094),
      T(0.027677925684998339149),  T(0.020790672103765093112),
      T(0.016644691189821192163),  T(0.013876128823070747999),
      T(0.011896709945891770095),  T(0.010411265261972096497),
      T(0.0092554621827127329177), T(0.0083305634333628712565),
  };
  if (k < 10) {
    return first[static_cast<int>(k)];
  }
  const T part = 1 / (k + 1);
  const T square = part * part;
  return detail::round_now(
      part * (T(1) / 12 -
              detail::round_now(
                  square * (T(1) / 360 - detail::round_now(square / 1260)))));
}

/// The chances of 0, 1, 2 and so on are side by side from 0 to 1, and `share`
/// falls into one of them. `chance` is that of 0, and next(k) times the chance
/// of k - 1 is that of k. If it falls into none up to `most`, because the
/// chances were rounded, the result is one more.
template <class T, class Next>
constexpr int walk_chances(T share, T chance, int most, Next next) {
  int k = 0;
  while (share >= chance && k <= most) {
    share -= chance;
    ++k;
    chance = detail::round_now(chance * next(static_cast<T>(k)));
  }
  return k;
}
/// A number up to `most` with these chances.
template <class T, class Random, class Next>
constexpr T pick_by_chances(Random &random, T chance, int most, Next next) {
  int k = most + 1;
  while (k > most) {
    k = detail::walk_chances(detail::canonical<T>(random), chance, most, next);
  }
  return static_cast<T>(k);
}

/// The logarithm of the chance that something happens k times, if it happens
/// `mean` times on average.
///
/// That is k * log(mean / next) and some more. But k can be as large as 2^63,
/// and the quotient is so close to 1 then that its last digit alone would
/// change the result by hundreds. How far it is from 1 is known better.
template <class T> constexpr T log_of_events(T k, T mean) noexcept {
  constexpr T half_log_2_pi = T(0.91893853320467274178);
  const T next = k + 1;
  const T above = next - mean;
  return detail::round_now(k * detail::log_of_rest(above / next)) + above -
         (detail::find_log(next) / 2) - half_log_2_pi -
         detail::stirling_rest(k);
}
template <class T, class Random>
constexpr T guess_events(Random &random, T mean) {
  const T width =
      T(0.931) + detail::round_now(T(2.53) * detail::find_sqrt(mean));
  const T curve = detail::round_now(T(0.02483) * width) - T(0.059);
  const T sure = T(0.9277) - (T(3.6224) / (width - 2));
  for (;;) {
    const T x = detail::positive_canonical<T>(random) - T(0.5);
    const T y = detail::canonical<T>(random);
    const T side = T(0.5) - detail::absolute(x);
    const T k = detail::round_down(
        detail::round_now(((2 * curve / side) + width) * x) + mean + T(0.43));
    if (side >= T(0.07) && y <= sure) {
      return k;
    }
    if (k < 0 || (side < T(0.013) && y > side)) {
      continue;
    }
    const T height = y * (T(1.1239) + (T(1.1328) / (width - T(3.4)))) /
                     ((curve / (side * side)) + width);
    if (detail::find_log(height) <= detail::log_of_events(k, mean)) {
      return k;
    }
  }
}
/// How often something happens that happens `mean` times on average. NaN makes
/// 0, because no guess would ever be right.
template <class T, class Random>
constexpr T count_events(Random &random, T mean) {
  if (mean >= 10) {
    return detail::guess_events(random, mean);
  }
  return detail::pick_by_chances(random, detail::find_exp(-mean), 100,
                                 [mean](T k) { return mean / k; });
}

/// The logarithm of the chance of k successes in some tries, without what is
/// the same for each k. It takes the same care as log_of_events().
template <class T>
constexpr T log_of_successes(T k, T tries, T chance) noexcept {
  const T failures = tries - k;
  const T above = (k + 1) - detail::round_now((tries + 1) * chance);
  return detail::round_now(k * detail::log_of_rest(above / (k + 1))) +
         detail::round_now(failures *
                           detail::log_of_rest((1 - above) / (failures + 1))) -
         (detail::find_log(detail::round_now((k + 1) * (failures + 1))) / 2) -
         detail::stirling_rest(k) - detail::stirling_rest(failures);
}
template <class T, class Random>
constexpr T guess_successes(Random &random, T tries, T chance) {
  const T mean = detail::round_now(tries * chance);
  const T spread = detail::find_sqrt(mean * (1 - chance));
  const T width = T(1.15) + detail::round_now(T(2.53) * spread);
  const T curve = detail::round_now(T(0.0248) * width) +
                  detail::round_now(T(0.01) * chance) - T(0.0873);
  for (;;) {
    const T x = detail::positive_canonical<T>(random) - T(0.5);
    const T y = detail::canonical<T>(random);
    const T side = T(0.5) - detail::absolute(x);
    const T k = detail::round_down(
        detail::round_now(((2 * curve / side) + width) * x) + mean + T(0.5));
    if (side >= T(0.07) && y <= T(0.92) - (T(4.2) / width)) {
      return k;
    }
    if (k < 0 || k > tries) {
      continue;
    }
    const T height = y * (T(2.83) + (T(5.1) / width)) * spread /
                     ((curve / (side * side)) + width);
    const T likeliest =
        detail::round_down(detail::round_now((tries + 1) * chance));
    if (detail::find_log(height) <=
        detail::log_of_successes(k, tries, chance) -
            detail::log_of_successes(likeliest, tries, chance)) {
      return k;
    }
  }
}
/// How many of some tries succeed, where the chance of each is a half at most.
/// With a chance of NaN it is none of them.
template <class T, class Random>
constexpr T count_successes(Random &random, T tries, T chance) {
  if (tries * chance >= 10) {
    return detail::guess_successes(random, tries, chance);
  }
  const T odds = chance / (1 - chance);
  return detail::pick_by_chances(
      random,
      detail::find_exp(detail::round_now(tries * detail::log_of_rest(chance))),
      tries < 100 ? static_cast<int>(tries) : 100,
      [tries, odds](T k) { return (tries - k + 1) / k * odds; });
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
