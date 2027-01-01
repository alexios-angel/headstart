// What a container finds with a comparison that is no order. That may be
// anything, but nothing that isn't there.
#include "check.hpp"

#include <headstart/flat_set.hpp>
#include <headstart/set.hpp>

namespace hs = headstart;

namespace {
/// Whether one of the numbers 0, 1 and 2 is less than another one. Each of the
/// nine answers is a bit, so there are 512 such comparisons.
struct some_answers {
  int bits;

  constexpr bool operator()(int a, int b) const {
    return ((bits >> (3 * a + b)) & 1) != 0;
  }
};
constexpr int less_or_equal = 0b100110111;

template <class All> HEADSTART_CONSTEXPR20 void finds_what_is_there(int bits) {
  All all{some_answers{bits}};
  for (const int number : {1, 2, 0, 1, 2, 1, 0}) {
    all.insert(number);
  }
  for (const int key : {0, 1, 2}) {
    const auto range = all.equal_range(key);
    int steps = 0;
    for (auto it = range.first; it != range.second && steps < 8; ++it) {
      ++steps;
    }
    CHECK(steps < 8);
    All rest = all;
    CHECK_EQ(static_cast<int>(rest.erase(key)), steps);
    CHECK_EQ(static_cast<int>(rest.size()), 7 - steps);
  }
}
} // namespace

CONSTEXPR_20_TEST(set, finds_nothing_else_with_less_or_equal) {
  finds_what_is_there<hs::multiset<int, some_answers>>(less_or_equal);
  finds_what_is_there<hs::flat_multiset<int, some_answers>>(less_or_equal);
}
// They only run, because 512 of them take long in a constant.
TEST(set, finds_nothing_else_with_any_comparison) {
  for (int bits = 0; bits < 512; ++bits) {
    finds_what_is_there<hs::multiset<int, some_answers>>(bits);
    finds_what_is_there<hs::flat_multiset<int, some_answers>>(bits);
  }
}
