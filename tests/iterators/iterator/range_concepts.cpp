// The concepts of ranges have to give the same answers as those of std.
// needs: c++20
#include "check.hpp"

#include <headstart/iterator.hpp>

#include <array>
#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <list>
#include <string>
#include <type_traits>
#include <vector>

// Older libraries follow rules that have changed since.
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;

namespace asked {
/// A list of one or more parts, which is a view if its base says so.
template <class... Base> struct row : Base... {
  int *begin() const;
  int *end() const;
};
struct only_moves : row<> {
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
};

#if HEADSTART_ASKS_STD
template <class T> consteval unsigned ours() {
  unsigned bits = 0;
  bits |= hs::ranges::range<T> ? 1U : 0U;
  bits |= hs::ranges::borrowed_range<T> ? 2U : 0U;
  bits |= hs::ranges::sized_range<T> ? 4U : 0U;
  bits |= hs::ranges::view<T> ? 8U : 0U;
  bits |= hs::ranges::output_range<T, int> ? 0x10U : 0U;
  bits |= hs::ranges::input_range<T> ? 0x20U : 0U;
  bits |= hs::ranges::forward_range<T> ? 0x40U : 0U;
  bits |= hs::ranges::bidirectional_range<T> ? 0x80U : 0U;
  bits |= hs::ranges::random_access_range<T> ? 0x100U : 0U;
  bits |= hs::ranges::contiguous_range<T> ? 0x200U : 0U;
  bits |= hs::ranges::common_range<T> ? 0x400U : 0U;
  bits |= hs::ranges::viewable_range<T> ? 0x800U : 0U;
  return bits;
}
template <class T> consteval unsigned theirs() {
  unsigned bits = 0;
  bits |= std::ranges::range<T> ? 1U : 0U;
  bits |= std::ranges::borrowed_range<T> ? 2U : 0U;
  bits |= std::ranges::sized_range<T> ? 4U : 0U;
  bits |= std::ranges::view<T> ? 8U : 0U;
  bits |= std::ranges::output_range<T, int> ? 0x10U : 0U;
  bits |= std::ranges::input_range<T> ? 0x20U : 0U;
  bits |= std::ranges::forward_range<T> ? 0x40U : 0U;
  bits |= std::ranges::bidirectional_range<T> ? 0x80U : 0U;
  bits |= std::ranges::random_access_range<T> ? 0x100U : 0U;
  bits |= std::ranges::contiguous_range<T> ? 0x200U : 0U;
  bits |= std::ranges::common_range<T> ? 0x400U : 0U;
  bits |= std::ranges::viewable_range<T> ? 0x800U : 0U;
  return bits;
}
/// It is a class of its own so that an error names the type, and both numbers.
template <class T> struct like_std {
  static_assert(ours<T>() == theirs<T>());
  static constexpr bool value = true;
};
template <class... T>
inline constexpr bool all_like_std =
    ((like_std<T>::value && like_std<T &>::value && like_std<const T>::value &&
      like_std<const T &>::value) &&
     ...);

static_assert(all_like_std<int[3], const int[2], std::vector<int>,
                           std::vector<bool>, std::list<int>, std::string,
                           std::forward_list<int>, std::array<int, 3>,
                           std::initializer_list<int>, int, row<>, only_moves>);
#endif

// Our own ways to say that a type is a view.
static_assert(!hs::ranges::view<row<>>);
static_assert(hs::ranges::view<row<hs::ranges::view_base>>);
static_assert(!hs::ranges::view<const row<hs::ranges::view_base>>);
static_assert(std::is_same_v<hs::ranges::sentinel_t<row<>>,
                             hs::ranges::iterator_t<row<>>>);
static_assert(std::is_same_v<hs::ranges::range_value_t<const int[3]>, int>);
static_assert(std::is_same_v<hs::ranges::range_reference_t<int[3]>, int &>);
static_assert(
    std::is_same_v<hs::ranges::range_rvalue_reference_t<int[3]>, int &&>);
static_assert(
    std::is_same_v<hs::ranges::range_common_reference_t<int[3]>, int &>);
static_assert(
    std::is_same_v<hs::ranges::range_difference_t<int[3]>, hs::ptrdiff_t>);
static_assert(std::is_same_v<hs::ranges::range_size_t<int[3]>, hs::size_t>);
} // namespace asked

TEST(iterator, range_concepts_are_asked_only_while_compiling) {}
