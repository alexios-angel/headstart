// What a CHECK sees.
// needs: googletest
#include "check.hpp"

#include <gtest/gtest-spi.h>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

namespace {
constexpr bool right_only_in_constants() { return hs::is_constant_evaluated(); }
static_assert(right_only_in_constants());
} // namespace

// Only at run time, where a mistake makes a test fail. In a constant it doesn't
// compile.
TEST(check, notices_a_mistake_of_the_way_for_run_time) {
  EXPECT_NONFATAL_FAILURE(CHECK(right_only_in_constants()),
                          "right_only_in_constants() doesn't hold");
  EXPECT_NONFATAL_FAILURE(CHECK_EQ(right_only_in_constants(), true),
                          "aren't equal");
}

#if defined(__GNUC__) && !defined(__OPTIMIZE__)
namespace {
constexpr bool is_worked_out(int number) {
  return __builtin_constant_p(number);
}
static_assert(is_worked_out(7));
} // namespace

// The compiler may work out a call with constants, and then no sanitizer sees
// it. Without optimization it has to be a call.
TEST(check, runs_what_it_looks_at) {
  CHECK(!is_worked_out(7));
  CHECK_EQ(is_worked_out(7), false);
}
#endif
