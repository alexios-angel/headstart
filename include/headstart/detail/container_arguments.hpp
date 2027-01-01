#ifndef HEADSTART_DETAIL_CONTAINER_ARGUMENTS_HPP
#define HEADSTART_DETAIL_CONTAINER_ARGUMENTS_HPP

#include "allocator_traits.hpp"
#include "range_access.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the functions of a container ask about their arguments.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The iterator of a range, and what it leads to.
template <class Range>
using range_iterator = decltype(headstart::begin(declval<Range &>()));
template <class Range> using range_value = iter_value<range_iterator<Range>>;
/// Keeps a function out for all but ranges whose elements become a T.
template <class Range, class T>
using if_range_of =
    enable_if_t<is_convertible_v<iter_reference<range_iterator<Range>>, T>,
                int>;
/// Keeps a deduction guide out if a comparison, a hash or a container is an
/// allocator.
template <class... F>
using if_no_allocator = enable_if_t<!(is_allocator<F> || ...), int>;

/// Whether a container knows how many elements it has.
template <class C, class = void> inline constexpr bool knows_size = false;
template <class C>
inline constexpr bool
    knows_size<C, void_t<decltype(declval<const C &>().size())>> = true;

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
