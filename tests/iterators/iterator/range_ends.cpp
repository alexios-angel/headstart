// Where a range begins and ends: ranges::begin, end, size and the like.
// needs: c++20
#include "check.hpp"

#include <headstart/iterator.hpp>

#include <array>
#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <list>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

// Older libraries follow rules that have changed since.
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;

#if HEADSTART_ASKS_STD
namespace asked {
/// Whether two functions take the same types and give the same, asked for an
/// object that stays, for one that only reads, and for two that go away.
template <class F, class G, class T> consteval bool gives_the_same() {
  if constexpr (std::is_invocable_v<F, T> && std::is_invocable_v<G, T>) {
    return std::is_same_v<std::invoke_result_t<F, T>,
                          std::invoke_result_t<G, T>> &&
           std::is_nothrow_invocable_v<F, T> ==
               std::is_nothrow_invocable_v<G, T>;
  } else {
    return std::is_invocable_v<F, T> == std::is_invocable_v<G, T>;
  }
}
template <class F, class G, class T> consteval bool is_alike() {
  return gives_the_same<F, G, T &>() && gives_the_same<F, G, const T &>() &&
         gives_the_same<F, G, T>() && gives_the_same<F, G, const T>();
}
/// An error names the type and the line of the function.
template <class T> struct like_std {
#define HEADSTART_SAME(name)                                                   \
  static_assert(                                                               \
      is_alike<decltype(hs::ranges::name), decltype(std::ranges::name), T>())
  HEADSTART_SAME(begin);
  HEADSTART_SAME(end);
  HEADSTART_SAME(size);
  HEADSTART_SAME(ssize);
  HEADSTART_SAME(empty);
  HEADSTART_SAME(data);
#undef HEADSTART_SAME
  static constexpr bool value = true;
};
template <class... T>
inline constexpr bool all_like_std = (like_std<T>::value && ...);

/// It has functions beside it, and no members.
struct has_friends {
  friend int *begin(has_friends &) noexcept;
  friend const int *begin(const has_friends &);
  friend int *end(has_friends &) noexcept;
  friend const int *end(const has_friends &);
  friend unsigned size(const has_friends &);
};
struct has_a_small_size {
  unsigned char size() const;
};
/// Its members don't give what they should.
struct has_wrong_members {
  void begin();
  int end();
  bool size();
  void empty();
  void *data();
};
/// Its members are wrong, but the functions beside it are good.
struct has_both : has_wrong_members {
  friend short *begin(has_both &);
  friend short *end(has_both &);
  friend char size(const has_both &);
};
struct has_no_end {
  int *begin() const;
};
struct knows_if_empty {
  explicit operator bool() const;
  knows_if_empty empty() const;
};
/// What reads from a source: it can be asked for its elements only once.
struct reads_once {
  struct iterator {
    using value_type = int;
    using difference_type = int;
    int operator*() const;
    iterator &operator++();
    void operator++(int);
    friend bool operator==(const iterator &, std::default_sentinel_t);
  };
  iterator begin();
  std::default_sentinel_t end();
};
enum class color { red };
const color *begin(color);
const color *end(color);
struct incomplete;

static_assert(
    all_like_std<int[3], const int[3], int[2][3], int[], std::string>);
static_assert(
    all_like_std<std::vector<int>, std::vector<bool>, std::list<int>,
                 std::forward_list<int>, std::map<int, int>, std::array<int, 3>,
                 std::array<int, 0>, std::initializer_list<int>,
                 std::list<incomplete *>>);
static_assert(all_like_std<has_friends, has_wrong_members, has_both, has_no_end,
                           knows_if_empty, reads_once, has_a_small_size, color,
                           int, int *>);
} // namespace asked
#endif

namespace {
/// A range that says how long it is, but only from both ends.
struct row {
  int values[3] = {1, 2, 3};
  constexpr int *begin() { return values; }
  constexpr const int *begin() const { return values; }
  constexpr int *end() { return values + 3; }
  constexpr const int *end() const { return values + 3; }
};
/// It only looks at a row, and has a size() that is wrong.
struct look {
  const row *from;
  constexpr const int *begin() const { return from->begin(); }
  constexpr const int *end() const { return from->end(); }
  constexpr int size() const { return 99; }
};
/// A text that ends at a zero, so nobody knows how long it is.
struct text {
  struct zero {
    friend constexpr bool operator==(const char *it, zero) { return *it == 0; }
  };
  const char *first;
  constexpr const char *begin() const { return first; }
  constexpr zero end() const { return {}; }
};
/// Goes to the back with functions of its own.
struct knows_both_ways : row {
  constexpr const int *rbegin() const { return values + 1; }
  constexpr const int *rend() const { return values + 2; }
};
} // namespace
template <>
inline constexpr bool hs::ranges::enable_borrowed_range<look> = true;
template <> inline constexpr bool hs::ranges::disable_sized_range<look> = true;

CONSTEXPR_TEST(iterator, ranges_ends_of_arrays_and_classes) {
  int array[] = {4, 5, 6};
  CHECK(hs::ranges::begin(array) == array);
  CHECK(hs::ranges::end(array) == array + 3);
  CHECK_EQ(*hs::ranges::rbegin(array), 6);
  CHECK(hs::ranges::rend(array).base() == array);
  CHECK_EQ(hs::ranges::size(array), 3U);
  CHECK_EQ(hs::ranges::ssize(array), 3);
  CHECK(!hs::ranges::empty(array));
  CHECK(hs::ranges::data(array) == array);
  row r;
  CHECK_EQ(hs::ranges::end(r) - hs::ranges::begin(r), 3);
  CHECK_EQ(hs::ranges::size(r), 3U);
  CHECK_EQ(hs::ranges::ssize(r), 3);
  CHECK(!hs::ranges::empty(r));
  *hs::ranges::data(r) = 7;
  CHECK_EQ(*hs::ranges::cbegin(r), 7);
  CHECK_EQ(hs::ranges::cend(r) - hs::ranges::cbegin(r), 3);
  CHECK_EQ(*hs::ranges::crbegin(r), 3);
  CHECK(hs::ranges::crend(r).base() == r.values);
  CHECK(hs::ranges::cdata(r) == r.values);
  static_assert(std::is_same_v<decltype(hs::ranges::cdata(r)), const int *>);
  CHECK(hs::ranges::empty(text{""}) && !hs::ranges::empty(text{"a"}));
}

CONSTEXPR_TEST(iterator, ranges_ends_ask_the_type_first) {
  const row r;
  CHECK_EQ(*hs::ranges::begin(look{&r}), 1); // It may go away.
  CHECK_EQ(*hs::ranges::rbegin(look{&r}), 3);
  CHECK_EQ(hs::ranges::size(look{&r}), 3U);
  CHECK_EQ(hs::ranges::size(row()), 3U);
  CHECK(!hs::ranges::empty(row()));
  const knows_both_ways k;
  CHECK_EQ(*hs::ranges::rbegin(k), 2);
  CHECK_EQ(hs::ranges::rend(k) - hs::ranges::rbegin(k), 1);
}

namespace {
/// It says where it begins and ends, and nothing else.
struct two_ends {
  int numbers[3] = {1, 2, 3};
  [[nodiscard]] constexpr const int *begin() const { return numbers; }
  [[nodiscard]] constexpr const int *end() const { return numbers + 3; }
};
} // namespace
CONSTEXPR_TEST(iterator, a_range_can_be_read_without_a_way_to_change_it) {
  int numbers[] = {1, 2, 3};
  CHECK_EQ(*hs::ranges::cbegin(numbers), 1);
  CHECK(hs::ranges::cend(numbers) == numbers + 3);
  CHECK_EQ(*hs::ranges::crbegin(numbers), 3);
  CHECK(hs::ranges::crend(numbers) == hs::ranges::rend(numbers));
  CHECK(hs::ranges::cdata(numbers) == numbers);
  CHECK(!hs::ranges::empty(two_ends()));
}
CONSTEXPR_TEST(iterator, iter_move_moves_out_of_a_move_iterator) {
  int number = 4;
  const hs::move_iterator<int *> at(&number);
  CHECK_EQ(hs::ranges::iter_move(at), 4);
}
