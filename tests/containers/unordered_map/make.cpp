// How tables are made, copied and moved, and which types come out.
#include "../tables.hpp"

#include <headstart/type_traits.hpp>

#include <iterator>
#include <sstream>

namespace hs = headstart;

// It has no memory, and no buckets.
CONSTEXPR_20_TEST(unordered_map, begins_empty) {
  with_each_table([](const auto &none) {
    using table = hs::remove_cvref_t<decltype(none)>;
    CHECK_EQ(digits(none), 0);
    CHECK(none.begin() == none.end());
    CHECK(none.find(1) == none.end());
    CHECK(none.equal_range(1).first == none.end());
    CHECK_EQ(none.bucket_count(), 0U);
    CHECK_EQ(none.load_factor(), 0.0F);
    CHECK_EQ(none.max_load_factor(), 1.0F);
    static_assert(hs::is_nothrow_default_constructible_v<table>);
    static_assert(hs::is_nothrow_move_constructible_v<table>);
    static_assert(hs::is_nothrow_move_assignable_v<table>);
    static_assert(hs::is_nothrow_swappable_v<table>);
    static_assert(sizeof(table) == 7 * sizeof(void *));
  });
}

namespace {
/// Makes tables with these arguments behind the elements.
template <class... Args>
HEADSTART_CONSTEXPR20 void makes(hs::size_t buckets, const Args &...args) {
  const int row[] = {1, 2, 2, 3};
  const hs::unordered_set<int> a(row, row + 4, args...);
  const hs::unordered_set<int> b({1, 2, 2, 3}, args...);
  const hs::unordered_multiset<int> c(hs::from_range, row, args...);
  CHECK_EQ(digits(a), 123);
  CHECK_EQ(digits(b), 123);
  CHECK_EQ(digits(c), 1223);
  CHECK(a.bucket_count() >= buckets);
  CHECK(b.bucket_count() >= buckets);
  CHECK(c.bucket_count() >= buckets);
}
/// The same without elements.
template <class... Args>
HEADSTART_CONSTEXPR20 void makes_none(hs::size_t buckets, const Args &...args) {
  const hs::unordered_set<int> none(args...);
  CHECK(none.empty());
  CHECK(none.bucket_count() >= buckets);
}
} // namespace
CONSTEXPR_20_TEST(unordered_map, takes_what_it_needs) {
  const hs::hash<int> hash;
  const hs::equal_to<int> equal;
  const hs::allocator<int> alloc;
  makes(1);
  makes(1, alloc);
  makes(50, 50U);
  makes(50, 50U, alloc);
  makes(50, 50U, hash);
  makes(50, 50U, hash, alloc);
  makes(50, 50U, hash, equal);
  makes(50, 50U, hash, equal, alloc);
  makes_none(0, alloc);
  makes_none(50, 50U);
  makes_none(50, 50U, alloc);
  makes_none(50, 50U, hash);
  makes_none(50, 50U, hash, alloc);
  makes_none(50, 50U, hash, equal);
  makes_none(50, 50U, hash, equal, alloc);
}
// An input iterator gives each element only once, and one of std doesn't work
// in a constant.
TEST(unordered_map, of_what_is_read_once) {
  std::istringstream text("5 6 5");
  const hs::unordered_multiset<int> all{std::istream_iterator<int>(text),
                                        std::istream_iterator<int>()};
  CHECK_EQ(digits(all), 556);
}

CONSTEXPR_20_TEST(unordered_map, copies_and_moves) {
  with_each_table([](auto &first) {
    using table = hs::remove_cvref_t<decltype(first)>;
    first = {element<table>(1), element<table>(3), element<table>(2)};
    const auto *const place = &*first.find(1);
    table copy = first;
    CHECK(copy == first);
    CHECK(&*copy.find(1) != place);
    table moved = static_cast<table &&>(first);
    CHECK(&*moved.find(1) == place);
    CHECK_EQ(digits(first), 0); // NOLINT(bugprone-use-after-move)
    first.insert(element<table>(7));
    CHECK_EQ(digits(first), 7);
    first = copy;
    CHECK(first == copy);
    copy = static_cast<table &&>(moved);
    CHECK(&*copy.find(1) == place);
    moved = {element<table>(5)};
    CHECK_EQ(digits(moved), 5);
    swap(moved, copy);
    CHECK_EQ(digits(moved), 123);
    CHECK_EQ(digits(copy), 5);
    const table &same = moved;
    moved = same;
    CHECK_EQ(digits(moved), 123);
    moved = table();
    CHECK_EQ(digits(moved), 0);
  });
}

// The hash and the comparison have a state here, which goes along with the
// elements.
namespace {
struct rest {
  int divisor;
  constexpr explicit rest(int number) : divisor(number) {}
  constexpr hs::size_t operator()(int a) const {
    return static_cast<hs::size_t>(a % divisor);
  }
  constexpr bool operator()(int a, int b) const {
    return a % divisor == b % divisor;
  }
};
using by_rest = hs::unordered_set<int, rest, rest>;

HEADSTART_CONSTEXPR20 void goes_by(const by_rest &all, int divisor) {
  CHECK_EQ(all.hash_function().divisor, divisor);
  CHECK_EQ(all.key_eq().divisor, divisor);
}
} // namespace
CONSTEXPR_20_TEST(unordered_map, has_functions_of_its_own) {
  by_rest tens(0, rest(10), rest(10));
  tens.insert({31, 12, 21});
  CHECK_EQ(tens.size(), 2U);
  CHECK_EQ(*tens.find(1), 31);
  by_rest hundreds({131, 12, 21}, 0, rest(100), rest(100));
  hundreds = tens;
  goes_by(hundreds, 10);
  by_rest sevens(0, rest(7), rest(7));
  sevens.swap(hundreds);
  goes_by(hundreds, 7);
  CHECK_EQ(*sevens.find(1), 31);
  hundreds = static_cast<by_rest &&>(sevens);
  goes_by(hundreds, 10);
  CHECK(sevens.insert(5).second); // NOLINT(bugprone-use-after-move)
  const by_rest moved(static_cast<by_rest &&>(hundreds));
  goes_by(moved, 10);
  goes_by(by_rest(moved), 10);
}
CONSTEXPR_20_TEST(unordered_map, takes_the_load_factor_along) {
  hs::unordered_set<int> all{1, 2, 3};
  all.max_load_factor(0.25F);
  hs::unordered_set<int> copy = all;
  CHECK_EQ(copy.max_load_factor(), 0.25F);
  CHECK(copy.load_factor() <= 0.25F);
  hs::unordered_set<int> other;
  other.swap(copy);
  CHECK_EQ(other.max_load_factor(), 0.25F);
  CHECK_EQ(copy.max_load_factor(), 1.0F);
  copy = other;
  CHECK_EQ(copy.max_load_factor(), 0.25F);
  const hs::unordered_set<int> moved(hs::move(copy));
  CHECK_EQ(moved.max_load_factor(), 0.25F);
}

CONSTEXPR_20_TEST(unordered_map, finds_its_type) {
  using pair = hs::pair<int, long>;
  using fixed = hs::pair<const int, long>;
  using hash = opposite_hash;
  using equal = hs::equal_to<>;
  using alloc = hs::allocator<fixed>;
  const pair row[] = {{1, 2}};
  const fixed fixed_row[] = {{1, 2}};
  using plain = hs::unordered_map<int, long>;
  using other = hs::unordered_map<int, long, hash>;
  using another = hs::unordered_map<int, long, hash, equal>;
  is_a<plain>(hs::unordered_map(row, row + 1));
  is_a<plain>(hs::unordered_map(fixed_row, fixed_row + 1));
  is_a<plain>(hs::unordered_map(row, row + 1, 9U));
  is_a<plain>(hs::unordered_map(row, row + 1, 9U, alloc()));
  is_a<plain>(hs::unordered_map(row, row + 1, alloc()));
  is_a<other>(hs::unordered_map(row, row + 1, 9U, hash()));
  is_a<other>(hs::unordered_map(row, row + 1, 9U, hash(), alloc()));
  is_a<another>(hs::unordered_map(row, row + 1, 9U, hash(), equal()));
  is_a<another>(hs::unordered_map(row, row + 1, 9U, hash(), equal(), alloc()));
  is_a<plain>(hs::unordered_map(hs::from_range, row));
  is_a<plain>(hs::unordered_map(hs::from_range, row, alloc()));
  is_a<other>(hs::unordered_map(hs::from_range, row, 9U, hash()));
  is_a<plain>(hs::unordered_map({pair(1, 2), pair(3, 4)}));
  is_a<plain>(hs::unordered_map({fixed(1, 2)}));
  is_a<plain>(hs::unordered_map({pair(1, 2)}, alloc()));
  is_a<another>(hs::unordered_map({pair(1, 2)}, 9U, hash(), equal()));
  const plain source;
  is_a<plain>(hs::unordered_map(source));
  is_a<plain>(hs::unordered_map(source, alloc()));
  using many = hs::unordered_multimap<int, long>;
  using many_others = hs::unordered_multimap<int, long, hash>;
  is_a<many>(hs::unordered_multimap(row, row + 1));
  is_a<many_others>(hs::unordered_multimap(row, row + 1, 9U, hash()));
  is_a<many>(hs::unordered_multimap(hs::from_range, row, 9U, alloc()));
  is_a<many>(hs::unordered_multimap({pair(1, 2)}, alloc()));
  is_a<many>(hs::unordered_multimap(many(), alloc()));
}
// Braces look for a type in another way than parentheses.
CONSTEXPR_20_TEST(unordered_map, finds_its_type_in_braces) {
  using pair = hs::pair<int, long>;
  const hs::unordered_set some{3, 1, 2};
  are_found_in_braces<hs::unordered_set<int>>(hs::unordered_set{1}, some,
                                              hs::unordered_set{some});
  const hs::unordered_multiset equal{3, 1, 1};
  are_found_in_braces<hs::unordered_multiset<int>>(
      hs::unordered_multiset{1}, equal, hs::unordered_multiset{equal});
  const hs::unordered_map values{pair(3, 4), pair(1, 2), pair(2, 6)};
  are_found_in_braces<hs::unordered_map<int, long>>(
      hs::unordered_map{pair(1, 2)}, values, hs::unordered_map{values});
  const hs::unordered_multimap more{pair(3, 4), pair(1, 2), pair(1, 6)};
  are_found_in_braces<hs::unordered_multimap<int, long>>(
      hs::unordered_multimap{pair(1, 2)}, more, hs::unordered_multimap{more});
}
