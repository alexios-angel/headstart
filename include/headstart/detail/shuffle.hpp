#ifndef HEADSTART_DETAIL_SHUFFLE_HPP
#define HEADSTART_DETAIL_SHUFFLE_HPP

#include "advance.hpp"
#include "pick_below.hpp"
#include "rotate.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Putting elements into a random order, and choosing some of them at random.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Puts the elements into a random order. Each order is as likely as the
/// others, as far as the generator is good.
template <class It, class Random, class... Never>
constexpr void shuffle(It first, It last, Random &&random,
                       detail::never<Never>...) {
  using difference = detail::iter_difference<It>;
  auto left = static_cast<unsigned long long>(last - first);
  const auto put_last = [&](unsigned long long at) {
    --left;
    --last;
    detail::swap_places(first + static_cast<difference>(at), last);
  };
  if constexpr (detail::gives_bits<remove_reference_t<Random>>) {
    while (left > 16384) {
      put_last(detail::pick_below(random, left));
    }
    while (left > 2) {
      const detail::two_picks at = detail::pick_two(random, left);
      put_last(at.first);
      put_last(at.second);
    }
  }
  while (left > 1) {
    put_last(detail::pick_below(random, left));
  }
}

namespace detail {
/// Chooses some elements of a range whose length is known, and leaves them in
/// their order. Each element has the chance that is left for it.
template <class In, class Out, class Random>
constexpr Out sample_known(In first, unsigned long long left, Out to,
                           unsigned long long wanted, Random &random) {
  for (; left > 0 && wanted > 0; --left) {
    if (left <= wanted || detail::pick_below(random, left) < wanted) {
      *to = *first;
      ++to;
      --wanted;
    }
    ++first;
  }
  return to;
}
/// The same for a range that can be read only once. Each element after the
/// first few takes the place of an earlier one, or of none.
template <class In, class S, class Out, class Random>
constexpr Out sample_once(In first, const S &last, Out to,
                          unsigned long long wanted, Random &random) {
  using difference = iter_difference<Out>;
  unsigned long long seen = 0;
  for (; first != last && seen < wanted; ++first) {
    to[static_cast<difference>(seen)] = *first;
    ++seen;
  }
  const Out end = to + static_cast<difference>(seen);
  for (; first != last && wanted > 0; ++first) {
    ++seen;
    const auto at = detail::pick_below(random, seen);
    if (at < wanted) {
      to[static_cast<difference>(at)] = *first;
    }
  }
  return end;
}
} // namespace detail
/// Copies this many elements that are chosen at random, or all if there aren't
/// so many. Each choice is as likely as the others.
template <class In, class Out, class Count, class Random, class... Never>
constexpr Out sample(In first, In last, Out to, Count count, Random &&random,
                     detail::never<Never>...) {
  const auto wanted = static_cast<unsigned long long>(count > 0 ? count : 0);
  if constexpr (detail::level_of<In> >= detail::level::forward) {
    const auto all = headstart::distance(first, last);
    return detail::sample_known(first, static_cast<unsigned long long>(all), to,
                                wanted, random);
  } else {
    return detail::sample_once(first, last, to, wanted, random);
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
