#ifndef HEADSTART_DETAIL_RANGE_OPERATIONS_HPP
#define HEADSTART_DETAIL_RANGE_OPERATIONS_HPP

#include "../concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// The comparisons that algorithms for ranges use. Two types can be compared
/// only if each can also be compared with itself, so that mixed comparisons
/// make sense. C++17 has no concepts to ask for that.
namespace ranges {
#if HEADSTART_CONCEPTS
#define HEADSTART_RANGE_OPERATION(name, concept_name, ...)                     \
  struct name {                                                                \
    using is_transparent = void;                                               \
    template <class T, class U>                                                \
      requires concept_name<T, U>                                              \
    [[nodiscard]] constexpr bool operator()(T &&a, U &&b) const                \
        noexcept(noexcept(static_cast<bool>(__VA_ARGS__))) {                   \
      return static_cast<bool>(__VA_ARGS__);                                   \
    }                                                                          \
  }
#else
#define HEADSTART_RANGE_OPERATION(name, concept_name, ...)                     \
  struct name {                                                                \
    using is_transparent = void;                                               \
    template <class T, class U>                                                \
    [[nodiscard]] constexpr auto operator()(T &&a, U &&b) const                \
        noexcept(noexcept(static_cast<bool>(__VA_ARGS__)))                     \
            -> decltype(static_cast<bool>(__VA_ARGS__)) {                      \
      return static_cast<bool>(__VA_ARGS__);                                   \
    }                                                                          \
  }
#endif
HEADSTART_RANGE_OPERATION(equal_to, equality_comparable_with,
                          static_cast<T &&>(a) == static_cast<U &&>(b));
HEADSTART_RANGE_OPERATION(not_equal_to, equality_comparable_with,
                          !(static_cast<T &&>(a) == static_cast<U &&>(b)));
HEADSTART_RANGE_OPERATION(less, totally_ordered_with,
                          static_cast<T &&>(a) < static_cast<U &&>(b));
HEADSTART_RANGE_OPERATION(greater, totally_ordered_with,
                          static_cast<U &&>(b) < static_cast<T &&>(a));
HEADSTART_RANGE_OPERATION(less_equal, totally_ordered_with,
                          !(static_cast<U &&>(b) < static_cast<T &&>(a)));
HEADSTART_RANGE_OPERATION(greater_equal, totally_ordered_with,
                          !(static_cast<T &&>(a) < static_cast<U &&>(b)));
} // namespace ranges

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
