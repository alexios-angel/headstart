// function keeps anything that can be called.
#include "check.hpp"

#include <headstart/functional.hpp>

namespace hs = headstart;

namespace {
constexpr int twice(int x) { return 2 * x; }
/// Counts how many of it are alive, and is no small object.
struct counted {
  int *alive;
  int filler[8] = {};
  constexpr explicit counted(int *a) : alive(a) { ++*alive; }
  constexpr counted(const counted &other) : alive(other.alive) { ++*alive; }
  HEADSTART_CONSTEXPR20 ~counted() { --*alive; }
  constexpr int operator()(int x) const { return x + *alive; }
};
} // namespace

#if __cplusplus >= 202002L
// A lambda without data needs no memory, so a constant can keep it.
constexpr hs::function<int(int)> no_data = [](int x) { return x + 1; };
CONSTEXPR_TEST(functional, constant_function) { CHECK_EQ(no_data(4), 5); }
#endif

namespace {
/// Too large to lie in a function itself.
struct lookup {
  long row[6];
  constexpr int operator()(int i) const { return static_cast<int>(row[i]); }
};
} // namespace

CONSTEXPR_20_TEST(functional, function_keeps_all_kinds) {
  hs::function<int(int)> f = twice;
  CHECK_EQ(f(4), 8);
  int by = 5;
  f = [by](int x) { return x + by; };
  CHECK_EQ(f(4), 9);
  f = [&by](int x) { return by = x; };
  CHECK_EQ(f(4), 4);
  CHECK_EQ(by, 4);
  f = lookup{{1, 2, 3, 4, 5, 6}};
  CHECK_EQ(f(5), 6);
  const hs::function<int(int)> copy = f;
  f = nullptr;
  CHECK(!f);
  CHECK(f == nullptr);
  CHECK_EQ(copy(4), 5);
}
// Visual Studio can't copy such a lambda in a constant, see
// docs/not-constexpr.md.
#if HEADSTART_MSVC
TEST(functional, function_keeps_a_lambda_with_an_array) {
#else
CONSTEXPR_20_TEST(functional, function_keeps_a_lambda_with_an_array) {
#endif
  long big[6] = {1, 2, 3, 4, 5, 6};
  hs::function<int(int)> f = [big](int i) { return static_cast<int>(big[i]); };
  CHECK_EQ(f(5), 6);
  const hs::function<int(int)> copy = f;
  f = nullptr;
  CHECK_EQ(copy(4), 5);
}

namespace {
struct handler {
  int before;
  hs::function<int(int)> act;
};
template <class F> HEADSTART_CONSTEXPR20 handler make_handler(F act) {
  return {1, hs::function<int(int)>(act)};
}
} // namespace

// In a constant, GCC gives what a function returns another address than its
// constructor saw.
CONSTEXPR_20_TEST(functional, function_is_returned_inside_of_another_object) {
  handler a = make_handler([](int number) { return number + 1; });
  CHECK_EQ(a.act(2), 3);
  a = make_handler([one = 1LL, two = 2LL, four = 4LL](int number) {
    return static_cast<int>(one + two + four) + number;
  });
  CHECK_EQ(a.act(2), 9);
}
CONSTEXPR_20_TEST(functional, function_ends_what_it_keeps) {
  int alive = 0;
  {
    hs::function<int(int)> a = counted(&alive);
    CHECK_EQ(alive, 1);
    hs::function<int(int)> b = a;
    CHECK_EQ(alive, 2);
    CHECK_EQ(b(10), 12);
    a = hs::move(b);
    CHECK_EQ(alive, 1);
    hs::function<int(int)> c = twice;
    swap(a, c);
    CHECK_EQ(a(1), 2);
    CHECK_EQ(c(1), 2);
    CHECK(c.target<counted>() != nullptr);
    CHECK(*a.target<int (*)(int)>() == twice);
  }
  CHECK_EQ(alive, 0);
}

// GCC 11 can't say in a constant that two different tables aren't the same.
#if HEADSTART_GCC == 11
TEST(functional, target_has_to_be_of_the_right_type) {
#else
CONSTEXPR_20_TEST(functional, target_has_to_be_of_the_right_type) {
#endif
  hs::function<int(int)> f = twice;
  CHECK(f.target<int (*)(int)>() != nullptr);
  CHECK(f.target<int (*const)(int)>() != nullptr);
  CHECK(f.target<counted>() == nullptr);
  f = nullptr;
  CHECK(f.target<int (*)(int)>() == nullptr);
}

CONSTEXPR_20_TEST(functional, function_of_nothing_is_empty) {
  int (*none)(int) = nullptr;
  CHECK(!hs::function<int(int)>(none));
  CHECK(!hs::function<long(int)>(hs::function<int(int)>()));
}

static_assert(!hs::is_constructible_v<hs::function<int(int)>, int>);
static_assert(!hs::is_constructible_v<hs::function<int(int *)>, int (*)(int)>);
static_assert(
    hs::is_same_v<decltype(hs::function(twice)), hs::function<int(int)>>);

#if HEADSTART_EXCEPTIONS
// Only C++26 can throw in a constant.
TEST(functional, empty_function_throws) {
  bool caught = false;
  try {
    hs::function<void()>()();
  } catch (const hs::bad_function_call &) {
    caught = true;
  }
  CHECK(caught);
}
#endif

CONSTEXPR_20_TEST(functional, function_can_be_given_to_itself) {
  int alive = 0;
  {
    hs::function<int(int)> f = counted(&alive);
    hs::function<int(int)> &same = f;
    f = same;
    CHECK_EQ(f(1), 2);
    f = hs::move(same);
    CHECK_EQ(f(1), 2);
    CHECK_EQ(alive, 1);
  }
  CHECK_EQ(alive, 0);
}

CONSTEXPR_20_TEST(functional, says_that_a_function_is_empty) {
  const hs::bad_function_call problem;
  const hs::exception &base = problem;
  CHECK_EQ(base.what()[0], 'h');
}
