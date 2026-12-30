// What is left in a flat container when an element can't be copied, or when two
// can't be compared.
#include "../flats.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
namespace {
template <class Set> void is_as_before() {
  using T = typename Set::value_type;
  CHECK(leaves_all<Set>([](Set &all) { all.emplace(6); }) > 0);
  CHECK(leaves_all<Set>([](Set &all) { all.insert(*all.begin()); }) > 0);
  CHECK(leaves_all<Set>([](Set &all) { all.insert(all.begin(), T(6)); }) > 0);
  CHECK(leaves_all<Set>([](Set &all) { all.erase(T(3)); }) > 0);
  CHECK(leaves_all<Set>([](Set &all) { static_cast<void>(all.count(3)); }) > 0);
  CHECK_EQ(leaves_all<Set>([](Set &all) { const Set copy(all); }), 5);
}
/// Elements that can't be compared any more are of no use, so there are either
/// all of them or none.
template <class Set, class Action> int leaves_all_or_none(Action action) {
  return fails_well(make_five<Set>, action, [](const Set &all, int /*living*/) {
    const int left = number_of_all(all);
    CHECK(left == 12345 || left == 0);
    CHECK_EQ(static_cast<int>(all.size()), fragile::living);
  });
}
template <class Set> void is_as_before_or_empty() {
  using T = typename Set::value_type;
  CHECK(leaves_all_or_none<Set>([](Set &all) { all.emplace(0); }) > 5);
  CHECK(leaves_all_or_none<Set>([](Set &all) { all.erase(all.begin()); }) > 0);
  CHECK(leaves_all_or_none<Set>([](Set &all) {
          const T more[] = {7, 0, 6};
          all.insert(more, more + 3);
        }) > 5);
  CHECK(leaves_all_or_none<Set>([](Set &all) {
          const T more[] = {7, 0, 6, 9, 8, 7, 9, 6, 7, 8};
          all.insert(more, more + 10);
        }) > 20);
  CHECK(leaves_all_or_none<Set>([](Set &all) {
          Set other;
          other.emplace(7);
          other = all;
        }) > 0);
}
/// Takes elements away with a test that fails at one of them.
template <class C> bool fails_at(C &all, int key) {
  try {
    erase_if(all, [&](const auto &one) {
      return key_of(one) == key ? throw key : key_of(one) == 1;
    });
  } catch (int) {
    return true;
  }
  return false;
}
} // namespace
TEST(flat_set, is_as_before_when_something_fails) {
  is_as_before<hs::flat_set<careful>>();
  is_as_before<hs::flat_multiset<careful>>();
}
TEST(flat_set, is_as_before_or_empty_when_something_fails) {
  is_as_before_or_empty<hs::flat_set<fragile>>();
  is_as_before_or_empty<hs::flat_multiset<fragile>>();
}
TEST(flat_set, is_as_before_without_memory) {
  using row = hs::vector<int, numbered_allocator<int>>;
  hs::flat_set<int, hs::less<int>, row> all(
      row({1, 2, 3, 4, 5, 6}, numbered_allocator<int>(1)));
  is_as_before_without_memory(all, 1);
}
// At the last one, some elements have moved already.
TEST(flat_set, is_empty_when_a_test_fails) {
  with_each_flat([](auto &all) {
    using flat = hs::remove_cvref_t<decltype(all)>;
    for (const int key : {1, 2, 3, 4}) {
      all = {element<flat>(1), element<flat>(2), element<flat>(3),
             element<flat>(4)};
      CHECK(fails_at(all, key));
      CHECK_EQ(count_in_rows(all), 0);
    }
  });
}
TEST(flat_set, stays_usable_when_something_fails) {
  stays_usable_when_something_fails<hs::flat_multiset<careful>>();
  stays_usable_when_something_fails<hs::flat_multiset<fragile>>();
}
TEST(flat_set, is_empty_when_its_container_is_in_disorder) {
  stands_on_a_clumsy_one<hs::flat_set<int, hs::less<int>, clumsy>>();
}
TEST(flat_set, that_cant_be_made_leaves_nothing) {
  that_cant_be_made_leaves_nothing<hs::flat_set<fragile>>();
}
#endif
