// Memory for a type that can't be made of nothing. At run time that needs
// nothing of std, in a constant it needs its <memory>.
#include <headstart/memory.hpp>

namespace {
struct never_empty {
  int value;
  constexpr explicit never_empty(int v) : value(v) {}
};
// Before <memory> is read. GoogleTest reads it, so this comes first.
int third_of_three() {
  headstart::allocator<never_empty> memory;
  never_empty *place = memory.allocate(3);
  const int value = headstart::construct_at(place + 2, 5)->value;
  memory.deallocate(place, 3);
  return value;
}
} // namespace

#include "check.hpp"

TEST(allocator, needs_nothing_of_std) { CHECK_EQ(third_of_three(), 5); }

#if HEADSTART_CONSTANT_MEMORY && __has_include(<memory>)
#include <memory>
namespace {
struct also_never_empty {
  int value;
  constexpr explicit also_never_empty(int v) : value(v) {}
};
} // namespace
CONSTEXPR_20_TEST(allocator, asks_std_in_a_constant) {
  headstart::allocator<also_never_empty> memory;
  also_never_empty *place = memory.allocate(3);
  CHECK_EQ(headstart::construct_at(place + 2, 5)->value, 5);
  memory.deallocate(place, 3);
}
#endif
