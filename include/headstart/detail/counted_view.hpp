#ifndef HEADSTART_DETAIL_COUNTED_VIEW_HPP
#define HEADSTART_DETAIL_COUNTED_VIEW_HPP

#include "counted_iterator.hpp"
#include "decay.hpp"
#include "span.hpp"
#include "subrange.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// So many elements from a place on: views::counted.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace views {

namespace detail_counted {
struct maker {
  template <class From, class Count, class It = decay_t<From>>
    requires input_or_output_iterator<It> &&
             convertible_to<Count, iter_difference_t<It>>
  [[nodiscard]] constexpr auto operator()(From &&from, Count &&count) const {
    It it(static_cast<From &&>(from));
    const auto n =
        static_cast<iter_difference_t<It>>(static_cast<Count &&>(count));
    if constexpr (contiguous_iterator<It>) {
      return span<remove_reference_t<iter_reference_t<It>>>(
          headstart::to_address(it), static_cast<size_t>(n));
    } else if constexpr (random_access_iterator<It>) {
      return subrange(it, it + n);
    } else {
      return subrange(counted_iterator<It>(static_cast<It &&>(it), n),
                      default_sentinel);
    }
  }
};
} // namespace detail_counted
/// A place and how many elements there are from it on, as a view. That is how
/// a function of C gives a row:
///
///     for (int n : hs::views::counted(numbers, count)) { ... }
inline constexpr detail_counted::maker counted{};

} // namespace views
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
