// The iterators of Headstart have to fulfil the same concepts as those of std.
// needs: c++20
#include "../../algorithms/range_kinds.hpp"
#include "../concepts_of.hpp"

#include <headstart/iterator.hpp>

#include <compare>
#include <iterator>
#include <list>
#include <type_traits>
#include <vector>

namespace hs = headstart;

// Its functions have no bodies, as nothing here runs. So it can't be in a
// namespace without a name.
namespace adapted {
/// Reads each element once, and can't be copied.
struct only_moves {
  using value_type = int;
  using difference_type = long;
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
  int operator*() const;
  only_moves &operator++();
  void operator++(int);
};
/// Goes only forward, and makes its elements. It names no tag.
struct makes_values {
  using value_type = int;
  using difference_type = long;
  int operator*() const;
  makes_values &operator++();
  makes_values operator++(int);
  bool operator==(const makes_values &) const;
};
/// Two that can be compared, although there is nothing in which both fit.
template <class... Others> struct counts {
  using value_type = int;
  using difference_type = int;
  int &operator*() const;
  counts &operator++();
  counts operator++(int);
  bool operator==(const counts &) const;
  std::strong_ordering operator<=>(const counts &) const;
  template <class Other>
    requires(std::is_same_v<Other, Others> || ...)
  bool operator==(const Other &) const;
  template <class Other>
    requires(std::is_same_v<Other, Others> || ...)
  std::strong_ordering operator<=>(const Other &) const;
};

/// The concept that an iterator names itself, or void.
template <class It> struct named_concept {
  using type = void;
};
template <class It>
  requires requires { typename It::iterator_concept; }
struct named_concept<It> {
  using type = typename It::iterator_concept;
};
template <class Ours, class Theirs>
inline constexpr bool alike =
    concepts_of::ours<Ours>() == concepts_of::theirs<Theirs>() &&
    std::is_same_v<typename named_concept<Ours>::type,
                   typename named_concept<Theirs>::type>;
static_assert(alike<hs::reverse_iterator<int *>, std::reverse_iterator<int *>>);
static_assert(alike<hs::reverse_iterator<std::list<int>::iterator>,
                    std::reverse_iterator<std::list<int>::iterator>>);
static_assert(alike<hs::reverse_iterator<kinds::counter>,
                    std::reverse_iterator<kinds::counter>>);
// Before that, one of std could read its elements only once.
#if __cpp_lib_move_iterator_concept >= 202207L
static_assert(alike<hs::move_iterator<int *>, std::move_iterator<int *>>);
static_assert(alike<hs::move_iterator<std::list<int>::iterator>,
                    std::move_iterator<std::list<int>::iterator>>);
static_assert(alike<hs::move_iterator<kinds::counter>,
                    std::move_iterator<kinds::counter>>);
static_assert(
    alike<hs::move_iterator<makes_values>, std::move_iterator<makes_values>>);
static_assert(
    alike<hs::move_iterator<only_moves>, std::move_iterator<only_moves>>);
#endif
static_assert(hs::random_access_iterator<hs::move_iterator<kinds::counter>>);
static_assert(hs::forward_iterator<hs::move_iterator<makes_values>>);
static_assert(hs::input_iterator<hs::move_iterator<only_moves>>);
static_assert(alike<hs::counted_iterator<int *>, std::counted_iterator<int *>>);
static_assert(alike<hs::counted_iterator<const int *>,
                    std::counted_iterator<const int *>>);
static_assert(alike<hs::counted_iterator<std::list<int>::iterator>,
                    std::counted_iterator<std::list<int>::iterator>>);
static_assert(
    alike<hs::counted_iterator<only_moves>, std::counted_iterator<only_moves>>);
static_assert(alike<hs::back_insert_iterator<std::vector<int>>,
                    std::back_insert_iterator<std::vector<int>>>);
static_assert(alike<hs::front_insert_iterator<std::list<int>>,
                    std::front_insert_iterator<std::list<int>>>);
static_assert(alike<hs::insert_iterator<std::vector<int>>,
                    std::insert_iterator<std::vector<int>>>);

// With <compare>, they have a <=> if the iterator inside has one.
template <class It>
inline constexpr bool has_order = std::three_way_comparable<It>;
static_assert(has_order<hs::reverse_iterator<int *>>);
static_assert(has_order<hs::move_iterator<int *>>);
static_assert(has_order<hs::counted_iterator<int *>>);
static_assert(!has_order<hs::reverse_iterator<std::list<int>::iterator>>);
static_assert(!has_order<hs::move_iterator<std::list<int>::iterator>>);
template <class A, class B>
concept ordered = requires(const A &a, const B &b) { a <=> b; };
static_assert(ordered<counts<>, counts<counts<>>>);
static_assert(
    ordered<hs::move_iterator<int *>, hs::move_iterator<const int *>>);
static_assert(!ordered<hs::move_iterator<int *>, hs::move_iterator<char *>>);
static_assert(
    ordered<hs::reverse_iterator<int *>, hs::reverse_iterator<const int *>>);
static_assert(
    !ordered<hs::reverse_iterator<int *>, hs::reverse_iterator<char *>>);
static_assert(
    !ordered<hs::move_iterator<counts<>>, hs::move_iterator<counts<counts<>>>>);

static_assert(std::is_default_constructible_v<hs::move_iterator<int *>>);
static_assert(!std::is_default_constructible_v<hs::move_iterator<only_moves>>);
} // namespace adapted

// With a <=> inside, that one would answer for all six.
CONSTEXPR_TEST(iterator, adaptors_compare_what_has_no_order) {
  using walks = kinds::walker<int, std::random_access_iterator_tag>;
  int numbers[] = {1, 2};
  const hs::reverse_iterator<walks> last(walks{numbers});
  const hs::reverse_iterator<walks> first(walks{numbers + 2});
  CHECK(first < last && first <= last && first <= first && !(last <= first));
  CHECK(last > first && last >= first && first >= first && !(first >= last));
  CHECK(!(first < first) && !(first > first) && first != last);
  const hs::move_iterator<walks> begin(walks{numbers});
  const hs::move_iterator<walks> end(walks{numbers + 2});
  CHECK(begin < end && begin <= end && begin <= begin && !(end <= begin));
  CHECK(end > begin && end >= begin && begin >= begin && !(begin >= end));
  CHECK(!(begin < begin) && !(begin > begin) && begin != end);
}

CONSTEXPR_TEST(iterator, adaptors_have_the_order_of_what_is_inside) {
  int numbers[] = {1, 2};
  CHECK((hs::reverse_iterator<int *>(numbers) <=>
         hs::reverse_iterator<const int *>(numbers + 1)) > 0);
  CHECK((hs::move_iterator<int *>(numbers) <=>
         hs::move_iterator<const int *>(numbers + 1)) < 0);
}
