// Which allocator a tree has, and who gives which memory back.
#include "../trees.hpp"

namespace hs = headstart;

namespace {
template <int Follows>
using tree = hs::set<int, hs::less<int>, booking_allocator<int, Follows>>;
template <class Key, class T, int Follows = never>
using pairs = hs::map<Key, T, hs::less<Key>,
                      booking_allocator<hs::pair<const Key, T>, Follows>>;
template <int Follows>
using many = hs::multimap<int, int, hs::less<int>,
                          booking_allocator<hs::pair<const int, int>, Follows>>;
} // namespace

CONSTEXPR_20_TEST(map, takes_the_allocator_along) {
  goes_along<tree<never>>(2, 3, 3);
  goes_along<tree<copies>>(1, 3, 3);
  goes_along<tree<moves>>(2, 1, 3);
  goes_along<tree<swaps>>(2, 3, 4);
  goes_along<many<never>>(2, 3, 3);
  goes_along<many<copies>>(1, 3, 3);
  goes_along<many<moves>>(2, 1, 3);
  goes_along<many<swaps>>(2, 3, 4);
}
CONSTEXPR_20_TEST(map, is_made_with_an_allocator) {
  is_made_with_an_allocator<tree<never>>();
  book in;
  const tree<never> all(hs::less<int>(), booking_allocator<int>(in, 1));
  CHECK(all.empty());
  CHECK_EQ(in.blocks[1], 0);
}
CONSTEXPR_20_TEST(map, moves_elements_to_another_allocator) {
  moves_elements_to_another_allocator<pairs<int, hs::unique_ptr<int>>>();
}
TEST(map, moves_keys_to_another_allocator) {
  moves_keys_to_another_allocator<pairs<hs::unique_ptr<int>, int>>();
}
CONSTEXPR_20_TEST(map, gives_a_node_back_to_its_allocator) {
  gives_a_node_back_to_its_allocator<tree<never>>();
}
