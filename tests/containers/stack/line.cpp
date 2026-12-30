// What stack and queue have in common.
#include "../adaptors.hpp"

#include <headstart/stack.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(stack, is_made) { is_made<hs::stack>(); }
CONSTEXPR_TEST(stack, needs_little_of_a_container) {
  needs_little_of_a_container<hs::stack>();
}
CONSTEXPR_20_TEST(stack, is_made_with_an_allocator) {
  is_made_with_an_allocator<hs::stack>();
}
CONSTEXPR_20_TEST(stack, takes_elements) { takes_elements<hs::stack>(); }
CONSTEXPR_20_TEST(stack, compares_its_container) {
  compares_its_container<hs::stack>();
}
CONSTEXPR_20_TEST(stack, exchanges) { exchanges<hs::stack>(); }

CONSTEXPR_20_TEST(stack, finds_its_type) {
  const int row[] = {1, 2, 3};
  const hs::stack in_a_list(hs::list<int>{1, 2});
  static_assert(
      hs::is_same_v<decltype(in_a_list), const hs::stack<int, hs::list<int>>>);
  const hs::stack pointers(row, row + 3);
  static_assert(hs::is_same_v<decltype(pointers), const hs::stack<int>>);
  const hs::stack range(hs::from_range, row);
  static_assert(hs::is_same_v<decltype(range), const hs::stack<int>>);
  const hs::stack copy = range;
  static_assert(hs::is_same_v<decltype(copy), const hs::stack<int>>);
  CHECK_EQ(pointers.size() + range.size() + copy.size(), 9U);
  CHECK_EQ(in_a_list.size(), 2U);
}
CONSTEXPR_20_TEST(stack, finds_its_type_with_an_allocator) {
  const int row[] = {1, 2, 3};
  using alloc = booking_allocator<int>;
  using line = hs::stack<int, hs::deque<int, alloc>>;
  book seen;
  const alloc with(seen, 1);
  const hs::stack given(hs::deque<int, alloc>(with), with);
  static_assert(hs::is_same_v<decltype(given), const line>);
  const hs::stack other(given, with);
  static_assert(hs::is_same_v<decltype(other), const line>);
  const hs::stack more_pointers(row, row + 3, with);
  static_assert(hs::is_same_v<decltype(more_pointers), const line>);
  const hs::stack more_range(hs::from_range, row, with);
  static_assert(hs::is_same_v<decltype(more_range), const line>);
  CHECK_EQ(more_pointers.size() + more_range.size() + other.size(), 6U);
}
