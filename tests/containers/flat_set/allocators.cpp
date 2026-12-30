// Flat sets whose elements are in the memory of an allocator with a number.
#include "../flats.hpp"

#include <headstart/inplace_vector.hpp>

namespace hs = headstart;

namespace {
using alloc = numbered_allocator<int>;
using row = hs::vector<int, alloc>;
/// The number of the allocator, and behind it the elements as three digits.
template <class Set> HEADSTART_CONSTEXPR20 long long seen_in(Set &&all) {
  const long long elements = digits(all);
  return elements +
         1000 * static_cast<Set &&>(all).extract().get_allocator().number;
}
} // namespace

// Each constructor also takes an allocator, behind all else.
CONSTEXPR_20_TEST(flat_set, takes_an_allocator) {
  using hs::sorted_unique;
  using set = hs::flat_set<int, hs::less<int>, row>;
  const alloc two(2);
  const int some[] = {1, 2, 4};
  const row keys({4, 1, 2}, alloc(1));
  const row sorted({1, 2, 4}, alloc(1));
  CHECK_EQ(seen_in(set(two)), 2000);
  CHECK_EQ(seen_in(set(some, some + 3, two)), 2124);
  CHECK_EQ(seen_in(set(sorted_unique, some, some + 3, two)), 2124);
  CHECK_EQ(seen_in(set(hs::from_range, some, two)), 2124);
  CHECK_EQ(seen_in(set({2, 4, 1}, two)), 2124);
  CHECK_EQ(seen_in(set(sorted_unique, {1, 2, 4}, two)), 2124);
  CHECK_EQ(seen_in(set(keys, two)), 2124);
  CHECK_EQ(seen_in(set(sorted_unique, sorted, two)), 2124);
  set given(keys, alloc(1));
  CHECK_EQ(seen_in(set(given, two)), 2124);
  CHECK_EQ(seen_in(set(static_cast<set &&>(given), two)), 2124);
  CHECK_EQ(digits(given), 0); // NOLINT(bugprone-use-after-move)
}
BY_VALUE_TEST(flat_set, keeps_the_allocator_of_a_container) {
  using set = hs::flat_set<int, hs::less<int>, row>;
  CHECK_EQ(seen_in(set(row({4, 1, 2}, alloc(1)))), 1124);
}
// Of 6, 2 and 3, a division by 5 leaves 1, 2 and 3.
CONSTEXPR_20_TEST(flat_set, takes_an_allocator_behind_a_comparison) {
  using hs::sorted_unique;
  using set = hs::flat_set<int, by_rest, row>;
  const by_rest less(5);
  const alloc two(2);
  const int some[] = {6, 2, 3};
  const row keys({3, 6, 2}, alloc(1));
  const row sorted({6, 2, 3}, alloc(1));
  CHECK_EQ(seen_in(set(less, two)), 2000);
  CHECK_EQ(seen_in(set(some, some + 3, less, two)), 2623);
  CHECK_EQ(seen_in(set(sorted_unique, some, some + 3, less, two)), 2623);
  CHECK_EQ(seen_in(set(hs::from_range, some, less, two)), 2623);
  CHECK_EQ(seen_in(set({3, 6, 2}, less, two)), 2623);
  CHECK_EQ(seen_in(set(sorted_unique, {6, 2, 3}, less, two)), 2623);
  CHECK_EQ(seen_in(set(keys, less, two)), 2623);
  CHECK_EQ(seen_in(set(sorted_unique, sorted, less, two)), 2623);
}

CONSTEXPR_20_TEST(flat_set, needs_a_container_that_takes_the_allocator) {
  using set = hs::flat_set<int, hs::less<int>, row>;
  using fixed = hs::flat_set<int, hs::less<int>, hs::inplace_vector<int, 8>>;
  static_assert(hs::uses_allocator_v<set, alloc>);
  static_assert(!hs::uses_allocator_v<hs::flat_set<int>, alloc>);
  static_assert(!hs::uses_allocator_v<fixed, alloc>);
  static_assert(hs::is_constructible_v<set, alloc>);
  static_assert(!hs::is_constructible_v<fixed, alloc>);
  static_assert(hs::is_constructible_v<set, const int *, const int *, alloc>);
  static_assert(
      !hs::is_constructible_v<fixed, const int *, const int *, alloc>);
  static_assert(hs::is_constructible_v<fixed, const int *, const int *>);
}
