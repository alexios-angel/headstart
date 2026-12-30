// Flat maps whose elements are in the memory of allocators with numbers.
#include "../flats.hpp"

#include <headstart/inplace_vector.hpp>
#include <headstart/memory.hpp>

namespace hs = headstart;

namespace {
using alloc = numbered_allocator<int>;
using row = hs::vector<int, alloc>;
/// The number of both allocators, and behind it the keys as two digits.
template <class Map> HEADSTART_CONSTEXPR20 long long seen_in(Map &&all) {
  const long long keys = digits(all);
  for (const auto &[key, value] : all) {
    CHECK_EQ(value, 10 * key);
  }
  const auto parts = static_cast<Map &&>(all).extract();
  const int number = parts.keys.get_allocator().number;
  CHECK_EQ(parts.values.get_allocator().number, number);
  return keys + 100 * number;
}
} // namespace

// Each constructor also takes an allocator, behind all else.
CONSTEXPR_20_TEST(flat_map, takes_an_allocator) {
  using hs::sorted_unique;
  using map = hs::flat_map<int, int, hs::less<int>, row, row>;
  using pair = hs::pair<int, int>;
  const alloc two(2);
  const pair some[] = {{1, 10}, {2, 20}};
  const row keys({2, 1}, alloc(1));
  const row values({20, 10}, alloc(1));
  const row sorted({1, 2}, alloc(1));
  const row their_values({10, 20}, alloc(1));
  CHECK_EQ(seen_in(map(two)), 200);
  CHECK_EQ(seen_in(map(some, some + 2, two)), 212);
  CHECK_EQ(seen_in(map(sorted_unique, some, some + 2, two)), 212);
  CHECK_EQ(seen_in(map(hs::from_range, some, two)), 212);
  CHECK_EQ(seen_in(map({{2, 20}, {1, 10}}, two)), 212);
  CHECK_EQ(seen_in(map(sorted_unique, {{1, 10}, {2, 20}}, two)), 212);
  CHECK_EQ(seen_in(map(keys, values, two)), 212);
  CHECK_EQ(seen_in(map(sorted_unique, sorted, their_values, two)), 212);
  map given(keys, values, alloc(1));
  CHECK_EQ(seen_in(map(given, two)), 212);
  CHECK_EQ(seen_in(map(static_cast<map &&>(given), two)), 212);
  CHECK_EQ(digits(given), 0); // NOLINT(bugprone-use-after-move)
}
BY_VALUE_TEST(flat_map, keeps_the_allocators_of_containers) {
  using map = hs::flat_map<int, int, hs::less<int>, row, row>;
  CHECK_EQ(seen_in(map(row({2, 1}, alloc(1)), row({20, 10}, alloc(1)))), 112);
}
// Of 6 and 2, a division by 5 leaves 1 and 2.
CONSTEXPR_20_TEST(flat_map, takes_an_allocator_behind_a_comparison) {
  using hs::sorted_unique;
  using map = hs::flat_map<int, int, by_rest, row, row>;
  using pair = hs::pair<int, int>;
  const by_rest less(5);
  const alloc two(2);
  const pair some[] = {{6, 60}, {2, 20}};
  const row keys({2, 6}, alloc(1));
  const row values({20, 60}, alloc(1));
  const row sorted({6, 2}, alloc(1));
  const row their_values({60, 20}, alloc(1));
  CHECK_EQ(seen_in(map(less, two)), 200);
  CHECK_EQ(seen_in(map(some, some + 2, less, two)), 262);
  CHECK_EQ(seen_in(map(sorted_unique, some, some + 2, less, two)), 262);
  CHECK_EQ(seen_in(map(hs::from_range, some, less, two)), 262);
  CHECK_EQ(seen_in(map({{2, 20}, {6, 60}}, less, two)), 262);
  CHECK_EQ(seen_in(map(sorted_unique, {{6, 60}, {2, 20}}, less, two)), 262);
  CHECK_EQ(seen_in(map(keys, values, less, two)), 262);
  CHECK_EQ(seen_in(map(sorted_unique, sorted, their_values, less, two)), 262);
}

// Both containers have to take the allocator.
CONSTEXPR_20_TEST(flat_map, needs_containers_that_take_the_allocator) {
  using fixed = hs::inplace_vector<int, 8>;
  using less = hs::less<int>;
  using map = hs::flat_map<int, int, less, row, row>;
  using mixed = hs::flat_map<int, int, less, row, fixed>;
  static_assert(hs::uses_allocator_v<map, alloc>);
  static_assert(!hs::uses_allocator_v<mixed, alloc>);
  static_assert(
      !hs::uses_allocator_v<hs::flat_map<int, int, less, fixed, row>, alloc>);
  static_assert(hs::is_constructible_v<map, alloc>);
  static_assert(!hs::is_constructible_v<mixed, alloc>);
  static_assert(hs::is_constructible_v<map, row, row, alloc>);
  static_assert(!hs::is_constructible_v<mixed, row, fixed, alloc>);
}

// Values that can only be moved get into the memory of another allocator, too.
CONSTEXPR_20_TEST(flat_map, moves_to_another_allocator) {
  using owner = hs::unique_ptr<int>;
  using keys = hs::vector<int, booking_allocator<int>>;
  using values = hs::vector<owner, booking_allocator<owner>>;
  using map = hs::flat_map<int, owner, hs::less<int>, keys, values>;
  book in;
  {
    map a(booking_allocator<int>(in, 1));
    a[1] = hs::make_unique<int>(10);
    a.try_emplace(2, hs::make_unique<int>(20));
    const int *const ten = a[1].get();
    map b(static_cast<map &&>(a), booking_allocator<int>(in, 2));
    CHECK(b[1].get() == ten);
    CHECK_EQ(*b[2], 20);
    CHECK_EQ(in.living[1], 0);
    map c(booking_allocator<int>(in, 3));
    c = static_cast<map &&>(b);
    CHECK(c[1].get() == ten);
    CHECK(b.empty()); // NOLINT(bugprone-use-after-move)
    CHECK_EQ(in.living[2], 0);
    CHECK_EQ(in.living[3], 4);
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
