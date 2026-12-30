// What is left when an element can't be copied, or two can't be compared.
#include "../nodes.hpp"
#include "../trees.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
template <class C> C make_five() {
  C all;
  for (const int i : {3, 1, 4, 2, 5}) {
    all.emplace(i);
  }
  return all;
}
/// The numbers of the elements, as digits. Looks from both ends.
template <class C> int number_of(const C &all) {
  int number = 0;
  int back = 0;
  int power = 1;
  for (const fragile &one : all) {
    number = number * 10 + one.value;
  }
  for (auto at = all.rbegin(); at != all.rend(); ++at) {
    back += power * at->value;
    power *= 10;
  }
  CHECK_EQ(number, back);
  return number;
}
/// Lets something fail at each step, and sees that nothing has changed then.
/// Gives how often it failed.
template <class C, class Action> int leaves_all(Action action) {
  return fails_well(make_five<C>, action, [](const C &all, int living) {
    CHECK_EQ(number_of(all), 12345);
    CHECK_EQ(all.size(), 5U);
    CHECK_EQ(fragile::living, living);
  });
}
template <class C> void leaves_all_of_it() {
  CHECK(leaves_all<C>([](C &all) { all.emplace(6); }) > 1);
  CHECK(leaves_all<C>([](C &all) { all.insert(*all.begin()); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.insert(all.begin(), fragile(6)); }) > 1);
  CHECK(leaves_all<C>([](C &all) { all.erase(fragile(3)); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.extract(fragile(3)); }) > 0);
  CHECK(leaves_all<C>([](C &all) { static_cast<void>(all.count(3)); }) > 0);
  CHECK_EQ(leaves_all<C>([](C &all) { const C copy(all); }), 5);
  CHECK_EQ(leaves_all<C>([](C &all) {
             C other;
             other.emplace(7);
             other = all;
           }),
           5);
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(map, is_as_before_when_something_fails) {
  leaves_all_of_it<hs::set<fragile>>();
  leaves_all_of_it<hs::multiset<fragile>>();
}
TEST(map, stays_usable_when_something_fails) {
  using fragiles = hs::multiset<fragile>;
  const auto is_whole = [](const fragiles &all, int /*living*/) {
    static_cast<void>(number_of(all));
    CHECK_EQ(static_cast<int>(all.size()), fragile::living);
  };
  CHECK(fails_well(
            make_five<fragiles>,
            [](fragiles &all) {
              const fragile more[] = {0, 7, 3, 3};
              all.insert(more, more + 4);
            },
            is_whole) > 4);
  CHECK_EQ(fails_well(
               make_five<fragiles>,
               [](fragiles &all) {
                 erase_if(all, [](const fragile &one) { return one == 3; });
               },
               is_whole),
           5);
}
TEST(map, merges_without_a_loss) {
  using fragiles = hs::set<fragile>;
  fragiles other;
  const auto make = [&] {
    other.clear();
    for (const int i : {0, 3, 9}) {
      other.emplace(i);
    }
    return make_five<fragiles>();
  };
  const int failures = fails_well(
      make,
      [&](fragiles &all) {
        all.merge(other);
        CHECK_EQ(number_of(all), 123459);
        CHECK_EQ(number_of(other), 3);
        other.clear();
        all.clear();
      },
      [&](const fragiles &all, int living) {
        CHECK_EQ(all.size() + other.size(), 8U);
        CHECK_EQ(fragile::living, living);
        static_cast<void>(number_of(all));
        static_cast<void>(number_of(other));
        other.clear();
      });
  CHECK(failures > 2);
}
TEST(map, keeps_a_node_when_a_comparison_fails) {
  using fragiles = hs::set<fragile>;
  auto all = make_five<fragiles>();
  auto node = all.extract(all.begin());
  fragile::compares_left = 0;
  try {
    all.insert(hs::move(node));
  } catch (int) {
    CHECK_EQ(node.value().value, 1);
  }
  fragile::refill();
  CHECK_EQ(number_of(all), 2345);
  CHECK(all.insert(hs::move(node)).inserted);
  CHECK_EQ(number_of(all), 12345);
}

// A constructor that fails gives everything back.
TEST(map, that_cant_be_made_leaves_nothing) {
  const auto none = [] { return 0; };
  const auto nothing = [](int, int) {};
  CHECK(fails_well(
            none,
            [](int) {
              const fragile row[] = {2, 1, 3};
              const hs::set<fragile> all(row, row + 3);
              const hs::set<fragile> copy(all);
            },
            nothing) > 5);
}
#endif
