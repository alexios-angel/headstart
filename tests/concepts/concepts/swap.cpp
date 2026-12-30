// needs: c++20
// ranges::swap uses the swap of a type, then moves, then goes into arrays.
#include "check.hpp"

#include <headstart/concepts.hpp>

namespace hs = headstart;

namespace {

struct own_swap {
  int value;
  friend constexpr void swap(own_swap &a, own_swap &b) noexcept {
    a.value = 7;
    b.value = 7;
  }
};

CONSTEXPR_TEST(concepts, swaps) {
  int a = 1;
  int b = 2;
  hs::ranges::swap(a, b);
  CHECK(a == 2 && b == 1);
  int left[2] = {1, 2};
  int right[2] = {3, 4};
  hs::ranges::swap(left, right);
  CHECK(left[0] == 3 && right[1] == 2);
  own_swap own{1};
  own_swap other{2};
  hs::ranges::swap(own, other);
  CHECK(own.value == 7 && other.value == 7);
}
static_assert(noexcept(hs::ranges::swap(hs::declval<int &>(),
                                        hs::declval<int &>())));

} // namespace
