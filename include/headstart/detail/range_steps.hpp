#ifndef HEADSTART_DETAIL_RANGE_STEPS_HPP
#define HEADSTART_DETAIL_RANGE_STEPS_HPP

#include "range_concepts.hpp"
#include "sentinels.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Steps of an iterator that may end at a sentinel: ranges::advance, next,
/// prev and distance.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_steps {
/// Goes this many steps, back if the number is negative, but not over the end.
/// Returns how many are left.
template <class It, class S>
constexpr iter_difference_t<It> walk(It &it, iter_difference_t<It> n,
                                     const S &last) {
  for (; n > 0 && it != last; --n) {
    ++it;
  }
  if constexpr (bidirectional_iterator<It>) {
    for (; n < 0 && it != last; ++n) {
      --it;
    }
  }
  return n;
}

struct advancer {
  template <input_or_output_iterator It>
  constexpr void operator()(It &it, iter_difference_t<It> n) const {
    if constexpr (random_access_iterator<It>) {
      it += n;
    } else {
      detail_steps::walk(it, n, unreachable_sentinel);
    }
  }
  /// Goes to the end.
  template <input_or_output_iterator It, sentinel_for<It> S>
  constexpr void operator()(It &it, S last) const {
    if constexpr (assignable_from<It &, S>) {
      it = static_cast<S &&>(last);
    } else if constexpr (sized_sentinel_for<S, It>) {
      (*this)(it, last - it);
    } else {
      while (it != last) {
        ++it;
      }
    }
  }
  template <input_or_output_iterator It, sentinel_for<It> S>
  constexpr iter_difference_t<It> operator()(It &it, iter_difference_t<It> n,
                                             S last) const {
    if constexpr (sized_sentinel_for<S, It>) {
      // If this has the other sign, the end is farther away than it can say.
      const iter_difference_t<It> most = last - it;
      if (n < 0 ? most <= 0 && n <= most : most >= 0 && n >= most) {
        (*this)(it, last);
        return static_cast<iter_difference_t<It>>(n - most);
      }
      (*this)(it, n);
      return 0;
    } else {
      return detail_steps::walk(it, n, last);
    }
  }
};
} // namespace detail_steps
inline namespace functions {
/// Moves an iterator some steps on, or to an end, or some steps but not over an
/// end. The last one returns how many steps were left.
inline constexpr detail_steps::advancer advance{};
} // namespace functions

namespace detail_steps {
struct forward_stepper {
  template <input_or_output_iterator It>
  [[nodiscard]] constexpr It operator()(It it) const {
    ++it;
    return it;
  }
  template <input_or_output_iterator It>
  [[nodiscard]] constexpr It operator()(It it, iter_difference_t<It> n) const {
    ranges::advance(it, n);
    return it;
  }
  template <input_or_output_iterator It, sentinel_for<It> S>
  [[nodiscard]] constexpr It operator()(It it, S last) const {
    ranges::advance(it, last);
    return it;
  }
  template <input_or_output_iterator It, sentinel_for<It> S>
  [[nodiscard]] constexpr It operator()(It it, iter_difference_t<It> n,
                                        S last) const {
    ranges::advance(it, n, last);
    return it;
  }
};
struct backward_stepper {
  template <bidirectional_iterator It>
  [[nodiscard]] constexpr It operator()(It it) const {
    --it;
    return it;
  }
  template <bidirectional_iterator It>
  [[nodiscard]] constexpr It operator()(It it, iter_difference_t<It> n) const {
    ranges::advance(it, -n);
    return it;
  }
  template <bidirectional_iterator It>
  [[nodiscard]] constexpr It operator()(It it, iter_difference_t<It> n,
                                        It first) const {
    ranges::advance(it, -n, first);
    return it;
  }
};
struct measurer {
  template <class It, sentinel_for<It> S>
    requires(!sized_sentinel_for<S, It>)
  [[nodiscard]] constexpr iter_difference_t<It> operator()(It first,
                                                           S last) const {
    iter_difference_t<It> count = 0;
    for (; first != last; ++first) {
      ++count;
    }
    return count;
  }
  template <class It, sized_sentinel_for<decay_t<It>> S>
  [[nodiscard]] constexpr iter_difference_t<decay_t<It>>
  operator()(It &&first, S last) const {
    if constexpr (is_same_v<decay_t<It>, remove_cvref_t<It>>) {
      return last - first;
    } else {
      return last - static_cast<decay_t<It>>(first); // It is an array.
    }
  }
  template <range R>
  [[nodiscard]] constexpr range_difference_t<R> operator()(R &&r) const {
    if constexpr (sized_range<R>) {
      return static_cast<range_difference_t<R>>(ranges::size(r));
    } else {
      return (*this)(ranges::begin(r), ranges::end(r));
    }
  }
};
} // namespace detail_steps
inline namespace functions {
/// The iterator some steps behind this one, or as many as there are up to an
/// end.
inline constexpr detail_steps::forward_stepper next{};
/// The iterator some steps before this one.
inline constexpr detail_steps::backward_stepper prev{};
/// How many steps lead from an iterator to the end, or through a range.
inline constexpr detail_steps::measurer distance{};
} // namespace functions

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
