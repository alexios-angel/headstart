// apply, make_from_tuple and tuple_cat.
#include "check.hpp"

#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

namespace {
struct point {
  int x;
  int y;
  constexpr point(int a, int b) : x(a), y(b) {}
  constexpr int scaled(int by) const { return (x + y) * by; }
};
} // namespace

CONSTEXPR_TEST(tuple, apply_calls_with_all_parts) {
  auto sum = [](int a, int b, int c) { return a + 10 * b + 100 * c; };
  CHECK_EQ(hs::apply(sum, hs::make_tuple(1, 2, 3)), 321);
  CHECK_EQ(hs::apply(&point::scaled, hs::make_tuple(point(1, 2), 5)), 15);
  CHECK_EQ(hs::apply([] { return 4; }, hs::tuple<>()), 4);
}

CONSTEXPR_TEST(tuple, makes_objects_of_parts) {
  auto p = hs::make_from_tuple<point>(hs::make_pair(3, 4));
  CHECK_EQ(p.x, 3);
  CHECK_EQ(p.y, 4);
}

CONSTEXPR_TEST(tuple, cat_joins_any_number) {
  auto all = hs::tuple_cat(hs::make_tuple(1, 'a'), hs::tuple<>(),
                           hs::make_pair(2L, 3), hs::make_tuple(4));
  static_assert(
      hs::is_same_v<decltype(all), hs::tuple<int, char, long, int, int>>);
  CHECK(all == hs::make_tuple(1, 'a', 2L, 3, 4));
  CHECK(hs::tuple_cat() == hs::tuple<>());
}

CONSTEXPR_TEST(tuple, forwards_references) {
  int value = 1;
  auto refs = hs::forward_as_tuple(value, 2);
  static_assert(hs::is_same_v<decltype(refs), hs::tuple<int &, int &&>>);
  hs::get<0>(refs) = 5;
  CHECK_EQ(value, 5);
}

namespace {
struct pool {};
struct wants_pool {
  using allocator_type = pool;
  int from = 0;
  constexpr wants_pool() = default;
  constexpr wants_pool(int, const pool &) : from(1) {}
};
struct wants_pool_first {
  using allocator_type = pool;
  int from = 0;
  constexpr wants_pool_first() = default;
  constexpr wants_pool_first(hs::allocator_arg_t, const pool &, int)
      : from(2) {}
  constexpr explicit wants_pool_first(int) : from(3) {}
};
} // namespace

CONSTEXPR_TEST(tuple, parts_take_an_allocator) {
  hs::tuple<int, wants_pool_first> t(hs::allocator_arg, pool(), 1, 2);
  CHECK_EQ(hs::get<0>(t), 1);
  CHECK_EQ(hs::get<1>(t).from, 2);
}

namespace {
struct only_once {
  constexpr int operator()(int x) && { return x; }
  constexpr int operator()(int) & { return -1; }
};
} // namespace
CONSTEXPR_TEST(tuple, apply_passes_on_that_the_function_is_temporary) {
  CHECK_EQ(hs::apply(only_once(), hs::make_tuple(7)), 7);
  only_once kept;
  CHECK_EQ(hs::apply(kept, hs::make_tuple(7)), -1);
}

CONSTEXPR_TEST(tuple, a_part_is_found_by_its_type) {
  hs::tuple<int, long, char> parts(1, 2L, 'c');
  CHECK_EQ(hs::get<long>(parts), 2L);
  CHECK_EQ(hs::get<char>(hs::move(parts)), 'c');
  const hs::tuple<int, char> fixed(1, 'd');
  CHECK_EQ(hs::get<char>(fixed), 'd');
  CHECK_EQ(hs::get<char>(hs::move(fixed)), 'd');
}
