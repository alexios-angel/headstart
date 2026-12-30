// Values that are found by their keys.
#include "../flats.hpp"

#include <headstart/memory.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(flat_map, index_makes_what_is_missing) {
  hs::flat_map<int, int> all;
  index_makes_what_is_missing(all);
}
CONSTEXPR_20_TEST(flat_map, is_the_value_of_another_map) {
  is_the_value_of_another_map<hs::flat_map<int, hs::flat_map<int, int>>>();
}
CONSTEXPR_20_TEST(flat_map, at_finds_what_is_there) {
  hs::flat_map<int, int> all;
  at_finds_what_is_there(all);
}
#if HEADSTART_EXCEPTIONS
// An exception in a constant is an error.
TEST(flat_map, at_throws_if_nothing_is_there) {
  at_throws_if_nothing_is_there<hs::flat_map<int, int>>();
}
#endif
CONSTEXPR_20_TEST(flat_map, insert_or_assign_does_one_of_both) {
  hs::flat_map<int, int> all;
  insert_or_assign_does_one_of_both(all);
}
CONSTEXPR_20_TEST(flat_map, makes_a_key_only_when_it_has_to) {
  hs::flat_map<label, int, smaller_number> all;
  makes_a_key_only_when_it_has_to(all);
}
CONSTEXPR_20_TEST(flat_map, adds_what_becomes_an_element) {
  hs::flat_map<long, long> all;
  adds_what_becomes_an_element(all);
}
CONSTEXPR_20_TEST(flat_map, finds_a_key_to_change_its_value) {
  finds_a_key_to_change_its_value<hs::flat_multimap<int, int>>();
}
CONSTEXPR_20_TEST(flat_map, puts_an_equal_key_near_the_hint) {
  puts_an_equal_key_near_the_hint<hs::flat_multimap<int, int>>();
}

CONSTEXPR_20_TEST(flat_map, try_emplace_keeps_what_it_does_not_need) {
  hs::flat_map<ticket, ticket> all;
  ticket key(1);
  ticket value(10);
  CHECK(all.try_emplace(static_cast<ticket &&>(key),
                        static_cast<ticket &&>(value))
            .second);
  CHECK_EQ(key.number, -1);
  CHECK_EQ(value.number, -1);
  key.number = 1;
  value.number = 20;
  const auto again = all.try_emplace(static_cast<ticket &&>(key),
                                     static_cast<ticket &&>(value));
  CHECK(!again.second);
  CHECK(again.first == all.begin());
  CHECK_EQ(key.number, 1);
  CHECK_EQ(value.number, 20);
  CHECK_EQ(again.first->second.number, 10);
  CHECK_EQ(all.try_emplace(all.begin(), ticket(0), 6)->second.number, 6);
  all.insert_or_assign(ticket(1), ticket(7));
  all.insert_or_assign(ticket(2), ticket(8));
  CHECK_EQ(all.at(ticket(0)).number, 6);
  CHECK_EQ(all.at(ticket(1)).number, 7);
  CHECK_EQ(all.at(ticket(2)).number, 8);
  CHECK_EQ(all.size(), 3U);
}
namespace {
template <class C, class Key>
using index_of = decltype(hs::declval<C &>()[hs::declval<Key>()]);
template <class C, class... Args>
using insert_of = decltype(hs::declval<C &>().insert(hs::declval<Args>()...));
template <class C, class... Args>
using emplace_of = decltype(hs::declval<C &>().emplace(hs::declval<Args>()...));
template <class C, class... Args>
using try_emplace_of =
    decltype(hs::declval<C &>().try_emplace(hs::declval<Args>()...));
template <class C, class... Args>
using insert_or_assign_of =
    decltype(hs::declval<C &>().insert_or_assign(hs::declval<Args>()...));
/// Whether a container has such a function for these arguments.
template <class, template <class...> class Of, class... Args>
constexpr bool has_one = false;
template <template <class...> class Of, class... Args>
constexpr bool has_one<hs::void_t<Of<Args...>>, Of, Args...> = true;
template <template <class...> class Of, class... Args>
constexpr bool has = has_one<void, Of, Args...>;
} // namespace
// A function is there only if it could do its work. A ticket is made of a
// number, but a number never becomes one, and nothing doesn't make one.
CONSTEXPR_20_TEST(flat_map, offers_only_what_it_can_do) {
  using map = hs::flat_map<int, ticket>;
  static_assert(has<index_of, hs::flat_map<int, int>, int>);
  static_assert(!has<index_of, map, int>);
  static_assert(has<try_emplace_of, map, int, int>);
  static_assert(!has<try_emplace_of, map, int>);
  static_assert(!has<try_emplace_of, map, int, int, int>);
  static_assert(has<emplace_of, map, int, ticket>);
  static_assert(!has<emplace_of, map, int>);
  static_assert(has<insert_or_assign_of, map, int, ticket>);
  static_assert(!has<insert_or_assign_of, map, int, int>);
}
// The comparison takes a label for a number, but no number is made of one.
CONSTEXPR_20_TEST(flat_map, makes_no_key_of_what_is_only_like_one) {
  using map = hs::flat_map<int, int, smaller_number>;
  static_assert(has<index_of, map, long>);
  static_assert(!has<index_of, map, label>);
  static_assert(!has<try_emplace_of, map, label, int>);
  static_assert(!has<insert_or_assign_of, map, label, int>);
  using set = hs::flat_set<int, smaller_number>;
  static_assert(has<insert_of, set, long>);
  static_assert(!has<insert_of, set, label>);
  static_assert(!has<insert_of, set, set::const_iterator, label>);
}
CONSTEXPR_20_TEST(flat_map, holds_what_only_moves) {
  hs::flat_map<int, hs::unique_ptr<int>> all;
  for (int i = 0; i < 6; ++i) {
    all[i * 5 % 6] = hs::make_unique<int>(i);
  }
  CHECK_EQ(all.erase(3), 1U);
  hs::flat_map<int, hs::unique_ptr<int>> other;
  other = static_cast<hs::flat_map<int, hs::unique_ptr<int>> &&>(all);
  for (const auto &[key, value] : other) {
    CHECK_EQ(*value * 5 % 6, key);
  }
  CHECK_EQ(other.size(), 5U);
}
// The new value is a copy of one that moves out of the way.
CONSTEXPR_20_TEST(flat_map, adds_a_copy_of_its_own) {
  using row = hs::vector<int>;
  hs::flat_map<row, row> all{{row{5}, row{1, 2}}};
  for (int i = 4; i > 0; --i) {
    all.try_emplace(row{i}, all.begin()->second);
    all.insert_or_assign(row{i, i}, all.at(row{5}));
    all.emplace(row{i, 0}, all.begin()->second);
  }
  CHECK_EQ(all.size(), 13U);
  for (const auto &[key, value] : all) {
    CHECK((value == row{1, 2}));
  }
  all[all.begin()->second] = row{3};
  CHECK((all.at(row{1, 2}) == row{3}));
}
