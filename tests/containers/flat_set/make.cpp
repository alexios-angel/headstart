// How flat containers are made, copied and moved, and which types come out.
#include "../flats.hpp"

#include <headstart/deque.hpp>
#include <headstart/string.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

CONSTEXPR_20_TEST(flat_set, begins_empty) {
  with_each_flat([](const auto &none) {
    using flat = hs::remove_cvref_t<decltype(none)>;
    CHECK_EQ(digits(none), 0);
    CHECK(none.begin() == none.end());
    CHECK(none.find(1) == none.end());
    CHECK(none.lower_bound(1) == none.end());
    CHECK(none.upper_bound(1) == none.end());
    CHECK(none.max_size() > 1000);
    static_assert(hs::is_nothrow_default_constructible_v<flat>);
    static_assert(hs::is_nothrow_move_constructible_v<flat>);
    static_assert(hs::is_nothrow_move_assignable_v<flat>);
    static_assert(hs::is_nothrow_swappable_v<flat>);
    static_assert(sizeof(flat) ==
                  (is_a_set<flat> ? 1 : 2) * sizeof(hs::vector<int>));
  });
}

CONSTEXPR_20_TEST(flat_set, of_a_range) {
  const int row[] = {3, 1, 3, 2};
  const hs::flat_set<int> all(row, row + 4);
  CHECK_EQ(digits(all), 123);
  CHECK((all == hs::flat_set<int>{2, 3, 1}));
  CHECK((all == hs::flat_set<int>(hs::from_range, row)));
  const hs::flat_multiset<int> many(row, row + 4);
  CHECK_EQ(digits(many), 1233);
  const hs::flat_set<int, hs::greater<>> down(many.begin(), many.end());
  CHECK_EQ(digits(down), 321);
}
// An input iterator gives each element only once, and one of std doesn't work
// in a constant.
TEST(flat_set, of_what_is_read_once) {
  std::istringstream text("5 6 5");
  const hs::flat_multiset<int> all{std::istream_iterator<int>(text),
                                   std::istream_iterator<int>()};
  CHECK_EQ(digits(all), 556);
}

CONSTEXPR_20_TEST(flat_set, takes_what_is_sorted) {
  with_each_flat([](auto &all) {
    using flat = hs::remove_cvref_t<decltype(all)>;
    constexpr auto tag = sorted_tag<flat>();
    const hs::vector<typename flat::value_type> row{element<flat>(1),
                                                    element<flat>(3)};
    all = flat(tag, row.begin(), row.end());
    CHECK_EQ(digits(all), 13);
    all.insert(tag, {element<flat>(2), element<flat>(4)});
    CHECK_EQ(digits(all), 1234);
    all.insert(tag, row.begin(), row.end());
    all.insert_range(tag, row);
    CHECK_EQ(digits(all), once_or_many<flat>(1234, 11123334));
    CHECK_EQ(digits(flat(tag, {element<flat>(5), element<flat>(6)})), 56);
  });
}
// Nothing is compared if somebody says that it is sorted. If not, it takes one
// question for each pair of neighbors to see that it is.
BY_VALUE_TEST(flat_set, asks_no_more_than_it_has_to) {
  using set = hs::flat_set<int, counting>;
  const int row[] = {1, 2, 4};
  int asked = 0;
  const counting less{&asked};
  CHECK_EQ(digits(set(hs::sorted_unique, row, row + 3, less)), 124);
  CHECK_EQ(digits(set(hs::sorted_unique, {1, 2, 4}, less)), 124);
  const hs::vector<int> sorted{1, 2, 4};
  CHECK_EQ(digits(set(hs::sorted_unique, sorted, less)), 124);
  CHECK_EQ(digits(set(hs::sorted_unique, sorted, less, hs::allocator<int>())),
           124);
  CHECK_EQ(asked, 0);
  CHECK_EQ(digits(set(row, row + 3, less)), 124);
  CHECK_EQ(asked, 2);
}

CONSTEXPR_20_TEST(flat_set, copies_and_moves) {
  with_each_flat([](auto &all) { copies_and_moves(all); });
}
CONSTEXPR_20_TEST(flat_set, has_a_comparison_of_its_own) {
  has_a_comparison_of_its_own<hs::flat_set<int, by_rest>>();
}

// Elements can forbid to ask for their addresses.
namespace {
struct secret {
  hs::string name;
  template <class T> friend void operator&(T &&) = delete;
  friend HEADSTART_CONSTEXPR20 bool operator<(const secret &a,
                                              const secret &b) {
    return a.name < b.name;
  }
};
} // namespace
CONSTEXPR_20_TEST(flat_set, of_what_forbids_addresses) {
  hs::flat_set<secret> all{secret{"c"}, secret{"a"}, secret{"b"}};
  hs::flat_set<secret> copy;
  copy = all;
  all = static_cast<hs::flat_set<secret> &&>(copy);
  all.erase(secret{"a"});
  all.insert(secret{"d"});
  CHECK(all.begin()->name == "b");
  CHECK(all.find(secret{"c"})->name == "c");
  CHECK_EQ(all.size(), 3U);
}

namespace {
using down = hs::greater<int>;
using alloc = hs::allocator<int>;
using pages = hs::deque<int>;
} // namespace
BY_VALUE_TEST(flat_set, finds_its_type) {
  using hs::sorted_unique;
  const hs::vector<int> row{1};
  is_a<hs::flat_set<int>>(hs::flat_set(row));
  is_a<hs::flat_set<int, down>>(hs::flat_set(row, down()));
  is_a<hs::flat_set<int>>(hs::flat_set(row, alloc()));
  is_a<hs::flat_set<int, down>>(hs::flat_set(row, down(), alloc()));
  is_a<hs::flat_set<int, hs::less<int>, pages>>(hs::flat_set(pages()));
  is_a<hs::flat_set<int>>(hs::flat_set(sorted_unique, row));
  is_a<hs::flat_set<int, down, pages>>(
      hs::flat_set(sorted_unique, pages(), down()));
  is_a<hs::flat_set<int>>(hs::flat_set(sorted_unique, row, alloc()));
  is_a<hs::flat_set<int, down>>(
      hs::flat_set(sorted_unique, row, down(), alloc()));

  is_a<hs::flat_set<int>>(hs::flat_set(row.begin(), row.end()));
  is_a<hs::flat_set<int, down>>(hs::flat_set(row.begin(), row.end(), down()));
  is_a<hs::flat_set<int>>(hs::flat_set(sorted_unique, row.begin(), row.end()));
  is_a<hs::flat_set<int, down>>(
      hs::flat_set(sorted_unique, row.begin(), row.end(), down()));

  hs::flat_set some{3, 1, 2};
  are_found_in_braces<hs::flat_set<int>>(hs::flat_set{1}, some,
                                         hs::flat_set{some});
  is_a<hs::flat_set<int>>(hs::flat_set({1, 2}));
  is_a<hs::flat_set<int, down>>(hs::flat_set({1, 2}, down()));
  is_a<hs::flat_set<int>>(hs::flat_set(sorted_unique, {1, 2}));
  is_a<hs::flat_set<int, down>>(hs::flat_set(sorted_unique, {2, 1}, down()));
}
CONSTEXPR_20_TEST(flat_set, finds_its_type_from_a_range) {
  using memory = numbered_allocator<char>;
  using numbered = hs::vector<int, numbered_allocator<int>>;
  const int row[] = {1, 2};
  const hs::flat_set<int> source;
  is_a<hs::flat_set<int>>(hs::flat_set(source));
  is_a<hs::flat_set<int>>(hs::flat_set(source, alloc()));
  is_a<hs::flat_set<int>>(hs::flat_set(hs::from_range, row));
  is_a<hs::flat_set<int, down>>(hs::flat_set(hs::from_range, row, down()));
  is_a<hs::flat_set<int>>(hs::flat_set(hs::from_range, row, alloc()));
  // The allocator may be one for something else.
  is_a<hs::flat_set<int, hs::less<int>, numbered>>(
      hs::flat_set(hs::from_range, row, memory(1)));
  is_a<hs::flat_set<int, down, numbered>>(
      hs::flat_set(hs::from_range, row, down(), memory(1)));
}
BY_VALUE_TEST(flat_set, finds_the_type_of_a_multiset) {
  using hs::sorted_equivalent;
  using many = hs::flat_multiset<int>;
  using many_down = hs::flat_multiset<int, down>;
  const hs::vector<int> row{1, 1};
  const many source;
  is_a<many>(hs::flat_multiset(row));
  is_a<many_down>(hs::flat_multiset(row, down()));
  is_a<many>(hs::flat_multiset(row, alloc()));
  is_a<many_down>(hs::flat_multiset(sorted_equivalent, row, down(), alloc()));
  is_a<many_down>(hs::flat_multiset(row.begin(), row.end(), down()));
  is_a<many>(hs::flat_multiset(sorted_equivalent, row.begin(), row.end()));
  hs::flat_multiset equal{3, 1, 1};
  are_found_in_braces<many>(hs::flat_multiset{1}, equal,
                            hs::flat_multiset{equal});
  is_a<many_down>(hs::flat_multiset(sorted_equivalent, {1, 1}, down()));
  is_a<many>(hs::flat_multiset(source, alloc()));
  is_a<many_down>(hs::flat_multiset(hs::from_range, row, down()));
  is_a<many>(hs::flat_multiset(hs::from_range, row, alloc()));
}
