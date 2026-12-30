// A priority queue always gives the largest element.
#include "../adaptors.hpp"
#include "same.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/functional.hpp>
#include <headstart/queue.hpp>

#include <queue>

namespace hs = headstart;

CONSTEXPR_20_TEST(priority_queue, gives_the_largest_one_first) {
  hs::priority_queue<int> all;
  const int two = 2;
  all.push(two);
  all.push(3);
  all.emplace(1);
  CHECK_EQ(all.top(), 3);
  static_assert(hs::is_same_v<decltype(all.top()), const int &>);
  static_assert(hs::is_same_v<decltype(all.emplace(1)), void>);
  all.pop();
  CHECK_EQ(all.top(), 2);
  const int more[] = {5, 9, 7};
  all.push_range(more);
  CHECK_EQ(all.top(), 9);
  CHECK_EQ(all.size(), 5U);
}

CONSTEXPR_20_TEST(priority_queue, of_owners) {
  const auto less = [](const auto &a, const auto &b) { return *a < *b; };
  using owner = hs::unique_ptr<int>;
  hs::priority_queue<owner, hs::vector<owner>, decltype(less)> all(less);
  for (const int i : {3, 1, 4, 1, 5}) {
    all.push(hs::make_unique<int>(i));
  }
  all.emplace(new int(9));
  int digits = 0;
  while (!all.empty()) {
    digits = digits * 10 + *all.top();
    all.pop();
  }
  CHECK_EQ(digits, 954311);
}

namespace {
/// The standard names both members, so a class that inherits can use them.
struct with_a_way_out : hs::priority_queue<int> {
  HEADSTART_CONSTEXPR20 hs::vector<int> take_all() {
    hs::sort_heap(c.begin(), c.end(), comp);
    return static_cast<hs::vector<int> &&>(c);
  }
};
template <class T, class = void> inline constexpr bool is_comparable = false;
template <class T>
inline constexpr bool is_comparable<
    T, hs::void_t<decltype(hs::declval<T>() == hs::declval<T>())>> = true;
} // namespace

CONSTEXPR_20_TEST(priority_queue, shows_its_members_to_heirs) {
  with_a_way_out all;
  for (const int i : {3, 1, 2}) {
    all.push(i);
  }
  CHECK(all.take_all() == hs::vector<int>{1, 2, 3});
}

CONSTEXPR_20_TEST(priority_queue, exchanges_its_comparison_too) {
  using by = bool (*)(int, int);
  const by up = [](int a, int b) { return a < b; };
  const by down = [](int a, int b) { return b < a; };
  using line = hs::priority_queue<int, hs::vector<int>, by>;
  line largest(up, {1, 2, 3});
  line smallest(down, {4, 5});
  largest.swap(smallest);
  largest.push(6);
  CHECK_EQ(largest.top(), 4);
  swap(largest, smallest);
  largest.push(0);
  CHECK_EQ(largest.top(), 3);
  static_assert(noexcept(largest.swap(smallest)));
  static_assert(noexcept(swap(largest, smallest)));
  // Two queues with the same elements may keep them in another order.
  static_assert(!is_comparable<line>);
  static_assert(is_comparable<hs::queue<int>>);
}

namespace {
template <class Ours, class Theirs> same::u64 plays() {
  return same::rows<same::priority_queue_driver, Ours, Theirs>(3000);
}
} // namespace

// They only run, because std::priority_queue isn't constexpr in every version.
TEST(priority_queue, does_the_same_as_std) {
  CHECK_EQ((plays<hs::priority_queue<int>, std::priority_queue<int>>()), 3000U);
  using smallest = hs::priority_queue<int, hs::deque<int>, hs::greater<int>>;
  using theirs = std::priority_queue<int, std::deque<int>, std::greater<int>>;
  CHECK_EQ((plays<smallest, theirs>()), 3000U);
  CHECK_EQ((plays<hs::priority_queue<same::heavy>,
                  std::priority_queue<same::heavy>>()),
           3000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(priority_queue, does_the_same_while_compiling) {
  CHECK_EQ(
      (same::compiled_rows<same::priority_queue_driver, hs::priority_queue<int>,
                           std::priority_queue<int>>(
          std::make_index_sequence<20>{})),
      100);
}
#endif
