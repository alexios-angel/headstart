// count, count_if, all_of, any_of and none_of.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::level;

namespace {
/// Counts how often it is asked.
struct is_even {
  int *asked;
  constexpr kinds::answer operator()(int x) const {
    ++*asked;
    return {x % 2 == 0};
  }
};
} // namespace

CONSTEXPR_TEST(algorithm, counts_with_all_kinds) {
  kinds::each<level::input>([](auto it) {
    int row[] = {2, 1, 2, 3, 2, 4};
    CHECK_EQ(hs::count(it(row + 0), it(row + 6), 2), 3);
    CHECK_EQ(hs::count(it(row + 0), it(row + 6), 9L), 0);
    CHECK_EQ(hs::count(it(row + 0), it(row + 0), 2), 0);
    int asked = 0;
    CHECK_EQ(hs::count_if(it(row + 0), it(row + 6), is_even{&asked}), 4);
    CHECK_EQ(asked, 6);
    static_assert(
        hs::is_same_v<decltype(hs::count(it(row), it(row), 2)), hs::ptrdiff_t>);
  });
}
CONSTEXPR_TEST(algorithm, asks_whether_all_or_some_pass) {
  kinds::each<level::input>([](auto it) {
    int row[] = {2, 4, 5, 6, 7, 9};
    const auto ask = [&](int from, int to, bool all, bool any, int first_no) {
      int asked[3] = {};
      CHECK_EQ(hs::all_of(it(row + from), it(row + to), is_even{&asked[0]}),
               all);
      CHECK_EQ(hs::any_of(it(row + from), it(row + to), is_even{&asked[1]}),
               any);
      CHECK_EQ(hs::none_of(it(row + from), it(row + to), is_even{&asked[2]}),
               !any);
      CHECK_EQ(asked[0], first_no);
      CHECK_EQ(asked[1], asked[2]);
    };
    ask(0, 0, true, false, 0);
    ask(0, 2, true, true, 2);
    ask(0, 6, false, true, 3);
    ask(4, 6, false, false, 1);
    ask(2, 4, false, true, 1);
  });
}
