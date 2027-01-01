#include "check.hpp"
#include "constant.hpp"
#include "say.hpp"

namespace {

// MSVC can't read a null pointer of these types in a constant, unless it's one.
constexpr void *nowhere = nullptr;
constexpr const void *nothing = nullptr;

int somewhere = 0;
template <bool IsNull> struct write_a_place {
  constexpr void operator()() const {
    const void *const place = IsNull ? nullptr : &somewhere;
    static_cast<void>(say::with("{}", place));
  }
};

} // namespace

CONSTEXPR_TEST(format, null_pointer) {
  CHECK_EQ(say::with("{} {:p} {:P}", nullptr, nullptr, nullptr), "0x0 0x0 0X0");
  CHECK_EQ(say::with("{} {:p}", nowhere, nothing), "0x0 0x0");
}
TEST(format, null_pointer_from_a_program) {
  void *const changeable = nullptr;
  const void *const pointer = nullptr;
  CHECK_EQ(hs::format("{} {:p}", changeable, pointer), "0x0 0x0");
}

CONSTEXPR_TEST(format, pointer_in_a_field) {
  CHECK_EQ(say::with("{:6}|{:<6}|{:^6}", nullptr, nullptr, nullptr),
           "   0x0|0x0   | 0x0  ");
  CHECK_EQ(say::with("{:06}", nullptr), "0x0000");
  CHECK_EQ(say::with("{:*>6}", nullptr), "***0x0");
}

// A constant doesn't know at which address something is.
CONSTEXPR_TEST(format, pointer_to_something_is_no_constant) {
  CHECK(is_constant<write_a_place<true>>(0));
  CHECK(!is_constant<write_a_place<false>>(0));
}
TEST(format, pointer_to_something) {
  int value = 0;
  const auto number = reinterpret_cast<hs::size_t>(&value);
  const void *const pointer = &value;
  void *const changeable = &value;
  CHECK_EQ(hs::format("{}", pointer), hs::format("{:#x}", number));
  CHECK_EQ(hs::format("{:p}", changeable), hs::format("{:#x}", number));
  CHECK_EQ(hs::format("{:P}", pointer), hs::format("{:#X}", number));
}
