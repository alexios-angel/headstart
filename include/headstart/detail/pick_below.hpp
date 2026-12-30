#ifndef HEADSTART_DETAIL_PICK_BELOW_HPP
#define HEADSTART_DETAIL_PICK_BELOW_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Choosing a number at random, so that each one is as likely as the others.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The next number of a generator, counted from its smallest one.
template <class Random> constexpr unsigned long long draw(Random &random) {
  return static_cast<unsigned long long>(random()) -
         static_cast<unsigned long long>((Random::min)());
}
/// The largest number that draw() gives.
template <class Random>
inline constexpr unsigned long long most_drawn =
    static_cast<unsigned long long>((Random::max)()) -
    static_cast<unsigned long long>((Random::min)());

/// A number below `count`, which isn't 0, from any generator.
template <class Random>
constexpr unsigned long long pick_by_division(Random &random,
                                              unsigned long long count) {
  constexpr unsigned long long most = most_drawn<Random>;
  for (;;) {
    // Small numbers are the digits of a larger one, until that has enough.
    unsigned long long value = 0;
    unsigned long long largest = 0;
    do {
      value = (value * (most + 1)) + detail::draw(random);
      largest = (largest * (most + 1)) + most;
    } while (largest < count - 1);
    // If `count` doesn't divide their number, a few are too many.
    if (value <= largest - ((largest - count + 1) % count)) {
      return value % count;
    }
  }
}
/// The same with one multiplication, if the generator gives 32 random bits, or
/// 64, and `count` has 32 at most. The bits are a fraction behind the point,
/// and `count` times that is the answer. Lemire has shown which few of them are
/// too many: "Fast Random Integer Generation in an Interval", 2019.
template <class Random>
constexpr unsigned long long pick_by_bits(Random &random,
                                          unsigned long long count) {
  constexpr unsigned long long half = 0xffffffff;
  constexpr unsigned unused = most_drawn<Random> == half ? 0 : 32;
  unsigned long long product = (detail::draw(random) >> unused) * count;
  if ((product & half) < count) {
    const unsigned long long too_many = (half + 1 - count) % count;
    while ((product & half) < too_many) {
      product = (detail::draw(random) >> unused) * count;
    }
  }
  return product >> 32U;
}
/// Whether a generator gives 32 random bits, or 64.
template <class Random>
inline constexpr bool gives_bits =
    most_drawn<Random> == 0xffffffff || most_drawn<Random> == ~0ULL;

/// Two numbers, the first one below `count` and the other one below the number
/// before that. They are made of one random number: what a multiplication
/// leaves behind the point is as random as before. `count` is 2 to 16,384.
/// Brackett-Rozinsky and Lemire: "Batched Ranged Random Integer Generation",
/// 2024.
struct two_picks {
  unsigned long long first;
  unsigned long long second;
};
template <class Random>
constexpr two_picks pick_two(Random &random, unsigned long long count) {
  constexpr unsigned long long half = 0xffffffff;
  constexpr unsigned unused = most_drawn<Random> == half ? 0 : 32;
  const unsigned long long both = count * (count - 1);
  for (;;) {
    const unsigned long long first = (detail::draw(random) >> unused) * count;
    const unsigned long long second = (first & half) * (count - 1);
    if ((second & half) >= both || (second & half) >= (half + 1) % both) {
      return {first >> 32U, second >> 32U};
    }
  }
}

/// A number below `count`, which isn't 0.
template <class Random>
constexpr unsigned long long pick_below(Random &random,
                                        unsigned long long count) {
  if constexpr (gives_bits<Random>) {
    if (count <= 0xffffffff) {
      return detail::pick_by_bits(random, count);
    }
  }
  return detail::pick_by_division(random, count);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
