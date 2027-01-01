// A tree that can't be copied or moved gives everything back.
#include "../without_memory.hpp"

#include <headstart/map.hpp>
#include <headstart/set.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
using pairs = hs::pair<const rationed_row, rationed_row>;
using map = hs::map<rationed_row, rationed_row, hs::less<rationed_row>,
                    rationed_allocator<pairs>>;
using set = hs::multiset<rationed_row, hs::less<rationed_row>,
                         rationed_allocator<rationed_row>>;
} // namespace

// They only run, because an exception in a constant is an error.
TEST(map, is_copied_without_memory) {
  is_copied_without_memory(map{{{1}, {5}}, {{2, 3}, {6}}, {{4}, {7}}},
                           map::allocator_type(2));
}
TEST(set, is_copied_without_memory) {
  is_copied_without_memory(set{{1}, {2, 3}, {4}, {4}}, set::allocator_type(2));
}
#endif
