// The order of errors with <=>.
// needs: c++20
#include "check.hpp"

#include <compare>
#include <headstart/system_error.hpp>

namespace hs = headstart;

#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
constexpr bool sorts_by_number() {
  const hs::error_code two(2, hs::generic_category());
  const hs::error_code three(3, hs::generic_category());
  const hs::error_condition four(4, hs::generic_category());
  return (two <=> three) == std::strong_ordering::less &&
         (three <=> two) == std::strong_ordering::greater &&
         (two <=> two) == std::strong_ordering::equal && two <= three &&
         three >= two && three > two &&
         (four <=> four) == std::strong_ordering::equal && four <= four;
}
CONSTEXPR_TEST(error_code, has_a_three_way_order) { CHECK(sorts_by_number()); }

TEST(error_category, has_a_three_way_order) {
  const hs::error_category &a = hs::generic_category();
  const hs::error_category &b = hs::system_category();
  CHECK((a <=> a) == std::strong_ordering::equal);
  CHECK(((a <=> b) == std::strong_ordering::less) == (a < b));
}
#endif
