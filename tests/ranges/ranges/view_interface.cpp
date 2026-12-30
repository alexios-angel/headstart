// What a view gets from its begin() and end().
// needs: c++20
#include "../../algorithms/kinds.hpp"

#include <headstart/ranges.hpp>

#include <iterator>
#include <type_traits>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1
#endif

namespace hs = headstart;
using hs::detail::level;

namespace {
/// A view with nothing of its own but two ends.
template <class It, template <class> class Base = hs::ranges::view_interface>
struct part : Base<part<It, Base>> {
  It first{};
  It last{};
  constexpr part() = default;
  constexpr part(It from, It upto) : first(from), last(upto) {}
  constexpr It begin() const { return first; }
  constexpr It end() const { return last; }
};
/// The same, but its ends are only there while it can be changed.
template <class It, template <class> class Base = hs::ranges::view_interface>
struct changing_part : Base<changing_part<It, Base>> {
  It *begin() { return nullptr; }
  It *end() { return nullptr; }
};

/// Which members a type has, as a number: a bit for each.
template <class V> consteval unsigned members() {
  unsigned bits = 0;
  bits |= requires(V &view) { view.empty(); } ? 1U : 0U;
  bits |= requires(V &view) { static_cast<bool>(view); } ? 2U : 0U;
  bits |= requires(V &view) { view.data(); } ? 4U : 0U;
  bits |= requires(V &view) { view.size(); } ? 8U : 0U;
  bits |= requires(V &view) { view.front(); } ? 0x10U : 0U;
  bits |= requires(V &view) { view.back(); } ? 0x20U : 0U;
  bits |= requires(V &view) { view[0]; } ? 0x40U : 0U;
  return bits;
}
template <class Tag> using walks = part<kinds::walker<int, Tag>>;
static_assert(members<walks<hs::input_iterator_tag>>() == 0);
static_assert(members<walks<hs::forward_iterator_tag>>() == 0x13);
static_assert(members<walks<hs::bidirectional_iterator_tag>>() == 0x33);
static_assert(members<walks<hs::random_access_iterator_tag>>() == 0x7B);
static_assert(members<const walks<hs::contiguous_iterator_tag>>() == 0x7F);
static_assert(members<part<int *>>() == 0x7F);
static_assert(members<changing_part<int>>() == 0x7F);
static_assert(members<const changing_part<int>>() == 0);

#if HEADSTART_ASKS_STD
template <class Tag> consteval bool is_like_std() {
  using It = kinds::walker<int, Tag>;
  using ours = part<It>;
  using theirs = part<It, std::ranges::view_interface>;
  return members<ours>() == members<theirs>() &&
         members<const ours>() == members<const theirs>();
}
static_assert(is_like_std<std::input_iterator_tag>());
static_assert(is_like_std<std::forward_iterator_tag>());
static_assert(is_like_std<std::bidirectional_iterator_tag>());
static_assert(is_like_std<std::random_access_iterator_tag>());
static_assert(is_like_std<std::contiguous_iterator_tag>());
#endif
static_assert(hs::ranges::view<part<int *>>);
static_assert(std::is_same_v<decltype(part<int *>().size()), hs::size_t>);
static_assert(!std::is_convertible_v<part<int *>, bool>);
static_assert(std::is_empty_v<hs::ranges::view_interface<part<int *>>>);

/// It can be read only once, but knows how much there is.
struct counted : hs::ranges::view_interface<counted> {
  unsigned left = 0;
  constexpr explicit counted(unsigned size) : left(size) {}
  kinds::walker<int, hs::input_iterator_tag> begin() const;
  kinds::walker<int, hs::input_iterator_tag> end() const;
  [[nodiscard]] constexpr unsigned size() const { return left; }
};
} // namespace

CONSTEXPR_TEST(ranges, view_interface_does_what_the_iterators_can_do) {
  kinds::each<level::forward>([](auto make) {
    int numbers[] = {1, 2, 3, 4};
    using It = decltype(make(numbers));
    part<It> view(make(numbers), make(numbers + 4));
    const part<It> same = view;
    CHECK(!view.empty() && !same.empty());
    CHECK(static_cast<bool>(view) && static_cast<bool>(same));
    CHECK_EQ(same.front(), 1);
    view.front() = 5;
    CHECK_EQ(numbers[0], 5);
    if constexpr (hs::bidirectional_iterator<It>) {
      CHECK_EQ(same.back(), 4);
      view.back() = 6;
      CHECK_EQ(numbers[3], 6);
    }
    if constexpr (hs::random_access_iterator<It>) {
      CHECK_EQ(view.size(), 4U);
      CHECK_EQ(same.size(), 4U);
      CHECK_EQ(same[2], 3);
      view[1] = 7;
      CHECK_EQ(numbers[1], 7);
    }
    if constexpr (hs::contiguous_iterator<It>) {
      CHECK(view.data() == numbers && same.data() == numbers);
    }
    const part<It> none(make(numbers), make(numbers));
    CHECK(none.empty() && !static_cast<bool>(none));
  });
}

CONSTEXPR_TEST(ranges, view_interface_asks_a_size_first) {
  counted some(2);
  const counted none(0);
  CHECK(!some.empty() && none.empty());
  CHECK(static_cast<bool>(some) && !static_cast<bool>(none));
}
