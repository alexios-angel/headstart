// What may stand behind a pipe, and how it is called.
// needs: c++20
#include "../../check.hpp"

#include <headstart/ranges.hpp>

namespace hs = headstart;
namespace views = hs::views;

namespace {
/// Functions of a user behind a pipe.
struct sum : hs::ranges::range_adaptor_closure<sum> {
  template <hs::ranges::input_range R>
  constexpr int operator()(R &&range) const {
    int all = 0;
    for (int n : range) {
      all += n;
    }
    return all;
  }
};
struct times : hs::ranges::range_adaptor_closure<times> {
  int by;
  constexpr explicit times(int n) : by(n) {}
  constexpr int operator()(int (&range)[3]) const { return by * range[0]; }
  constexpr int operator()(int (&range)[3]) { return -by * range[0]; }
};
/// It can't be copied.
struct adder {
  int more;
  constexpr explicit adder(int n) : more(n) {}
  adder(adder &&) = default;
  adder &operator=(adder &&) = default;
  constexpr int operator()(int n) const { return n + more; }
};
struct no_adaptor {
  template <class R> void operator()(R &&) const;
};
struct wrong_name : hs::ranges::range_adaptor_closure<sum> {
  template <class R> void operator()(R &&) const;
};
template <class A, class B>
concept pipes =
    requires(A &&a, B &&b) { static_cast<A &&>(a) | static_cast<B &&>(b); };
static_assert(pipes<int (&)[3], sum> && pipes<sum, sum>);
static_assert(!pipes<int, sum>);
static_assert(!pipes<int (&)[3], no_adaptor> && !pipes<sum, no_adaptor>);
static_assert(!pipes<int (&)[3], wrong_name>);
static_assert(!pipes<int (&)[2], times>);

CONSTEXPR_TEST(ranges, a_pipe_calls_what_is_behind_it) {
  int numbers[] = {3, 4, 5};
  CHECK_EQ(numbers | sum(), 12);
  constexpr auto is_odd = [](int n) { return n % 2 == 1; };
  constexpr auto twice = [](int n) { return n * 2; };
  CHECK_EQ(numbers | views::filter(is_odd) | views::transform(twice) | sum(),
           16);
  // The same without a range, to use it later.
  const auto odd_twice = views::filter(is_odd) | views::transform(twice);
  CHECK_EQ(numbers | odd_twice | sum(), 16);
  const auto all_in_one = odd_twice | sum();
  CHECK_EQ(all_in_one(numbers), 16);
  CHECK_EQ(numbers | (views::all | sum()), 12);
  CHECK_EQ(views::filter(is_odd)(numbers).front(), 3);
  // Functions that can only be moved are moved along.
  CHECK_EQ(numbers | (views::transform(adder(1)) | views::transform(adder(2))) |
               sum(),
           21);
  // It is called as what it is: a constant or not.
  const times constant(2);
  times changing(2);
  CHECK_EQ(numbers | constant, 6);
  CHECK_EQ(numbers | changing, -6);
}
} // namespace
