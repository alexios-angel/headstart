#ifndef HEADSTART_DETAIL_DANGLING_HPP
#define HEADSTART_DETAIL_DANGLING_HPP

#include "range_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an algorithm gives back for a range that is gone after the call.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// Stands where an iterator into a temporary range would be. Nobody could use
/// that one, and with this type a compiler finds everybody who tries.
struct dangling {
  constexpr dangling() noexcept = default;
  template <class... Args> constexpr dangling(Args &&...) noexcept {}
};

/// The iterator that an algorithm gives back for a range.
template <range R>
using borrowed_iterator_t =
    conditional_t<borrowed_range<R>, iterator_t<R>, dangling>;

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
