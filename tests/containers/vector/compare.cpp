#include "check.hpp"

#include <headstart/compare.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

template <class C> constexpr void is_smaller(const C &small, const C &large) {
  CHECK(small != large);
  CHECK(!(small == large));
  CHECK(small < large);
  CHECK(small <= large);
  CHECK(large > small);
  CHECK(large >= small);
  CHECK(!(large < small));
  CHECK(!(large <= small));
  CHECK(!(small > large));
  CHECK(!(small >= large));
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  CHECK((small <=> large) < 0);
  CHECK((large <=> small) > 0);
  CHECK((small <=> small) == 0);
#endif
}

HEADSTART_CONSTEXPR20 void check_difference(hs::size_t length,
                                            hs::size_t place) {
  const hs::vector<int> small(length, 5);
  hs::vector<int> large = small;
  CHECK(small == large);
  CHECK(small <= large);
  CHECK(!(small < large));
  large[place] = 300; // Its lowest byte is larger, too, but not the next.
  is_smaller(small, large);
  if (place + 1 < length) {
    large[place + 1] = 0;
    is_smaller(small, large);
  }
}
// Of the same length, with the difference at the first element, in the middle
// and at the last one.
CONSTEXPR_20_TEST(vector, finds_the_difference) {
  for (const hs::size_t length : {1U, 2U, 7U, 8U, 9U, 40U}) {
    for (hs::size_t place = 0; place < length; ++place) {
      check_difference(length, place);
    }
  }
}

CONSTEXPR_20_TEST(vector, that_begins_like_another_is_smaller) {
  const hs::vector<int> none;
  const hs::vector<int> one{1};
  const hs::vector<int> two{1, 2};
  is_smaller(none, one);
  is_smaller(one, two);
  is_smaller(two, hs::vector<int>{2});
  CHECK(none == hs::vector<int>());
  is_smaller(hs::vector<hs::vector<int>>{{1, 2}, {3}},
             hs::vector<hs::vector<int>>{{1, 2}, {3, 0}});
}

namespace {
struct only_less {
  int value;
  friend constexpr bool operator==(const only_less &a, const only_less &b) {
    return a.value == b.value;
  }
  friend constexpr bool operator<(const only_less &a, const only_less &b) {
    return a.value < b.value;
  }
};
struct only_equal {
  int value;
  friend constexpr bool operator==(const only_equal &a, const only_equal &b) {
    return a.value == b.value;
  }
};
} // namespace

CONSTEXPR_20_TEST(vector, compares_what_its_elements_compare) {
  is_smaller(hs::vector<only_less>{{1}, {2}}, hs::vector<only_less>{{1}, {3}});
  CHECK(hs::vector<only_equal>{{1}} == hs::vector<only_equal>{{1}});
  CHECK(hs::vector<only_equal>{{1}} != hs::vector<only_equal>{{2}});
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  static_assert(hs::is_same_v<decltype(hs::vector<int>() <=> hs::vector<int>()),
                              std::strong_ordering>);
  static_assert(
      hs::is_same_v<decltype(hs::vector<double>() <=> hs::vector<double>()),
                    std::partial_ordering>);
  static_assert(hs::is_same_v<decltype(hs::vector<only_less>() <=>
                                       hs::vector<only_less>()),
                              std::weak_ordering>);
  static_assert(!hs::three_way_comparable<hs::vector<only_equal>>);
#endif
}
