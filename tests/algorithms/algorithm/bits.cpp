// A vector<bool> of std gives objects that stand for its bits, so none of its
// elements has an address, and a copy of one may still be the bit itself.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/numeric.hpp>

#include <algorithm>
#include <numeric>
#include <vector>

namespace hs = headstart;

namespace {
/// Calls the same algorithm of both libraries with bits chosen at random. They
/// have to give the same answer, and to leave the same bits.
template <class Ours, class Theirs> void same(Ours ours, Theirs theirs) {
  kinds::dice dice;
  for (int size = 0; size < 140; ++size) {
    std::vector<bool> a(static_cast<hs::size_t>(size));
    for (auto &&bit : a) {
      bit = dice.below(2) == 1;
    }
    std::vector<bool> b = a;
    CHECK(ours(a.begin(), a.begin() + size / 2, a.end()) ==
          theirs(b.begin(), b.begin() + size / 2, b.end()));
    CHECK(a == b);
  }
}
constexpr bool is_set(bool bit) { return bit; }
/// Says that a lambda may leave some of its parameters alone. Visual Studio
/// can't read an attribute in front of `auto` there.
template <class... T> void unused(const T &.../*all*/) {}
} // namespace

// An algorithm for the bits from a to z, with m in the middle.
#define SAME(...)                                                              \
  same(                                                                        \
      [](auto a, auto m, auto z) {                                             \
        unused(a, m, z);                                                       \
        namespace lib = headstart;                                             \
        return __VA_ARGS__;                                                    \
      },                                                                       \
      [](auto a, auto m, auto z) {                                             \
        unused(a, m, z);                                                       \
        namespace lib = std;                                                   \
        return __VA_ARGS__;                                                    \
      })

// All of this at run time only: std has no constexpr vector in C++17.
TEST(bits, are_found) {
  SAME(lib::count(a, z, true));
  SAME(lib::find(a, z, true) - a);
  SAME(lib::find_if_not(a, z, is_set) - a);
  SAME(lib::adjacent_find(a, z) - a);
  SAME(lib::search_n(a, z, 3, true) - a);
  SAME(lib::search(m, z, a, m) - a);
  SAME(lib::max_element(a, z) - a);
  SAME(lib::minmax_element(a, z).second - a);
  SAME(lib::equal(a, m, m));
  SAME(lib::mismatch(a, m, m).second - a);
  SAME(lib::lexicographical_compare(a, m, m, z));
  SAME(lib::is_permutation(a, m, m));
  SAME(lib::is_sorted(a, z));
  SAME(lib::accumulate(a, z, 0));
  SAME(lib::reduce(a, z, 0));
}
TEST(bits, are_put_in_order) {
  SAME((lib::sort(a, z), lib::lower_bound(a, z, true) - a));
  SAME((lib::stable_sort(a, z), 0));
  SAME((lib::partial_sort(a, m, z), lib::sort(m, z), 0));
  SAME((lib::nth_element(a, m, z), lib::sort(a, m), lib::sort(m, z), 0));
  SAME((lib::make_heap(a, z), lib::sort_heap(a, z), 0));
  SAME((lib::sort(a, m), lib::sort(m, z), lib::inplace_merge(a, m, z), 0));
  SAME(lib::partition(a, z, is_set) - a);
  SAME(lib::stable_partition(a, z, is_set) - a);
  SAME(lib::next_permutation(a, z));
  SAME(lib::prev_permutation(a, z));
}
TEST(bits, are_moved) {
  SAME((lib::reverse(a, z), 0));
  SAME(lib::rotate(a, m, z) - a);
  SAME(lib::swap_ranges(a, m, m) - a);
  SAME(lib::copy(m, z, a) - a);
  SAME(lib::copy_backward(a, m, z) - a);
  SAME(lib::move(m, z, a) - a);
  SAME((lib::fill(lib::remove(a, z, true), z, false), 0));
  SAME((lib::fill(lib::unique(a, z), z, false), 0));
}
TEST(bits, are_changed) {
  SAME((lib::fill(m, z, true), 0));
  SAME(lib::fill_n(a, m - a, true) - a);
  SAME((lib::replace(a, z, true, false), 0));
  SAME(lib::transform(a, z, a, [](bool bit) { return !bit; }) - a);
  SAME((lib::for_each(a, m, [](auto &&bit) { bit = !bit; }), 0));
  SAME((lib::generate(a, z, [n = 0]() mutable { return ++n % 3 == 0; }), 0));
}
