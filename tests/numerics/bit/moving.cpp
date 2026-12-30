#include "check.hpp"

#include <headstart/bit.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(bit, moving) {
  CHECK(hs::rotl(static_cast<unsigned char>(0x81), 1) == 0x03);
  CHECK(hs::rotl(static_cast<unsigned char>(0x81), 0) == 0x81);
  CHECK(hs::rotl(static_cast<unsigned char>(0x81), 9) == 0x03);
  CHECK(hs::rotl(static_cast<unsigned char>(0x81), -1) == 0xc0);
  CHECK(hs::rotr(static_cast<unsigned char>(0x81), 1) == 0xc0);
  CHECK(hs::rotr(0x80000001U, -1) == 3);
  CHECK(hs::rotr(1ULL, 1) == 0x8000000000000000);
  CHECK(hs::rotl(0x8000000000000000ULL, 65) == 1);
  CHECK(hs::byteswap(static_cast<unsigned char>(0x12)) == 0x12);
  CHECK(hs::byteswap(static_cast<unsigned short>(0x1234)) == 0x3412);
  CHECK(hs::byteswap(0x12345678) == 0x78563412);
  CHECK(hs::byteswap(0x0123456789abcdefULL) == 0xefcdab8967452301ULL);
}
#ifdef __SIZEOF_INT128__
CONSTEXPR_TEST(bit, byteswap_of_128_bits) {
  CHECK(hs::byteswap(static_cast<hs::detail::uint128>(1)) ==
        static_cast<hs::detail::uint128>(1) << 120);
}
#endif

// The order of the bytes is what the machine shows.
TEST(bit, endian) {
  const int one = 1;
  CHECK((*reinterpret_cast<const char *>(&one) == 1) ==
        (hs::endian::native == hs::endian::little));
}
