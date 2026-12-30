#ifndef HEADSTART_DETAIL_FRONT_SEQUENCE_HPP
#define HEADSTART_DETAIL_FRONT_SEQUENCE_HPP

#include "container.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// One more layer for containers, see container.hpp: what those have that also
/// grow at their front. `Base` is the layer below. The container has
/// emplace_front(args...).
template <class Base> class front_sequence : public Base {
public:
  using typename Base::value_type;

  /// Adds an element in front of the first one.
  constexpr void push_front(const value_type &value) {
    this->self().emplace_front(value);
  }
  constexpr void push_front(value_type &&value) {
    this->self().emplace_front(static_cast<value_type &&>(value));
  }
  /// Adds the elements of a range in front of the first one, in their order.
  template <class Range, if_range_of<Range, value_type> = 0>
  constexpr void prepend_range(Range &&range) {
    this->self().insert_from(this->self().begin(), headstart::begin(range),
                             headstart::end(range));
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
