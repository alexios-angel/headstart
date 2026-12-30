#ifndef HEADSTART_DETAIL_CONST_ENDS_HPP
#define HEADSTART_DETAIL_CONST_ENDS_HPP

#include "const_iterator.hpp"
#include "range_concepts.hpp"
#include "range_rbegin.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where a range begins and ends for somebody who only reads its elements:
/// ranges::cbegin, cend and the like.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// A range that doesn't let anybody change its elements.
template <class R>
concept constant_range = input_range<R> && detail::only_reads<iterator_t<R>>;

namespace detail_ends {
/// The range as const, if it can be read then.
template <input_range R> constexpr auto &only_read(R &range) noexcept {
  if constexpr (input_range<const R>) {
    return const_cast<const R &>(range);
  } else {
    return range;
  }
}
template <class T> constexpr const T *only_read(const T *first) noexcept {
  return first;
}

// The elements of a constant range can still be changed if they aren't its own,
// as those of a span<int>. So the iterator is made constant, too.
#define HEADSTART_CONST_RANGE_ACCESS(name, inner, make)                        \
  struct name {                                                                \
    template <input_range T>                                                   \
      requires lasts<T>                                                        \
    [[nodiscard]] constexpr auto operator()(T &&t) const                       \
        noexcept(noexcept(make(ranges::inner(detail_ends::only_read(t)))))     \
            -> decltype(make(ranges::inner(detail_ends::only_read(t)))) {      \
      return make(ranges::inner(detail_ends::only_read(t)));                   \
    }                                                                          \
  }
HEADSTART_CONST_RANGE_ACCESS(cbegin, begin, headstart::make_const_iterator);
HEADSTART_CONST_RANGE_ACCESS(cend, end, headstart::make_const_sentinel);
HEADSTART_CONST_RANGE_ACCESS(crbegin, rbegin, headstart::make_const_iterator);
HEADSTART_CONST_RANGE_ACCESS(crend, rend, headstart::make_const_sentinel);
HEADSTART_CONST_RANGE_ACCESS(cdata, data, detail_ends::only_read);
#undef HEADSTART_CONST_RANGE_ACCESS
} // namespace detail_ends
inline namespace functions {
/// Where a range begins and ends, and its first element as a pointer. Nobody
/// can change an element through what these give.
inline constexpr detail_ends::cbegin cbegin{};
inline constexpr detail_ends::cend cend{};
inline constexpr detail_ends::crbegin crbegin{};
inline constexpr detail_ends::crend crend{};
inline constexpr detail_ends::cdata cdata{};
} // namespace functions

template <range R>
using const_iterator_t = decltype(ranges::cbegin(declval<R &>()));
template <range R>
using const_sentinel_t = decltype(ranges::cend(declval<R &>()));
template <range R>
using range_const_reference_t = iter_const_reference_t<iterator_t<R>>;

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
