// A value of one of several types: making it, asking for it and changing it.
#include "check.hpp"

#include <headstart/string_view.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>
#include <headstart/variant.hpp>

#if __has_include(<compare>)
#include <compare>
#endif

namespace hs = headstart;

namespace {
/// Knows how many of its kind are alive.
struct counted {
  int *alive;
  int value;
  HEADSTART_CONSTEXPR20 counted(int &all, int v) : alive(&all), value(v) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(const counted &other)
      : alive(other.alive), value(other.value) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(counted &&other) noexcept
      : alive(other.alive), value(other.value) {
    ++*alive;
    other.value = -1;
  }
  HEADSTART_CONSTEXPR20 counted &operator=(const counted &other) {
    value = other.value;
    return *this;
  }
  HEADSTART_CONSTEXPR20 counted &operator=(counted &&other) noexcept {
    value = other.value;
    other.value = -1;
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~counted() { --*alive; }
};
using number = hs::variant<int, char, double>;
using owner = hs::variant<int, counted>;

struct cannot_move {
  int value;
  constexpr explicit cannot_move(int v) : value(v) {}
  cannot_move(const cannot_move &) = delete;
};
struct no_default {
  int value;
  constexpr no_default(std::initializer_list<int> list)
      : value(static_cast<int>(list.size())) {}
};

template <hs::size_t I> struct one {
  hs::size_t value = I;
};
template <hs::size_t... I>
hs::variant<one<I>...> make_crowd(hs::index_sequence<I...>);
using crowd = decltype(make_crowd(hs::make_index_sequence<40>()));
template <hs::size_t I> constexpr bool finds() {
  const crowd v(hs::in_place_index<I>);
  return v.index() == I && hs::get<I>(v).value == I &&
         hs::visit([](const auto &x) { return x.value; }, v) == I;
}
} // namespace

static_assert(sizeof(hs::variant<bool, char>) == 2);
static_assert(sizeof(number) == sizeof(double) + alignof(double));
static_assert(hs::is_trivially_copyable_v<number>);
static_assert(hs::is_trivially_destructible_v<number>);
static_assert(!hs::is_trivially_copyable_v<owner>);
static_assert(hs::is_nothrow_move_constructible_v<owner>);
static_assert(!hs::is_copy_constructible_v<hs::variant<int, cannot_move>>);
static_assert(!hs::is_copy_assignable_v<hs::variant<const int>>);
static_assert(hs::is_copy_constructible_v<hs::variant<const int>>);
static_assert(!hs::is_default_constructible_v<hs::variant<no_default, int>>);
static_assert(!hs::is_constructible_v<hs::variant<int, int>, int>);
static_assert(!hs::is_constructible_v<hs::variant<char>, int>);
static_assert(hs::variant_size_v<const number> == 3);
static_assert(
    hs::is_same_v<hs::variant_alternative_t<1, const number>, const char>);

CONSTEXPR_TEST(variant, begins_with_its_first_type) {
  const number v;
  CHECK_EQ(v.index(), 0U);
  CHECK_EQ(hs::get<0>(v), 0);
  CHECK(!v.valueless_by_exception());
}

CONSTEXPR_TEST(variant, takes_the_type_that_loses_nothing) {
  using word = hs::variant<bool, hs::string_view, long>;
  CHECK_EQ(word("text").index(), 1U);
  CHECK_EQ(word(true).index(), 0U);
  CHECK_EQ(word(7).index(), 2U);
  CHECK_EQ((hs::variant<float, long>(1).index()), 1U);
}

CONSTEXPR_TEST(variant, gives_its_value) {
  number v = 'x';
  CHECK(hs::holds_alternative<char>(v) && !hs::holds_alternative<int>(v));
  CHECK_EQ(hs::get<char>(v), 'x');
  CHECK_EQ(hs::get<1>(static_cast<const number &>(v)), 'x');
  CHECK(hs::get_if<int>(&v) == nullptr);
  *hs::get_if<1>(&v) = 'y';
  CHECK_EQ(*hs::get_if<char>(static_cast<const number *>(&v)), 'y');
  CHECK_EQ(hs::get<char>(hs::move(v)), 'y');
  CHECK(hs::get_if<0>(static_cast<number *>(nullptr)) == nullptr);
}

CONSTEXPR_TEST(variant, changes_its_type) {
  number v = 5;
  v = 'c';
  CHECK_EQ(v.index(), 1U);
  v = 2.5;
  CHECK_EQ(hs::get<2>(v), 2.5);
  CHECK_EQ(v.emplace<0>(7), 7);
  CHECK_EQ(v.emplace<char>('d'), 'd');
  number w = v;
  CHECK(w == v);
  w = 3;
  CHECK(w != v && w < v && v > w && w <= v && v >= w);
  w.swap(v);
  CHECK_EQ(hs::get<int>(v), 3);
  CHECK_EQ(hs::get<char>(w), 'd');
  hs::swap(v, w);
  CHECK_EQ(v.index(), 1U);
}

CONSTEXPR_TEST(variant, makes_its_value_in_place) {
  const hs::variant<int, cannot_move> v(hs::in_place_type<cannot_move>, 4);
  CHECK_EQ(hs::get<1>(v).value, 4);
  const hs::variant<no_default, int> w(hs::in_place_index<0>, {1, 2, 3});
  CHECK_EQ(hs::get<0>(w).value, 3);
  hs::variant<int, no_default> x;
  CHECK_EQ(x.emplace<no_default>({1, 2}).value, 2);
  CHECK_EQ(x.emplace<1>({1}).value, 1);
}

CONSTEXPR_TEST(variant, has_room_for_many_types) {
  CHECK(finds<0>() && finds<15>() && finds<16>());
  CHECK(finds<31>() && finds<32>() && finds<39>());
}

CONSTEXPR_TEST(variant, compares_and_hashes) {
  CHECK(hs::monostate() == hs::monostate());
  CHECK(!(hs::monostate() < hs::monostate()));
  using maybe = hs::variant<hs::monostate, int>;
  CHECK(maybe() < maybe(0) && maybe() == maybe());
  const hs::hash<number> hash;
  CHECK_EQ(hash(number(4)), hash(number(4)));
  CHECK(hash(number(4)) != hash(number('\4')));
}

CONSTEXPR_20_TEST(variant, ends_every_value_once) {
  int alive = 0;
  {
    owner v;
    v.emplace<1>(alive, 3);
    CHECK_EQ(alive, 1);
    owner copy = v;
    CHECK_EQ(alive, 2);
    copy = 5;
    CHECK_EQ(alive, 1);
    copy = v;
    CHECK_EQ(alive, 2);
    owner moved = hs::move(v);
    CHECK_EQ(alive, 3);
    CHECK_EQ(hs::get<1>(moved).value, 3);
    CHECK_EQ(hs::get<1>(v).value, -1);
    v = hs::move(moved);
    CHECK_EQ(hs::get<1>(v).value, 3);
    moved = 1;
    moved.swap(v);
    CHECK(v.index() == 0 && hs::get<1>(moved).value == 3);
    CHECK_EQ(alive, 2);
    copy.swap(moved);
    v = hs::move(copy);
    CHECK_EQ(hs::get<1>(v).value, 3);
    v.emplace<counted>(alive, 8);
    CHECK_EQ(alive, 3);
  }
  CHECK_EQ(alive, 0);
}

#if HEADSTART_EXCEPTIONS
namespace {
// A variable, because Visual Studio warns of what follows a call that never
// returns.
volatile bool copies_fail = true;
struct breaks {
  breaks() = default;
  breaks(const breaks & /*other*/) {
    if (copies_fail) {
      throw 1;
    }
  }
  breaks &operator=(const breaks &) = default;
};
template <class E, class F> bool throws(F f) {
  try {
    f();
  } catch (const E &) {
    return true;
  }
  return false;
}
} // namespace

TEST(variant, has_no_value_after_a_failure) {
  hs::variant<int, breaks> v = 3;
  const breaks from;
  CHECK(throws<int>([&] { v.emplace<1>(from); }));
  CHECK(v.valueless_by_exception());
  CHECK_EQ(v.index(), hs::variant_npos);
  CHECK(throws<hs::bad_variant_access>([&] { hs::visit([](auto &) {}, v); }));
  CHECK(throws<hs::bad_variant_access>([&] { return hs::get<int>(v); }));
  CHECK(hs::get_if<0>(&v) == nullptr);
  const hs::variant<int, breaks> copy = v;
  CHECK(copy.valueless_by_exception());
  v = 4;
  CHECK_EQ(hs::get<0>(v), 4);
  v = copy;
  CHECK(v.valueless_by_exception());
  hs::variant<int, breaks> w = 5;
  w.swap(v);
  CHECK(w.valueless_by_exception() && hs::get<0>(v) == 5);
  w.swap(v);
  CHECK(v.valueless_by_exception() && hs::get<0>(w) == 5);
}
#endif

CONSTEXPR_TEST(variant, constant_that_ends_gives_its_value) {
  const hs::variant<int, char> v = 5;
  CHECK_EQ(hs::get<int>(hs::move(v)), 5);
  CHECK_EQ(hs::get<0>(hs::move(v)), 5);
}
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
CONSTEXPR_TEST(variant, has_a_three_way_order) {
  using choice = hs::variant<int, char>;
  CHECK((hs::monostate() <=> hs::monostate()) == 0);
  CHECK((choice(1) <=> choice(2)) < 0);
  CHECK((choice(5) <=> choice('a')) < 0);
  CHECK((choice('b') <=> choice('a')) > 0);
}
#endif
CONSTEXPR_20_TEST(variant, says_that_it_has_another_value) {
  const hs::bad_variant_access problem;
  const hs::exception &base = problem;
  CHECK_EQ(base.what()[0], 'h');
}
