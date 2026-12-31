// The iterators of a product need no other header for their comparisons.
// needs: c++20
#include "check.hpp"

#include <headstart/ranges.hpp>

namespace views = headstart::views;

CONSTEXPR_TEST(ranges, cartesian_product_alone) {
  const int tens[] = {10, 20};
  const int ones[] = {1, 2, 3};
  const auto all = views::cartesian_product(tens, ones);
  int sum = 0;
  for (const auto [ten, one] : all) {
    sum += ten + one;
  }
  CHECK_EQ(sum, 102);
  CHECK(all.begin() == all.begin());
  CHECK(all.begin() != all.begin() + 1);
  CHECK(all.begin() + 2 < all.begin() + 3);
  CHECK(!(all.begin() + 3 < all.begin() + 2));
}
