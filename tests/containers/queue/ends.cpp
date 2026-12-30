// The two ends of a queue.
#include "../adaptors.hpp"

#include <headstart/queue.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(queue, gives_the_first_one_first) {
  hs::queue<int> all;
  all.push(1);
  all.push(2);
  all.push(3);
  CHECK_EQ(all.front() * 10 + all.back(), 13);
  all.front() = 4;
  all.back() = 5;
  const hs::queue<int> &same = all;
  CHECK_EQ(same.front() * 10 + same.back(), 45);
  static_assert(hs::is_same_v<decltype(same.front()), const int &>);
  static_assert(hs::is_same_v<decltype(same.back()), const int &>);
  all.pop();
  CHECK_EQ(all.front(), 2);
  all.pop();
  all.pop();
  CHECK(all.empty());
}

namespace {
/// The standard names the container, so a class that inherits can use it.
struct with_a_look_inside : hs::queue<int> {
  [[nodiscard]] HEADSTART_CONSTEXPR20 int second() const { return c[1]; }
};
} // namespace
CONSTEXPR_20_TEST(queue, shows_its_container_to_heirs) {
  with_a_look_inside all;
  all.push(1);
  all.push(2);
  CHECK_EQ(all.second(), 2);
}
