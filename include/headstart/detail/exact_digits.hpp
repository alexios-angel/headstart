#ifndef HEADSTART_DETAIL_EXACT_DIGITS_HPP
#define HEADSTART_DETAIL_EXACT_DIGITS_HPP

#include "digits.hpp"
#include "float_parts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Every digit of a floating-point number, without rounding. This is slow. The
/// quick ways ask it only for what they can't decide themselves, and they are
/// tested against it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// 19 digits are the most that always fit into 64 bits.
inline constexpr int chunk_digits = 19;
inline constexpr uint64 chunk_base = powers_of_10[chunk_digits];

/// (high * 2^64 + low) / 10^19, for high < 10^19: the quotient, and as `low`
/// the remainder. No division of 128 bits is needed, which is a function of the
/// compiler's own library: `inverse` is 2^128 / 10^19 - 2^64, rounded down, and
/// the first guess is at most 1 too large or too small (Moeller and Granlund,
/// "Improved division by invariant integers").
constexpr wide_number divide_by_chunk(uint64 high, uint64 low) noexcept {
  constexpr uint64 inverse = 0xd83c94fb6d2ac34a;
  const wide_number guess = detail::multiply_wide(inverse, high);
  const uint64 below = guess.low + low;
  uint64 quotient = guess.high + high + (below < low ? 1 : 0) + 1;
  uint64 rest = low - (quotient * chunk_base);
  if (rest > below) {
    --quotient;
    rest += chunk_base;
  }
  if (rest >= chunk_base) {
    ++quotient;
    rest -= chunk_base;
  }
  return {quotient, rest};
}

/// The digits of a number that is as large or small as a T can be, 19 at a time
/// from the highest on. It has room for one bit below the last one of a T, so
/// that it can also be the middle between two of them.
template <class T> class exact_digits {
public:
  constexpr exact_digits(uint64 mantissa, int exponent) noexcept {
    const auto bit = static_cast<unsigned>(exponent + (64 * parts));
    words_[bit / 64] = mantissa << (bit % 64);
    if (bit % 64 != 0) {
      words_[(bit / 64) + 1] = mantissa >> (64 - (bit % 64));
    }
    split_whole();
    trim_parts();
  }

  /// The next digits are a number times 10^this.
  constexpr int exponent() const noexcept { return unit_; }

  /// The next 19 digits.
  constexpr uint64 next() noexcept {
    unit_ -= chunk_digits;
    if (group_ != size) {
      return words_[group_++];
    }
    // What comes above the point when the rest is multiplied by 10^19.
    uint64 carry = 0;
    for (int i = lowest_; i < highest_; ++i) {
      const wide_number product = detail::multiply_wide(words_[i], chunk_base);
      words_[i] = product.low + carry;
      carry = product.high + (words_[i] < carry ? 1 : 0);
    }
    if (highest_ < parts) {
      words_[highest_++] = carry;
      carry = 0;
    }
    trim_parts();
    return carry;
  }

  /// Whether all digits that are left are 0.
  constexpr bool is_done() const noexcept {
    for (int i = group_; i < size; ++i) {
      if (words_[i] != 0) {
        return false;
      }
    }
    return lowest_ == highest_;
  }

private:
  // The words below the point, and those above it. The latter turn into groups
  // of 19 digits in the same place, which needs a little more of it.
  static constexpr int parts = (64 - lowest_exponent<T>) / 64;
  static constexpr int whole = ((exponent_count<T> / 2) + 63) / 64;
  static constexpr int size = parts + whole + (whole / 64) + 2;

  uint64 words_[size]{};
  int group_ = size; // the next group of digits above the point
  int lowest_ = 0;   // the words below the point that aren't 0
  int highest_ = parts;
  int unit_ = -chunk_digits;

  /// Turns the words above the point into groups of digits. The lowest one
  /// comes first and goes to the end, where the number has left its place.
  constexpr void split_whole() noexcept {
    int count = whole;
    for (;;) {
      while (count > 0 && words_[parts + count - 1] == 0) {
        --count;
      }
      if (count == 0) {
        return;
      }
      uint64 rest = 0;
      for (int i = parts + count - 1; i >= parts; --i) {
        const wide_number result = detail::divide_by_chunk(rest, words_[i]);
        words_[i] = result.high;
        rest = result.low;
      }
      words_[--group_] = rest;
      unit_ += chunk_digits;
    }
  }
  constexpr void trim_parts() noexcept {
    while (lowest_ < highest_ && words_[lowest_] == 0) {
      ++lowest_;
    }
    while (lowest_ < highest_ && words_[highest_ - 1] == 0) {
      --highest_;
    }
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
