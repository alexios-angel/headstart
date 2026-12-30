// How maps are made, copied and moved, and which types come out.
#include "../trees.hpp"

#include <headstart/tuple.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

CONSTEXPR_20_TEST(map, begins_empty) {
  with_each_tree([](const auto &none) {
    using tree = hs::remove_cvref_t<decltype(none)>;
    CHECK_EQ(digits(none), 0);
    CHECK(none.begin() == none.end());
    CHECK(none.find(1) == none.end());
    CHECK(none.lower_bound(1) == none.end());
    CHECK(none.upper_bound(1) == none.end());
    static_assert(hs::is_nothrow_default_constructible_v<tree>);
    static_assert(hs::is_nothrow_move_constructible_v<tree>);
    static_assert(hs::is_nothrow_move_assignable_v<tree>);
    static_assert(hs::is_nothrow_swappable_v<tree>);
    static_assert(sizeof(tree) == 5 * sizeof(void *));
  });
}

CONSTEXPR_20_TEST(map, of_a_range) {
  using number = hs::pair<int, int>;
  const number numbers[] = {{3, 1}, {1, 2}, {3, 3}, {2, 4}};
  const hs::map<int, int> all(numbers, numbers + 4);
  CHECK((all == hs::map<int, int>{{1, 2}, {2, 4}, {3, 1}}));
  const hs::map<int, int> same(hs::from_range, numbers);
  CHECK(all == same);
  const hs::multimap<int, int> many(numbers, numbers + 4);
  CHECK((many == hs::multimap<int, int>{{1, 2}, {2, 4}, {3, 1}, {3, 3}}));
  const hs::multimap<int, int> more(hs::from_range, all);
  CHECK_EQ(digits(more), 123);
  const hs::map<int, int, hs::greater<>> down(all.begin(), all.end());
  CHECK_EQ(digits(down), 321);
}
// An input iterator gives each element only once, and one of std doesn't work
// in a constant.
TEST(map, of_what_is_read_once) {
  std::istringstream text("5 6 5");
  const hs::multiset<int> all{std::istream_iterator<int>(text),
                              std::istream_iterator<int>()};
  CHECK_EQ(digits(all), 556);
}

CONSTEXPR_20_TEST(map, copies_and_moves) {
  with_each_tree([](auto &first) {
    using tree = hs::remove_cvref_t<decltype(first)>;
    first = {element<tree>(1), element<tree>(3), element<tree>(2)};
    const auto *const place = &*first.begin();
    tree copy = first;
    CHECK(copy == first);
    CHECK(&*copy.begin() != place);
    tree moved = static_cast<tree &&>(first);
    CHECK(&*moved.begin() == place);
    CHECK_EQ(digits(first), 0); // NOLINT(bugprone-use-after-move)
    first.insert(element<tree>(7));
    CHECK_EQ(digits(first), 7);
    first = copy;
    CHECK(first == copy);
    copy = static_cast<tree &&>(moved);
    CHECK(&*copy.begin() == place);
    CHECK_EQ(digits(moved), 0); // NOLINT(bugprone-use-after-move)
    copy = {element<tree>(5), element<tree>(4)};
    CHECK_EQ(digits(copy), 45);
    copy = {};
    CHECK_EQ(digits(copy), 0);
    tree &same = first;
    first = same;
    CHECK_EQ(digits(first), 123);
    swap(first, copy);
    CHECK_EQ(digits(copy), 123);
    CHECK_EQ(digits(first), 0);
  });
}

// A map can be in itself, and in a vector that grows.
namespace {
struct folder {
  hs::map<int, folder> folders;
  int files = 0;
};
} // namespace
CONSTEXPR_20_TEST(map, of_maps) {
  folder root;
  root.folders[1].folders[2].files = 7;
  const folder copy = root;
  root.folders.clear();
  CHECK_EQ(copy.folders.at(1).folders.at(2).files, 7);
  hs::vector<hs::map<int, int>> all;
  for (int i = 0; i < 9; ++i) {
    all.push_back({{i, i}});
  }
  CHECK_EQ(all[8].at(8), 8);
}

// Keys and values can forbid to ask for their addresses.
namespace {
struct secret {
  int value;
  template <class T> friend void operator&(T &&) = delete;
  friend constexpr bool operator<(const secret &a, const secret &b) {
    return a.value < b.value;
  }
};
} // namespace
CONSTEXPR_20_TEST(map, of_what_forbids_addresses) {
  hs::map<secret, secret> all;
  all[secret{1}] = secret{2};
  all.insert({secret{3}, secret{4}});
  hs::map<secret, secret> copy;
  copy = all;
  all = static_cast<hs::map<secret, secret> &&>(copy);
  all.erase(secret{1});
  CHECK_EQ(all.find(secret{3})->second.value, 4);
  CHECK_EQ(all.size(), 1U);
}

// The comparison comes along with the elements.
namespace {
struct by_rest {
  int divisor;
  constexpr explicit by_rest(int number) : divisor(number) {}
  constexpr bool operator()(int a, int b) const {
    return a % divisor < b % divisor;
  }
};
} // namespace
CONSTEXPR_20_TEST(map, has_a_comparison_of_its_own) {
  hs::set<int, by_rest> tens(by_rest(10));
  tens.insert({31, 12, 21});
  CHECK_EQ(tens.size(), 2U);
  CHECK_EQ(tens.key_comp().divisor, 10);
  CHECK_EQ(tens.value_comp().divisor, 10);
  hs::set<int, by_rest> hundreds({131, 12, 21}, by_rest(100));
  hundreds = tens;
  CHECK_EQ(hundreds.key_comp().divisor, 10);
  hs::set<int, by_rest> sevens(by_rest(7));
  sevens.swap(hundreds);
  CHECK_EQ(hundreds.key_comp().divisor, 7);
  CHECK_EQ(*sevens.begin(), 31);
  hundreds = static_cast<hs::set<int, by_rest> &&>(sevens);
  CHECK_EQ(hundreds.key_comp().divisor, 10);
  const hs::set<int, by_rest> moved(
      static_cast<hs::set<int, by_rest> &&>(hundreds));
  CHECK_EQ(moved.key_comp().divisor, 10);

  const hs::map<int, int> all{{1, 9}, {2, 8}};
  CHECK(all.value_comp()(*all.begin(), *--all.end()));
  CHECK(!all.value_comp()(*--all.end(), *all.begin()));
  CHECK(all.key_comp()(1, 2));
}

CONSTEXPR_20_TEST(map, finds_its_type) {
  using pair = hs::pair<int, long>;
  using fixed = hs::pair<const int, long>;
  using down = hs::greater<int>;
  using alloc = hs::allocator<fixed>;
  const pair row[] = {{1, 2}};
  const fixed fixed_row[] = {{1, 2}};
  const hs::map<int, long> source;
  is_a<hs::map<int, long>>(hs::map(row, row + 1));
  is_a<hs::map<int, long>>(hs::map(fixed_row, fixed_row + 1));
  is_a<hs::map<int, long, down>>(hs::map(row, row + 1, down()));
  is_a<hs::map<int, long, down>>(hs::map(row, row + 1, down(), alloc()));
  is_a<hs::map<int, long>>(hs::map(row, row + 1, alloc()));
  is_a<hs::map<int, long>>(hs::map(hs::from_range, row));
  is_a<hs::map<int, long, down>>(hs::map(hs::from_range, row, down()));
  is_a<hs::map<int, long>>(hs::map(hs::from_range, row, alloc()));
  is_a<hs::map<int, long>>(hs::map({pair(1, 2), pair(3, 4)}));
  is_a<hs::map<int, long>>(hs::map({fixed(1, 2), fixed(3, 4)}));
  is_a<hs::map<int, long, down>>(hs::map({pair(1, 2)}, down()));
  is_a<hs::map<int, long>>(hs::map({pair(1, 2)}, alloc()));
  is_a<hs::map<int, long>>(hs::map(source));
  is_a<hs::map<int, long>>(hs::map(source, alloc()));
  const hs::tuple<int, long> tuples[] = {{1, 2}};
  is_a<hs::map<int, long>>(hs::map(tuples, tuples + 1));
  is_a<hs::multimap<int, long, down>>(hs::multimap(row, row + 1, down()));
  is_a<hs::multimap<int, long>>(hs::multimap(row, row + 1, alloc()));
  is_a<hs::multimap<int, long>>(hs::multimap(hs::from_range, row));
  is_a<hs::multimap<int, long>>(hs::multimap(hs::from_range, row, alloc()));
  is_a<hs::multimap<int, long>>(hs::multimap({pair(1, 2)}));
  is_a<hs::multimap<int, long>>(hs::multimap({pair(1, 2)}, alloc()));
}
// Braces look for a type in another way than parentheses.
CONSTEXPR_20_TEST(map, finds_its_type_in_braces) {
  using pair = hs::pair<int, long>;
  hs::set some{3, 1, 2};
  are_found_in_braces<hs::set<int>>(hs::set{1}, some, hs::set{some});
  hs::multiset equal{3, 1, 1};
  are_found_in_braces<hs::multiset<int>>(hs::multiset{1}, equal,
                                         hs::multiset{equal});
  const hs::map values{pair(3, 4), pair(1, 2), pair(2, 6)};
  are_found_in_braces<hs::map<int, long>>(hs::map{pair(1, 2)}, values,
                                          hs::map{values});
  const hs::multimap more{pair(3, 4), pair(1, 2), pair(1, 6)};
  are_found_in_braces<hs::multimap<int, long>>(hs::multimap{pair(1, 2)}, more,
                                               hs::multimap{more});
}
