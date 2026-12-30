// The names are those of std, because the compiler knows them.
#include "check.hpp"

#include <headstart/new.hpp>

#include <new>
#include <type_traits>

namespace hs = headstart;

static_assert(std::is_same_v<hs::bad_alloc, std::bad_alloc>);
static_assert(hs::hardware_destructive_interference_size >= 64);

CONSTEXPR_TEST(new, launder) {
  int number = 3;
  CHECK_EQ(*hs::launder(&number), 3);
}
