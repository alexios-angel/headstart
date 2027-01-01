// A table that can't be copied or moved gives everything back.
#include "../without_memory.hpp"

#include <headstart/unordered_map.hpp>
#include <headstart/unordered_set.hpp>

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
namespace {
struct by_first {
  hs::size_t operator()(const rationed_row &row) const {
    return static_cast<hs::size_t>(row.front());
  }
};
using pairs = hs::pair<const rationed_row, rationed_row>;
using map =
    hs::unordered_map<rationed_row, rationed_row, by_first,
                      hs::equal_to<rationed_row>, rationed_allocator<pairs>>;
using set =
    hs::unordered_multiset<rationed_row, by_first, hs::equal_to<rationed_row>,
                           rationed_allocator<rationed_row>>;
} // namespace

// They only run, because an exception in a constant is an error.
TEST(unordered_map, is_copied_without_memory) {
  is_copied_without_memory(map{{{1}, {5}}, {{2, 3}, {6}}, {{4}, {7}}},
                           map::allocator_type(2));
}
TEST(unordered_set, is_copied_without_memory) {
  is_copied_without_memory(set{{1}, {2, 3}, {4}, {4}}, set::allocator_type(2));
}
#endif
