// What is left when an element can't be copied or compared any more: whatever
// an algorithm made has ended, and nothing of the range has.
#include "containers/nodes.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/iterator.hpp>

#include <list>
#include <vector>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using row = std::vector<fragile>;

/// Lets an algorithm fail at each copy and each comparison. There are 40
/// elements in two parts, each of which is in order. The first one has `left`.
template <class Row, class Action> void ends_all(int left, Action action) {
  const auto make = [left] {
    Row all;
    for (int i = 0; i < 40; ++i) {
      all.emplace_back(i < left ? (3 * i) + 5 : 2 * (i - left));
    }
    return all;
  };
  const int failures = fails_well(make, action, [](const Row &all, int living) {
    CHECK_EQ(all.size(), 40U);
    CHECK_EQ(fragile::living, living);
  });
  CHECK(failures > 2);
}
bool is_even(const fragile &x) {
  fragile::use_up(fragile::compares_left);
  return x.value % 2 == 0;
}
bool is_less(const fragile &a, const fragile &b) { return a < b; }
bool is_more(const fragile &a, const fragile &b) { return b < a; }
} // namespace

// They only run, because an exception in a constant is an error.
TEST(throwing, while_sorting) {
  ends_all<row>(20, [](row &r) { hs::sort(r.begin(), r.end(), is_less); });
  ends_all<row>(40, [](row &r) { hs::sort(r.begin(), r.end(), is_more); });
  ends_all<row>(20, [](row &r) { hs::stable_sort(r.begin(), r.end()); });
  ends_all<row>(9,
                [](row &r) { hs::stable_sort(r.begin(), r.end(), is_more); });
  ends_all<row>(
      20, [](row &r) { hs::partial_sort(r.begin(), r.begin() + 9, r.end()); });
  ends_all<row>(
      20, [](row &r) { hs::nth_element(r.begin(), r.begin() + 9, r.end()); });
  ends_all<row>(20, [](row &r) {
    hs::make_heap(r.begin(), r.end());
    hs::sort_heap(r.begin(), r.end());
  });
}
TEST(throwing, while_merging) {
  for (const int left : {1, 3, 12, 20, 29, 37, 39}) {
    ends_all<row>(left, [left](row &r) {
      hs::inplace_merge(r.begin(), r.begin() + left, r.end());
    });
    ends_all<std::list<fragile>>(left, [left](auto &r) {
      hs::inplace_merge(r.begin(), hs::next(r.begin(), left), r.end());
    });
  }
}
TEST(throwing, while_splitting) {
  ends_all<row>(20, [](row &r) { hs::partition(r.begin(), r.end(), is_even); });
  ends_all<row>(
      20, [](row &r) { hs::stable_partition(r.begin(), r.end(), is_even); });
  ends_all<std::list<fragile>>(
      20, [](auto &r) { hs::stable_partition(r.begin(), r.end(), is_even); });
}
TEST(throwing, while_moving) {
  ends_all<row>(20,
                [](row &r) { hs::rotate(r.begin(), r.begin() + 13, r.end()); });
  ends_all<row>(20, [](row &r) { hs::reverse(r.begin(), r.end()); });
  ends_all<row>(20, [](row &r) {
    static_cast<void>(hs::remove_if(r.begin(), r.end(), is_even));
  });
  ends_all<std::list<fragile>>(
      20, [](auto &r) { hs::shift_right(r.begin(), r.end(), 7); });
}
#if HEADSTART_CONCEPTS
TEST(throwing, while_a_range_is_sorted) {
  ends_all<row>(20, [](row &r) { hs::ranges::sort(r, is_less); });
  ends_all<row>(20, [](row &r) { hs::ranges::stable_sort(r, is_less); });
  ends_all<row>(
      20, [](row &r) { hs::ranges::nth_element(r, r.begin() + 9, is_less); });
  ends_all<row>(29, [](row &r) {
    hs::ranges::inplace_merge(r, r.begin() + 29, is_less);
  });
  ends_all<row>(20, [](row &r) { hs::ranges::stable_partition(r, is_even); });
}
#endif
#endif
