#ifndef HEADSTART_DETAIL_MONOSTATE_HPP
#define HEADSTART_DETAIL_MONOSTATE_HPP

#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// The type of nothing. As the first type of a variant it lets the variant
/// begin without a value.
struct monostate {};
// NOLINTBEGIN(bugprone-macro-parentheses): the sign is an operator.
#define HEADSTART_MONOSTATE_RELATION(sign)                                     \
  [[nodiscard]] constexpr bool operator sign(monostate, monostate) noexcept {  \
    return 0 sign 0;                                                           \
  }
HEADSTART_MONOSTATE_RELATION(==)
HEADSTART_MONOSTATE_RELATION(!=)
HEADSTART_MONOSTATE_RELATION(<)
HEADSTART_MONOSTATE_RELATION(>)
HEADSTART_MONOSTATE_RELATION(<=)
HEADSTART_MONOSTATE_RELATION(>=)
// NOLINTEND(bugprone-macro-parentheses)
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class None = int>
[[nodiscard]] constexpr auto operator<=>(monostate, monostate) noexcept
    -> detail::known<std::strong_ordering, None> {
  return detail::later<std::strong_ordering, None>::type::equal;
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
