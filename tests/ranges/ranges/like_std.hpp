// Compares a view with the one of std that has the same name. Only the types:
// what a view shows is a test of its own, and so is whether it may be borrowed,
// because std doesn't know that of our ranges.
#ifndef HEADSTART_TESTS_LIKE_STD_HPP
#define HEADSTART_TESTS_LIKE_STD_HPP

#include <iterator>
#include <type_traits>
#include <utility>
#if _GLIBCXX_RELEASE >= 14 && !(defined(__clang__) && __clang_major__ < 17)
#include <ranges>
#define HEADSTART_ASKS_STD 1

namespace like_std {
/// What the iterators promise, to algorithms with concepts and to older ones.
template <class It> consteval auto levels() {
  if constexpr (requires { typename It::iterator_category; }) {
    using old = typename std::iterator_traits<It>::iterator_category;
    if constexpr (std::random_access_iterator<It>) {
      return std::pair(std::random_access_iterator_tag(), old());
    } else if constexpr (std::bidirectional_iterator<It>) {
      return std::pair(std::bidirectional_iterator_tag(), old());
    } else {
      return std::pair(std::bool_constant<std::forward_iterator<It>>(), old());
    }
  } else {
    return std::pair(std::bool_constant<std::random_access_iterator<It>>(),
                     std::bool_constant<std::forward_iterator<It>>());
  }
}
template <class It, class Other> consteval bool have_same_iterators() {
  static_assert(std::is_same_v<decltype(like_std::levels<It>()),
                               decltype(like_std::levels<Other>())>);
  static_assert(
      std::is_same_v<std::iter_value_t<It>, std::iter_value_t<Other>>);
  static_assert(
      std::is_same_v<std::iter_reference_t<It>, std::iter_reference_t<Other>>);
  static_assert(std::is_same_v<std::iter_rvalue_reference_t<It>,
                               std::iter_rvalue_reference_t<Other>>);
  return true;
}
/// What can be said of views whose elements are views of each library's own.
template <class Ours, class Theirs> consteval bool have_alike_parts() {
  namespace sr = std::ranges;
  static_assert(sr::common_range<Ours> == sr::common_range<Theirs>);
  static_assert(sr::sized_range<Ours> == sr::sized_range<Theirs>);
  static_assert(sr::range<const Ours> == sr::range<const Theirs>);
  return std::is_same_v<decltype(like_std::levels<sr::iterator_t<Ours>>()),
                        decltype(like_std::levels<sr::iterator_t<Theirs>>())>;
}
template <class Ours, class Theirs> consteval bool are_alike() {
  namespace sr = std::ranges;
  static_assert(like_std::have_alike_parts<Ours, Theirs>());
  if constexpr (sr::range<const Ours>) {
    static_assert(
        like_std::have_same_iterators<sr::iterator_t<const Ours>,
                                      sr::iterator_t<const Theirs>>());
  }
  return like_std::have_same_iterators<sr::iterator_t<Ours>,
                                       sr::iterator_t<Theirs>>();
}
} // namespace like_std
#endif

#endif
