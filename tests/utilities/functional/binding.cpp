// Functions that are made of other functions.
#include "check.hpp"

#include <headstart/functional.hpp>

namespace hs = headstart;

namespace {
constexpr int digits(int a, int b, int c) { return 100 * a + 10 * b + c; }
struct counter {
  int count = 0;
  constexpr int add(int n) { return count += n; }
};
struct picky {
  constexpr int operator()() & { return 1; }
  constexpr int operator()() const & { return 2; }
  constexpr int operator()() && { return 3; }
  constexpr int operator()() const && { return 4; }
};
} // namespace

CONSTEXPR_TEST(functional, invoke_calls_members) {
  counter c;
  CHECK_EQ(hs::invoke(&counter::add, c, 3), 3);
  CHECK_EQ(hs::invoke(&counter::add, &c, 4), 7);
  CHECK_EQ(hs::invoke(&counter::count, hs::ref(c)), 7);
  CHECK_EQ(hs::invoke_r<long>(digits, 1, 2, 3), 123L);
  hs::invoke_r<void>(digits, 1, 2, 3);
  auto add = hs::mem_fn(&counter::add);
  CHECK_EQ(add(c, 1), 8);
}

CONSTEXPR_TEST(functional, front_and_back_are_bound) {
  CHECK_EQ(hs::bind_front(digits, 1, 2)(3), 123);
  CHECK_EQ(hs::bind_back(digits, 1, 2)(3), 312);
  CHECK_EQ(hs::bind_front<digits>(4)(5, 6), 456);
  CHECK_EQ(hs::bind_back<digits>(4)(5, 6), 564);
  int x = 1;
  auto change = hs::bind_front([](int &a, int b) { a += b; }, hs::ref(x));
  change(5);
  CHECK_EQ(x, 6);
}

CONSTEXPR_TEST(functional, wrappers_call_as_what_they_are) {
  auto f = hs::bind_front(picky());
  const auto g = f;
  CHECK_EQ(f(), 1);
  CHECK_EQ(g(), 2);
  CHECK_EQ(hs::move(f)(), 3);
  CHECK_EQ(hs::move(g)(), 4);
}

CONSTEXPR_TEST(functional, not_fn_turns_the_answer_round) {
  auto is_odd = [](int x) { return x % 2 != 0; };
  CHECK(hs::not_fn(is_odd)(4));
  CHECK(!hs::not_fn(is_odd)(5));
}

CONSTEXPR_TEST(functional, bind_puts_arguments_in_place) {
  using namespace hs::placeholders;
  CHECK_EQ(hs::bind(digits, _3, _1, _2)(1, 2, 3), 312);
  CHECK_EQ(hs::bind(digits, _1, _1, 7)(2, 9), 227);
  auto inner = hs::bind(hs::plus<>(), _1, 1);
  CHECK_EQ(hs::bind(digits, inner, _2, 0)(4, 6), 560);
  static_assert(
      hs::is_same_v<decltype(hs::bind<long>(digits, 1, 2, 3)()), long>);
  int x = 5;
  auto set = hs::bind([](int &a, int b) { a = b; }, hs::ref(x), _1);
  set(8);
  CHECK_EQ(x, 8);
  CHECK_EQ(hs::bind<long>(digits, 1, 2, 3)(), 123L);
}
static_assert(hs::is_placeholder_v<decltype(hs::placeholders::_4)> == 4);
