#include "check.hpp"

#include <headstart/charconv.hpp>

#include <charconv>
#include <limits>
#include <string>

namespace hs = headstart;

template <class T> constexpr void writes(T value, int base, const char *text) {
  int length = 0;
  while (text[length] != '\0') {
    ++length;
  }
  char room[140]{};
  // Exactly enough room, and nothing is written behind it.
  const hs::to_chars_result all =
      hs::to_chars(room + 1, room + 1 + length, value, base);
  CHECK(all.ec == hs::errc());
  CHECK(all.ptr == room + 1 + length);
  for (int i = 0; i < length; ++i) {
    CHECK_EQ(room[1 + i], text[i]);
  }
  CHECK_EQ(room[0], '\0');
  CHECK_EQ(room[1 + length], '\0');
  for (int less = 0; less < length; ++less) {
    const hs::to_chars_result none =
        hs::to_chars(room + 1, room + 1 + less, value, base);
    CHECK(none.ec == hs::errc::value_too_large);
    CHECK(none.ptr == room + 1 + less);
  }
}

CONSTEXPR_TEST(write_whole, decimal) {
  writes(0, 10, "0");
  writes(7, 10, "7");
  writes(-7, 10, "-7");
  writes(10, 10, "10");
  writes(-99, 10, "-99");
  writes(1234567890, 10, "1234567890");
  writes((std::numeric_limits<signed char>::min)(), 10, "-128");
  writes((std::numeric_limits<unsigned char>::max)(), 10, "255");
  writes((std::numeric_limits<short>::min)(), 10, "-32768");
  writes((std::numeric_limits<unsigned short>::max)(), 10, "65535");
  writes((std::numeric_limits<int>::min)(), 10, "-2147483648");
  writes((std::numeric_limits<unsigned>::max)(), 10, "4294967295");
  writes((std::numeric_limits<long long>::min)(), 10, "-9223372036854775808");
  writes((std::numeric_limits<long long>::max)(), 10, "9223372036854775807");
  writes(~0ULL, 10, "18446744073709551615");
  writes('A', 10, "65");
  writes(1L, 10, "1");
}

CONSTEXPR_TEST(write_whole, other_bases) {
  writes(0, 2, "0");
  writes(-5, 2, "-101");
  writes(255, 16, "ff");
  writes(-255, 16, "-ff");
  writes(511U, 8, "777");
  writes(35, 36, "z");
  writes(36, 36, "10");
  writes(80, 3, "2222");
  writes(~0ULL, 16, "ffffffffffffffff");
  writes(~0ULL, 36, "3w5e11264sgsf");
  writes((std::numeric_limits<long long>::min)(), 2,
         "-1000000000000000000000000000000000000000000000000000000000000000");
}

#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(write_whole, of_128_bits) {
  using hs::detail::int128;
  using hs::detail::uint128;
  writes(uint128(0), 10, "0");
  writes(~uint128(0), 10, "340282366920938463463374607431768211455");
  writes(~uint128(0), 16, "ffffffffffffffffffffffffffffffff");
  writes(~uint128(0), 7, "3115512162124626343001006330151620356026315303");
  writes(static_cast<int128>(uint128(1) << 127U), 10,
         "-170141183460469231731687303715884105728");
  writes(uint128(1) << 64U, 10, "18446744073709551616");
  writes(static_cast<uint128>(10000000000000000000ULL) * 10, 10,
         "100000000000000000000");
  writes(static_cast<uint128>(10000000000000000000ULL) *
             10000000000000000000ULL,
         10, "100000000000000000000000000000000000000");
}
#endif

template <class T> static void same_as_std(T value, int base) {
  char ours[80];
  char theirs[80];
  for (int i = 0; i < 80; ++i) {
    ours[i] = '~';
    theirs[i] = '~';
  }
  const auto a = hs::to_chars(ours, ours + 80, value, base);
  const auto b = std::to_chars(theirs, theirs + 80, value, base);
  CHECK_EQ(a.ptr - ours, b.ptr - theirs);
  // With what lies behind the text: that stays as it was.
  CHECK_EQ(std::string(ours, 80), std::string(theirs, 80));
}

#ifdef __SIZEOF_INT128__
// It only runs, because the ways for a constant and for run time differ, and
// millions of numbers are too many for a constant. std has no such type in
// every version, so the digits are made by hand.
TEST(write_whole, any_of_128_bits) {
  using hs::detail::uint128;
  uint128 random = 1;
  for (int i = 0; i < 300000; ++i) {
    random = random * 0xd1342543de82ef95 + 1;
    const uint128 value = random >> (i % 128);
    const int base = i % 2 == 0 ? 10 : 2 + i / 2 % 35;
    std::string expected;
    for (uint128 rest = value; rest != 0 || expected.empty();
         rest /= static_cast<unsigned>(base)) {
      expected.insert(expected.begin(),
                      "0123456789abcdefghijklmnopqrstuvwxyz"[static_cast<int>(
                          rest % static_cast<unsigned>(base))]);
    }
    char text[130];
    const auto all = hs::to_chars(text, text + 130, value, base);
    CHECK_EQ(std::string(text, all.ptr), expected);
    CHECK(hs::to_chars(text, all.ptr - 1, value, base).ec ==
          hs::errc::value_too_large);
    uint128 back = 0;
    CHECK(hs::from_chars(text, all.ptr, back, base).ptr == all.ptr);
    CHECK(back == value);
  }
}
#endif

// It only runs, because std::to_chars isn't constexpr before C++23.
TEST(write_whole, same_as_std) {
  unsigned long long random = 1;
  for (int i = 0; i < 300000; ++i) {
    random = random * 0xd1342543de82ef95 + 1;
    const int base = i % 3 == 0 ? 10 : 2 + i / 3 % 35;
    const unsigned long long part = random >> (i % 64);
    same_as_std(part, base);
    same_as_std(static_cast<long long>(random) >> (i % 64), base);
    same_as_std(static_cast<unsigned long>(part), base);
    same_as_std(static_cast<long>(part), base);
    same_as_std(static_cast<unsigned>(part), base);
    same_as_std(static_cast<int>(random >> 32U) >> (i % 32), base);
    same_as_std(static_cast<unsigned short>(random >> 40U), base);
    same_as_std(static_cast<short>(random >> 40U), base);
    same_as_std(static_cast<unsigned char>(random >> 50U), base);
    same_as_std(static_cast<signed char>(random >> 50U), base);
    same_as_std(static_cast<char>(random >> 50U), base);
  }
}
