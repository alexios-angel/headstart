#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, bool_is_a_word) {
  CHECK_EQ(say::with("{} {}", true, false), "true false");
  CHECK_EQ(say::with("{:s} {:>6} {:^7}|", true, true, false),
           "true   true  false |");
}

CONSTEXPR_TEST(format, bool_as_a_number) {
  CHECK_EQ(say::with("{:d}{:d}", true, false), "10");
  CHECK_EQ(say::with("{:#x} {:#b} {:+d} {:04d}", true, true, true, true),
           "0x1 0b1 +1 0001");
}

CONSTEXPR_TEST(format, character) {
  CHECK_EQ(say::with("{}{:c}", 'a', 'b'), "ab");
  CHECK_EQ(say::with("{:3}|{:>3}|{:*^3}", 'a', 'b', 'c'), "a  |  b|*c*");
}

CONSTEXPR_TEST(format, character_as_a_number) {
  CHECK_EQ(say::with("{:d} {:x} {:#X} {:o} {:b}", 'A', 'A', 'A', 'A', 'A'),
           "65 41 0X41 101 1000001");
  CHECK_EQ(say::with("{:+d} {:04d}", 'A', 'A'), "+65 0065");
  // It counts as if it had no sign, whether char has one or not.
  CHECK_EQ(say::with("{:d} {:#x}", '\xff', '\x80'), "255 0x80");
}
