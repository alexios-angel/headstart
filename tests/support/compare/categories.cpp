// needs: c++20
// Which ordering several types have in common, and what can be compared.
#include "check.hpp"

#include <headstart/compare.hpp>

#include <compare>

namespace hs = headstart;

using strong = std::strong_ordering;
using weak = std::weak_ordering;
using partial = std::partial_ordering;

static_assert(hs::is_same_v<hs::common_comparison_category_t<>, strong>);
static_assert(
    hs::is_same_v<hs::common_comparison_category_t<strong, weak>, weak>);
static_assert(
    hs::is_same_v<hs::common_comparison_category_t<partial, weak>, partial>);
static_assert(
    hs::is_same_v<hs::common_comparison_category_t<strong, int>, void>);

static_assert(hs::three_way_comparable<int, strong>);
static_assert(hs::three_way_comparable<double>);
static_assert(!hs::three_way_comparable<double, weak>);
static_assert(hs::three_way_comparable_with<int, long>);
static_assert(hs::is_same_v<hs::compare_three_way_result_t<int>, strong>);
static_assert(
    hs::is_same_v<hs::compare_three_way_result_t<int, double>, partial>);

CONSTEXPR_TEST(compare, named_questions) {
  CHECK(hs::is_lt(1 <=> 2));
  CHECK(hs::is_lteq(1 <=> 2));
  CHECK(hs::is_gt(2 <=> 1));
  CHECK(hs::is_gteq(2 <=> 2));
  CHECK(hs::is_eq(2 <=> 2));
  CHECK(hs::is_neq(1 <=> 2));
  CHECK(hs::compare_three_way{}(1, 2L) < 0);
}
