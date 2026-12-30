// What functions and comparisons may answer. Where an `if` asks, anything will
// do that it takes, such as an optional. Where the standard asks for something
// that converts to bool, it has to do so by itself.
#include "algorithms/kinds.hpp"

#include <headstart/atomic.hpp>
#include <headstart/expected.hpp>
#include <headstart/forward_list.hpp>
#include <headstart/functional.hpp>
#include <headstart/iterator.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/optional.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/unordered_set.hpp>
#include <headstart/utility.hpp>

#include <iterator>

namespace hs = headstart;
using kinds::answer;
using kinds::hint;

namespace {
struct comes_first {
  constexpr hint operator()(int a, int b) const { return {a < b}; }
};
struct is_same {
  constexpr hint operator()(int a, int b) const { return {a == b}; }
};
constexpr hint is_even(int x) { return {x % 2 == 0}; }

template <class List> HEADSTART_CONSTEXPR20 void check_list() {
  List all = {3, 1, 2, 3, 4};
  CHECK_EQ(all.remove_if(is_even), 2U);
  all.sort(comes_first());
  CHECK_EQ(all.unique(is_same()), 1U);
  List more = {2};
  all.merge(more, comes_first());
  CHECK(all == List{1, 2, 3});
}
} // namespace

CONSTEXPR_20_TEST(answers, lists_take_what_an_if_takes) {
  check_list<hs::list<int>>();
  check_list<hs::forward_list<int>>();
}
CONSTEXPR_20_TEST(answers, maps_take_what_an_if_takes) {
  hs::map<int, int, comes_first> all = {{3, 30}, {1, 10}, {2, 20}};
  CHECK(all.size() == 3U && all.begin()->first == 1);
  CHECK(all.find(3)->second == 30 && !all.contains(4));
  CHECK(all.lower_bound(2)->second == 20 && all.upper_bound(2)->second == 30);
  CHECK(!all.insert({2, 0}).second && all.erase(1) == 1U);
  const auto is_two = [](const auto &one) { return hint{one.first == 2}; };
  CHECK(hs::erase_if(all, is_two) == 1U && all.size() == 1U);
}
CONSTEXPR_20_TEST(answers, tables_take_what_an_if_takes) {
  hs::unordered_set<int, hs::hash<int>, is_same> all = {3, 1, 2, 3};
  CHECK(all.size() == 3U && all.contains(2) && !all.contains(4));
  CHECK(hs::erase_if(all, is_even) == 1U && all.size() == 2U);
}

namespace {
/// A number whose comparisons give something else than a bool.
template <class Answer> struct asked {
  int value = 0;
  friend constexpr Answer operator==(const asked &a, const asked &b) {
    return {a.value == b.value};
  }
  friend constexpr Answer operator<(const asked &a, const asked &b) {
    return {a.value < b.value};
  }
};
using number = asked<answer>;

template <class T, class = void> inline constexpr bool has_equal = false;
template <class T>
inline constexpr bool
    has_equal<T, hs::void_t<decltype(hs::declval<const T &>() ==
                                     hs::declval<const T &>())>> = true;
} // namespace

CONSTEXPR_TEST(answers, optional_takes_what_turns_into_a_bool) {
  const hs::optional<number> none;
  const hs::optional<number> two(number{2});
  const hs::optional<number> three(number{3});
  CHECK(two == two && !(two == three) && !(two == none));
  CHECK(two < three && none < two);
  CHECK(two == number{2} && number{2} < three);
  static_assert(has_equal<hs::optional<number>>);
  static_assert(!has_equal<hs::optional<asked<hint>>>);
}
CONSTEXPR_TEST(answers, expected_takes_what_turns_into_a_bool) {
  using result = hs::expected<number, number>;
  const result two(number{2});
  const result failed(hs::unexpect, number{2});
  CHECK(two == two && !(two == failed) && failed == failed);
  CHECK(two == number{2} && failed == hs::unexpected<number>(number{2}));
  const hs::expected<void, number> nothing(hs::unexpect, number{4});
  CHECK(nothing == nothing);
  static_assert(has_equal<result>);
  static_assert(!has_equal<hs::expected<asked<hint>, int>>);
}

namespace {
/// An iterator whose comparisons give an answer.
struct asked_place {
  using iterator_category = std::bidirectional_iterator_tag;
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  using pointer = const int *;
  using reference = const int &;

  const int *at = nullptr;

  constexpr reference operator*() const { return *at; }
  constexpr asked_place &operator++() {
    ++at;
    return *this;
  }
  constexpr asked_place operator++(int) { return asked_place{at++}; }
  constexpr asked_place &operator--() {
    --at;
    return *this;
  }
  constexpr asked_place operator--(int) { return asked_place{at--}; }
  friend constexpr answer operator==(asked_place a, asked_place b) {
    return {a.at == b.at};
  }
  friend constexpr answer operator!=(asked_place a, asked_place b) {
    return {a.at != b.at};
  }
  friend constexpr answer operator<(asked_place a, asked_place b) {
    return {a.at < b.at};
  }
  friend constexpr answer operator>(asked_place a, asked_place b) {
    return {a.at > b.at};
  }
};
} // namespace

CONSTEXPR_TEST(answers, adaptors_take_what_turns_into_a_bool) {
  const int row[] = {1, 2, 3};
  const hs::reverse_iterator<asked_place> first(asked_place{row + 3});
  const hs::reverse_iterator<asked_place> last(asked_place{row});
  CHECK(first == first && first != last && first < last && *first == 3);
  CHECK(asked_place{row + 1} > asked_place{row});
  const hs::move_iterator<asked_place> begin(asked_place{row});
  const hs::move_iterator<asked_place> end(asked_place{row + 3});
  CHECK(begin == begin && begin != end && begin < end && *begin == 1);
}

namespace {
/// Has bytes between its members, so a constant can't compare all bytes.
struct padded {
  char letter;
  int value;
  friend constexpr answer operator==(const padded &a, const padded &b) {
    return {a.letter == b.letter && a.value == b.value};
  }
};
constexpr bool is_exchanged() {
  hs::atomic<padded> one{padded{'a', 1}};
  padded expected{'a', 1};
  return one.compare_exchange_strong(expected, padded{'b', 2}) &&
         one.load().value == 2;
}
static_assert(is_exchanged());
} // namespace
