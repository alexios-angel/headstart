// Two ends as one range.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "check.hpp"

#include <headstart/ranges.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

#include <forward_list>
#include <iterator>
#include <list>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;
namespace hr = headstart::ranges;
using hr::subrange_kind;
using hs::detail::level;

namespace {
template <class Tag> using walks = kinds::walker<int, Tag>;
using steps = walks<std::forward_iterator_tag>;

/// Reads each number once, and can't be copied.
struct only_moves {
  using value_type = int;
  using difference_type = int;
  int number = 0;
  constexpr only_moves() = default;
  constexpr explicit only_moves(int first) : number(first) {}
  constexpr only_moves(only_moves &&) = default;
  constexpr only_moves &operator=(only_moves &&) = default;
  constexpr int operator*() const { return number; }
  constexpr only_moves &operator++() {
    ++number;
    return *this;
  }
  constexpr void operator++(int) { ++number; }
};
/// Where it ends.
struct stop {
  int number = 0;
  friend constexpr bool operator==(const only_moves &it, stop end) {
    return it.number == end.number;
  }
};
struct base {
  int x;
};
struct derived : base {
  int y;
};
struct three {
  int *a, *b, *c;
};
} // namespace

// Which kind it is, and which types the guides find.
static_assert(
    std::is_same_v<decltype(hr::subrange((int *)nullptr, (int *)nullptr)),
                   hr::subrange<int *, int *, subrange_kind::sized>>);
static_assert(
    std::is_same_v<decltype(hr::subrange(steps(), steps())),
                   hr::subrange<steps, steps, subrange_kind::unsized>>);
static_assert(std::is_same_v<decltype(hr::subrange(steps(), steps(), 1U)),
                             hr::subrange<steps, steps, subrange_kind::sized>>);
static_assert(std::is_same_v<
              decltype(hr::subrange(std::declval<std::list<int> &>())),
              hr::subrange<std::list<int>::iterator, std::list<int>::iterator,
                           subrange_kind::sized>>);
static_assert(std::is_same_v<
              decltype(hr::subrange(std::declval<std::forward_list<int> &>())),
              hr::subrange<std::forward_list<int>::iterator>>);
static_assert(
    std::is_same_v<
        decltype(hr::subrange(std::declval<std::forward_list<int> &>(), 3U)),
        hr::subrange<std::forward_list<int>::iterator,
                     std::forward_list<int>::iterator, subrange_kind::sized>>);

// It takes no more room than its parts, and is a view that anyone may borrow.
static_assert(sizeof(hr::subrange<int *>) == 2 * sizeof(int *));
static_assert(sizeof(hr::subrange<steps, steps, subrange_kind::sized>) ==
              3 * sizeof(int *));
static_assert(hr::view<hr::subrange<int *>> &&
              hr::borrowed_range<hr::subrange<int *>>);
static_assert(
    hr::sized_range<hr::subrange<int *>> &&
    !hr::sized_range<hr::subrange<steps>> &&
    hr::sized_range<hr::subrange<steps, steps, subrange_kind::sized>>);
static_assert(hr::contiguous_range<hr::subrange<int *>>);

// Its two parts, also when it is const: get() makes a new object.
using part = hr::subrange<int *, const int *>;
static_assert(hs::tuple_size_v<part> == 2 && hs::tuple_size_v<const part> == 2);
static_assert(std::is_same_v<hs::tuple_element_t<0, part>, int *> &&
              std::is_same_v<hs::tuple_element_t<1, part>, const int *> &&
              std::is_same_v<hs::tuple_element_t<0, const part>, int *> &&
              std::is_same_v<hs::tuple_element_t<1, const part>, const int *>);

// What it turns into, and what not. A pointer to a derived class counts in
// other steps than one to its base.
static_assert(std::is_convertible_v<part, hs::pair<int *, const int *>> &&
              std::is_convertible_v<part, hs::tuple<int *, const int *>> &&
              std::is_convertible_v<part, hs::pair<const int *, const int *>>);
// In C++23, clang 16 can't ask whether a range becomes a std::pair.
#if HEADSTART_STD_MAKES_TUPLES &&                                              \
    !(defined(__clang__) && __clang_major__ == 16 && __cplusplus > 202002L)
static_assert(std::is_convertible_v<part, std::pair<int *, const int *>>);
#endif
static_assert(!std::is_convertible_v<part, hs::pair<int *, int *>> &&
              !std::is_convertible_v<part, hs::tuple<int *>> &&
              !std::is_convertible_v<part, three> &&
              !std::is_convertible_v<part, int *>);
static_assert(
    std::is_constructible_v<hr::subrange<const int *>, int *, int *> &&
    !std::is_constructible_v<hr::subrange<int *>, const int *, const int *> &&
    !std::is_constructible_v<hr::subrange<base *>, derived *, derived *> &&
    !std::is_constructible_v<hr::subrange<const base *>, derived *, derived *>);
static_assert(
    !std::is_convertible_v<hr::subrange<derived *>, hs::pair<base *, base *>>);
static_assert(
    std::is_convertible_v<std::vector<int> &,
                          hr::subrange<std::vector<int>::const_iterator>> &&
    !std::is_convertible_v<std::vector<int>,
                           hr::subrange<std::vector<int>::const_iterator>>);
// It has to know its size, or to be told.
static_assert(
    !std::is_constructible_v<hr::subrange<steps, steps, subrange_kind::sized>,
                             steps, steps> &&
    std::is_constructible_v<hr::subrange<steps, steps, subrange_kind::sized>,
                            steps, steps, hs::size_t> &&
    !std::is_constructible_v<hr::subrange<steps>, steps, steps, hs::size_t>);
using listed = std::forward_list<int>;
static_assert(
    !std::is_constructible_v<
        hr::subrange<listed::iterator, listed::iterator, subrange_kind::sized>,
        listed &> &&
    std::is_constructible_v<
        hr::subrange<std::list<int>::iterator, std::list<int>::iterator,
                     subrange_kind::sized>,
        std::list<int> &>);

static_assert(
    std::is_same_v<hr::borrowed_subrange_t<int (&)[3]>, hr::subrange<int *>>);
static_assert(
    std::is_same_v<hr::borrowed_subrange_t<std::vector<int>>, hr::dangling>);

#if HEADSTART_ASKS_STD
namespace {
/// The answers about our type and about the one of std, as a bit for each. What
/// it turns into isn't among them: libstdc++ 14 makes no pair of pointers.
template <class Part, class It, class S, class Size>
consteval unsigned asked() {
  unsigned bits = 0;
  bits |= std::is_default_constructible_v<Part> ? 1U : 0U;
  bits |= std::is_copy_constructible_v<Part> ? 2U : 0U;
  bits |= std::is_move_constructible_v<Part> ? 4U : 0U;
  bits |= std::is_constructible_v<Part, It, S> ? 8U : 0U;
  bits |= std::is_constructible_v<Part, It, S, Size> ? 0x10U : 0U;
  bits |= std::is_constructible_v<Part, std::vector<int> &> ? 0x20U : 0U;
  bits |= std::is_constructible_v<Part, std::vector<int> &, Size> ? 0x40U : 0U;
  bits |= std::is_constructible_v<Part, std::vector<int>> ? 0x80U : 0U;
  bits |= requires(const Part &p) { p.next(); } ? 0x400U : 0U;
  bits |= requires(Part &&p) { static_cast<Part &&>(p).next(); } ? 0x800U : 0U;
  bits |= requires(const Part &p) { p.prev(); } ? 0x1000U : 0U;
  bits |= requires(const Part &p) { p.size(); } ? 0x2000U : 0U;
  bits |= requires(const Part &p) { p.begin(); } ? 0x4000U : 0U;
  bits |= requires(Part &p) { p.begin(); } ? 0x8000U : 0U;
  bits |= requires(const Part &p) { p.back(); } ? 0x10000U : 0U;
  bits |= requires(const Part &p) { p[1]; } ? 0x20000U : 0U;
  bits |= std::is_trivially_copyable_v<Part> ? 0x40000U : 0U;
  bits |= sizeof(Part) << 20;
  return bits;
}
template <class It, class S, bool Sized> struct like_std {
  using size = hs::detail::unsigned_of<hs::iter_difference_t<It>>;
  static constexpr unsigned ours =
      asked<hr::subrange<It, S,
                         Sized ? subrange_kind::sized : subrange_kind::unsized>,
            It, S, size>();
  static constexpr unsigned theirs =
      asked<std::ranges::subrange<It, S,
                                  Sized ? std::ranges::subrange_kind::sized
                                        : std::ranges::subrange_kind::unsized>,
            It, S, size>();
  static_assert(ours == theirs);
  static constexpr bool value = ours == theirs;
};
static_assert(like_std<int *, int *, true>::value &&
              like_std<int *, const int *, true>::value &&
              like_std<steps, steps, false>::value &&
              like_std<steps, steps, true>::value &&
              like_std<walks<std::bidirectional_iterator_tag>,
                       walks<std::bidirectional_iterator_tag>, false>::value &&
              like_std<walks<std::random_access_iterator_tag>,
                       walks<std::random_access_iterator_tag>, true>::value &&
              like_std<std::vector<int>::iterator, std::vector<int>::iterator,
                       true>::value &&
              like_std<only_moves, stop, false>::value &&
              like_std<only_moves, stop, true>::value &&
              like_std<int *, std::unreachable_sentinel_t, false>::value &&
              like_std<int *, std::unreachable_sentinel_t, true>::value);
} // namespace
#endif

CONSTEXPR_TEST(ranges, subrange_is_what_lies_between_two_ends) {
  kinds::each<level::forward>([](auto make) {
    int numbers[] = {1, 2, 3, 4, 5};
    using It = decltype(make(numbers));
    const hr::subrange<It> some(make(numbers + 1), make(numbers + 4));
    int sum = 0;
    for (const int x : some) {
      sum = sum * 10 + x;
    }
    CHECK_EQ(sum, 234);
    CHECK(kinds::place(some.begin()) == numbers + 1);
    CHECK(kinds::place(some.end()) == numbers + 4);
    CHECK(!some.empty() && hr::subrange<It>().empty());
    CHECK_EQ(some.front(), 2);
    if constexpr (hs::random_access_iterator<It>) {
      CHECK_EQ(some.size(), 3U);
      CHECK_EQ(some[2], 4);
    }
  });
}

namespace {
/// A part with a size, which only some iterators know by themselves.
template <class It>
constexpr hr::subrange<It, It, subrange_kind::sized> sized(It first, It last,
                                                           hs::size_t size) {
  if constexpr (hs::sized_sentinel_for<It, It>) {
    return {first, last};
  } else {
    return {first, last, size};
  }
}
} // namespace

CONSTEXPR_TEST(ranges, subrange_moves_its_beginning) {
  kinds::each<level::forward>([](auto make) {
    int numbers[] = {1, 2, 3, 4, 5};
    using It = decltype(make(numbers));
    auto all = sized(make(numbers), make(numbers + 5), 5);
    CHECK_EQ(all.next().front(), 2);
    CHECK_EQ(all.next().size(), 4U);
    CHECK_EQ(all.next(3).front(), 4);
    CHECK(all.next(9).empty() && all.next(9).size() == 0);
    CHECK_EQ(all.size(), 5U);
    CHECK(&all.advance(2) == &all);
    CHECK_EQ(all.front(), 3);
    CHECK_EQ(all.size(), 3U);
    if constexpr (hs::bidirectional_iterator<It>) {
      CHECK_EQ(all.prev().front(), 2);
      CHECK_EQ(all.prev(2).size(), 5U);
      CHECK_EQ(all.advance(-1).front(), 2);
      CHECK_EQ(all.next(-1).size(), 5U);
      CHECK_EQ(all.size(), 4U);
    }
    all.advance(9);
    CHECK(all.empty() && all.size() == 0);
    CHECK_EQ(static_cast<decltype(all) &&>(all).next().size(), 0U);
  });
}

CONSTEXPR_TEST(ranges, subrange_comes_from_a_range) {
  int numbers[] = {1, 2, 3};
  hr::subrange all(numbers);
  CHECK(all.data() == numbers && all.size() == 3);
  const hr::subrange<const int *> read = all;
  CHECK(read.data() == numbers && read.size() == 3);
  hr::subrange<int *, hs::unreachable_sentinel_t, subrange_kind::sized> told(
      hr::subrange<int *, hs::unreachable_sentinel_t>(numbers, {}), 3U);
  CHECK_EQ(told.size(), 3U);
  CHECK_EQ(told.next(2).size(), 1U);
  CHECK_EQ(hr::subrange(told).size(), 3U);
  // This one has a size of its own, and takes it from the other range.
  const hr::subrange<const int *, hs::unreachable_sentinel_t,
                     subrange_kind::sized>
      copy(told);
  CHECK_EQ(copy.size(), 3U);
}

CONSTEXPR_TEST(ranges, subrange_is_a_pair) {
  int numbers[] = {1, 2, 3};
  const hr::subrange all(numbers);
  const auto [first, last] = all;
  CHECK(first == numbers && last == numbers + 3);
  CHECK(hs::get<0>(all) == numbers && hr::get<1>(all) == numbers + 3);
  CHECK(hs::get<0>(hr::subrange(numbers)) == numbers);
  CHECK(hs::get<1>(hr::subrange(numbers)) == numbers + 3);
  const hs::pair<const int *, const int *> pair = all;
  CHECK(pair.first == numbers && pair.second == numbers + 3);
  const hs::tuple<int *, int *> tuple = all;
  CHECK(hs::get<0>(tuple) == numbers && hs::get<1>(tuple) == numbers + 3);
}

CONSTEXPR_TEST(ranges, subrange_gives_away_what_cannot_be_copied) {
  hr::subrange<only_moves, stop> three(only_moves(4), stop{7});
  CHECK(!three.empty());
  three.advance(1);
  int sum = 0;
  for (const int x : three) {
    sum = sum * 10 + x;
  }
  CHECK_EQ(sum, 56);
  auto rest = hr::subrange<only_moves, stop>(only_moves(4), stop{7}).next(2);
  CHECK_EQ(*rest.begin(), 6);
  CHECK_EQ(*hs::get<0>(hr::subrange<only_moves, stop>(only_moves(4), {})), 4);
}

TEST(ranges, subrange_of_a_list_keeps_its_size) { // std::list isn't constexpr
  std::list<int> numbers{1, 2, 3, 4};
  const hr::subrange all(numbers);
  CHECK_EQ(all.size(), 4U);
  CHECK_EQ(all.next(3).size(), 1U);
  CHECK_EQ(all.next(3).front(), 4);
  CHECK_EQ(all.next(3).prev(2).size(), 3U);
}
