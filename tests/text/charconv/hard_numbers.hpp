// Floating-point numbers that are hard to write and to read, each chosen by the
// number of its row, so that a failure can be repeated.
#ifndef HEADSTART_TESTS_HARD_NUMBERS_HPP
#define HEADSTART_TESTS_HARD_NUMBERS_HPP

#include <headstart/charconv.hpp>

#include <charconv>

// The libraries of older compilers can't write or read floating point.
#if defined(__cpp_lib_to_chars)
#define STD_HAS_FLOAT_CHARS 1
#else
#define STD_HAS_FLOAT_CHARS 0
#endif

namespace hard {
namespace detail = headstart::detail;
using detail::uint64;

struct dice {
  uint64 state;

  constexpr explicit dice(unsigned row)
      : state((row * 0x9e3779b97f4a7c15) + 0x632be59bd9b4e019) {}
  constexpr uint64 next() {
    state ^= state << 13U;
    state ^= state >> 7U;
    state ^= state << 17U;
    return state * 0x2545f4914f6cdd1d;
  }
  constexpr int below(int count) {
    return static_cast<int>(next() >> 33U) % count;
  }
};

/// A number around 10^exponent.
template <class T> constexpr detail::float_parts<T> near_power(int exponent) {
  constexpr int bits = detail::mantissa_bits<T>;
  const uint64 high = detail::power_of_ten(exponent).high;
  return {high >> unsigned{64 - bits},
          detail::log2_of_power(exponent) + 1 - bits};
}

template <class T> constexpr T number(unsigned row) {
  constexpr int bits = detail::mantissa_bits<T>;
  constexpr int lowest = detail::lowest_exponent<T>;
  constexpr int highest = detail::infinite_exponent<T> - 1;
  constexpr uint64 first_bit = uint64{1} << unsigned{bits - 1};
  dice random(row);
  const uint64 digits = first_bit | (random.next() >> unsigned{65 - bits});
  detail::float_parts<T> parts{digits, lowest};
  switch (row % 8) {
  case 0: // any
    parts.exponent += random.below(highest - lowest + 1);
    break;
  case 1: // around a power of two
    parts.exponent += random.below(highest - lowest);
    parts.mantissa = first_bit + static_cast<uint64>(random.below(3));
    break;
  case 2: // smaller than the usual ones
    parts.mantissa = digits >> static_cast<unsigned>(1 + random.below(bits));
    break;
  case 3: // around the largest whole numbers without gaps
    parts.exponent = random.below(24) - 12;
    break;
  case 4: // in the middle between two texts with a few digits
    parts.mantissa =
        first_bit | (digits & (uint64{0xfff} << unsigned{bits - 13}));
    parts.exponent = 8 - bits - random.below(6);
    break;
  case 5: // the largest ones
    parts.exponent = highest;
    parts.mantissa = first_bit + (first_bit - 1) - (row % 7);
    break;
  case 6: // a price
    return static_cast<T>(random.below(1000000)) / 100;
  default: // around a power of ten
    parts = near_power<T>(random.below(sizeof(T) == 4 ? 76 : 614) -
                          (sizeof(T) == 4 ? 37 : 307));
    parts.mantissa += static_cast<uint64>(random.below(5)) - 2;
  }
  return detail::put_together(parts, row % 3 == 0);
}

/// One number made of everything that is added to it.
struct digest {
  uint64 value = 0xcbf29ce484222325;

  constexpr void add(uint64 more) {
    value = (value ^ more) * 0x100000001b3;
    value ^= value >> 29U;
  }
  constexpr void add(const char *from, const char *to) {
    for (; from != to; ++from) {
      add(static_cast<uint64>(*from));
    }
  }
};

} // namespace hard

#endif
