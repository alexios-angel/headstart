#ifndef HEADSTART_DETAIL_UNIFORM_NUMBERS_HPP
#define HEADSTART_DETAIL_UNIFORM_NUMBERS_HPP

#include "canonical.hpp"
#include "distribution.hpp"
#include "whole_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The two distributions of <random> with numbers that are all as likely as the
/// others.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A random number times `count`, in two halves that are as large as the random
/// number.
template <class Random>
constexpr wide_number scale_draw(Random &random, unsigned long long count) {
  if constexpr (most_drawn<Random> == ~0ULL) {
    return detail::multiply_wide(detail::draw(random), count);
  } else {
    const unsigned long long product = detail::draw(random) * count;
    return {product >> 32U, product & 0xffffffff};
  }
}
/// A number below `count`, which is 1 to the largest random number.
///
/// If a generator gives random bits, they are a fraction, with all of them
/// behind the point. `count` times that is the result, and what is behind the
/// point then says whether it is one of the few that are too many. That is how
/// Lemire does it: "Fast Random Integer Generation in an Interval", 2019. From
/// other generators each result gets as many numbers as possible, side by side.
template <class Random>
constexpr unsigned long long number_below(Random &random,
                                          unsigned long long count) {
  constexpr unsigned long long most = most_drawn<Random>;
  if constexpr (gives_bits<Random>) {
    wide_number scaled = detail::scale_draw(random, count);
    // This is less than `count`, so most calls don't need the division.
    const unsigned long long too_many =
        scaled.low < count ? (most - count + 1) % count : 0;
    while (scaled.low < too_many) {
      scaled = detail::scale_draw(random, count);
    }
    return scaled.high;
  } else {
    const unsigned long long each = most / count;
    unsigned long long number = detail::draw(random);
    while (number >= count * each) {
      number = detail::draw(random);
    }
    return number / each;
  }
}
/// A number from 0 to `largest`. If that needs more than one random number, the
/// last one of them is the lowest part.
///
/// pick_below() is another way, which may change when there is a faster one.
/// This one may not, because uniform_int_distribution promises its numbers.
template <class Random>
constexpr unsigned long long number_up_to(Random &random,
                                          unsigned long long largest) {
  constexpr unsigned long long most = most_drawn<Random>;
  if (largest < most) {
    return detail::number_below(random, largest + 1);
  }
  if (largest == most) {
    return detail::draw(random);
  }
  // This isn't reached if `most` is the largest number there is.
  constexpr unsigned long long count = most == ~0ULL ? most : most + 1;
  for (;;) {
    const unsigned long long upper =
        detail::number_up_to(random, largest / count) * count;
    const unsigned long long number = upper + detail::draw(random);
    if (upper <= number && number <= largest) {
      return number;
    }
  }
}

template <class T> class uniform_int_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit uniform_int_parameters(T a = 0,
                                            T b = (numeric_limits<T>::max)())
      : base(a, b) {
    HEADSTART_EXPECT(a <= b, "a is larger than b");
  }
  [[nodiscard]] constexpr T a() const { return this->first_number; }
  [[nodiscard]] constexpr T b() const { return this->second_number; }
};
template <class T> class uniform_real_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit uniform_real_parameters(T a = 0, T b = 1) : base(a, b) {
    HEADSTART_EXPECT(b >= a && (numeric_limits<T>::max)() >= b - a,
                     "a is larger than b, or too far away");
  }
  [[nodiscard]] constexpr T a() const { return this->first_number; }
  [[nodiscard]] constexpr T b() const { return this->second_number; }
};

} // namespace detail

/// Whole numbers from a to b.
template <class T = int>
class uniform_int_distribution
    : public detail::distribution<uniform_int_distribution<T>, T,
                                  detail::uniform_int_parameters<T>> {
  static_assert(detail::is_integer<T> && sizeof(T) <= 8,
                "T is a type of whole numbers with 64 bits at most");
  using base = typename uniform_int_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  uniform_int_distribution() = default;
  constexpr explicit uniform_int_distribution(T a,
                                              T b = (numeric_limits<T>::max)())
      : base(param_type(a, b)) {}
  constexpr explicit uniform_int_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] constexpr T min() const { return this->a(); }
  [[nodiscard]] constexpr T max() const { return this->b(); }

private:
  template <class Random>
  static constexpr T pick(Random &random,
                          const detail::uniform_int_parameters<T> &range) {
    const auto first = static_cast<unsigned long long>(range.a());
    const auto last = static_cast<unsigned long long>(range.b());
    return static_cast<T>(first + detail::number_up_to(random, last - first));
  }
};

/// Numbers from a to b, but never b.
template <class T = double>
class uniform_real_distribution
    : public detail::distribution<uniform_real_distribution<T>, T,
                                  detail::uniform_real_parameters<T>> {
  using base = typename uniform_real_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  uniform_real_distribution() = default;
  constexpr explicit uniform_real_distribution(T a, T b = 1)
      : base(param_type(a, b)) {}
  constexpr explicit uniform_real_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] constexpr T min() const { return this->a(); }
  [[nodiscard]] constexpr T max() const { return this->b(); }

private:
  template <class Random>
  static constexpr T pick(Random &random,
                          const detail::uniform_real_parameters<T> &range) {
    const T share = detail::canonical<T>(random);
    const T number =
        detail::round_now(share * (range.b() - range.a())) + range.a();
    // Rounding can make it b.
    return number < range.b() ? number
                              : detail::step_towards(range.b(), range.a());
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
