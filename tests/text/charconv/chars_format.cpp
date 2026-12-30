#include "check.hpp"

#include <headstart/charconv.hpp>

#include <charconv>

using headstart::chars_format;

CONSTEXPR_TEST(chars_format, has_the_values_of_std) {
  CHECK_EQ(static_cast<int>(chars_format::scientific),
           static_cast<int>(std::chars_format::scientific));
  CHECK_EQ(static_cast<int>(chars_format::fixed),
           static_cast<int>(std::chars_format::fixed));
  CHECK_EQ(static_cast<int>(chars_format::hex),
           static_cast<int>(std::chars_format::hex));
  CHECK_EQ(static_cast<int>(chars_format::general),
           static_cast<int>(std::chars_format::general));
}

CONSTEXPR_TEST(chars_format, is_a_set) {
  CHECK((chars_format::scientific | chars_format::fixed) ==
        chars_format::general);
  CHECK((chars_format::general & chars_format::fixed) == chars_format::fixed);
  CHECK((chars_format::general ^ chars_format::fixed) ==
        chars_format::scientific);
  CHECK((~chars_format::fixed & chars_format::general) ==
        chars_format::scientific);
  chars_format format{};
  format |= chars_format::hex;
  CHECK(format == chars_format::hex);
  format ^= chars_format::general;
  format &= chars_format::fixed;
  CHECK(format == chars_format::fixed);
}
