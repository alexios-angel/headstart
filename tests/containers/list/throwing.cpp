// What is left when an element can't be copied or compared.
#include "../nodes.hpp"
#include "check.hpp"

#include <headstart/list.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using fragiles = hs::list<fragile>;

fragiles make_five() {
  fragiles all;
  for (const int i : {3, 1, 4, 1, 5}) {
    all.emplace_back(i);
  }
  return all;
}
/// The numbers of the elements, as digits.
int digits(const fragiles &all) {
  int number = 0;
  int back = 0;
  int power = 1;
  for (const fragile &one : all) {
    number = number * 10 + one.value;
  }
  for (auto it = all.rbegin(); it != all.rend(); ++it) {
    back += power * it->value;
    power *= 10;
  }
  CHECK_EQ(number, back);
  return number;
}
template <class Action> int leaves_all(Action action) {
  return fails_well(make_five, action, [](const fragiles &all, int living) {
    CHECK_EQ(digits(all), 31415);
    CHECK_EQ(all.size(), 5U);
    CHECK_EQ(fragile::living, living);
  });
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(list, is_as_before_when_a_copy_fails) {
  CHECK_EQ(leaves_all([](auto &all) { all.push_back(all.front()); }), 1);
  CHECK_EQ(leaves_all([](auto &all) { all.push_front(all.front()); }), 1);
  CHECK_EQ(
      leaves_all([](auto &all) { all.insert(++all.begin(), 3, all.front()); }),
      3);
  CHECK_EQ(leaves_all([](auto &all) {
             all.insert(++all.begin(), all.begin(), all.end());
           }),
           5);
  CHECK_EQ(leaves_all([](auto &all) { all.resize(9, all.front()); }), 4);
  CHECK_EQ(leaves_all([](auto &all) { all.append_range(all); }), 5);
}
TEST(list, is_as_before_when_a_comparison_fails) {
  CHECK(leaves_all([](auto &all) { all.sort(); }) > 4);
}

// Elements may have been taken away already, but none is lost.
TEST(list, stays_usable_when_a_comparison_fails) {
  const auto is_whole = [](const fragiles &all, int /*living*/) {
    static_cast<void>(digits(all));
    CHECK_EQ(static_cast<int>(all.size()), fragile::living);
  };
  CHECK_EQ(
      fails_well(make_five, [](auto &all) { all.remove(1); }, is_whole), 5);
  CHECK_EQ(fails_well(make_five, [](auto &all) { all.unique(); }, is_whole), 4);
}
TEST(list, merges_without_a_loss) {
  fragiles other;
  const auto make = [&] {
    other.clear();
    other.emplace_back(0);
    other.emplace_back(2);
    other.emplace_back(9);
    fragiles all;
    all.emplace_back(1);
    all.emplace_back(3);
    return all;
  };
  const int failures = fails_well(
      make,
      [&](auto &all) {
        all.merge(other);
        other.clear();
        all.clear();
      },
      [&](const fragiles &all, int living) {
        CHECK_EQ(all.size() + other.size(), 5U);
        CHECK_EQ(fragile::living, living);
        static_cast<void>(digits(all));
        static_cast<void>(digits(other));
        other.clear();
      });
  CHECK(failures > 2);
}

// A constructor that fails gives everything back.
TEST(list, that_cant_be_made_leaves_nothing) {
  const auto none = [] { return 0; };
  const auto nothing = [](int, int) {};
  CHECK_EQ(fails_well(
               none,
               [](int) {
                 const fragile row[] = {1, 2, 3};
                 const fragiles all(row, row + 3);
                 const fragiles copy(all);
               },
               nothing),
           6);
  CHECK_EQ(fails_well(
               none,
               [](int) {
                 const fragile one(1);
                 const fragiles all(4, one);
               },
               nothing),
           4);
}
#endif
