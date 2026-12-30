// What a tuple of values and a tuple of references have in common.
// needs: c++20
#include "check.hpp"
#include "like_std.hpp"

#include <headstart/ranges.hpp>
#include <headstart/tuple.hpp>

namespace hs = headstart;
using hs::same_as;

namespace {
template <class A, class B>
concept have_common = requires { typename hs::common_reference_t<A, B>; };
static_assert(same_as<hs::common_reference_t<hs::tuple<int &, char>,
                                             hs::tuple<int, char> &>,
                      hs::tuple<int &, char>>);
static_assert(
    same_as<hs::common_type_t<hs::tuple<int, char>, hs::tuple<long, char>>,
            hs::tuple<long, char>>);

static_assert(
    same_as<hs::common_reference_t<hs::tuple<>, hs::tuple<> &>, hs::tuple<>>);
static_assert(!have_common<hs::tuple<int>, hs::tuple<int *>>);
static_assert(!have_common<hs::tuple<int>, hs::tuple<int, int>>);

#if HEADSTART_ASKS_STD
// The iterator concepts of std ask std.
static_assert(same_as<std::common_reference_t<hs::tuple<int &, char>,
                                              hs::tuple<int, char> &>,
                      hs::tuple<int &, char>>);
#endif
} // namespace

CONSTEXPR_TEST(ranges, tuples_with_a_common_type_turn_into_it) {
  int one = 1;
  const hs::tuple<int &, char> given(one, 'a');
  const hs::common_type_t<hs::tuple<long, char>, hs::tuple<int, char>> kept =
      given;
  one = 2;
  CHECK(hs::get<0>(given) == 2 && hs::get<0>(kept) == 1);
  CHECK_EQ(hs::get<1>(kept), 'a');
}
