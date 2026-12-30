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
  // The same without a range, to use it later.
  const auto sum_of_all = views::all | sum();
  CHECK_EQ(numbers | sum_of_all, 12);
  CHECK_EQ(sum_of_all(numbers), 12);
  // It is called as what it is: a constant or not.
  const times constant(2);
  times changing(2);
  CHECK_EQ(numbers | constant, 6);
  CHECK_EQ(numbers | changing, -6);
}
} // namespace
