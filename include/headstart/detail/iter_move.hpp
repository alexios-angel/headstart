#ifndef HEADSTART_DETAIL_ITER_MOVE_HPP
#define HEADSTART_DETAIL_ITER_MOVE_HPP

#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Moving a value out of the element behind an iterator. An iterator may have
/// a function of its own for it, for example when its elements aren't objects.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

namespace ranges {
namespace detail_iter_move {
// It hides the object below, because only an iterator's own is wanted here. It
// has no body. With `= delete`, GCC 10 and 11 would find no other either.
void iter_move();
template <class It>
concept moves_itself =
    (__is_class(remove_cvref_t<It>) || __is_union(remove_cvref_t<It>) ||
     __is_enum(remove_cvref_t<It>)) &&
    requires(It &&it) { iter_move(static_cast<It &&>(it)); };
/// What `*it` gives. If `it` points to an array, Visual Studio takes the type
/// of the pointer for that of `*static_cast<It &&>(it)`.
template <class It> using element = decltype(*declval<It>());
template <class It>
concept gives_object = is_lvalue_reference_v<element<It>>;
// Whether there is a * at all is asked below, where the function says what it
// returns. A pointer that gives no object is one to void, and clang before 16
// only warns of a * for that.
template <class It>
concept may_give_value =
    !gives_object<It> && !detail::is_plain_pointer<remove_cvref_t<It>>;

// The types that it gives are written out. A compiler that has to find them in
// the body would need the body of every * that is only asked for.
struct mover {
  template <class It>
    requires moves_itself<It>
  [[nodiscard]] constexpr auto operator()(It &&it) const
      noexcept(noexcept(iter_move(static_cast<It &&>(it))))
          -> decltype(iter_move(static_cast<It &&>(it))) {
    return iter_move(static_cast<It &&>(it));
  }
  template <class It>
    requires(!moves_itself<It>) && gives_object<It>
  [[nodiscard]] constexpr auto operator()(It &&it) const
      noexcept(noexcept(*static_cast<It &&>(it)))
          -> remove_reference_t<element<It>> && {
    return static_cast<remove_reference_t<element<It>> &&>(
        *static_cast<It &&>(it));
  }
  template <class It>
    requires(!moves_itself<It>) && may_give_value<It>
  [[nodiscard]] constexpr auto operator()(It &&it) const
      noexcept(noexcept(*static_cast<It &&>(it))) -> element<It> {
    return *static_cast<It &&>(it);
  }
};
} // namespace detail_iter_move
inline namespace functions {
/// What an algorithm takes from an iterator to move the element behind it.
inline constexpr detail_iter_move::mover iter_move{};
} // namespace functions
} // namespace ranges

namespace detail {
template <class It>
using moved_reference = decltype(ranges::iter_move(declval<It &>()));
} // namespace detail

template <class It> class reverse_iterator;
/// What ranges::iter_move does for an iterator that goes backwards.
template <class It>
[[nodiscard]] constexpr detail::moved_reference<It>
iter_move(const reverse_iterator<It> &it) noexcept(
    is_nothrow_constructible_v<It, const It &> &&
    noexcept(ranges::iter_move(--declval<It &>()))) {
  It before = it.base();
  return ranges::iter_move(--before);
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
