#ifndef HEADSTART_DETAIL_RANGE_RBEGIN_HPP
#define HEADSTART_DETAIL_RANGE_RBEGIN_HPP

#include "range_ends.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where a range begins and ends from the back: ranges::rbegin and rend. And
/// ssize.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_ends {
/// Whether a range can be gone through from the back with what it has.
template <class T>
concept turns_round = lasts<T> && requires(T &t) {
  { ranges::begin(t) } -> bidirectional_iterator;
  { ranges::end(t) } -> same_as<iterator_t<T>>;
};
HEADSTART_RANGE_ACCESS(rbegin, begins);
struct back_beginner {
  HEADSTART_RANGE_CALLS(rbegin);
  template <class T>
    requires(!member_rbegin<T>) && (!function_rbegin<T>) && turns_round<T>
  [[nodiscard]] constexpr reverse_iterator<iterator_t<T>>
  operator()(T &&t) const noexcept(noexcept(ranges::end(t))) {
    return reverse_iterator<iterator_t<T>>(ranges::end(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// Where a range begins from the back.
inline constexpr detail_ends::back_beginner rbegin{};
} // namespace functions

namespace detail_ends {
template <class S, class T>
concept ends_back =
    lasts<T> &&
    sentinel_for<decay_t<S>, decltype(ranges::rbegin(declval<T &>()))>;
HEADSTART_RANGE_ACCESS(rend, ends_back);
struct back_ender {
  HEADSTART_RANGE_CALLS(rend);
  template <class T>
    requires(!member_rend<T>) && (!function_rend<T>) && turns_round<T>
  [[nodiscard]] constexpr reverse_iterator<iterator_t<T>>
  operator()(T &&t) const noexcept(noexcept(ranges::begin(t))) {
    return reverse_iterator<iterator_t<T>>(ranges::begin(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// Where a range ends from the back.
inline constexpr detail_ends::back_ender rend{};
} // namespace functions

namespace detail_ends {
template <class T>
using signed_size = typename detail::sign_pair<decltype(ranges::size(
    declval<T &>()))>::with_sign;
struct signed_sizer {
  template <has_size T>
  [[nodiscard]] constexpr auto operator()(T &&t) const
      noexcept(noexcept(ranges::size(t)))
          -> conditional_t<(sizeof(ptrdiff_t) > sizeof(signed_size<T>)),
                           ptrdiff_t, signed_size<T>> {
    return static_cast<
        conditional_t<(sizeof(ptrdiff_t) > sizeof(signed_size<T>)), ptrdiff_t,
                      signed_size<T>>>(ranges::size(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// How long a range is, as a number that has a sign.
inline constexpr detail_ends::signed_sizer ssize{};
} // namespace functions

#undef HEADSTART_RANGE_ACCESS
#undef HEADSTART_RANGE_CALLS

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
