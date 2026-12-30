#include "../nodes.hpp"
#include "check.hpp"

#include <headstart/compare.hpp>
#include <headstart/list.hpp>

namespace hs = headstart;

HEADSTART_CONSTEXPR20 void check_difference(hs::size_t length,
                                            hs::size_t place) {
  const hs::list<int> small(length, 5);
  hs::list<int> large = small;
  CHECK(small == large);
  CHECK(small <= large);
  CHECK(!(small < large));
  auto at = large.begin();
  for (; place > 0; --place) {
    ++at;
  }
  *at = 300;
  is_smaller(small, large);
  if (++at != large.end()) {
    *at = 0;
    is_smaller(small, large);
  }
}
// Of the same length, with the difference at the first element, in the middle
// and at the last one.
CONSTEXPR_20_TEST(list, finds_the_difference) {
  for (const hs::size_t length : {1U, 2U, 7U}) {
    for (hs::size_t place = 0; place < length; ++place) {
      check_difference(length, place);
    }
  }
}

CONSTEXPR_20_TEST(list, that_begins_like_another_is_smaller) {
  const hs::list<int> none;
  const hs::list<int> one{1};
  const hs::list<int> two{1, 2};
  is_smaller(none, one);
  is_smaller(one, two);
  is_smaller(two, hs::list<int>{2});
  CHECK(none == hs::list<int>());
  is_smaller(hs::list<hs::list<int>>{{1, 2}, {3}},
             hs::list<hs::list<int>>{{1, 2}, {3, 0}});
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  static_assert(hs::is_same_v<decltype(one <=> two), std::strong_ordering>);
  static_assert(
      hs::is_same_v<decltype(hs::list<double>() <=> hs::list<double>()),
                    std::partial_ordering>);
#endif
}
