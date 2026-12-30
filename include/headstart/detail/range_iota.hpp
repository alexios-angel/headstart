#ifndef HEADSTART_DETAIL_RANGE_IOTA_HPP
#define HEADSTART_DETAIL_RANGE_IOTA_HPP

#include "dangling.hpp"
#include "range_results.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Filling a range with a value, the next one, and so on: ranges::iota().

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_algorithms {
struct counts_up {
  template <input_or_output_iterator Out, sentinel_for<Out> S,
            weakly_incrementable T>
    requires indirectly_writable<Out, const T &>
  constexpr out_value_result<Out, T> operator()(Out first, S last,
                                                T value) const {
    for (; first != last; ++first) {
      *first = static_cast<const T &>(value);
      ++value;
    }
    return {static_cast<Out &&>(first), static_cast<T &&>(value)};
  }
  template <weakly_incrementable T, output_range<const T &> R>
  constexpr out_value_result<borrowed_iterator_t<R>, T>
  operator()(R &&r, T value) const {
    return (*this)(ranges::begin(r), ranges::end(r), static_cast<T &&>(value));
  }
};
} // namespace detail_algorithms

template <class Out, class T> using iota_result = out_value_result<Out, T>;

inline namespace functions {
/// Fills a range with a value, the next one, and so on. Gives the end, and the
/// value that would come next.
inline constexpr detail_algorithms::counts_up iota{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
