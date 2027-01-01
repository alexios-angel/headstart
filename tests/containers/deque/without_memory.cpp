// A deque that can't be made or changed gives everything back.
#include "../without_memory.hpp"

#include <headstart/deque.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using rows = hs::deque<rationed_row, rationed_allocator<rationed_row>>;
}

// They only run, because an exception in a constant is an error.
TEST(deque, is_copied_without_memory) {
  is_copied_without_memory(rows{{1}, {2, 3}, {4}}, rows::allocator_type(2));
}
TEST(deque, is_made_without_memory) {
  const rationed_row row{1, 2};
  runs_out_of_memory([&] { const rows all(3, row); });
  runs_out_of_memory([&] {
    rows all{row};
    all.push_front(row);
    all.insert(all.begin() + 1, 2, row);
    all.resize(5, row);
    all.assign(7, row);
  });
}
#endif
