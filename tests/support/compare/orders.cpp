// needs: c++20
// The three orders, for numbers, floating point and types of one's own.
#include "check.hpp"

#include <headstart/compare.hpp>
#include <headstart/limits.hpp>
#include <headstart/type_traits.hpp>

#include <compare>

namespace hs = headstart;

namespace {
struct only_less {
  int value;
  constexpr bool operator==(const only_less &) const = default;
  constexpr bool operator<(const only_less &other) const {
    return value < other.value;
  }
};
struct has_own {
  friend constexpr hs::strong_ordering strong_order(has_own, has_own) {
    return hs::strong_ordering::greater;
  }
};
} // namespace

template <class T> constexpr void check_total_order() {
  constexpr T nan = hs::numeric_limits<T>::quiet_NaN();
  const T sorted[] = {-nan, T(-1.5), T(-0.0), T(0), T(1.5), nan};
  for (int i = 0; i < 6; ++i) {
    for (int j = 0; j < 6; ++j) {
      CHECK(hs::strong_order(sorted[i], sorted[j]) == (i <=> j));
    }
  }
}
CONSTEXPR_TEST(compare, floating_point_has_a_total_order) {
  check_total_order<float>();
  check_total_order<double>();
  check_total_order<long double>();
}

CONSTEXPR_TEST(compare, zeros_are_equivalent_in_the_weak_order) {
  CHECK(hs::weak_order(-0.0, 0.0) == 0);
  CHECK(hs::weak_order(1.0, 2.0) < 0);
  CHECK(hs::weak_order(hs::numeric_limits<double>::quiet_NaN(), 2.0) > 0);
}

// GCC 10 and 11 can't compare a NaN with `<` in a constant.
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 12
TEST(compare, nan_has_no_partial_order) {
#else
CONSTEXPR_TEST(compare, nan_has_no_partial_order) {
#endif
  CHECK(hs::partial_order(1.0, hs::numeric_limits<double>::quiet_NaN()) ==
        hs::partial_ordering::unordered);
}

CONSTEXPR_TEST(compare, own_order_comes_first) {
  CHECK(hs::strong_order(has_own{}, has_own{}) > 0);
  CHECK(hs::weak_order(has_own{}, has_own{}) > 0);
  CHECK(hs::partial_order(has_own{}, has_own{}) > 0);
}

CONSTEXPR_TEST(compare, fallback_uses_less) {
  CHECK(hs::compare_strong_order_fallback(only_less{1}, only_less{2}) < 0);
  CHECK(hs::compare_weak_order_fallback(only_less{2}, only_less{2}) == 0);
  CHECK(hs::compare_partial_order_fallback(only_less{3}, only_less{2}) > 0);
}

static_assert(!hs::is_invocable_v<decltype(hs::strong_order), int, long>);
static_assert(
    !hs::is_invocable_v<decltype(hs::strong_order), only_less, only_less>);

CONSTEXPR_TEST(compare, numbers_have_all_three_orders) {
  CHECK(hs::strong_order(1, 2) < 0);
  CHECK(hs::weak_order(2, 1) > 0);
  CHECK(hs::partial_order(1, 1) == 0);
}
