// What is known about an iterator, whether its tag is ours or that of std.
#include "check.hpp"

#include <headstart/iterator.hpp>
#include <headstart/type_traits.hpp>

#include <deque>
#include <forward_list>
#include <iterator>
#include <list>
#include <vector>

namespace hs = headstart;

namespace {
template <class It> inline constexpr auto level = hs::detail::level_of<It>;
using is = hs::detail::level;

template <class It, class Tag>
inline constexpr bool has_tag =
    hs::is_same_v<typename hs::iterator_traits<It>::iterator_category, Tag>;

template <class It, class = void> inline constexpr bool has_types = false;
template <class It>
inline constexpr bool
    has_types<It, hs::void_t<typename hs::iterator_traits<It>::value_type>> =
        true;

/// A tag that derives from one of ours, and one that derives from std's.
struct own : hs::bidirectional_iterator_tag {};
struct from_std : std::random_access_iterator_tag {};
template <class Tag> struct with_tag {
  using iterator_category = Tag;
  using value_type = int;
  using difference_type = long;
  using pointer = int *;
  using reference = int &;
};
struct incomplete;
} // namespace

static_assert(level<int *> == is::contiguous);
static_assert(level<const incomplete *> == is::contiguous);
static_assert(level<std::deque<int>::iterator> == is::random_access);
static_assert(level<std::list<int>::const_iterator> == is::bidirectional);
static_assert(level<std::forward_list<int>::iterator> == is::forward);
static_assert(level<std::istream_iterator<int>> == is::input);
static_assert(level<std::back_insert_iterator<std::vector<int>>> == is::output);
static_assert(level<int> == is::none);
static_assert(level<void *> == is::none);
static_assert(level<const void *> == is::none);
static_assert(level<int (*)()> == is::none);
static_assert(level<with_tag<own>> == is::bidirectional);
static_assert(level<with_tag<from_std>> == is::random_access);
static_assert(level<with_tag<hs::contiguous_iterator_tag>> == is::contiguous);

static_assert(
    has_tag<std::list<int>::iterator, hs::bidirectional_iterator_tag>);
static_assert(has_tag<int *, hs::random_access_iterator_tag>);
static_assert(has_tag<with_tag<own>, own>);
static_assert(hs::is_same_v<hs::iterator_traits<const int *>::value_type, int>);
static_assert(
    hs::is_same_v<hs::iterator_traits<const int *>::reference, const int &>);
static_assert(hs::is_same_v<hs::iterator_traits<int *>::difference_type,
                            decltype(static_cast<int *>(nullptr) -
                                     static_cast<int *>(nullptr))>);
static_assert(!has_types<int>);
static_assert(!has_types<void *>);
static_assert(!has_types<int (*)()>);
static_assert(has_types<incomplete *>);

#if HEADSTART_CONCEPTS
namespace {
// Iterators of C++20, which name only two types.
struct reads_once {
  using value_type = int;
  using difference_type = long;
  int operator*() const;
  reads_once &operator++();
  reads_once operator++(int);
  bool operator==(const reads_once &) const;
};
struct goes_both_ways {
  using value_type = int;
  using difference_type = long;
  int &operator*() const;
  goes_both_ways &operator++();
  goes_both_ways operator++(int);
  goes_both_ways &operator--();
  goes_both_ways operator--(int);
  bool operator==(const goes_both_ways &) const;
};
struct only_writes {
  using difference_type = long;
  int &operator*() const;
  only_writes &operator++();
  only_writes operator++(int);
};
} // namespace
static_assert(level<reads_once> == is::input);
static_assert(level<goes_both_ways> == is::bidirectional);
static_assert(level<only_writes> == is::output);
static_assert(
    hs::is_same_v<hs::iterator_traits<goes_both_ways>::reference, int &>);

// They have only declarations, so they can't be in a namespace without a name.
namespace declared {
struct number {
  int value;
};
/// Has a -> and jumps, but with a distance of its own.
struct jumps_and_points {
  using value_type = number;
  using difference_type = short;
  number &operator*() const;
  const number *operator->() const;
  number &operator[](short) const;
  jumps_and_points &operator++();
  jumps_and_points operator++(int);
  jumps_and_points &operator--();
  jumps_and_points operator--(int);
  jumps_and_points &operator+=(short);
  jumps_and_points &operator-=(short);
  jumps_and_points operator+(short) const;
  friend jumps_and_points operator+(short, const jumps_and_points &);
  jumps_and_points operator-(short) const;
  short operator-(const jumps_and_points &) const;
  bool operator==(const jumps_and_points &) const;
  bool operator<(const jumps_and_points &) const;
  bool operator>(const jumps_and_points &) const;
  bool operator<=(const jumps_and_points &) const;
  bool operator>=(const jumps_and_points &) const;
};
/// The same, but it says itself what it is.
struct says_less : jumps_and_points {
  using iterator_category = std::forward_iterator_tag;
  using reference = const number &;
  using pointer = const number *;
  says_less &operator++();
  says_less operator++(int);
};
} // namespace declared
template <class It> constexpr bool has_traits_of_std() {
  using ours = hs::iterator_traits<It>;
  using theirs = std::iterator_traits<It>;
  return hs::is_same_v<typename ours::iterator_category,
                       typename hs::detail::own_tag<
                           typename theirs::iterator_category>::type> &&
         hs::is_same_v<typename ours::value_type,
                       typename theirs::value_type> &&
         hs::is_same_v<typename ours::difference_type,
                       typename theirs::difference_type> &&
         hs::is_same_v<typename ours::pointer, typename theirs::pointer> &&
         hs::is_same_v<typename ours::reference, typename theirs::reference>;
}
static_assert(level<declared::jumps_and_points> == is::random_access);
static_assert(level<declared::says_less> == is::forward);
static_assert(has_traits_of_std<reads_once>());
static_assert(has_traits_of_std<goes_both_ways>());
static_assert(has_traits_of_std<only_writes>());
static_assert(has_traits_of_std<declared::jumps_and_points>());
static_assert(has_traits_of_std<declared::says_less>());
static_assert(has_traits_of_std<std::back_insert_iterator<std::vector<int>>>());
#endif

TEST(iterator, traits_are_asked_only_while_compiling) {}
