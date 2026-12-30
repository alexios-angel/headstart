#ifndef HEADSTART_TESTS_ITERATORS_CONCEPTS_OF_HPP
#define HEADSTART_TESTS_ITERATORS_CONCEPTS_OF_HPP

/// \file
/// Which concepts of iterators a type fulfils, asked of Headstart and of std.

#include <headstart/iterator.hpp>

#include <iterator>

namespace concepts_of {
namespace hs = headstart;

/// Every concept of one type, as a number: a bit for each.
template <class T> consteval unsigned ours() {
  unsigned bits = 0;
  bits |= hs::indirectly_readable<T> ? 1U : 0U;
  bits |= hs::indirectly_writable<T, int> ? 2U : 0U;
  bits |= hs::weakly_incrementable<T> ? 4U : 0U;
  bits |= hs::incrementable<T> ? 8U : 0U;
  bits |= hs::input_or_output_iterator<T> ? 0x10U : 0U;
  bits |= hs::input_iterator<T> ? 0x20U : 0U;
  bits |= hs::output_iterator<T, int> ? 0x40U : 0U;
  bits |= hs::forward_iterator<T> ? 0x80U : 0U;
  bits |= hs::bidirectional_iterator<T> ? 0x100U : 0U;
  bits |= hs::random_access_iterator<T> ? 0x200U : 0U;
  bits |= hs::contiguous_iterator<T> ? 0x400U : 0U;
  bits |= hs::sentinel_for<T, T> ? 0x800U : 0U;
  bits |= hs::sized_sentinel_for<T, T> ? 0x1000U : 0U;
  bits |= hs::indirectly_swappable<T> ? 0x2000U : 0U;
  bits |= hs::indirectly_movable<T, int *> ? 0x4000U : 0U;
  bits |= hs::indirectly_movable_storable<T, int *> ? 0x8000U : 0U;
  bits |= hs::indirectly_copyable<T, int *> ? 0x10000U : 0U;
  bits |= hs::indirectly_copyable_storable<T, int *> ? 0x20000U : 0U;
  bits |= hs::permutable<T> ? 0x40000U : 0U;
  bits |= hs::sortable<T> ? 0x80000U : 0U;
  bits |= hs::mergeable<T, int *, int *> ? 0x100000U : 0U;
  bits |= hs::sentinel_for<hs::unreachable_sentinel_t, T> ? 0x200000U : 0U;
  return bits;
}
template <class T> consteval unsigned theirs() {
  unsigned bits = 0;
  bits |= std::indirectly_readable<T> ? 1U : 0U;
  bits |= std::indirectly_writable<T, int> ? 2U : 0U;
  bits |= std::weakly_incrementable<T> ? 4U : 0U;
  bits |= std::incrementable<T> ? 8U : 0U;
  bits |= std::input_or_output_iterator<T> ? 0x10U : 0U;
  bits |= std::input_iterator<T> ? 0x20U : 0U;
  bits |= std::output_iterator<T, int> ? 0x40U : 0U;
  bits |= std::forward_iterator<T> ? 0x80U : 0U;
  bits |= std::bidirectional_iterator<T> ? 0x100U : 0U;
  bits |= std::random_access_iterator<T> ? 0x200U : 0U;
  bits |= std::contiguous_iterator<T> ? 0x400U : 0U;
  bits |= std::sentinel_for<T, T> ? 0x800U : 0U;
  bits |= std::sized_sentinel_for<T, T> ? 0x1000U : 0U;
  bits |= std::indirectly_swappable<T> ? 0x2000U : 0U;
  bits |= std::indirectly_movable<T, int *> ? 0x4000U : 0U;
  bits |= std::indirectly_movable_storable<T, int *> ? 0x8000U : 0U;
  bits |= std::indirectly_copyable<T, int *> ? 0x10000U : 0U;
  bits |= std::indirectly_copyable_storable<T, int *> ? 0x20000U : 0U;
  bits |= std::permutable<T> ? 0x40000U : 0U;
  bits |= std::sortable<T> ? 0x80000U : 0U;
  bits |= std::mergeable<T, int *, int *> ? 0x100000U : 0U;
  bits |= std::sentinel_for<std::unreachable_sentinel_t, T> ? 0x200000U : 0U;
  return bits;
}

} // namespace concepts_of

#endif
