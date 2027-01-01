// A forward_list that can't be made or changed gives everything back.
#include "../without_memory.hpp"

#include <headstart/forward_list.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using rows = hs::forward_list<rationed_row, rationed_allocator<rationed_row>>;
}

// They only run, because an exception in a constant is an error.
TEST(forward_list, is_copied_without_memory) {
  is_copied_without_memory(rows{{1}, {2, 3}, {4}}, rows::allocator_type(2));
}
TEST(forward_list, is_made_without_memory) {
  const rationed_row row{1, 2};
  runs_out_of_memory([&] { const rows all(3, row); });
  runs_out_of_memory([&] {
    rows all{row};
    all.push_front(row);
    all.insert_after(all.begin(), 2, row);
    all.resize(5, row);
    all.assign(7, row);
  });
}
#endif
