#ifndef HEADSTART_DETAIL_SENTINELS_HPP
#define HEADSTART_DETAIL_SENTINELS_HPP

#include "iterator_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Ends of a range that aren't iterators.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

/// The end of a range whose iterators know by themselves when they are there.
struct default_sentinel_t {};
inline constexpr default_sentinel_t default_sentinel{};

/// The end of a range that has none. A search for something that is certainly
/// there then needn't ask for the end.
struct unreachable_sentinel_t {
  template <weakly_incrementable It>
  [[nodiscard]] friend constexpr bool operator==(unreachable_sentinel_t,
                                                 const It &) noexcept {
    return false;
  }
};
inline constexpr unreachable_sentinel_t unreachable_sentinel{};

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
