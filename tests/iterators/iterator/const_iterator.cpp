// Iterators through which nobody can change an element.
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/iterator.hpp>
#include <headstart/utility.hpp>

#include <iterator>

namespace hs = headstart;
using hs::basic_const_iterator;
using hs::detail::level;

namespace {
/// Makes its elements when they are asked for.
struct squares {
  using value_type = int;
  using difference_type = hs::ptrdiff_t;
  int root = 0;
  constexpr int operator*() const { return root * root; }
  constexpr squares &operator++() {
    ++root;
    return *this;
  }
  constexpr squares operator++(int) { return {root++}; }
  friend constexpr bool operator==(squares, squares) = default;
};
/// The end of an array whose last element is 0.
struct at_zero {
  friend constexpr bool operator==(const int *it, at_zero) { return *it == 0; }
};
/// An end that knows how far away it is.
struct at_place {
  int *end = nullptr;
  friend constexpr bool operator==(int *it, at_place last) {
    return it == last.end;
  }
  friend constexpr hs::ptrdiff_t operator-(int *it, at_place last) {
    return it - last.end;
  }
  friend constexpr hs::ptrdiff_t operator-(at_place last, int *it) {
    return last.end - it;
  }
};
struct point {
  int x = 0;
};

template <class Tag> using walk = kinds::walker<int, Tag>;
using walk_once = walk<hs::input_iterator_tag>;
using walk_on = walk<hs::forward_iterator_tag>;
using walk_back = walk<hs::bidirectional_iterator_tag>;
using walk_far = walk<hs::random_access_iterator_tag>;

template <class A, class B>
concept differ = requires(A a, B b) { a - b; };
template <class A, class B>
concept in_order = requires(A a, B b) { a < b; };
template <class It, class T>
concept writes = requires(It it, T value) { *it = value; };
} // namespace

CONSTEXPR_TEST(iterator, const_iterator_wraps_only_what_can_write) {
  static_assert(hs::same_as<hs::const_iterator<int *>, //
                            basic_const_iterator<int *>>);
  static_assert(hs::same_as<hs::const_iterator<const int *>, const int *>);
  static_assert(hs::same_as<hs::const_iterator<squares>, squares>);
  CHECK(hs::make_const_iterator(squares{2}) == squares{2});
  static_assert(hs::same_as<hs::const_iterator<basic_const_iterator<int *>>,
                            basic_const_iterator<int *>>);
  static_assert(hs::same_as<hs::const_sentinel<int *>, //
                            basic_const_iterator<int *>>);
  static_assert(hs::same_as<hs::const_sentinel<const int *>, const int *>);
  static_assert(hs::same_as<hs::const_sentinel<at_zero>, at_zero>);

  static_assert(hs::same_as<hs::iter_const_reference_t<int *>, const int &>);
  static_assert(hs::same_as<hs::iter_const_reference_t<squares>, int>);
  static_assert(
      hs::same_as<hs::iter_const_reference_t<hs::move_iterator<int *>>,
                  const int &&>);

  int numbers[] = {1, 2, 3};
  auto it = hs::make_const_iterator(numbers);
  static_assert(hs::same_as<decltype(it), basic_const_iterator<int *>>);
  static_assert(!writes<decltype(it), int> && writes<int *, int>);
  CHECK(it.base() == numbers);
  auto last = hs::make_const_sentinel(numbers + 3);
  static_assert(hs::same_as<decltype(last), decltype(it)>);
  CHECK_EQ(last - it, 3);
  static_assert(
      hs::same_as<decltype(hs::make_const_iterator(hs::as_const(numbers) + 0)),
                  const int *>);
  static_assert(noexcept(hs::make_const_iterator(numbers + 0)));
  static_assert(noexcept(hs::make_const_sentinel(at_zero())));
}

CONSTEXPR_TEST(iterator, const_iterators_take_the_same_steps) {
  int numbers[] = {1, 2, 3, 4};
  kinds::each<level::input>([&](auto make) {
    auto it = hs::make_const_iterator(make(numbers));
    static_assert(hs::same_as<decltype(*it), const int &>);
    static_assert(hs::same_as<decltype(it.operator->()), const int *>);
    CHECK_EQ(*it, 1);
    CHECK(it.operator->() == numbers);
    CHECK_EQ(*++it, 2);
    CHECK(kinds::place(it.base()) == numbers + 1);
    it++;
    CHECK_EQ(*it, 3);
    CHECK(it == hs::make_const_iterator(make(numbers + 2)));
    CHECK(it != hs::make_const_iterator(make(numbers)));
  });
  kinds::each<level::forward>([&](auto make) {
    auto it = hs::make_const_iterator(make(numbers));
    CHECK_EQ(*it++, 1);
    CHECK_EQ(*it, 2);
  });
  kinds::each<level::bidirectional>([&](auto make) {
    auto it = hs::make_const_iterator(make(numbers + 3));
    CHECK_EQ(*it--, 4);
    CHECK_EQ(*--it, 2);
  });
  kinds::each<level::random_access>([&](auto make) {
    auto it = hs::make_const_iterator(make(numbers));
    it += 3;
    CHECK_EQ(*it, 4);
    it -= 2;
    CHECK_EQ(*it, 2);
    CHECK_EQ(it[1], 3);
    static_assert(hs::same_as<decltype(it[1]), const int &>);
    CHECK_EQ(*(it + 2), 4);
    CHECK_EQ(*(2 + it), 4);
    CHECK_EQ(*(it - 1), 1);
    CHECK_EQ(it + 2 - it, 2);
  });
}

CONSTEXPR_TEST(iterator, const_iterators_compare_with_what_is_inside) {
  int numbers[] = {1, 2, 3, 0};
  int *second = numbers + 1;
  const int *third = numbers + 2;
  const basic_const_iterator<int *> it = second;
  CHECK(it == second && second == it && it != third && third != it);
  CHECK(it < third && it <= third && !(it > third) && !(it >= third));
  CHECK(third > it && third >= it && !(third < it) && !(third <= it));
  CHECK(it <= second && second >= it && !(it < second) && !(second < it));
  CHECK_EQ(third - it, 1);
  CHECK_EQ(it - third, -1);
  CHECK(it < it + 1 && it + 1 > it && it <= it && it >= it);
#if HEADSTART_SPACESHIP
  CHECK((it <=> it + 1) < 0);
  CHECK((it <=> third) < 0);
  CHECK((third <=> it) > 0);
#endif

  // Two that differ in what is inside.
  const basic_const_iterator<const int *> other = it;
  CHECK(it == other && other == it && it <= other && other - it == 0);
  CHECK(other < it + 1 && it < other + 1);
#if HEADSTART_SPACESHIP
  CHECK((it <=> other) == 0);
  CHECK((other <=> it) == 0);
#endif

  CHECK(it != at_zero() && at_zero() != it);
  CHECK(it + 2 == at_zero());
  const at_place last{numbers + 3};
  CHECK(it != last && last == it + 2);
  CHECK_EQ(last - it, 2);
  CHECK_EQ(it - last, -2);
  static_assert(!differ<basic_const_iterator<int *>, at_zero>);
  static_assert(!in_order<basic_const_iterator<int *>, at_zero>);
  static_assert(!in_order<basic_const_iterator<walk_back>, walk_back>);
  static_assert(!differ<basic_const_iterator<int *>, char *>);
}

CONSTEXPR_TEST(iterator, const_iterators_become_others_that_only_read) {
  int numbers[] = {1, 2, 3};
  const basic_const_iterator<int *> it = numbers + 1;
  const int *pointer = it;
  CHECK_EQ(*pointer, 2);
  pointer = basic_const_iterator<int *>(numbers);
  CHECK_EQ(*pointer, 1);
  static_assert(!hs::is_convertible_v<basic_const_iterator<int *>, int *>);
  static_assert(!hs::is_convertible_v<basic_const_iterator<int *>, bool>);
  static_assert(!hs::is_convertible_v<basic_const_iterator<const int *>,
                                      basic_const_iterator<int *>>);

  static_assert(
      hs::same_as<hs::common_type_t<basic_const_iterator<int *>, int *>,
                  basic_const_iterator<int *>>);
  static_assert(
      hs::same_as<hs::common_type_t<const int *, basic_const_iterator<int *>>,
                  basic_const_iterator<const int *>>);
  static_assert(hs::same_as<hs::common_type_t<basic_const_iterator<const int *>,
                                              basic_const_iterator<int *>>,
                            basic_const_iterator<const int *>>);
  static_assert(hs::totally_ordered_with<basic_const_iterator<int *>, int *>);
  static_assert(hs::totally_ordered_with<basic_const_iterator<int *>,
                                         basic_const_iterator<const int *>>);
}

CONSTEXPR_TEST(iterator, const_iterators_give_no_element_away) {
  point points[] = {{4}};
  const basic_const_iterator<point *> it = points;
  static_assert(hs::same_as<decltype(hs::ranges::iter_move(it)), //
                            const point &&>);
  static_assert(
      hs::same_as<hs::iter_rvalue_reference_t<decltype(it)>, const point &&>);
  static_assert(noexcept(hs::ranges::iter_move(it)));
  CHECK_EQ(hs::ranges::iter_move(it).x, 4);
  CHECK_EQ(it->x, 4);
  static_assert(!hs::indirectly_writable<decltype(it), point>);

  const auto moving = hs::make_const_iterator(hs::move_iterator(points));
  static_assert(hs::same_as<decltype(*moving), const point &&>);
  CHECK_EQ((*moving).x, 4);
}

namespace {
template <class It, class Tag>
constexpr bool promises =
    hs::same_as<typename basic_const_iterator<It>::iterator_concept, Tag>;
template <class It>
concept has_old_name = requires { typename It::iterator_category; };
template <class It, class Tag>
constexpr bool promised_before =
    hs::same_as<typename basic_const_iterator<It>::iterator_category, Tag>;

static_assert(promises<int *, std::contiguous_iterator_tag>);
static_assert(promises<walk_back, std::bidirectional_iterator_tag>);
static_assert(promises<walk_on, std::forward_iterator_tag>);
static_assert(promises<walk_once, std::input_iterator_tag>);
static_assert(promises<squares, std::forward_iterator_tag>);
static_assert(promised_before<int *, std::random_access_iterator_tag>);
static_assert(promised_before<walk_back, std::bidirectional_iterator_tag>);
static_assert(promised_before<squares, std::input_iterator_tag>);
static_assert(!has_old_name<basic_const_iterator<walk_once>>);

static_assert(hs::contiguous_iterator<basic_const_iterator<int *>>);
static_assert(std::contiguous_iterator<basic_const_iterator<int *>>);
static_assert(hs::bidirectional_iterator<basic_const_iterator<walk_back>>);
static_assert(!hs::random_access_iterator<basic_const_iterator<walk_back>>);
static_assert(hs::input_iterator<basic_const_iterator<walk_once>>);
static_assert(!hs::forward_iterator<basic_const_iterator<walk_once>>);
static_assert(hs::totally_ordered<basic_const_iterator<int *>>);
// The operators of one are found for the other, too, and mustn't ask for ever.
using inside =
    kinds::walker<basic_const_iterator<int *>, hs::random_access_iterator_tag>;
static_assert(hs::random_access_iterator<basic_const_iterator<inside>>);
static_assert(hs::random_access_iterator<inside>);
using from_behind = hs::reverse_iterator<basic_const_iterator<walk_far>>;
static_assert(hs::random_access_iterator<from_behind>);
static_assert(hs::totally_ordered<from_behind>);
static_assert(hs::random_access_iterator<hs::reverse_iterator<inside>>);

#if __cpp_lib_ranges_as_const
template <class It> consteval bool is_like_std() {
  using ours = basic_const_iterator<It>;
  using theirs = std::basic_const_iterator<It>;
  static_assert(std::is_same_v<typename ours::iterator_concept,
                               typename theirs::iterator_concept>);
  static_assert(has_old_name<ours> == has_old_name<theirs>);
  if constexpr (has_old_name<ours>) {
    static_assert(std::is_same_v<typename ours::iterator_category,
                                 typename theirs::iterator_category>);
  }
  static_assert(std::is_same_v<std::iter_reference_t<ours>,
                               std::iter_reference_t<theirs>>);
  static_assert(std::is_same_v<std::iter_rvalue_reference_t<ours>,
                               std::iter_rvalue_reference_t<theirs>>);
  static_assert(std::is_same_v<hs::iter_const_reference_t<It>,
                               std::iter_const_reference_t<It>>);
  return std::is_same_v<hs::const_iterator<It>, It> ==
         std::is_same_v<std::const_iterator<It>, It>;
}
static_assert(is_like_std<int *>() && is_like_std<const int *>());
static_assert(is_like_std<volatile int *>());
static_assert(is_like_std<squares>());
static_assert(is_like_std<std::move_iterator<int *>>());
#endif
} // namespace
