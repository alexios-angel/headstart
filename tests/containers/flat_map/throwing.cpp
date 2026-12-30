// What is left in a flat map when a key or a value can't be made.
#include "../flats.hpp"

namespace hs = headstart;

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
namespace {
template <class Map> Map make_three() {
  Map all;
  for (const int i : {5, 1, 3}) {
    all.emplace(i, i);
  }
  return all;
}
/// The keys as digits. Each of them has to have its value.
template <class Map> int number_of_pairs(const Map &all) {
  int number = 0;
  for (const auto &[key, value] : all) {
    CHECK_EQ(key.value, value.value);
    number = number * 10 + key.value;
  }
  CHECK_EQ(all.keys().size(), all.values().size());
  CHECK_EQ(2 * static_cast<int>(all.size()), fragile::living);
  return number;
}
/// Lets something fail at each step, and gives how often it failed. Then there
/// are as many elements as before, or none if that is allowed, too.
template <class Map, class Action>
int leaves(bool may_be_empty, Action action) {
  return fails_well(make_three<Map>, action, [&](const Map &all, int) {
    const int left = number_of_pairs(all);
    CHECK(left == 135 || (may_be_empty && left == 0));
  });
}
template <class Map> void adds_one(bool may_be_empty) {
  using K = typename Map::key_type;
  using V = typename Map::mapped_type;
  CHECK(leaves<Map>(may_be_empty, [](Map &all) { all.emplace(2, 2); }) > 0);
  CHECK(leaves<Map>(may_be_empty, [](Map &all) {
          const hs::pair<K, V> two(2, 2);
          all.insert(two);
        }) > 1);
  CHECK(leaves<Map>(may_be_empty, [](Map &all) {
          const K two(2);
          const V value(2);
          all.try_emplace(two, value);
        }) > 1);
  CHECK(leaves<Map>(may_be_empty, [](Map &all) {
          const K three(3);
          const V value(3);
          all.insert_or_assign(three, value);
        }) > 0);
}
template <class Map> void adds_many() {
  using pair = typename Map::value_type;
  for (const int count : {2, 12}) {
    CHECK(leaves<Map>(true, [&](Map &all) {
            pair more[12] = {{2, 2}, {4, 4}, {9, 9}, {8, 8}, {7, 7}, {6, 6},
                             {0, 0}, {9, 9}, {4, 4}, {2, 2}, {8, 8}, {7, 7}};
            all.insert(more, more + count);
          }) > count);
  }
  CHECK(leaves<Map>(true, [](Map &all) {
          erase_if(all, [](const auto &one) {
            return one.first < typename Map::key_type(4);
          });
        }) > 2);
}
} // namespace
TEST(flat_map, is_as_before_when_something_fails) {
  adds_one<hs::flat_map<careful, careful>>(false);
}
// If the value moves, but the key doesn't, both have to go.
TEST(flat_map, is_as_before_or_empty_when_something_fails) {
  adds_one<hs::flat_map<fragile, fragile>>(true);
  adds_one<hs::flat_map<fragile, careful>>(true);
  adds_one<hs::flat_map<careful, fragile>>(true);
}
TEST(flat_map, is_empty_when_a_container_is_in_disorder) {
  using less = hs::less<int>;
  using row = hs::vector<int>;
  stands_on_a_clumsy_one<hs::flat_map<int, int, less, clumsy, row>>();
  stands_on_a_clumsy_one<hs::flat_map<int, int, less, row, clumsy>>();
}
TEST(flat_map, is_whole_when_many_fail) {
  adds_many<hs::flat_map<careful, careful>>();
  adds_many<hs::flat_map<fragile, fragile>>();
  adds_many<hs::flat_multimap<fragile, careful>>();
}

// There is memory for the key, but not for the value, or the other way round.
TEST(flat_map, is_as_before_without_memory) {
  using row = hs::vector<int, numbered_allocator<int>>;
  for (const int failing : {1, 2}) {
    hs::flat_map<int, int, hs::less<int>, row, row> all(
        row({1, 2, 3, 4, 5, 6}, numbered_allocator<int>(1)),
        row({1, 2, 3, 4, 5, 6}, numbered_allocator<int>(2)));
    is_as_before_without_memory(all, failing);
    CHECK(all.keys() == all.values());
  }
}
#endif
