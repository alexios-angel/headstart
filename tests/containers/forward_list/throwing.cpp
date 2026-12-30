// What is left when an element can't be copied or compared.
#include "../nodes.hpp"
#include "check.hpp"

#include <headstart/forward_list.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using fragiles = hs::forward_list<fragile>;

fragiles make_five() {
  fragiles all;
  for (const int i : {5, 1, 4, 1, 3}) {
    all.emplace_front(i);
  }
  return all;
}
/// The numbers of the elements, as digits.
int digits(const fragiles &all) {
  int number = 0;
  for (const fragile &one : all) {
    number = number * 10 + one.value;
  }
  return number;
}
int count(const fragiles &all) {
  int number = 0;
  for (auto it = all.begin(); it != all.end(); ++it) {
    ++number;
  }
  return number;
}
template <class Action> int leaves_all(Action action) {
  return fails_well(make_five, action, [](const fragiles &all, int living) {
    CHECK_EQ(digits(all), 31415);
    CHECK_EQ(fragile::living, living);
  });
}
} // namespace

// They only run, because an exception in a constant is an error.
TEST(forward_list, is_as_before_when_a_copy_fails) {
  CHECK_EQ(leaves_all([](auto &all) { all.push_front(all.front()); }), 1);
  CHECK_EQ(leaves_all([](auto &all) {
             all.insert_after(all.begin(), 3, all.front());
           }),
           3);
  CHECK_EQ(leaves_all([](auto &all) {
             all.insert_after(all.begin(), all.begin(), all.end());
           }),
           5);
  CHECK_EQ(leaves_all([](auto &all) { all.resize(9, all.front()); }), 4);
  CHECK_EQ(leaves_all([](auto &all) { all.prepend_range(all); }), 5);
}

// The order may be another one or elements may be gone, but none is lost.
TEST(forward_list, stays_usable_when_a_comparison_fails) {
  const auto is_whole = [](const fragiles &all, int /*living*/) {
    CHECK_EQ(count(all), fragile::living);
  };
  const auto has_all = [](const fragiles &all, int living) {
    CHECK_EQ(count(all), 5);
    CHECK_EQ(fragile::living, living);
    int sum = 0;
    for (const fragile &one : all) {
      sum += one.value;
    }
    CHECK_EQ(sum, 14);
  };
  CHECK(fails_well(make_five, [](auto &all) { all.sort(); }, has_all) > 4);
  CHECK_EQ(
      fails_well(make_five, [](auto &all) { all.remove(1); }, is_whole), 5);
  CHECK_EQ(fails_well(make_five, [](auto &all) { all.unique(); }, is_whole), 4);
}
TEST(forward_list, merges_without_a_loss) {
  fragiles other;
  const auto make = [&] {
    other.clear();
    for (const int i : {9, 2, 0}) {
      other.emplace_front(i);
    }
    fragiles all;
    all.emplace_front(3);
    all.emplace_front(1);
    return all;
  };
  const int failures = fails_well(
      make,
      [&](auto &all) {
        all.merge(other);
        CHECK_EQ(digits(all), 1239);
        CHECK(other.empty());
        all.clear();
      },
      [&](const fragiles &all, int living) {
        CHECK_EQ(count(all) + count(other), 5);
        CHECK_EQ(fragile::living, living);
        other.clear();
      });
  CHECK(failures > 2);
}

// A constructor that fails gives everything back.
TEST(forward_list, that_cant_be_made_leaves_nothing) {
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
