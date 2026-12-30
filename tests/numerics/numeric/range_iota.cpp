// needs: c++23
#include "algorithms/range_kinds.hpp"

#include <headstart/numeric.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using hs::detail::level;
using kinds::holds;
using kinds::place;
using kinds::sink;
using kinds::stop;

CONSTEXPR_TEST(ranges_iota, numbers) {
  int a[4] = {};
  kinds::each_range<level::forward>(a, [&](auto &&r) {
    ranges::fill(a, 0);
    const auto [out, value] = ranges::iota(r, 7);
    CHECK(place(out) == a + 4 && value == 11 && holds(a, {7, 8, 9, 10}));
  });
  // A place that can only be written to, and a value of another type.
  const auto [out, value] =
      ranges::iota(sink<int>(a), stop<int>{a + 2}, short{1});
  CHECK(place(out) == a + 2 && value == 3 && holds(a, {1, 2, 9, 10}));
  CHECK(ranges::iota(a, a, 5).value == 5 && a[0] == 1);
  static_assert(hs::is_same_v<decltype(ranges::iota(kinds::gone{}, 1L)),
                              ranges::iota_result<ranges::dangling, long>>);
}
CONSTEXPR_TEST(ranges_iota, values_that_only_go_up) {
  // An iterator is such a value, too.
  const char text[] = "abc";
  const char *places[3] = {};
  CHECK(ranges::iota(places, text + 0).value == text + 3);
  CHECK(places[0] == text && places[2] == text + 2);
}
