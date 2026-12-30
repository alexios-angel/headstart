// The functions of <bit> against slow ones that go from bit to bit.
#include "check.hpp"

#include <headstart/bit.hpp>

namespace hs = headstart;

namespace {

template <class T> constexpr bool bit_of(T value, int place) {
  return ((value >> place) & 1) != 0;
}

template <class T> constexpr bool counts(T value) {
  constexpr int width = static_cast<int>(sizeof(T)) * 8;
  int left = 0;
  while (left < width && !bit_of(value, width - 1 - left)) {
    ++left;
  }
  int right = 0;
  while (right < width && !bit_of(value, right)) {
    ++right;
  }
  int ones = 0;
  for (int i = 0; i < width; ++i) {
    ones += bit_of(value, i);
  }
  CHECK(hs::countl_zero(value) == left);
  CHECK(hs::countr_zero(value) == right);
  CHECK(hs::countl_one(static_cast<T>(~value)) == left);
  CHECK(hs::countr_one(static_cast<T>(~value)) == right);
  CHECK(hs::popcount(value) == ones);
  CHECK(hs::bit_width(value) == width - left);
  CHECK(hs::has_single_bit(value) == (ones == 1));
  return true;
}

template <class T> constexpr bool counts_all() {
  constexpr int width = static_cast<int>(sizeof(T)) * 8;
  bool good = counts(static_cast<T>(0)) && counts(static_cast<T>(-1));
  for (int i = 0; i < width; ++i) {
    const T one = static_cast<T>(static_cast<T>(1) << i);
    good = good && counts(one) && counts(static_cast<T>(one - 1)) &&
           counts(static_cast<T>(one | 1));
  }
  return good;
}

CONSTEXPR_TEST(bit, counts) {
  CHECK(counts_all<unsigned char>());
  CHECK(counts_all<unsigned short>());
  CHECK(counts_all<unsigned>());
  CHECK(counts_all<unsigned long>());
  CHECK(counts_all<unsigned long long>());
}
#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(bit, counts_128_bits) {
  CHECK(counts_all<hs::detail::uint128>());
}
#endif

template <class T> constexpr bool rounds() {
  CHECK(hs::bit_floor(static_cast<T>(0)) == 0);
  CHECK(hs::bit_ceil(static_cast<T>(0)) == 1);
  for (unsigned i = 1; i < 128; ++i) {
    const T value = static_cast<T>(i);
    unsigned power = 1;
    while (power * 2 <= i) {
      power *= 2;
    }
    CHECK(hs::bit_floor(value) == power);
    CHECK(hs::bit_ceil(value) == (power == i ? power : 2 * power));
  }
  return true;
}
CONSTEXPR_TEST(bit, rounds) {
  CHECK(rounds<unsigned char>());
  CHECK(rounds<unsigned>());
  CHECK(rounds<unsigned long long>());
}

} // namespace
