// The containers that hold the elements of a flat set.
#include "../flats.hpp"

#include <headstart/deque.hpp>
#include <headstart/inplace_vector.hpp>

namespace hs = headstart;

namespace {
template <class Keys> HEADSTART_CONSTEXPR20 void holds_elements() {
  does_its_work<hs::flat_set<int, hs::less<int>, Keys>>();
  does_its_work<hs::flat_multiset<int, hs::less<int>, Keys>>();
}
} // namespace
CONSTEXPR_20_TEST(flat_set, is_in_a_deque) { holds_elements<hs::deque<int>>(); }
CONSTEXPR_20_TEST(flat_set, needs_no_memory) {
  using row = hs::inplace_vector<int, 20>;
  holds_elements<row>();
  leaves_nothing_behind<hs::flat_set<int, hs::less<int>, row>>();
}
CONSTEXPR_20_TEST(flat_set, needs_little_of_a_container) {
  holds_elements<plain<int>>();
}

// The container comes and goes as a whole, so its elements stay in their
// places.
BY_VALUE_TEST(flat_set, takes_and_gives_a_container) {
  hs::vector<int> given{3, 1, 3, 2};
  const int *const place = given.data();
  hs::flat_set<int> all(static_cast<hs::vector<int> &&>(given));
  CHECK_EQ(digits(all), 123);
  CHECK(first_key(all) == place);
  hs::vector<int> back = static_cast<hs::flat_set<int> &&>(all).extract();
  CHECK((back == hs::vector<int>{1, 2, 3}));
  CHECK(back.data() == place);
  CHECK_EQ(digits(all), 0); // NOLINT(bugprone-use-after-move)
  all.replace(static_cast<hs::vector<int> &&>(back));
  CHECK_EQ(digits(all), 123);
  CHECK(first_key(all) == place);
}
BY_VALUE_TEST(flat_set, sorts_what_it_is_given) {
  using row = hs::vector<int>;
  const row numbers{3, 1, 3, 2};
  CHECK_EQ(digits(hs::flat_set<int>(numbers)), 123);
  CHECK_EQ(digits(hs::flat_multiset<int>(numbers)), 1233);
  using down = hs::flat_multiset<int, hs::greater<int>>;
  CHECK_EQ(digits(down(numbers)), 3321);
  CHECK_EQ(digits(down(hs::sorted_equivalent, row{3, 3, 1})), 331);
  row many;
  for (int i = 0; i < 30; ++i) {
    many.push_back(i * 7 % 10);
  }
  CHECK_EQ(digits(hs::flat_set<int>(many)), 123456789);
}
// A container never becomes a set where nobody has asked for one.
CONSTEXPR_20_TEST(flat_set, has_to_be_asked_for) {
  using row = hs::vector<int>;
  using set = hs::flat_set<int>;
  static_assert(hs::is_constructible_v<set, row>);
  static_assert(!hs::is_convertible_v<row, set>);
  static_assert(!hs::is_convertible_v<hs::less<int>, set>);
  static_assert(!hs::is_convertible_v<hs::allocator<int>, set>);
  static_assert(!hs::is_constructible_v<set, int>);
  static_assert(hs::is_same_v<set::container_type, row>);
  static_assert(
      hs::is_same_v<decltype(*hs::declval<set &>().begin()), const int &>);
  static_assert(hs::is_same_v<set::reference, int &>);
}
