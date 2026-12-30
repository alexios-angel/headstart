#include "check.hpp"

#include <headstart/bit.hpp>

namespace hs = headstart;

namespace {
struct halves {
  unsigned first;
  unsigned second;
};
} // namespace

// GCC 10 has no way to do it in a constant.
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 11
TEST(bit, bit_cast) {
#else
CONSTEXPR_TEST(bit, bit_cast) {
#endif
  CHECK_EQ(hs::bit_cast<unsigned>(1.0F), 0x3f800000U);
  CHECK_EQ(hs::bit_cast<double>(0x3ff0000000000000ULL), 1.0);
  CHECK_EQ(hs::bit_cast<halves>(0x0000000700000007ULL).first, 7U);
}
