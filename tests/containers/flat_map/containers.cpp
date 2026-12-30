// The two containers of a flat map: one of keys, and one of values.
#include "../flats.hpp"

#include <headstart/deque.hpp>
#include <headstart/inplace_vector.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

namespace {
template <class Keys, class Values>
HEADSTART_CONSTEXPR20 void holds_elements() {
  does_its_work<hs::flat_map<int, int, hs::less<int>, Keys, Values>>();
  does_its_work<hs::flat_multimap<int, int, hs::less<int>, Keys, Values>>();
}
} // namespace
CONSTEXPR_20_TEST(flat_map, is_in_a_deque_and_a_vector) {
  holds_elements<hs::deque<int>, hs::vector<int>>();
}
CONSTEXPR_20_TEST(flat_map, needs_no_memory) {
  using few = hs::inplace_vector<int, 20>;
  using more = hs::inplace_vector<int, 30>;
  using less = hs::less<int>;
  holds_elements<few, more>();
  CHECK_EQ((hs::flat_map<int, int, less, few, more>().max_size()), 20U);
  CHECK_EQ((hs::flat_map<int, int, less, more, few>().max_size()), 20U);
  leaves_nothing_behind<hs::flat_map<int, int, less, few, more>>();
}
CONSTEXPR_20_TEST(flat_map, needs_little_of_a_container) {
  holds_elements<plain<int>, plain<int>>();
}

BY_VALUE_TEST(flat_map, takes_and_gives_containers) {
  using row = hs::vector<int>;
  using map = hs::flat_map<int, int>;
  row keys{2, 3, 1};
  row values{20, 30, 10};
  const int *const first_of_keys = keys.data();
  const int *const first_of_values = values.data();
  map all(static_cast<row &&>(keys), static_cast<row &&>(values));
  CHECK(all.keys().data() == first_of_keys);
  CHECK(all.values().data() == first_of_values);
  map::containers parts = static_cast<map &&>(all).extract();
  CHECK((parts.keys == row{1, 2, 3}));
  CHECK((parts.values == row{10, 20, 30}));
  CHECK_EQ(digits(all), 0); // NOLINT(bugprone-use-after-move)
  CHECK(all.values().empty());
  all.replace(static_cast<row &&>(parts.keys),
              static_cast<row &&>(parts.values));
  CHECK_EQ(digits(all), 123);
  CHECK_EQ(all.at(2), 20);
  CHECK(all.keys().data() == first_of_keys);
  CHECK(all.values().data() == first_of_values);
}

// Whatever order the keys come in, each value stays with its key.
namespace {
/// Some of the keys go in front of the first one.
constexpr int key_for(int value) { return (value * 7 + 5) % 10; }
template <class Map>
HEADSTART_CONSTEXPR20 void keeps_values_with_keys(int before, int more) {
  Map all;
  for (int i = 0; i < before; ++i) {
    all.emplace(key_for(i), i);
  }
  hs::vector<hs::pair<int, int>> row;
  for (int i = before; i < before + more; ++i) {
    row.push_back({key_for(i), i});
  }
  all.insert(row.begin(), row.end());
  int last_key = -1;
  int last_value = 0;
  for (const auto &[key, value] : all) {
    CHECK_EQ(key_for(value), key);
    // The first one stays, or all are there in the order in which they came.
    CHECK(value < once_or_many<Map>(10, before + more));
    CHECK(key > last_key || value > last_value);
    last_key = key;
    last_value = value;
  }
  CHECK_EQ(static_cast<int>(all.size()),
           once_or_many<Map>(before + more < 10 ? before + more : 10,
                             before + more));
}
template <class Map> HEADSTART_CONSTEXPR20 void adds_few_and_many() {
  for (const int before : {0, 1, 9, 14}) {
    for (const int more : {1, 8, 9, 25}) {
      keeps_values_with_keys<Map>(before, more);
    }
  }
}
} // namespace
CONSTEXPR_20_TEST(flat_map, keeps_values_with_their_keys) {
  keeps_values_with_keys<hs::flat_map<int, int>>(3, 4);
  keeps_values_with_keys<hs::flat_map<int, int>>(3, 15);
  keeps_values_with_keys<hs::flat_multimap<int, int>>(3, 4);
  keeps_values_with_keys<hs::flat_multimap<int, int>>(3, 15);
}
TEST(flat_map, keeps_many_values_with_their_keys) {
  adds_few_and_many<hs::flat_map<int, int>>();
  adds_few_and_many<hs::flat_multimap<int, int>>();
  using text = hs::string_view;
  hs::flat_map<text, text> names{{"three", "drei"}, {"one", "eins"}};
  names["two"] = "zwei";
  CHECK_EQ(names.at("one"), "eins");
  CHECK_EQ(names.begin()[2].second, "zwei");
}
