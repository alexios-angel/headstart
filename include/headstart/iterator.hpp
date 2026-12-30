#ifndef HEADSTART_ITERATOR_HPP
#define HEADSTART_ITERATOR_HPP

#include "detail/advance.hpp"
#include "detail/insert_iterators.hpp"
#include "detail/iterator_traits.hpp"
#include "detail/move_iterator.hpp"
#include "detail/pointer_traits.hpp"
#include "detail/range_access.hpp"
#include "detail/reverse_iterator.hpp"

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
