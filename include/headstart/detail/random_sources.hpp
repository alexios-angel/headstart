#ifndef HEADSTART_DETAIL_RANDOM_SOURCES_HPP
#define HEADSTART_DETAIL_RANDOM_SOURCES_HPP

#include "canonical.hpp"
#include "distribution.hpp"
#include "power_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Random numbers with a normal and with a gamma distribution, which others are
/// made from.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Normal numbers around 0, with a standard deviation of 1. A random point in a
/// circle gives two of them, as Marsaglia has shown, so one may be left for the
/// next time.
template <class T> class normal_source {
public:
  template <class Random> constexpr T next_normal(Random &random) {
    if (has_spare_) {
      has_spare_ = false;
      return spare_;
    }
    T x = 0;
    T y = 0;
    T square = 0;
    do {
      x = (2 * detail::canonical<T>(random)) - 1;
      y = (2 * detail::canonical<T>(random)) - 1;
      square = detail::round_now(x * x) + detail::round_now(y * y);
    } while (square > 1 || square == 0);
    const T factor = detail::find_sqrt(-2 * detail::find_log(square) / square);
    spare_ = x * factor;
    has_spare_ = true;
    return y * factor;
  }
  template <class Function> constexpr void show_source(Function &show) {
    show(has_spare_);
    show(spare_);
  }
  friend constexpr bool operator==(const normal_source &a,
                                   const normal_source &b) {
    return a.has_spare_ == b.has_spare_ &&
           (!a.has_spare_ || a.spare_ == b.spare_);
  }

private:
  T spare_ = 0;
  bool has_spare_ = false;
};

/// Gamma numbers with a scale of 1. After Marsaglia and Tsang: "A Simple Method
/// for Generating Gamma Variables", 2000.
template <class T> class gamma_source {
public:
  template <class Random> constexpr T next_gamma(Random &random, T alpha) {
    const T shape = (alpha < 1 ? alpha + 1 : alpha) - (T(1) / 3);
    const T cube = next_cube(random, shape);
    const T share =
        alpha < 1
            ? detail::find_pow(detail::positive_canonical<T>(random), 1 / alpha)
            : T(1);
    return share * shape * cube;
  }
  template <class Function> constexpr void show_source(Function &show) {
    normal_.show_source(show);
  }
  friend constexpr bool operator==(const gamma_source &a,
                                   const gamma_source &b) {
    return a.normal_ == b.normal_;
  }

private:
  /// The cube of a normal number around 1. Some of them are left out, so that
  /// the others have the right distribution.
  template <class Random> constexpr T next_cube(Random &random, T shape) {
    const T width = 1 / detail::find_sqrt(9 * shape);
    for (;;) {
      const T x = normal_.next_normal(random);
      const T root = 1 + detail::round_now(width * x);
      const T cube = detail::round_now(root * root * root);
      // If the shape is no number, the cube is none, and this ends, too.
      if (!(root <= 0) && stays(random, x * x, cube, shape)) {
        return cube;
      }
    }
  }
  /// The first test is enough for most of them, and needs no logarithm.
  template <class Random>
  static constexpr bool stays(Random &random, T square, T cube, T shape) {
    const T share = detail::canonical<T>(random);
    return share <= 1 - detail::round_now(T(0.0331) * square * square) ||
           detail::find_log(share) <=
               (square / 2) + detail::round_now(
                                  shape * (1 - cube + detail::find_log(cube)));
  }
  normal_source<T> normal_;
};

/// The two sources that a quotient is made from.
template <class First, class Second> struct two_sources {
  First first;
  Second second;
  template <class Function> constexpr void show_source(Function &show) {
    first.show_source(show);
    second.show_source(show);
  }
  friend constexpr bool operator==(const two_sources &a, const two_sources &b) {
    return a.first == b.first && a.second == b.second;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
