// The end that a stack shows and takes from.
#include "../adaptors.hpp"

#include <headstart/stack.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(stack, gives_the_last_one_first) {
  hs::stack<int> all;
  all.push(1);
  all.push(2);
  CHECK_EQ(all.top(), 2);
  all.top() = 3;
  const hs::stack<int> &same = all;
  CHECK_EQ(same.top(), 3);
  static_assert(hs::is_same_v<decltype(same.top()), const int &>);
  all.pop();
  CHECK_EQ(all.top(), 1);
  all.pop();
  CHECK(all.empty());
}

namespace {
/// The standard names the container, so a class that inherits can use it.
struct with_a_look_below : hs::stack<int> {
  [[nodiscard]] HEADSTART_CONSTEXPR20 int second() const {
    return c[c.size() - 2];
  }
};
} // namespace
CONSTEXPR_20_TEST(stack, shows_its_container_to_heirs) {
  with_a_look_below all;
  all.push(1);
  all.push(2);
  CHECK_EQ(all.second(), 1);
}
