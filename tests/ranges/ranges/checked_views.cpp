// With HEADSTART_CHECKS=1 a view that nobody can make sense of ends the
// program, where it is made.
// needs: googlemock c++20
#define HEADSTART_CHECKS 1
#define HEADSTART_ABORT(text) (std::fputs(text, stderr), std::_Exit(1))
#include "check.hpp"

#include <cstdio>
#include <cstdlib>

#include <headstart/ranges.hpp>

namespace views = headstart::views;

namespace {
int numbers[] = {1, 2, 3};
} // namespace

// Each of these ends a process of its own.
TEST(checked_views, nothing_is_enough_for_most) {
  CHECK((numbers | views::take(0)).empty());
  CHECK_EQ((numbers | views::drop(0)).size(), 3U);
  CHECK(views::repeat(7, 0).empty());
  CHECK(views::iota(1, 1).empty());
  CHECK_EQ((numbers | views::stride(1)).size(), 3U);
}
TEST(checked_views, less_ends_the_program) {
  EXPECT_DEATH((void)(numbers | views::take(-1)), "take of less than nothing");
  EXPECT_DEATH((void)(numbers | views::drop(-1)), "drop of less than nothing");
  EXPECT_DEATH((void)views::repeat(7, -1), "repeat of less than nothing");
  const int seven = 7;
  EXPECT_DEATH((void)views::repeat(seven, -1), "repeat of less than nothing");
  EXPECT_DEATH((void)views::iota(1, 0), "to a smaller one");
  EXPECT_DEATH((void)(numbers | views::stride(0)), "steps of one or more");
  EXPECT_DEATH((void)(numbers | views::stride(-2)), "steps of one or more");
  EXPECT_DEATH((void)(numbers | views::chunk(0)), "chunk needs parts of one");
  EXPECT_DEATH((void)(views::iota(1) | views::slide(0)), "slide needs parts");
}
TEST(checked_views, what_is_empty_has_no_ends) {
  const auto none =
      views::empty<int> | views::transform([](int n) { return n; });
  EXPECT_DEATH((void)none.front(), "no first element");
  EXPECT_DEATH((void)none.back(), "no last element");
}
