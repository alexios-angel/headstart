#ifndef HEADSTART_DETAIL_RANGE_CONCEPTS_HPP
#define HEADSTART_DETAIL_RANGE_CONCEPTS_HPP

#include "initializer_list.hpp"
#include "range_ends.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The kinds of ranges, and the types that belong to one.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// What has a beginning and an end.
template <class T>
concept range = requires(T &t) {
  ranges::begin(t);
  ranges::end(t);
};
/// A range whose iterators are still good when the range itself is gone.
template <class T>
concept borrowed_range = range<T> && detail_ends::lasts<T>;

template <range T> using sentinel_t = decltype(ranges::end(declval<T &>()));
template <range T> using range_difference_t = iter_difference_t<iterator_t<T>>;
template <range T> using range_value_t = iter_value_t<iterator_t<T>>;
template <range T> using range_reference_t = iter_reference_t<iterator_t<T>>;
template <range T>
using range_rvalue_reference_t = iter_rvalue_reference_t<iterator_t<T>>;
template <range T>
using range_common_reference_t = iter_common_reference_t<iterator_t<T>>;

/// A range that knows its size at once.
template <class T>
concept sized_range = range<T> && detail_ends::has_size<T>;
template <sized_range T>
using range_size_t = decltype(ranges::size(declval<T &>()));

/// The base class that tells a view from a container.
struct view_base {};
template <class Derived>
  requires(__is_class(Derived)) && same_as<Derived, remove_cv_t<Derived>>
class view_interface;
namespace detail_view {
template <class T, class Derived>
  requires(!same_as<T, view_interface<Derived>>)
void has_interface(const view_interface<Derived> *);
} // namespace detail_view
/// Whether copies of a type are cheap, because it only looks at its elements.
/// Specialise it for a type that says so in no other way.
template <class T>
inline constexpr bool enable_view = derived_from<T, view_base> || requires {
  detail_view::has_interface<T>(static_cast<T *>(nullptr));
};
template <class Char, class Traits>
inline constexpr bool enable_view<basic_string_view<Char, Traits>> = true;
template <class T, size_t Extent>
inline constexpr bool enable_view<span<T, Extent>> = true;
// `movable` comes last, because it asks the most. clang 16 and 17 can't ask it
// in C++23 of an array of std::pair: it leads them into an error of GCC's
// <utility>.
template <class T>
concept view = range<T> && enable_view<T> && movable<T>;

/// The kinds of ranges, from the weakest to the strongest.
template <class R, class T>
concept output_range = range<R> && output_iterator<iterator_t<R>, T>;
template <class T>
concept input_range = range<T> && input_iterator<iterator_t<T>>;
template <class T>
concept forward_range = input_range<T> && forward_iterator<iterator_t<T>>;
template <class T>
concept bidirectional_range =
    forward_range<T> && bidirectional_iterator<iterator_t<T>>;
template <class T>
concept random_access_range =
    bidirectional_range<T> && random_access_iterator<iterator_t<T>>;
template <class T>
concept contiguous_range =
    random_access_range<T> && contiguous_iterator<iterator_t<T>> &&
    requires(T &t) {
      {
        ranges::data(t)
      } -> same_as<remove_reference_t<range_reference_t<T>> *>;
    };
/// A range whose end is an iterator, too, as C++17 wants it.
template <class T>
concept common_range = range<T> && same_as<iterator_t<T>, sentinel_t<T>>;

namespace detail_view {
template <class T> inline constexpr bool is_list = false;
template <class T>
inline constexpr bool is_list<std::initializer_list<T>> = true;
} // namespace detail_view
/// A range that can be made a view of.
template <class T>
concept viewable_range =
    range<T> &&
    ((view<remove_cvref_t<T>> && constructible_from<remove_cvref_t<T>, T>) ||
     (!view<remove_cvref_t<T>> &&
      (is_lvalue_reference_v<T> ||
       (movable<remove_reference_t<T>> &&
        !detail_view::is_list<remove_cvref_t<T>>))));

/// Functions that make views.
namespace views {}
} // namespace ranges
// NOLINTNEXTLINE(misc-unused-alias-decls): the standard has both names.
namespace views = ranges::views;

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
