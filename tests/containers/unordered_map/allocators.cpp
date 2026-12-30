// Which allocator a table has, and who gives which memory back.
#include "../tables.hpp"

namespace hs = headstart;

namespace {
template <int Follows>
using table = hs::unordered_set<int, hs::hash<int>, hs::equal_to<int>,
                                booking_allocator<int, Follows>>;
template <class Key, class T>
using pairs = hs::unordered_map<Key, T, hs::hash<Key>, hs::equal_to<Key>,
                                booking_allocator<hs::pair<const Key, T>>>;
template <int Follows>
using many = hs::unordered_multimap<
    int, int, hs::hash<int>, hs::equal_to<int>,
    booking_allocator<hs::pair<const int, int>, Follows>>;
} // namespace

CONSTEXPR_20_TEST(unordered_map, takes_the_allocator_along) {
  goes_along<table<never>>(2, 3, 3);
  goes_along<table<copies>>(1, 3, 3);
  goes_along<table<moves>>(2, 1, 3);
  goes_along<table<swaps>>(2, 3, 4);
  goes_along<many<never>>(2, 3, 3);
  goes_along<many<copies>>(1, 3, 3);
  goes_along<many<moves>>(2, 1, 3);
  goes_along<many<swaps>>(2, 3, 4);
}
CONSTEXPR_20_TEST(unordered_map, is_made_with_an_allocator) {
  is_made_with_an_allocator<table<never>>();
}
CONSTEXPR_20_TEST(unordered_map, moves_elements_to_another_allocator) {
  moves_elements_to_another_allocator<pairs<int, hs::unique_ptr<int>>>();
}
TEST(unordered_map, moves_keys_to_another_allocator) {
  moves_keys_to_another_allocator<pairs<hs::unique_ptr<int>, int>>();
}
CONSTEXPR_20_TEST(unordered_map, gives_a_node_back_to_its_allocator) {
  gives_a_node_back_to_its_allocator<table<never>>();
}
// One block for each element, and one for all buckets.
CONSTEXPR_20_TEST(unordered_map, has_its_buckets_from_the_allocator) {
  book in;
  {
    table<never> all(booking_allocator<int>(in, 1));
    all.max_load_factor(2);
    all.clear();
    CHECK_EQ(in.blocks[1], 0);
    all.insert({1, 2, 3});
    CHECK_EQ(in.blocks[1], 4);
    all.rehash(100);
    CHECK_EQ(in.blocks[1], 4);
    all.clear();
    CHECK_EQ(in.blocks[1], 1);
    all.rehash(0);
    CHECK_EQ(in.blocks[1], 0);
    all.reserve(100);
    all.insert(1);
    const table<never> other(hs::move(all));
    CHECK_EQ(in.blocks[1], 2);
  }
  CHECK_EQ(in.all_blocks(), 0);
}
