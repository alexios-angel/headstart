#include "check.hpp"
#include "say.hpp"

#include <headstart/limits.hpp>

CONSTEXPR_TEST(format, every_whole_type) {
  CHECK_EQ(say::with("{} {}", static_cast<signed char>(-5),
                     static_cast<unsigned char>(200)),
           "-5 200");
  CHECK_EQ(say::with("{} {}", static_cast<short>(-5),
                     static_cast<unsigned short>(65535)),
           "-5 65535");
  CHECK_EQ(say::with("{} {}", -5, 5U), "-5 5");
  CHECK_EQ(say::with("{} {}", -5L, 5UL), "-5 5");
  CHECK_EQ(say::with("{} {}", -5LL, 5ULL), "-5 5");
}

CONSTEXPR_TEST(format, smallest_and_largest_numbers) {
  using small = hs::numeric_limits<int>;
  using large = hs::numeric_limits<long long>;
  CHECK_EQ(say::with("{} {}", (small::min)(), (small::max)()),
           "-2147483648 2147483647");
  CHECK_EQ(say::with("{} {}", (large::min)(), (large::max)()),
           "-9223372036854775808 9223372036854775807");
  CHECK_EQ(say::with("{} {}", 4294967295U, 18446744073709551615ULL),
           "4294967295 18446744073709551615");
  CHECK_EQ(say::with("{:b}", (small::min)()),
           "-10000000000000000000000000000000");
  CHECK_EQ(say::with("{:x}", (large::min)()), "-8000000000000000");
}

CONSTEXPR_TEST(format, every_base) {
  CHECK_EQ(say::with("{:d} {:b} {:B} {:o} {:x} {:X}", 42, 42, 42, 42, 42, 42),
           "42 101010 101010 52 2a 2A");
  CHECK_EQ(
      say::with("{:#d} {:#b} {:#B} {:#o} {:#x} {:#X}", 42, 42, 42, 42, 42, 42),
      "42 0b101010 0B101010 052 0x2a 0X2A");
  CHECK_EQ(say::with("{:b} {:o} {:x} {:X}", -42, -42, -42, -42),
           "-101010 -52 -2a -2A");
  CHECK_EQ(say::with("{:#b} {:#o} {:#x} {:#X}", -42, -42, -42, -42),
           "-0b101010 -052 -0x2a -0X2A");
  CHECK_EQ(say::with("{:X}", 0xabcdef12345ULL), "ABCDEF12345");
}

CONSTEXPR_TEST(format, zero_in_every_base) {
  CHECK_EQ(say::with("{} {:d} {:b} {:o} {:x}", 0, 0, 0, 0, 0), "0 0 0 0 0");
  // An octal 0 is a zero already, so it gets no other.
  CHECK_EQ(say::with("{:#b} {:#o} {:#x} {:#X}", 0, 0, 0, 0), "0b0 0 0x0 0X0");
}

CONSTEXPR_TEST(format, signs) {
  CHECK_EQ(say::with("{:} {:+} {:-} {: }", 7, 7, 7, 7), "7 +7 7  7");
  CHECK_EQ(say::with("{:} {:+} {:-} {: }", -7, -7, -7, -7), "-7 -7 -7 -7");
  CHECK_EQ(say::with("{:} {:+} {:-} {: }", 0, 0, 0, 0), "0 +0 0  0");
  CHECK_EQ(say::with("{:+} {: }", 7U, 7U), "+7  7");
  CHECK_EQ(say::with("{:+#x} {: #b}", 7, 7), "+0x7  0b111");
}

CONSTEXPR_TEST(format, zeros_behind_sign_and_base) {
  CHECK_EQ(say::with("{:06}", 42), "000042");
  CHECK_EQ(say::with("{:06}", -42), "-00042");
  CHECK_EQ(say::with("{:+06}", 42), "+00042");
  CHECK_EQ(say::with("{:#06x}", 10), "0x000a");
  CHECK_EQ(say::with("{:+#08b}", 5), "+0b00101");
  CHECK_EQ(say::with("{:#06o}", 8), "000010");
  CHECK_EQ(say::with("{:02}", 12345), "12345");
}

CONSTEXPR_TEST(format, zeros_lose_to_an_align) {
  CHECK_EQ(say::with("{:<06}", 42), "42    ");
  CHECK_EQ(say::with("{:>06}", 42), "    42");
  CHECK_EQ(say::with("{:^06}", 42), "  42  ");
  CHECK_EQ(say::with("{:*<06}", -42), "-42***");
}

CONSTEXPR_TEST(format, whole_number_as_a_character) {
  CHECK_EQ(say::with("{:c}{:c}{:c}", 72, 105U, 33LL), "Hi!");
  CHECK_EQ(say::with("{:3c}|{:>3c}", 72, 72), "H  |  H");
  // Every number takes a sign and zeros, but a character shows none of them.
  CHECK_EQ(say::with("{:+c}|{:#c}|{:03c}|{: 03c}", 72, 72, 72, 72),
           "H|H|H  |H  ");
}

#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(format, numbers_of_128_bits) {
  __extension__ typedef __int128 large;
  __extension__ typedef unsigned __int128 larger;
  const auto most = static_cast<larger>(-1);
  CHECK_EQ(say::with("{} {}", static_cast<large>(-5), static_cast<larger>(5)),
           "-5 5");
  CHECK_EQ(say::with("{}", most), "340282366920938463463374607431768211455");
  CHECK_EQ(say::with("{}", -static_cast<large>(most >> 1) - 1),
           "-170141183460469231731687303715884105728");
  CHECK_EQ(say::with("{:#x}", most), "0xffffffffffffffffffffffffffffffff");
  CHECK_EQ(say::with("{:o}", most),
           "3777777777777777777777777777777777777777777");
  CHECK_EQ(
      say::with("{:>+8}|{:08}", static_cast<large>(5), static_cast<large>(-5)),
      "      +5|-0000005");
}
#endif
