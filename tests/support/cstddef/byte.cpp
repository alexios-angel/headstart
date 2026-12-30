#include "check.hpp"

#include <headstart/cstddef.hpp>

#include <cstddef>
#include <type_traits>

namespace hs = headstart;

static_assert(std::is_same_v<hs::size_t, std::size_t>);
static_assert(std::is_same_v<hs::ptrdiff_t, std::ptrdiff_t>);
static_assert(std::is_same_v<hs::nullptr_t, std::nullptr_t>);
static_assert(alignof(hs::max_align_t) == alignof(std::max_align_t));

namespace {

struct three {
  char first;
  int second;
};

} // namespace

CONSTEXPR_TEST(cstddef, byte) {
  hs::byte value{0x0f};
  CHECK(hs::to_integer<int>(value) == 15);
  CHECK((value << 4) == hs::byte{0xf0});
  CHECK((value >> 2) == hs::byte{0x03});
  CHECK((value | hs::byte{0x30}) == hs::byte{0x3f});
  CHECK((value & hs::byte{0x05}) == hs::byte{0x05});
  CHECK((value ^ hs::byte{0xff}) == hs::byte{0xf0});
  CHECK(~value == hs::byte{0xf0});
  value <<= 1;
  CHECK(value == hs::byte{0x1e});
  value >>= 1;
  value |= hs::byte{0x80};
  CHECK(value == hs::byte{0x8f});
  value &= hs::byte{0x81};
  value ^= hs::byte{0x01};
  CHECK(value == hs::byte{0x80});
}

static_assert(offsetof(three, second) == alignof(int));

// Any object can be looked at as bytes. No constant can do that.
TEST(cstddef, looks_at_any_object) {
  const unsigned value = 0x01010101;
  CHECK(*reinterpret_cast<const hs::byte *>(&value) == hs::byte{1});
}
