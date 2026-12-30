// needs: c++20
#include "algorithms/range_kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
namespace ranges = headstart::ranges;
using kinds::amount;
using kinds::careful;

namespace {
/// Turns a result into one with other types, once as something that stays and
/// once as something that goes. Only the second one may take the value away.
template <class To, class From> constexpr bool turns(From from) {
  auto &[place, value] = from;
  const To copied = from;
  const auto &[same_place, same_value] = copied;
  if (value.is_moved || same_place != place || !(same_value == value)) {
    return false;
  }
  const careful before = value;
  const To moved = static_cast<From &&>(from);
  const auto &[last_place, last_value] = moved;
  return value.is_moved && last_place == place && last_value == before;
}
template <template <class, class> class Result> constexpr bool two_turn() {
  int a[] = {3, 1, 4};
  return turns<Result<const int *, careful>>(
      Result<int *, careful>{a + 1, careful(7)});
}
template <class From, class To>
constexpr bool is_kept_out =
    !hs::is_convertible_v<From, To> && !hs::is_convertible_v<const From &, To>;
} // namespace

CONSTEXPR_TEST(ranges_results, two_parts) {
  CHECK(two_turn<ranges::in_fun_result>());
  CHECK(two_turn<ranges::in_in_result>());
  CHECK(two_turn<ranges::in_out_result>());
  CHECK(two_turn<ranges::in_value_result>());
  CHECK(two_turn<ranges::out_value_result>());
  static_assert(is_kept_out<ranges::in_in_result<const int *, int *>,
                            ranges::in_in_result<int *, int *>>);
  static_assert(is_kept_out<ranges::in_in_result<int *, const int *>,
                            ranges::in_in_result<int *, int *>>);
}
CONSTEXPR_TEST(ranges_results, three_parts) {
  int a[] = {3, 1, 4};
  const ranges::in_in_out_result<int *, int *, careful> one{a, a + 1, 7};
  const ranges::in_in_out_result<const int *, const int *, careful> same = one;
  CHECK(same.in1 == a && same.in2 == a + 1 && same.out == careful(7));
  ranges::in_out_out_result<int *, careful, careful> other{a, 7, 8};
  const ranges::in_out_out_result<const int *, careful, careful> moved =
      static_cast<decltype(other) &&>(other);
  CHECK(moved.in == a && moved.out1 == careful(7) && moved.out2 == careful(8));
  CHECK(other.out1.is_moved && other.out2.is_moved);
  static_assert(is_kept_out<ranges::in_in_out_result<int *, int *, const int *>,
                            ranges::in_in_out_result<int *, int *, int *>>);
}
CONSTEXPR_TEST(ranges_results, the_same_type_twice_or_a_bool) {
  int a[] = {3, 1, 4};
  const ranges::min_max_result<int *> ends{a, a + 2};
  const ranges::min_max_result<const int *> seen = ends;
  CHECK(seen.min == a && seen.max == a + 2);
  ranges::min_max_result<amount> amounts{amount{1}, amount{4}};
  const ranges::min_max_result<int> numbers =
      static_cast<ranges::min_max_result<amount> &&>(amounts);
  CHECK(numbers.min == 1 && numbers.max == 4);
  const ranges::in_found_result<int *> found{a + 1, true};
  const ranges::in_found_result<const int *> same = found;
  CHECK(same.in == a + 1 && same.found);
  const ranges::in_found_result<const int *> end =
      ranges::in_found_result<int *>{a + 3, false};
  CHECK(end.in == a + 3 && !end.found);
  static_assert(is_kept_out<ranges::in_found_result<const int *>,
                            ranges::in_found_result<int *>>);
}
