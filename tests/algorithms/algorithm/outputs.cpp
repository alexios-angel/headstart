// Writing to an iterator that is no place in memory. Many programs have one
// that is its own element, and forget to say that some functions are const.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/numeric.hpp>

namespace hs = headstart;

namespace {
/// Only counts what it gets, and adds it up.
struct tally {
  using iterator_category = hs::output_iterator_tag;
  using value_type = void;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = void;

  int count = 0;
  int sum = 0;

  constexpr tally() = default;
  constexpr tally(int many, int all) : count(many), sum(all) {}
  constexpr tally &operator*() { return *this; }
  constexpr tally &operator++() { return *this; }
  constexpr tally &operator++(int) { return *this; }
  constexpr tally &operator=(int number) {
    ++count;
    sum += number;
    return *this;
  }
  friend constexpr bool operator==(const tally &a, const tally &b) {
    return a.count == b.count && a.sum == b.sum;
  }
};

constexpr bool is_even(int x) { return x % 2 == 0; }
constexpr int twice(int x) { return 2 * x; }
constexpr int add(int a, int b) { return a + b; }
constexpr int five() { return 5; }
/// Gives the same number all the time.
struct no_random {
  using result_type = unsigned;
  static constexpr unsigned(min)() { return 0; }
  static constexpr unsigned(max)() { return ~0U; }
  constexpr unsigned operator()() { return 12345; }
};
} // namespace

CONSTEXPR_TEST(outputs, of_copies) {
  const int a[] = {1, 2, 3, 4};
  const int *const end = a + 4;
  CHECK(hs::copy(a, end, tally()) == tally(4, 10));
  CHECK(hs::copy_n(a, 3, tally()) == tally(3, 6));
  CHECK(hs::copy_if(a, end, tally(), is_even) == tally(2, 6));
  CHECK(hs::move(a, end, tally()) == tally(4, 10));
  CHECK(hs::transform(a, end, tally(), twice) == tally(4, 20));
  CHECK(hs::transform(a, end, a, tally(), add) == tally(4, 20));
  CHECK(hs::replace_copy(a, end, tally(), 2, 7) == tally(4, 15));
  CHECK(hs::replace_copy_if(a, end, tally(), is_even, 0) == tally(4, 4));
  CHECK(hs::remove_copy(a, end, tally(), 2) == tally(3, 8));
  CHECK(hs::remove_copy_if(a, end, tally(), is_even) == tally(2, 4));
  CHECK(hs::unique_copy(a, end, tally()) == tally(4, 10));
  CHECK(hs::reverse_copy(a, end, tally()) == tally(4, 10));
  CHECK(hs::rotate_copy(a, a + 1, end, tally()) == tally(4, 10));
  const auto both = hs::partition_copy(a, end, tally(), tally(), is_even);
  CHECK(both.first == tally(2, 6) && both.second == tally(2, 4));
  CHECK(hs::sample(a, end, tally(), 9, no_random()) == tally(4, 10));
  CHECK(hs::fill_n(tally(), 3, 5) == tally(3, 15));
  CHECK(hs::generate_n(tally(), 3, five) == tally(3, 15));
}

CONSTEXPR_TEST(outputs, of_two_ranges) {
  const int a[] = {1, 2, 3, 4};
  const int *const end = a + 4;
  const int *const half = a + 2;
  CHECK(hs::merge(a, end, a, half, tally()) == tally(6, 13));
  CHECK(hs::set_union(a, end, a, half, tally()) == tally(4, 10));
  CHECK(hs::set_intersection(a, end, a, half, tally()) == tally(2, 3));
  CHECK(hs::set_difference(a, end, a, half, tally()) == tally(2, 7));
  CHECK(hs::set_symmetric_difference(a, end, a, half, tally()) == tally(2, 7));
}

CONSTEXPR_TEST(outputs, of_sums) {
  const int a[] = {1, 2, 3, 4};
  const int *const end = a + 4;
  CHECK(hs::partial_sum(a, end, tally()) == tally(4, 20));
  CHECK(hs::adjacent_difference(a, end, tally()) == tally(4, 4));
  CHECK(hs::inclusive_scan(a, end, tally()) == tally(4, 20));
  CHECK(hs::exclusive_scan(a, end, tally(), 0) == tally(4, 10));
  CHECK(hs::transform_inclusive_scan(a, end, tally(), add, twice) ==
        tally(4, 40));
  CHECK(hs::transform_exclusive_scan(a, end, tally(), 0, add, twice) ==
        tally(4, 20));
}

#if HEADSTART_CONCEPTS
CONSTEXPR_TEST(outputs, of_ranges) {
  namespace ranges = hs::ranges;
  const int a[] = {1, 2, 3, 4};
  CHECK(ranges::copy(a, tally()).out == tally(4, 10));
  CHECK(ranges::copy_n(a, 3, tally()).out == tally(3, 6));
  CHECK(ranges::copy_if(a, tally(), is_even).out == tally(2, 6));
  CHECK(ranges::move(a, tally()).out == tally(4, 10));
  CHECK(ranges::transform(a, tally(), twice).out == tally(4, 20));
  CHECK(ranges::transform(a, a, tally(), add).out == tally(4, 20));
  CHECK(ranges::replace_copy(a, tally(), 2, 7).out == tally(4, 15));
  CHECK(ranges::replace_copy_if(a, tally(), is_even, 0).out == tally(4, 4));
  CHECK(ranges::remove_copy(a, tally(), 2).out == tally(3, 8));
  CHECK(ranges::remove_copy_if(a, tally(), is_even).out == tally(2, 4));
  CHECK(ranges::unique_copy(a, tally()).out == tally(4, 10));
  CHECK(ranges::reverse_copy(a, tally()).out == tally(4, 10));
  CHECK(ranges::rotate_copy(a, a + 1, tally()).out == tally(4, 10));
  CHECK(ranges::sample(a, tally(), 9, no_random()) == tally(4, 10));
  CHECK(ranges::fill_n(tally(), 3, 5) == tally(3, 15));
  CHECK(ranges::generate_n(tally(), 3, five) == tally(3, 15));
}
CONSTEXPR_TEST(outputs, of_two_ranges_with_concepts) {
  namespace ranges = hs::ranges;
  const int a[] = {1, 2, 3, 4};
  const int b[] = {1, 2};
  const auto [in, even, odd] =
      ranges::partition_copy(a, tally(), tally(), is_even);
  CHECK(in == a + 4 && even == tally(2, 6) && odd == tally(2, 4));
  CHECK(ranges::merge(a, b, tally()).out == tally(6, 13));
  CHECK(ranges::set_union(a, b, tally()).out == tally(4, 10));
  CHECK(ranges::set_intersection(a, b, tally()).out == tally(2, 3));
  CHECK(ranges::set_difference(a, b, tally()).out == tally(2, 7));
  CHECK(ranges::set_symmetric_difference(a, b, tally()).out == tally(2, 7));
}
#endif
