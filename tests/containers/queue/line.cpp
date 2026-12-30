// What stack and queue have in common.
#include "../adaptors.hpp"

#include <headstart/queue.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(queue, is_made) { is_made<hs::queue>(); }
CONSTEXPR_TEST(queue, needs_little_of_a_container) {
  needs_little_of_a_container<hs::queue>();
}
CONSTEXPR_20_TEST(queue, is_made_with_an_allocator) {
  is_made_with_an_allocator<hs::queue>();
}
CONSTEXPR_20_TEST(queue, takes_elements) { takes_elements<hs::queue>(); }
CONSTEXPR_20_TEST(queue, compares_its_container) {
  compares_its_container<hs::queue>();
}
CONSTEXPR_20_TEST(queue, exchanges) { exchanges<hs::queue>(); }

CONSTEXPR_20_TEST(queue, finds_its_type) {
  const int row[] = {1, 2, 3};
  const hs::queue in_a_list(hs::list<int>{1, 2});
  static_assert(
      hs::is_same_v<decltype(in_a_list), const hs::queue<int, hs::list<int>>>);
  const hs::queue pointers(row, row + 3);
  static_assert(hs::is_same_v<decltype(pointers), const hs::queue<int>>);
  const hs::queue range(hs::from_range, row);
  static_assert(hs::is_same_v<decltype(range), const hs::queue<int>>);
  const hs::queue copy = range;
  static_assert(hs::is_same_v<decltype(copy), const hs::queue<int>>);
  CHECK_EQ(pointers.size() + range.size() + copy.size(), 9U);
  CHECK_EQ(in_a_list.size(), 2U);
}
CONSTEXPR_20_TEST(queue, finds_its_type_with_an_allocator) {
  const int row[] = {1, 2, 3};
  using alloc = booking_allocator<int>;
  using line = hs::queue<int, hs::deque<int, alloc>>;
  book seen;
  const alloc with(seen, 1);
  const hs::queue given(hs::deque<int, alloc>(with), with);
  static_assert(hs::is_same_v<decltype(given), const line>);
  const hs::queue other(given, with);
  static_assert(hs::is_same_v<decltype(other), const line>);
  const hs::queue more_pointers(row, row + 3, with);
  static_assert(hs::is_same_v<decltype(more_pointers), const line>);
  const hs::queue more_range(hs::from_range, row, with);
  static_assert(hs::is_same_v<decltype(more_range), const line>);
  CHECK_EQ(more_pointers.size() + more_range.size() + other.size(), 6U);
}
