// The header alone has all that its classes use when nobody says anything else.
#include <headstart/queue.hpp>

#include "check.hpp"

CONSTEXPR_20_TEST(priority_queue, needs_no_other_header) {
  headstart::priority_queue<int> all;
  all.push(1);
  all.push(3);
  all.push(2);
  CHECK_EQ(all.top(), 3);
}

CONSTEXPR_20_TEST(queue, needs_no_other_header) {
  headstart::queue<int> line;
  line.push(1);
  line.push(3);
  CHECK_EQ(line.front(), 1);
}
