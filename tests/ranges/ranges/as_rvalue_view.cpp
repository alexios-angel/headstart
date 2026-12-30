// The elements as temporaries.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "like_std.hpp"

#include <headstart/array.hpp>
#include <headstart/ranges.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;
namespace hr = headstart::ranges;
namespace views = hs::views;
using hs::same_as;
using hs::detail::level;

namespace {
/// It says when its value was taken away.
struct treasure {
  int value = 0;
  constexpr treasure() = default;
  constexpr treasure(int n) : value(n) {}
  constexpr treasure(const treasure &other) = default;
  constexpr treasure(treasure &&other) noexcept
      : value(hs::exchange(other.value, -1)) {}
  constexpr treasure &operator=(const treasure &) = default;
  constexpr treasure &operator=(treasure &&other) noexcept {
    value = hs::exchange(other.value, -1);
    return *this;
  }
};
constexpr auto twice = [](int n) { return n * 2; };
} // namespace

CONSTEXPR_TEST(ranges, as_rvalue_gives_the_values_away) {
  treasure chest[] = {1, 2, 3};
  int sum = 0;
  for (treasure mine : chest | views::as_rvalue) {
    sum = sum * 10 + mine.value;
  }
  CHECK_EQ(sum, 123);
  CHECK_EQ(chest[0].value, -1);
  CHECK_EQ(chest[2].value, -1);
}

CONSTEXPR_TEST(ranges, as_rvalue_works_with_iterators_of_each_kind) {
  int numbers[] = {1, 2, 3};
  kinds::each<level::input>([&](auto make) {
    const auto all = hr::subrange(make(numbers), make(numbers + 3));
    const auto read = all | views::as_rvalue;
    static_assert(same_as<hr::range_reference_t<decltype(read)>, int &&>);
    static_assert(hr::common_range<decltype(read)>);
    static_assert(hr::borrowed_range<decltype(read)>);
    CHECK(read.base().begin() == all.begin());
    int sum = 0;
    for (int &&n : read) {
      sum = sum * 10 + n;
    }
    CHECK_EQ(sum, 123);
  });
  auto some = views::as_rvalue(hs::array<int, 2>{4, 5});
  CHECK_EQ(some.size(), 2U);
  CHECK_EQ(hs::as_const(some).size(), 2U);
  static_assert(same_as<decltype(*some.begin()), int &&>);
  static_assert(same_as<decltype(*hs::as_const(some).begin()), const int &&>);
  auto open =
      views::counted(kinds::maker<hs::forward_iterator_tag>()(numbers), 2) |
      views::as_rvalue;
  static_assert(
      same_as<decltype(open.end()), hs::move_sentinel<hs::default_sentinel_t>>);
  CHECK_EQ(open.end() - open.begin(), 2);
}

namespace {
template <class R> using seen = decltype(hs::declval<R>() | views::as_rvalue);
using numbers = hs::array<int, 3>;
// What is made on the way is a temporary already.
using made = decltype(hs::declval<numbers &>() | views::transform(twice));
static_assert(same_as<seen<made>, made>);
static_assert(
    same_as<seen<numbers &>, hr::as_rvalue_view<hr::ref_view<numbers>>>);

#if HEADSTART_ASKS_STD && __cpp_lib_ranges_as_rvalue
static_assert(like_std::are_alike<
              hr::as_rvalue_view<hr::subrange<int *>>,
              std::ranges::as_rvalue_view<std::ranges::subrange<int *>>>());
#endif
} // namespace
