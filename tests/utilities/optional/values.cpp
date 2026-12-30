// Making, changing and reading an optional.
#include "check.hpp"

#include <headstart/optional.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
/// Counts how many of it are alive.
struct counted {
  int *alive;
  int value;
  HEADSTART_CONSTEXPR20 counted(int *a, int v) : alive(a), value(v) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(const counted &other)
      : alive(other.alive), value(other.value) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted &operator=(const counted &other) {
    value = other.value;
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~counted() { --*alive; }
};
struct only_moves {
  int value;
  constexpr explicit only_moves(int v) : value(v) {}
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
};
struct fixed {
  fixed() = default;
  fixed(const fixed &) = delete;
};
struct no_assignment {
  const int value;
};
} // namespace

static_assert(sizeof(hs::optional<int>) == 2 * sizeof(int));
static_assert(hs::is_trivially_copyable_v<hs::optional<int>>);
static_assert(hs::is_trivially_destructible_v<hs::optional<only_moves>>);
static_assert(!hs::is_trivially_copyable_v<hs::optional<counted>>);
static_assert(hs::is_copy_assignable_v<hs::optional<counted>>);
static_assert(!hs::is_copy_constructible_v<hs::optional<only_moves>>);
static_assert(hs::is_move_assignable_v<hs::optional<only_moves>>);
static_assert(!hs::is_move_constructible_v<hs::optional<fixed>>);
static_assert(hs::is_copy_constructible_v<hs::optional<no_assignment>>);
static_assert(!hs::is_copy_assignable_v<hs::optional<no_assignment>>);
static_assert(!hs::is_constructible_v<hs::optional<int>, const char *>);
static_assert(hs::is_same_v<decltype(hs::optional(5)), hs::optional<int>>);

CONSTEXPR_TEST(optional, begins_empty) {
  hs::optional<int> o;
  CHECK(!o);
  CHECK(!o.has_value());
  CHECK_EQ(o.value_or(7), 7);
  o = 5;
  CHECK(o.has_value());
  CHECK_EQ(*o, 5);
  CHECK_EQ(o.value(), 5);
  CHECK_EQ(o.value_or(7), 5);
  o = hs::nullopt;
  CHECK(!o);
  o.emplace(6) = 8;
  CHECK_EQ(*o, 8);
  o.reset();
  CHECK(!o);
}

CONSTEXPR_TEST(optional, takes_values_of_other_types) {
  hs::optional<long> a = 5;
  const hs::optional<int> b = 6;
  a = b;
  CHECK_EQ(*a, 6L);
  a = hs::optional<int>();
  CHECK(!a);
  const hs::optional<long> c = b;
  CHECK_EQ(*c, 6L);
  const hs::optional<hs::optional<int>> d = b;
  CHECK_EQ(**d, 6);
  hs::optional<int> e = {};
  CHECK(!e);
}

CONSTEXPR_TEST(optional, moves_what_cannot_be_copied) {
  hs::optional<only_moves> a(hs::in_place, 5);
  hs::optional<only_moves> b = hs::move(a);
  CHECK_EQ(b->value, 5);
  a = only_moves(6);
  b = hs::move(a);
  CHECK_EQ(hs::move(b).value().value, 6);
}

CONSTEXPR_20_TEST(optional, ends_its_value_once) {
  int alive = 0;
  {
    hs::optional<counted> a(hs::in_place, &alive, 1);
    hs::optional<counted> b = a;
    hs::optional<counted> c;
    CHECK_EQ(alive, 2);
    c = a;
    CHECK_EQ(alive, 3);
    b->value = 2;
    c = hs::move(b);
    CHECK_EQ(c->value, 2);
    CHECK_EQ(alive, 3);
    c.emplace(&alive, 4);
    CHECK_EQ(alive, 3);
    c.reset();
    CHECK_EQ(alive, 2);
    c.swap(a);
    CHECK_EQ(alive, 2);
    CHECK_EQ(c->value, 1);
    CHECK(!a);
    swap(b, c);
    CHECK_EQ(c->value, 2);
    b = hs::nullopt;
    CHECK_EQ(alive, 1);
  }
  CHECK_EQ(alive, 0);
}

CONSTEXPR_TEST(optional, is_a_range_of_one) {
  hs::optional<int> o = 5;
  int sum = 0;
  for (int &value : o) {
    sum += value;
  }
  o.reset();
  for (const int value : o) {
    sum += 100 * value;
  }
  CHECK_EQ(sum, 5);
}

CONSTEXPR_TEST(optional, can_refer_to_a_variable) {
  int x = 1;
  int y = 2;
  hs::optional<int &> o = x;
  *o = 5;
  CHECK_EQ(x, 5);
  o = y;
  *o = 6;
  CHECK_EQ(x, 5);
  CHECK_EQ(y, 6);
  o.reset();
  CHECK(!o.has_value());
  CHECK_EQ(o.value_or(9), 9);
}

#if HEADSTART_EXCEPTIONS
// Only C++26 can throw in a constant.
TEST(optional, value_throws_when_there_is_none) {
  const hs::optional<int> none;
  bool caught = false;
  try {
    static_cast<void>(none.value());
  } catch (const hs::bad_optional_access &) {
    caught = true;
  }
  CHECK(caught);
}
#endif
