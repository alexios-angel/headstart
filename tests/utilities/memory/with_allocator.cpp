// Objects that are made with an allocator, whether they want one or not.
#include "check.hpp"

#include <headstart/memory.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>
#include <memory> // memory in a constant for a type that wants arguments

namespace hs = headstart;

namespace {
/// Stands for an allocator. Only its number counts.
struct source {
  using value_type = int;
  int number;
};

struct plain {
  int value;
  constexpr explicit plain(int v = 0) : value(v) {}
};
/// Takes the allocator in front of the other arguments.
struct first_taker {
  using allocator_type = source;
  int value;
  int from = 0;
  constexpr explicit first_taker(int v = 0) : value(v) {}
  constexpr first_taker(hs::allocator_arg_t, const source &s, int v = 0)
      : value(v), from(s.number) {}
  constexpr first_taker(hs::allocator_arg_t, const source &s,
                        const first_taker &other)
      : value(other.value), from(s.number) {}
};
/// Takes it behind them, and can't be moved.
struct last_taker {
  using allocator_type = source;
  int value;
  int from;
  constexpr explicit last_taker(const source &s) : value(0), from(s.number) {}
  constexpr last_taker(int v, const source &s) : value(v), from(s.number) {}
  last_taker(const last_taker &) = delete;
  last_taker &operator=(const last_taker &) = delete;
};
/// Isn't a pair, but can become one.
struct almost_a_pair {
  constexpr operator hs::pair<int, int>() const { return {3, 4}; }
};
} // namespace

CONSTEXPR_TEST(memory, objects_get_the_allocator_that_they_want) {
  const source s{7};
  CHECK_EQ(hs::make_obj_using_allocator<plain>(s, 1).value, 1);
  CHECK_EQ(hs::make_obj_using_allocator<const plain>(s, 1).value, 1);
  const first_taker first = hs::make_obj_using_allocator<first_taker>(s, 2);
  CHECK_EQ(first.value * 10 + first.from, 27);
  const last_taker last = hs::make_obj_using_allocator<last_taker>(s, 3);
  CHECK_EQ(last.value * 10 + last.from, 37);
  CHECK_EQ(hs::make_obj_using_allocator<last_taker>(s).from, 7);
}

CONSTEXPR_TEST(memory, parts_of_a_pair_get_the_allocator) {
  using both = hs::pair<first_taker, last_taker>;
  const source s{7};
  const both nothing = hs::make_obj_using_allocator<both>(s);
  CHECK_EQ(nothing.first.from + nothing.second.from, 14);
  const both two = hs::make_obj_using_allocator<both>(s, 1, 2);
  CHECK_EQ(two.first.value * 10 + two.second.value, 12);
  CHECK_EQ(two.first.from + two.second.from, 14);
  const both pieces = hs::make_obj_using_allocator<both>(
      s, hs::piecewise_construct, hs::make_tuple(3), hs::make_tuple(4));
  CHECK_EQ(pieces.first.value * 10 + pieces.second.value, 34);
  CHECK_EQ(pieces.first.from + pieces.second.from, 14);
  const hs::pair<int, int> numbers(5, 6);
  const both from_pair = hs::make_obj_using_allocator<both>(s, numbers);
  CHECK_EQ(from_pair.first.value * 10 + from_pair.second.value, 56);
  // A pair in a pair.
  using three = hs::pair<int, both>;
  const three deep =
      hs::make_obj_using_allocator<three>(s, 1, hs::make_pair(2, 3));
  CHECK_EQ(deep.second.first.value + deep.second.second.value, 5);
  CHECK_EQ(deep.second.first.from + deep.second.second.from, 14);
}

CONSTEXPR_TEST(memory, something_else_becomes_a_pair_first) {
  using two = hs::pair<first_taker, int>;
  struct taker {
    constexpr operator two() const { return two(first_taker(3), 4); }
  };
  const source s{7};
  // If it is const, GCC 16 warns that it has no value, which is wrong.
  auto numbers =
      hs::make_obj_using_allocator<hs::pair<int, int>>(s, almost_a_pair());
  CHECK_EQ(numbers.first * 10 + numbers.second, 34);
  const two made = hs::make_obj_using_allocator<two>(s, taker());
  CHECK_EQ(made.first.value * 10 + made.second, 34);
}

CONSTEXPR_TEST(memory, arguments_with_an_allocator_are_a_tuple) {
  const source s{7};
  int value = 1;
  const auto none = hs::uses_allocator_construction_args<plain>(s, value);
  static_assert(hs::is_same_v<decltype(none), const hs::tuple<int &>>);
  const auto first =
      hs::uses_allocator_construction_args<first_taker>(s, hs::move(value));
  static_assert(
      hs::is_same_v<decltype(first), const hs::tuple<hs::allocator_arg_t,
                                                     const source &, int &&>>);
  const auto last = hs::uses_allocator_construction_args<last_taker>(s, value);
  static_assert(
      hs::is_same_v<decltype(last), const hs::tuple<int &, const source &>>);
  CHECK_EQ(&hs::get<0>(none), &value);
  CHECK_EQ(hs::get<1>(first).number + hs::get<1>(last).number, 14);
}

CONSTEXPR_20_TEST(memory, objects_with_an_allocator_are_made_in_place) {
  const source s{7};
  hs::allocator<last_taker> memory;
  last_taker *const place = memory.allocate(1);
  CHECK_EQ(hs::uninitialized_construct_using_allocator(place, s, 3), place);
  CHECK_EQ(place->value * 10 + place->from, 37);
  hs::destroy_at(place);
  memory.deallocate(place, 1);
}

CONSTEXPR_TEST(memory, makes_a_number_where_one_was) {
  int number = 1;
  CHECK_EQ(hs::uninitialized_construct_using_allocator(
               &number, hs::allocator<char>(), 5),
           &number);
  CHECK_EQ(number, 5);
}
