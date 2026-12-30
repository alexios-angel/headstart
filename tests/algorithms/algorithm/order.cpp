// needs: c++20
// lexicographical_compare_three_way.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

#include <compare>

namespace hs = headstart;
using kinds::level;

CONSTEXPR_TEST(algorithm, orders_two_ranges_at_once) {
  kinds::each<level::input>([](auto in) {
    const int a[] = {1, 2, 3};
    const int b[] = {1, 2, 4, 0};
    const auto order = hs::lexicographical_compare_three_way(in(a), in(a + 3),
                                                             in(b), in(b + 4));
    static_assert(hs::is_same_v<decltype(order), const std::strong_ordering>);
    CHECK(order < 0);
    CHECK(hs::lexicographical_compare_three_way(in(a), in(a + 2), in(b),
                                                in(b + 2)) == 0);
    CHECK(hs::lexicographical_compare_three_way(in(a), in(a + 1), in(b),
                                                in(b + 2)) < 0);
    CHECK(hs::lexicographical_compare_three_way(in(a), in(a + 2), in(b),
                                                in(b + 1)) > 0);
    CHECK(hs::lexicographical_compare_three_way(in(b), in(b + 4), in(a),
                                                in(a + 3)) > 0);
    CHECK(hs::lexicographical_compare_three_way(in(a), in(a), in(b), in(b)) ==
          0);
  });
}

CONSTEXPR_TEST(algorithm, orders_two_ranges_with_a_function) {
  const int a[] = {10, 25};
  const int b[] = {11, 30};
  int asked = 0;
  const auto tens = [&asked](int x, int y) -> std::weak_ordering {
    ++asked;
    return x / 10 <=> y / 10;
  };
  const auto order =
      hs::lexicographical_compare_three_way(a, a + 2, b, b + 2, tens);
  static_assert(hs::is_same_v<decltype(order), const std::weak_ordering>);
  CHECK(order < 0);
  CHECK_EQ(asked, 2);
  CHECK(hs::lexicographical_compare_three_way(a, a + 1, b, b + 1, tens) == 0);
}

// At run time only, as GCC 10 and 11 refuse this comparison in a constant.
TEST(algorithm, orders_what_has_no_order) {
  const double nan[] = {__builtin_nan("")};
  const double one[] = {1.0};
  CHECK(hs::lexicographical_compare_three_way(nan, nan + 1, one, one + 1) ==
        std::partial_ordering::unordered);
}
