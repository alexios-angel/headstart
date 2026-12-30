// What the functions of a user may answer: anything that an `if` takes for a
// yes or a no. C++17 asks for no more, so an optional or a shared_ptr is one.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/memory.hpp>
#include <headstart/optional.hpp>

namespace hs = headstart;
using kinds::hint;
using kinds::holds;

namespace {
constexpr hint is_even(int x) { return {x % 2 == 0}; }
constexpr hint is_less(int a, int b) { return {a < b}; }
constexpr hint is_same(int a, int b) { return {a == b}; }
} // namespace

CONSTEXPR_TEST(algorithm, takes_an_optional_for_an_answer) {
  const int a[] = {1, 0, 3, 4};
  // Half of 0 is an answer, too: nobody asks whether that is 0.
  const auto half = [](int x) {
    return x % 2 == 0 ? hs::optional<int>(x / 2) : hs::nullopt;
  };
  CHECK(hs::find_if(a, a + 4, half) == a + 1);
  CHECK(hs::count_if(a, a + 4, half) == 2 && !hs::all_of(a, a + 4, half));
}

CONSTEXPR_20_TEST(algorithm, takes_a_shared_ptr_for_an_answer) {
  const hs::shared_ptr<int> number = hs::make_shared<int>(7);
  const hs::weak_ptr<int> links[] = {{}, number, {}, number};
  const auto owner = [](const hs::weak_ptr<int> &link) { return link.lock(); };
  CHECK(hs::find_if(links, links + 4, owner) == links + 1);
  CHECK(hs::any_of(links, links + 4, owner));
  CHECK(hs::count_if(links, links + 4, owner) == 2);
}

CONSTEXPR_TEST(algorithm, looks_for_what_an_if_takes) {
  const int a[] = {1, 3, 4, 4, 6, 7};
  const int *const end = a + 6;
  CHECK(hs::find_if(a, end, is_even) == a + 2);
  CHECK(hs::find_if_not(a, end, is_even) == a);
  CHECK(!hs::all_of(a, end, is_even) && !hs::none_of(a, end, is_even));
  CHECK(hs::any_of(a, end, is_even) && hs::count_if(a, end, is_even) == 3);
  CHECK(hs::adjacent_find(a, end, is_same) == a + 2);
  const int part[] = {4, 4};
  CHECK(hs::search(a, end, part, part + 2, is_same) == a + 2);
  CHECK(hs::find_end(a, end, part, part + 2, is_same) == a + 2);
  CHECK(hs::find_first_of(a, end, part, part + 2, is_same) == a + 2);
  CHECK(hs::search_n(a, end, 2, 4, is_same) == a + 2);
  CHECK(hs::equal(a, end, a, is_same) && hs::equal(a, end, a, end, is_same));
  CHECK(hs::mismatch(a, end, a, is_same).first == end);
  CHECK(hs::mismatch(a, end, a, end, is_same).second == end);
  CHECK(hs::is_permutation(a, end, a, is_same));
  CHECK(hs::is_permutation(a, end, a, end, is_same));
}

CONSTEXPR_TEST(algorithm, compares_with_what_an_if_takes) {
  const int a[] = {1, 3, 4, 4, 6, 7};
  const int *const end = a + 6;
  CHECK(hs::lower_bound(a, end, 4, is_less) == a + 2);
  CHECK(hs::upper_bound(a, end, 4, is_less) == a + 4);
  CHECK(hs::equal_range(a, end, 6, is_less).second == a + 5);
  CHECK(hs::binary_search(a, end, 7, is_less));
  CHECK(hs::lexicographical_compare(a, end, a + 1, end, is_less));
  CHECK(hs::includes(a, end, a + 1, a + 4, is_less));
  CHECK(hs::is_sorted(a, end, is_less) && !hs::is_heap(a, end, is_less));
  CHECK(hs::min_element(a, end, is_less) == a);
  CHECK(hs::max_element(a, end, is_less) == end - 1);
  CHECK(hs::minmax_element(a, end, is_less).second == end - 1);
  CHECK((hs::min)(3, 5, is_less) == 3 && (hs::max)(3, 5, is_less) == 5);
  CHECK((hs::min)({3, 5, 4}, is_less) == 3);
  CHECK((hs::max)({3, 5, 4}, is_less) == 5);
  CHECK(hs::minmax(5, 3, is_less).first == 3);
  CHECK(hs::minmax({5, 3, 4}, is_less).second == 5);
  CHECK(hs::clamp(9, 1, 5, is_less) == 5);
}

CONSTEXPR_TEST(algorithm, sorts_with_what_an_if_takes) {
  int a[] = {5, 2, 4, 1, 3, 6};
  int *const end = a + 6;
  hs::nth_element(a, a + 2, end, is_less);
  CHECK_EQ(a[2], 3);
  hs::partial_sort(a, a + 2, end, is_less);
  CHECK(a[0] == 1 && a[1] == 2);
  hs::sort(a, end, is_less);
  CHECK(holds(a, {1, 2, 3, 4, 5, 6}));
  CHECK(hs::next_permutation(a, end, is_less));
  CHECK(holds(a, {1, 2, 3, 4, 6, 5}));
  CHECK(hs::prev_permutation(a, end, is_less));
  hs::rotate(a, a + 3, end);
  hs::inplace_merge(a, a + 3, end, is_less);
  CHECK(holds(a, {1, 2, 3, 4, 5, 6}));
  hs::make_heap(a, end, is_less);
  hs::pop_heap(a, end, is_less);
  CHECK_EQ(a[5], 6);
  hs::push_heap(a, end, is_less);
  hs::sort_heap(a, end, is_less);
  hs::reverse(a, end);
  hs::stable_sort(a, end, is_less);
  CHECK(holds(a, {1, 2, 3, 4, 5, 6}));
}

CONSTEXPR_TEST(algorithm, changes_with_what_an_if_takes) {
  int a[] = {1, 2, 2, 3, 4, 4};
  int *const end = a + 6;
  int b[6] = {};
  int c[6] = {};
  CHECK(hs::copy_if(a, end, b, is_even) == b + 4);
  CHECK(hs::remove_copy_if(a, end, b, is_even) == b + 2);
  CHECK(hs::unique_copy(a, end, b, is_same) == b + 4);
  CHECK(hs::partition_copy(a, end, b, c, is_even).second == c + 2);
  hs::replace_copy_if(a, end, b, is_even, 0);
  CHECK(holds(b, {1, 0, 0, 3, 0, 0}));
  CHECK(hs::unique(a, end, is_same) == a + 4);
  CHECK(!hs::is_partitioned(a, a + 4, is_even));
  CHECK(hs::stable_partition(a, a + 4, is_even) == a + 2);
  CHECK(hs::partition_point(a, a + 4, is_even) == a + 2);
  CHECK(hs::partition(a, a + 4, is_even) == a + 2);
  hs::replace_if(a, a + 4, is_even, 7);
  CHECK(a[0] == 7 && a[1] == 7);
  CHECK(hs::remove_if(a, a + 2, is_even) == a + 2);
}

CONSTEXPR_TEST(algorithm, joins_with_what_an_if_takes) {
  const int a[] = {1, 2, 4};
  const int b[] = {2, 3};
  int to[5] = {};
  CHECK(hs::merge(a, a + 3, b, b + 2, to, is_less) == to + 5);
  CHECK(holds(to, {1, 2, 2, 3, 4}));
  CHECK(hs::set_union(a, a + 3, b, b + 2, to, is_less) == to + 4);
  CHECK(hs::set_difference(a, a + 3, b, b + 2, to, is_less) == to + 2);
  CHECK(hs::set_intersection(a, a + 3, b, b + 2, to, is_less) == to + 1);
  CHECK(hs::set_symmetric_difference(a, a + 3, b, b + 2, to, is_less) ==
        to + 3);
  CHECK(hs::partial_sort_copy(a, a + 3, to, to + 2, is_less) == to + 2);
}
