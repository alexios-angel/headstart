// Containers with the elements of a range.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/deque.hpp>
#include <headstart/map.hpp>
#include <headstart/ranges.hpp>
#include <headstart/set.hpp>
#include <headstart/string.hpp>
#include <headstart/tuple.hpp>
#include <headstart/vector.hpp>

#include <type_traits>
#include <vector>

namespace hs = headstart;
namespace views = hs::views;
using hs::detail::level;

namespace {
constexpr auto is_even = [](int n) { return n % 2 == 0; };

template <class C> constexpr bool holds(const C &container, auto... wanted) {
  const int all[] = {wanted..., 0};
  const int *next = all;
  for (const auto n : container) {
    if (next == all + sizeof...(wanted) || n != *next++) {
      return false;
    }
  }
  return next == all + sizeof...(wanted);
}

CONSTEXPR_20_TEST(ranges, to_makes_a_container) {
  int numbers[] = {1, 2, 3, 4};
  CHECK(holds(hs::ranges::to<hs::vector<int>>(numbers), 1, 2, 3, 4));
  CHECK(holds(numbers | hs::ranges::to<hs::vector<int>>(), 1, 2, 3, 4));
  CHECK(holds(numbers | views::filter(is_even) | hs::ranges::to<hs::vector>(),
              2, 4));
  CHECK(holds(hs::ranges::to<hs::vector>(views::iota(1) | views::take(3)), 1, 2,
              3));
  kinds::each<level::input>([&](auto make) {
    const hs::ranges::subrange part(make(numbers), make(numbers + 4));
    CHECK(holds(part | hs::ranges::to<hs::vector>(), 1, 2, 3, 4));
    CHECK(holds(part | hs::ranges::to<hs::vector<long>>(), 1, 2, 3, 4));
  });
  auto made = numbers | hs::ranges::to<hs::vector>();
  static_assert(std::is_same_v<decltype(made), hs::vector<int>>);
  // A container that is moved in keeps its room.
  const int *place = made.data();
  const auto moved =
      hs::ranges::to<hs::vector<int>>(static_cast<hs::vector<int> &&>(made));
  CHECK(moved.data() == place);
}

CONSTEXPR_20_TEST(ranges, to_makes_the_inner_containers) {
  const hs::string_view text = "some short words";
  const auto words =
      text | views::split(' ') | hs::ranges::to<hs::vector<hs::string>>();
  CHECK_EQ(words.size(), 3U);
  CHECK(words[0] == "some");
  CHECK(words[2] == "words");
  const int rows[2][3] = {{1, 2, 3}, {4, 5, 6}};
  const auto table = rows | hs::ranges::to<hs::vector<hs::vector<int>>>();
  CHECK_EQ(table.size(), 2U);
  CHECK(holds(table[1], 4, 5, 6));
}

TEST(ranges, to_makes_all_kinds_of_containers) {
  const int numbers[] = {3, 1, 2, 1};
  CHECK(holds(numbers | hs::ranges::to<hs::set>(), 1, 2, 3));
  CHECK(holds(numbers | hs::ranges::to<hs::deque>(), 3, 1, 2, 1));
  // What follows the range goes to the constructor.
  CHECK(holds(numbers |
                  hs::ranges::to<hs::set<int, hs::greater<>>>(hs::greater<>()),
              3, 2, 1));
  CHECK(holds(hs::ranges::to<hs::set>(numbers, hs::greater<int>()), 3, 2, 1));
  const auto squares =
      numbers | views::transform([](int n) { return hs::pair(n, n * n); }) |
      hs::ranges::to<hs::map>();
  static_assert(std::is_same_v<decltype(squares), const hs::map<int, int>>);
  CHECK_EQ(squares.at(3), 9);
  // The containers of std don't know from_range of Headstart.
  CHECK(holds(numbers | views::filter(is_even) |
                  hs::ranges::to<std::vector<int>>(),
              2));
  CHECK(holds(numbers | hs::ranges::to<std::vector>(), 3, 1, 2, 1));
}

/// Containers that can do one thing each.
struct bare {
  int values[8] = {};
  int count = 0;
  constexpr const int *begin() const { return values; }
  constexpr const int *end() const { return values + count; }
};
struct with_emplace_back : bare {
  constexpr void emplace_back(int n) { values[count++] = n; }
  // It has the others, too, but nobody should take them.
  constexpr void push_back(int /*n*/) {}
  constexpr void insert(const int * /*where*/, int /*n*/) {}
};
struct with_push_back : bare {
  constexpr void push_back(int n) { values[count++] = n; }
};
struct with_emplace : bare {
  constexpr void emplace(const int *where, int n) {
    values[where - values] = n;
    ++count;
  }
};
struct with_insert : bare {
  int start = 0;
  constexpr explicit with_insert(int from = 0) : start(from) {}
  constexpr void insert(const int *where, int n) {
    values[where - values] = start + n;
    ++count;
  }
};
struct with_room : with_push_back {
  hs::size_t room = 0;
  int reserved = 0;
  constexpr void reserve(hs::size_t n) {
    room = n;
    ++reserved;
  }
  constexpr hs::size_t size() const { return static_cast<hs::size_t>(count); }
  constexpr hs::size_t capacity() const { return room; }
  static constexpr hs::size_t max_size() { return 8; }
};
struct from_iterators : bare {
  template <class It> constexpr from_iterators(It first, It last) {
    for (; first != last; ++first) {
      values[count++] = *first;
    }
  }
};
CONSTEXPR_TEST(ranges, to_takes_the_best_way_of_a_container) {
  const int numbers[] = {1, 2, 3};
  CHECK(holds(numbers | hs::ranges::to<with_emplace_back>(), 1, 2, 3));
  CHECK(holds(numbers | hs::ranges::to<with_push_back>(), 1, 2, 3));
  CHECK(holds(numbers | hs::ranges::to<with_emplace>(), 1, 2, 3));
  CHECK(holds(numbers | hs::ranges::to<with_insert>(), 1, 2, 3));
  CHECK(holds(numbers | hs::ranges::to<with_insert>(5), 6, 7, 8));
  CHECK(holds(numbers | hs::ranges::to<from_iterators>(), 1, 2, 3));
  const auto roomy = numbers | hs::ranges::to<with_room>();
  CHECK_EQ(roomy.reserved, 1);
  CHECK_EQ(roomy.room, 3U);
  // Nobody knows how many these are.
  const auto even =
      numbers | views::filter(is_even) | hs::ranges::to<with_room>();
  CHECK_EQ(even.reserved, 0);
  CHECK(holds(even, 2));
}

/// It isn't a range, but it is made from one.
struct total {
  int sum = 0;
  template <hs::ranges::input_range R> constexpr explicit total(R &&range) {
    for (const int n : range) {
      sum += n;
    }
  }
};
#if HEADSTART_EXCEPTIONS
template <class C, class R> bool is_too_short_for(const R &range) {
  try {
    static_cast<void>(range | hs::ranges::to<C>());
  } catch (const hs::length_error &) {
    return true;
  }
  return false;
}
/// A size_t with 32 bits can't say how many these are. It would say 3.
TEST(ranges, to_refuses_more_than_a_container_can_have) {
  constexpr long long many = (1LL << 62) + 3;
  const auto row = views::iota(0LL, many);
  CHECK(is_too_short_for<hs::vector<long long>>(row));
  CHECK(is_too_short_for<hs::deque<long long>>(row));
  CHECK(!is_too_short_for<hs::vector<long long>>(views::iota(0LL, 3LL)));
  // Modulo 2^64 these have no combination at all.
  const auto some = views::iota(0, 1 << 22);
  const auto all = views::cartesian_product(some, some, some);
  CHECK(is_too_short_for<hs::vector<hs::tuple<int, int, int>>>(all));
}
#endif

CONSTEXPR_TEST(ranges, to_makes_other_classes) {
  const int numbers[] = {1, 2, 3};
  CHECK_EQ((numbers | hs::ranges::to<total>()).sum, 6);
  const auto sum_of_even = views::filter(is_even) | hs::ranges::to<total>();
  CHECK_EQ(sum_of_even(numbers).sum, 2);
}

template <class C, class R>
concept becomes = requires(R &&range) {
  hs::ranges::to<C>(static_cast<R &&>(range));
  static_cast<R &&>(range) | hs::ranges::to<C>();
};
static_assert(becomes<hs::vector<int>, int (&)[3]>);
static_assert(!becomes<hs::string_view, hs::string &>);
static_assert(!becomes<hs::vector<int>, int>);
} // namespace
