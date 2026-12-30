#ifndef HEADSTART_DETAIL_RANGE_PACKS_HPP
#define HEADSTART_DETAIL_RANGE_PACKS_HPP

#include "range_concepts.hpp"
#include "tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Questions about several ranges or iterators at once.
///
/// A constraint of C++26 looks into the concepts of a fold. clang (up to 23.1)
/// then gives constructible_from its arguments once for each type in the fold,
/// so `requires(view<V> && ...)` is wrong as soon as there are two views. The
/// folds here are plain expressions, and those work.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_packs {

template <class... R> inline constexpr bool are_ranges = (range<R> && ...);
template <class... R> inline constexpr bool are_sized = (sized_range<R> && ...);
template <class... R>
inline constexpr bool are_input_views = ((input_range<R> && view<R>) && ...);
template <class... R>
inline constexpr bool are_forward_views =
    ((forward_range<R> && view<R>) && ...);
template <class... R>
inline constexpr bool become_input_views =
    ((input_range<R> && viewable_range<R>) && ...);
template <class... R>
inline constexpr bool become_forward_views =
    ((forward_range<R> && viewable_range<R>) && ...);

// The iterators or ends of several ranges are in a tuple.

/// Each of the first tuple can be turned into the one at the same place in the
/// second.
template <class From, class To> inline constexpr bool turn_into = false;
template <class... From, class... To>
inline constexpr bool turn_into<tuple<From...>, tuple<To...>> =
    (convertible_to<From, To> && ...);
/// Each is an end for the iterator at the same place.
template <class Ends, class Places> inline constexpr bool are_ends_of = false;
template <class... S, class... It>
inline constexpr bool are_ends_of<tuple<S...>, tuple<It...>> =
    (sentinel_for<S, It> && ...);
/// And says how far that has to go.
template <class Ends, class Places> inline constexpr bool measure = false;
template <class... S, class... It>
inline constexpr bool measure<tuple<S...>, tuple<It...>> =
    (sized_sentinel_for<S, It> && ...);
template <class Places> inline constexpr bool can_swap = false;
template <class... It>
inline constexpr bool can_swap<tuple<It...>> =
    (indirectly_swappable<It> && ...);
/// Neither a swap nor a move of any of them can throw.
template <class Places> inline constexpr bool swap_quietly = false;
template <class... It>
inline constexpr bool swap_quietly<tuple<It...>> =
    (noexcept(
         ranges::iter_swap(declval<const It &>(), declval<const It &>())) &&
     ...);
template <class Places> inline constexpr bool move_quietly = false;
template <class... It>
inline constexpr bool move_quietly<tuple<It...>> =
    ((noexcept(ranges::iter_move(declval<const It &>())) &&
      is_nothrow_move_constructible_v<iter_rvalue_reference_t<It>>) &&
     ...);
template <class Places> inline constexpr bool can_be_equal = false;
template <class... It>
inline constexpr bool can_be_equal<tuple<It...>> =
    (equality_comparable<It> && ...);

} // namespace detail_packs
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
