#ifndef HEADSTART_DETAIL_WIDE_DIVIDE_HPP
#define HEADSTART_DETAIL_WIDE_DIVIDE_HPP

#include "bits.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Numbers of 128 bits, multiplied and divided by one of 64 bits.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// number * base + digit, which has to have 128 bits at most.
constexpr wide_number append_digit(wide_number number, unsigned long long base,
                                   unsigned long long digit) noexcept {
  wide_number result = detail::multiply_wide(number.low, base);
  result.low += digit;
  result.high += (number.high * base) + (result.low < digit ? 1 : 0);
  return result;
}

struct divided_number {
  unsigned long long quotient;
  unsigned long long rest;
};
/// Divides rest * 2^32 + digit by a number that begins with a 1 and is more
/// than `rest`. The upper halves alone say the quotient, or up to 2 too many.
constexpr divided_number divide_step(unsigned long long rest,
                                     unsigned long long digit,
                                     unsigned long long divisor) noexcept {
  const unsigned long long upper = divisor >> 32U;
  const unsigned long long lower = divisor & 0xffffffff;
  unsigned long long quotient = rest / upper;
  if (quotient >> 32U != 0) {
    quotient = 0xffffffff;
  }
  unsigned long long left = rest - (quotient * upper);
  while (left >> 32U == 0 && quotient * lower > ((left << 32U) | digit)) {
    --quotient;
    left += upper;
  }
  return {quotient, ((rest << 32U) | digit) - (quotient * divisor)};
}
/// Divides a number whose upper half is less than the divisor. For uint128 a
/// compiler would call a library, which a program may not have.
constexpr divided_number divide_wide(wide_number number,
                                     unsigned long long divisor) noexcept {
  const auto left = static_cast<unsigned>(detail::leading_zeros(divisor));
  const divided_number first = detail::divide_step(
      (number.high << left) | (number.low >> 1U >> (63 - left)),
      number.low << left >> 32U, divisor << left);
  const divided_number second = detail::divide_step(
      first.rest, (number.low << left) & 0xffffffff, divisor << left);
  return {
      (first.quotient << 32U) | second.quotient,
      second.rest >> left,
  };
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
