#ifndef HEADSTART_ITERATOR_HPP
#define HEADSTART_ITERATOR_HPP

#include "detail/advance.hpp"
#include "detail/insert_iterators.hpp"
#include "detail/iterator_traits.hpp"
#include "detail/move_iterator.hpp"
#include "detail/pointer_traits.hpp"
#include "detail/range_access.hpp"
#include "detail/reverse_iterator.hpp"

// C++17 has no use for these, and shouldn't pay for them. A header of ours that
// they include has to come before this line somewhere, or it would be missing
// from the single header in C++17.
#if HEADSTART_CONCEPTS
#include "detail/common_iterator.hpp"
#include "detail/const_ends.hpp"
#include "detail/const_iterator.hpp"
#include "detail/counted_iterator.hpp"
#include "detail/move_sentinel.hpp"
#include "detail/range_rbegin.hpp"
#include "detail/range_steps.hpp"
#include "detail/sentinels.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Iterators: places in a sequence of elements.

namespace headstart {
inline namespace HEADSTART_ABI {

/// The base class that gave an iterator its five types before C++17. Name them
/// in your own class instead.
template <class Category, class T, class Distance = ptrdiff_t,
          class Pointer = T *, class Reference = T &>
struct iterator {
  using iterator_category = Category;
  using value_type = T;
  using difference_type = Distance;
  using pointer = Pointer;
  using reference = Reference;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
