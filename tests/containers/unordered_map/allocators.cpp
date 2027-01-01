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
// Each ticket changes when it is moved away, and the next one is equal to what
// it was before. Both have to be found, and neither when they are gone.
namespace {
template <class Table, class... Value>
HEADSTART_CONSTEXPR20 void keeps_equal_keys_together(Value... value) {
  using alloc = typename Table::allocator_type;
  book in;
  {
    Table from(alloc(in, 1));
    for (const int number : {1, 1, 1, 2}) {
      from.emplace(ticket(number), value...);
    }
    Table to(hs::move(from), alloc(in, 2));
    CHECK_EQ(to.count(ticket(1)), 3U);
    for (int left = 3; left > 0; --left) {
      to.erase(to.find(ticket(1)));
    }
    CHECK(to.find(ticket(1)) == to.end());
    CHECK_EQ(to.size(), 1U);
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
} // namespace
CONSTEXPR_20_TEST(unordered_map, keeps_equal_keys_together) {
  keeps_equal_keys_together<
      hs::unordered_multiset<ticket, hs::hash<ticket>, hs::equal_to<ticket>,
                             booking_allocator<ticket>>>();
}
// Such a key is const in its element, so this can't be a constant.
TEST(unordered_map, keeps_equal_keys_of_pairs_together) {
  keeps_equal_keys_together<hs::unordered_multimap<
      ticket, int, hs::hash<ticket>, hs::equal_to<ticket>,
      booking_allocator<hs::pair<const ticket, int>>>>(0);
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
