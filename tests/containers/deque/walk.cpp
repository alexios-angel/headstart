// Iterators that go from one page to another.
#include "../pages.hpp"

#include <headstart/compare.hpp>

#include <iterator>

namespace hs = headstart;

using iterator = hs::deque<large>::iterator;
using const_iterator = hs::deque<large>::const_iterator;

CONSTEXPR_20_TEST(deque, steps_from_page_to_page) {
  hs::deque<large> all = numbers(1, 20);
  const auto &same = all;
  int number = 0;
  for (iterator at = all.begin(); at != all.end(); at++) {
    CHECK_EQ(at->value, ++number);
  }
  for (const_iterator at = same.end(); at != same.begin(); --number) {
    CHECK_EQ((--at)->value, number);
  }
  for (auto at = all.crbegin(); at != all.crend(); ++at) {
    CHECK_EQ(at->value, 20 - number);
    ++number;
  }
  const_iterator at = all.begin();
  CHECK_EQ((*at++).value, 1);
  CHECK_EQ((*at--).value, 2);
  CHECK(at == all.cbegin());
  CHECK(const_iterator() == const_iterator());
}
/// Compares two places in the numbers from 0 to 19, and goes from one to the
/// other.
static HEADSTART_CONSTEXPR20 void jumps(hs::deque<large> &all, int from,
                                        int to) {
  iterator a = all.begin() + from;
  const const_iterator b = to + all.cbegin();
  CHECK_EQ(b - a, to - from);
  CHECK(a + (to - from) == b);
  CHECK(b - (to - from) == a);
  CHECK((a < b) == (from < to));
  CHECK((b <= a) == (to <= from));
  CHECK((a > b) == (from > to));
  CHECK((b >= a) == (to >= from));
  CHECK((a != b) == (from != to));
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((a <=> b) == (from <=> to));
#endif
  if (to < 20) {
    CHECK_EQ(a[to - from].value, to);
  }
  a += to - from;
  CHECK(a == b);
  a -= to - from;
  CHECK(a - all.begin() == from);
}
CONSTEXPR_20_TEST(deque, jumps_between_pages) {
  hs::deque<large> all = numbers(0, 19);
  for (int from = 0; from <= 20; ++from) {
    for (int to = 0; to <= 20; to += 1 + from % 3) {
      jumps(all, from, to);
    }
  }
}
CONSTEXPR_20_TEST(deque, writes_through_an_iterator) {
  hs::deque<large> all = numbers(1, 3);
  *all.begin() = 4;
  *(all.rend() - 2) = 5;
  all.end()[-1].value = 6;
  CHECK(all == hs::deque<large>{4, 5, 6});
  static_assert(!hs::is_convertible_v<const_iterator, iterator>);
  static_assert(hs::is_same_v<decltype(*all.cbegin()), const large &>);
#if defined(__cpp_lib_ranges)
  static_assert(std::random_access_iterator<iterator>);
  static_assert(std::random_access_iterator<const_iterator>);
  static_assert(!std::contiguous_iterator<iterator>);
#endif
}
