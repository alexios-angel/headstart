// Values and errors in one object.
#include "check.hpp"

#include <headstart/expected.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
enum class error { none, not_a_digit, too_large };
constexpr hs::expected<int, error> digit(char c) {
  if (c < '0' || c > '9') {
    return hs::unexpected(error::not_a_digit);
  }
  return c - '0';
}
/// Counts how many of it are alive.
struct counted {
  int *alive;
  int value;
  HEADSTART_CONSTEXPR20 counted(int *a, int v) noexcept : alive(a), value(v) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted(const counted &other) noexcept
      : alive(other.alive), value(other.value) {
    ++*alive;
  }
  HEADSTART_CONSTEXPR20 counted &operator=(const counted &other) noexcept {
    value = other.value;
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~counted() { --*alive; }
};
} // namespace

static_assert(hs::is_trivially_copyable_v<hs::expected<int, error>>);
static_assert(hs::is_trivially_copyable_v<hs::expected<void, error>>);
static_assert(!hs::is_trivially_copyable_v<hs::expected<counted, error>>);
static_assert(!hs::is_convertible_v<error, hs::expected<int, error>>);
static_assert(hs::is_same_v<decltype(hs::unexpected(5)), hs::unexpected<int>>);

CONSTEXPR_TEST(expected, has_a_value_or_an_error) {
  auto good = digit('7');
  CHECK(good.has_value());
  CHECK_EQ(*good, 7);
  CHECK_EQ(good.value(), 7);
  CHECK(good.error_or(error::none) == error::none);
  auto bad = digit('x');
  CHECK(!bad);
  CHECK(bad.error() == error::not_a_digit);
  CHECK_EQ(bad.value_or(1), 1);
  bad = 5;
  CHECK_EQ(*bad, 5);
  good = hs::unexpected(error::too_large);
  CHECK(good.error() == error::too_large);
  good.emplace(4);
  CHECK_EQ(*good, 4);
  good.swap(bad);
  CHECK_EQ(*good, 5);
}

CONSTEXPR_TEST(expected, void_has_only_errors) {
  hs::expected<void, int> e;
  CHECK(e.has_value());
  *e;
  e.value();
  e = hs::unexpected(5);
  CHECK_EQ(e.error(), 5);
  e.emplace();
  CHECK(e.has_value());
  hs::expected<void, int> other(hs::unexpect, 7);
  swap(e, other);
  CHECK_EQ(e.error(), 7);
  CHECK(other.has_value());
}

CONSTEXPR_TEST(expected, functions_go_on_with_the_value) {
  auto twice = [](int x) { return hs::expected<int, error>(2 * x); };
  auto fail = [](int) {
    return hs::expected<int, error>(hs::unexpect, error::too_large);
  };
  CHECK_EQ(*digit('4').and_then(twice), 8);
  CHECK(digit('4').and_then(fail).error() == error::too_large);
  CHECK(digit('x').and_then(twice).error() == error::not_a_digit);
  CHECK_EQ(*digit('4').transform([](int x) { return x + 0.5; }), 4.5);
  CHECK(digit('4').transform([](int) {}).has_value());
  CHECK_EQ(
      *digit('x').or_else([](error) { return hs::expected<int, error>(9); }),
      9);
  CHECK_EQ(digit('x')
               .transform_error([](error e) { return static_cast<int>(e); })
               .error(),
           1);
  const hs::expected<void, int> nothing;
  CHECK_EQ(*nothing.transform([] { return 3; }), 3);
  CHECK_EQ(
      nothing.and_then([] { return hs::expected<int, int>(hs::unexpect, 2); })
          .error(),
      2);
}

CONSTEXPR_TEST(expected, takes_other_types) {
  const hs::expected<int, char> a = 5;
  const hs::expected<long, int> b = a;
  CHECK_EQ(*b, 5L);
  const hs::expected<int, char> c = hs::unexpected('c');
  const hs::expected<long, int> d = c;
  CHECK_EQ(d.error(), 'c');
}

CONSTEXPR_TEST(expected, equal_if_both_sides_say_the_same) {
  const hs::expected<int, int> five = 5;
  const hs::expected<int, int> error_five(hs::unexpect, 5);
  CHECK(five == 5);
  CHECK(5 == five);
  CHECK(five != 6);
  CHECK(five != error_five);
  CHECK(error_five == hs::unexpected(5));
  CHECK(error_five != 5);
  CHECK(five == hs::expected<long, char>(5));
  CHECK(hs::expected<void, int>() == hs::expected<void, long>());
}

CONSTEXPR_20_TEST(expected, ends_what_it_holds) {
  int values = 0;
  int errors = 0;
  {
    using result = hs::expected<counted, counted>;
    result a(hs::in_place, &values, 1);
    result b(hs::unexpect, &errors, 2);
    CHECK_EQ(values, 1);
    CHECK_EQ(errors, 1);
    swap(a, b);
    CHECK_EQ(a.error().value, 2);
    CHECK_EQ(b->value, 1);
    CHECK_EQ(values, 1);
    CHECK_EQ(errors, 1);
    a = b;
    CHECK_EQ(values, 2);
    CHECK_EQ(errors, 0);
    b = hs::unexpected(counted(&errors, 3));
    CHECK_EQ(values, 1);
    CHECK_EQ(errors, 1);
    const result c = b;
    CHECK_EQ(c.error().value, 3);
    CHECK_EQ(errors, 2);
  }
  CHECK_EQ(values, 0);
  CHECK_EQ(errors, 0);
}

#if HEADSTART_EXCEPTIONS
namespace {
struct fragile {
  int value;
  explicit fragile(int v) : value(v) {}
  fragile(const fragile &other) : value(other.value) {
    if (value < 0) {
      throw value;
    }
  }
  fragile &operator=(const fragile &) = default;
};
} // namespace

// Only C++26 can throw in a constant.
TEST(expected, value_throws_the_error) {
  int caught = 0;
  try {
    hs::expected<int, int>(hs::unexpect, 5).value();
  } catch (const hs::bad_expected_access<int> &e) {
    caught = e.error();
  }
  CHECK_EQ(caught, 5);
}

TEST(expected, keeps_the_error_when_a_value_cannot_be_made) {
  hs::expected<fragile, int> e(hs::unexpect, 7);
  const fragile bad(-1);
  bool caught = false;
  try {
    e = bad;
  } catch (int) {
    caught = true;
  }
  CHECK(caught);
  CHECK(!e.has_value());
  CHECK_EQ(e.error(), 7);
}
#endif

namespace {
/// Is made of everything, which must not be asked of the expected around it.
struct takes_all {
  constexpr takes_all() = default;
  constexpr takes_all(const takes_all &) = default;
  constexpr takes_all &operator=(const takes_all &) = default;
  template <class T,
            hs::enable_if_t<!hs::is_same_v<takes_all, hs::decay_t<T>> &&
                                hs::is_copy_constructible_v<hs::decay_t<T>>,
                            int> = 0>
  constexpr takes_all(T &&) {}
};
/// Can be assigned from a temporary, but not made of one.
struct only_assigned {
  only_assigned() = default;
  only_assigned(only_assigned &&) = delete;
  only_assigned &operator=(only_assigned &&) = default;
};
struct not_compared {};
struct never_copied {
  constexpr never_copied() = default;
  constexpr never_copied(never_copied &&) = default;
};
/// An error that remembers how it was copied.
struct traveller {
  int copies = 0;
  int changing_copies = 0;
  constexpr traveller() = default;
  constexpr traveller(const traveller &other)
      : copies(other.copies + 1), changing_copies(other.changing_copies) {}
  constexpr traveller(traveller &other)
      : copies(other.copies), changing_copies(other.changing_copies + 1) {}
  constexpr traveller(traveller &&other) noexcept
      : copies(other.copies), changing_copies(other.changing_copies) {}
};

template <class A, class B, class = void>
inline constexpr bool compares = false;
template <class A, class B>
inline constexpr bool
    compares<A, B, hs::void_t<decltype(hs::declval<A>() == hs::declval<B>())>> =
        true;
template <class T, class F, class = void>
inline constexpr bool continues = false;
template <class T, class F>
inline constexpr bool continues<
    T, F, hs::void_t<decltype(hs::declval<T>().transform(hs::declval<F>()))>> =
    true;
} // namespace

static_assert(hs::is_copy_constructible_v<hs::expected<takes_all, int>>);
static_assert(hs::is_constructible_v<hs::expected<takes_all, int>, double>);
static_assert(!hs::is_move_assignable_v<hs::expected<only_assigned, int>>);
static_assert(!hs::is_move_assignable_v<hs::expected<void, only_assigned>>);
static_assert(compares<hs::expected<int, int>, hs::expected<long, char>>);
static_assert(compares<hs::expected<void, int>, hs::expected<void, char>>);
static_assert(!compares<hs::expected<int, int>, hs::expected<void, int>>);
static_assert(!compares<hs::expected<not_compared, int>,
                        hs::expected<not_compared, int>>);
static_assert(!compares<hs::expected<void, not_compared>,
                        hs::expected<void, not_compared>>);
static_assert(!compares<hs::expected<int, not_compared>, hs::unexpected<int>>);
static_assert(continues<hs::expected<int, int> &, int (*)(int)>);
static_assert(continues<hs::expected<int, never_copied>, int (*)(int)>);
static_assert(!continues<hs::expected<int, never_copied> &, int (*)(int)>);

// At run time only, as an error can't be thrown in a constant before C++26.
TEST(expected, throws_a_copy_or_moves) {
  hs::expected<int, traveller> bad(hs::unexpect);
  try {
    static_cast<void>(bad.value());
  } catch (const hs::bad_expected_access<traveller> &caught) {
    CHECK_EQ(caught.error().copies, 1);
    CHECK_EQ(caught.error().changing_copies, 0);
  }
  try {
    static_cast<void>(hs::move(bad).value());
  } catch (const hs::bad_expected_access<traveller> &caught) {
    CHECK_EQ(caught.error().copies, 0);
  }
}

CONSTEXPR_TEST(expected, changes_a_constant_value) {
  hs::expected<const int, error> e(4);
  CHECK_EQ(*e, 4);
  CHECK_EQ(e.emplace(5), 5);
  e = hs::unexpected(error::too_large);
  CHECK(!e.has_value());
}

CONSTEXPR_TEST(expected, error_in_its_box) {
  hs::unexpected<hs::pair<int, int>> a(hs::in_place, 1, 2);
  hs::unexpected<hs::pair<int, int>> b(hs::in_place, 3, 4);
  swap(a, b);
  CHECK_EQ(a.error().first, 3);
  a.swap(b);
  CHECK_EQ(a.error().first, 1);
  CHECK(a == a && !(a == b));
  const hs::unexpected<int> c(5);
  CHECK_EQ(hs::move(c).error(), 5);
  CHECK_EQ(hs::unexpected<int>(6).error(), 6);
}
CONSTEXPR_20_TEST(expected, exception_carries_the_error) {
  hs::bad_expected_access<int> problem(5);
  problem.error() = 6;
  const hs::bad_expected_access<int> &fixed = problem;
  CHECK_EQ(fixed.error(), 6);
  CHECK_EQ(hs::move(fixed).error(), 6);
  CHECK_EQ(hs::move(problem).error(), 6);
  const hs::exception &base = problem;
  CHECK_EQ(base.what()[0], 'h');
}
namespace {
struct sum {
  int of = 0;
  constexpr sum() = default;
  constexpr sum(std::initializer_list<int> values, int more) noexcept
      : of(more) {
    for (const int value : values) {
      of += value;
    }
  }
};
} // namespace
CONSTEXPR_TEST(expected, value_is_made_of_a_list) {
  hs::expected<sum, int> e(hs::unexpect, 1);
  CHECK_EQ(e.emplace({1, 2, 3}, 4).of, 10);
  hs::expected<int, char> from = 5;
  const hs::expected<long, int> to = hs::move(from);
  CHECK_EQ(*to, 5L);
}
