// So many elements from a place on.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>
#include <headstart/span.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
/// It becomes a number when somebody asks for one.
struct three {
  constexpr operator int() const { return 3; }
};
template <class It, class Count>
concept can_count = requires(It it, Count count) { views::counted(it, count); };
} // namespace

CONSTEXPR_TEST(ranges, counted_shows_so_many_elements) {
  int numbers[] = {1, 2, 3, 4, 5};
  kinds::each<level::input>([&](auto make) {
    int sum = 0;
    for (int &n : views::counted(make(numbers + 1), 3)) {
      sum = sum * 10 + n;
    }
    CHECK_EQ(sum, 234);
    CHECK(views::counted(make(numbers), 0).empty());
    CHECK_EQ(views::counted(make(numbers), three()).size(), 3U);
  });
}

CONSTEXPR_TEST(ranges, counted_takes_the_simplest_view) {
  int numbers[] = {1, 2, 3};
  static_assert(same_as<decltype(views::counted(numbers, 2)), hs::span<int>>);
  static_assert(
      same_as<decltype(views::counted(hs::declval<const int *&>(), 2)),
              hs::span<const int>>);
  using one_piece = kinds::walker<int, hs::contiguous_iterator_tag>;
  static_assert(
      same_as<decltype(views::counted(one_piece(), 2)), hs::span<int>>);
  using far = kinds::walker<int, hs::random_access_iterator_tag>;
  static_assert(
      same_as<decltype(views::counted(far(), 2)), hr::subrange<far, far>>);
  using once = kinds::walker<int, hs::input_iterator_tag>;
  static_assert(
      same_as<
          decltype(views::counted(once(), 2)),
          hr::subrange<hs::counted_iterator<once>, hs::default_sentinel_t>>);
  CHECK(views::counted(numbers, 2).data() == numbers);

  static_assert(can_count<int *, long> && can_count<int *, three>);
  static_assert(!can_count<int *, int *> && !can_count<int, int>);
}
