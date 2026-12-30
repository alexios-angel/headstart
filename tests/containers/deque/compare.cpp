#include "../nodes.hpp"
#include "../pages.hpp"

#include <headstart/compare.hpp>

namespace hs = headstart;

HEADSTART_CONSTEXPR20 void check_difference(int length, int place) {
  const hs::deque<large> small = numbers(1, length);
  // On other places of its pages than the first one.
  hs::deque<large> large_one(static_cast<hs::size_t>(length), 0);
  large_one.assign(small.begin(), small.end());
  CHECK(small == large_one);
  CHECK(small <= large_one);
  CHECK(!(small < large_one));
  large_one[static_cast<hs::size_t>(place)] = 300;
  is_smaller(small, large_one);
  if (place + 1 < length) {
    large_one[static_cast<hs::size_t>(place) + 1] = 0;
    is_smaller(small, large_one);
  }
}
CONSTEXPR_20_TEST(deque, finds_the_difference) {
  for (const int length : {1, 2, 7, 8, 9, 20}) {
    for (int place = 0; place < length; ++place) {
      check_difference(length, place);
    }
  }
}

CONSTEXPR_20_TEST(deque, that_begins_like_another_is_smaller) {
  const hs::deque<int> none;
  const hs::deque<int> one{1};
  const hs::deque<int> two{1, 2};
  is_smaller(none, one);
  is_smaller(one, two);
  is_smaller(two, hs::deque<int>{2});
  CHECK(none == hs::deque<int>());
  is_smaller(hs::deque<hs::deque<int>>{{1, 2}, {3}},
             hs::deque<hs::deque<int>>{{1, 2}, {3, 0}});
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  static_assert(hs::is_same_v<decltype(one <=> two), std::strong_ordering>);
  static_assert(
      hs::is_same_v<decltype(hs::deque<double>() <=> hs::deque<double>()),
                    std::partial_ordering>);
#endif
}
