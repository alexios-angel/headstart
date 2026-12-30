// Functions that go on with a value, and comparisons.
#include "check.hpp"

#include <headstart/optional.hpp>

namespace hs = headstart;

namespace {
constexpr hs::optional<int> half(int x) {
  if (x % 2 != 0) {
    return hs::nullopt;
  }
  return x / 2;
}
struct cannot_move {
  int value;
  constexpr explicit cannot_move(int v) : value(v) {}
  cannot_move(cannot_move &&) = delete;
};
} // namespace

CONSTEXPR_TEST(optional, and_then_goes_on_while_there_is_a_value) {
  const hs::optional<int> twelve = 12;
  CHECK_EQ(*twelve.and_then(half).and_then(half), 3);
  CHECK(!twelve.and_then(half).and_then(half).and_then(half));
}

CONSTEXPR_TEST(optional, transform_changes_the_value) {
  const hs::optional<int> three = 3;
  CHECK_EQ(*three.transform([](int x) { return x * 1.5; }), 4.5);
  CHECK_EQ(three.transform([](int x) { return cannot_move(x + 1); })->value, 4);
  CHECK(!hs::optional<int>().transform([](int x) { return x; }));
}

CONSTEXPR_TEST(optional, or_else_fills_the_gap) {
  const hs::optional<int> none;
  auto five = [] { return hs::optional<int>(5); };
  CHECK_EQ(*none.or_else(five), 5);
  CHECK_EQ(*hs::optional<int>(6).or_else(five), 6);
}

CONSTEXPR_TEST(optional, no_value_is_less_than_any) {
  const hs::optional<int> none;
  const hs::optional<int> one = 1;
  const hs::optional<long> two = 2;
  CHECK(none == hs::nullopt);
  CHECK(hs::nullopt != one);
  CHECK(none < one);
  CHECK(one > none);
  CHECK(one < two);
  CHECK(two >= one);
  CHECK(one <= two);
  CHECK(one != two);
  CHECK(none == hs::optional<long>());
  CHECK(one == 1);
  CHECK(1 == one);
  CHECK(none != 1);
  CHECK(none < 0);
  CHECK(0 > none);
  CHECK(!(one < 1));
  CHECK(hs::nullopt < one);
}

CONSTEXPR_TEST(optional, has_the_hash_of_its_value) {
  CHECK_EQ(hs::hash<hs::optional<int>>()(5), hs::hash<int>()(5));
  CHECK(hs::hash<hs::optional<int>>()(hs::nullopt) != 0);
}
static_assert(!__is_constructible(hs::hash<hs::optional<cannot_move>>));

CONSTEXPR_TEST(optional, a_reference_goes_on_too) {
  int x = 4;
  const hs::optional<int &> o = x;
  const auto next = [](int &value) { return hs::optional<int>(value + 1); };
  CHECK_EQ(*o.and_then(next), 5);
}
