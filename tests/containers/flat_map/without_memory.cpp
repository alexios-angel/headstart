// A flat container that can't be copied or moved gives everything back.
#include "../without_memory.hpp"

#include <headstart/flat_map.hpp>
#include <headstart/flat_set.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using alloc = rationed_allocator<rationed_row>;
using rows = hs::vector<rationed_row, alloc>;
using map = hs::flat_map<rationed_row, rationed_row, hs::less<>, rows, rows>;
using set = hs::flat_multiset<rationed_row, hs::less<>, rows>;
} // namespace

// They only run, because an exception in a constant is an error.
TEST(flat_map, is_copied_without_memory) {
  is_copied_without_memory(map{{{1}, {5}}, {{2, 3}, {6}}, {{4}, {7}}},
                           alloc(2));
}
TEST(flat_set, is_copied_without_memory) {
  is_copied_without_memory(set{{1}, {2, 3}, {4}, {4}}, alloc(2));
}
#endif
