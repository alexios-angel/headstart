#ifndef HEADSTART_DETAIL_INNER_ITERATOR_HPP
#define HEADSTART_DETAIL_INNER_ITERATOR_HPP

#include "iterator_traits.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the iterators share that have another one inside: reverse_iterator,
/// move_iterator and counted_iterator.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The tag of std for an iterator with one inside that has this tag. The tag of
/// a user stays if it doesn't promise random access.
template <class Tag, level S = level_from<Tag>::value>
using outer_tag =
    conditional_t<(S >= level::random_access ||
                   is_same_v<typename own_tag<std_tag<S>>::type, Tag>),
                  std_tag<S>, Tag>;
/// The iterator_category for an iterator with this one inside. There is none if
/// only the concepts of C++20 know it.
template <class It, class = void> struct category_of_inner {};
template <class It>
struct category_of_inner<
    It, void_t<typename iterator_traits<It>::iterator_category>> {
  using iterator_category =
      outer_tag<typename iterator_traits<It>::iterator_category>;
};

#if HEADSTART_CONCEPTS
template <class It> using inner_value = iter_value_t<It>;
template <class It> using inner_difference = iter_difference_t<It>;
#else
template <class It> using inner_value = iter_value<It>;
template <class It> using inner_difference = iter_difference<It>;
#endif

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
/// The type of a <=> b for two iterators with a type in which both fit. That
/// comes first, because GCC 10 and 11 crash when they are asked for the <=> of
/// an int * and a char *.
template <class A, class B,
          class = decltype(true ? declval<const A &>() : declval<const B &>())>
using inner_order = three_way_of<A, B>;
#endif

} // namespace detail

/// HEADSTART_INNER_RELATION(name, sign, inner) defines one comparison for a
/// class template with an iterator inside: a sign b is a.base() inner b.base().
// NOLINTBEGIN(bugprone-macro-parentheses): the signs are operators.
#define HEADSTART_INNER_RELATION(name, sign, inner)                            \
  template <class It, class Other>                                             \
  [[nodiscard]] constexpr auto operator sign(const name<It> &a,                \
                                             const name<Other> &b)             \
      ->decltype(detail::as_bool(a.base() inner b.base())) {                   \
    return detail::as_bool(a.base() inner b.base());                           \
  }                                                                            \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
