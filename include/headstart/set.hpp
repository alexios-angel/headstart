#ifndef HEADSTART_SET_HPP
#define HEADSTART_SET_HPP

#include "detail/keyed_functions.hpp"
#include "detail/pmr.hpp"
#include "detail/tree.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <set>: values in a tree that is sorted by them.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Values that are sorted, each of them only once.
///
///     hs::set<int> primes{5, 2, 3, 2};
///     primes.size();      // 3
///     *primes.begin();    // 2
///     primes.contains(4); // false
///
/// An element never moves, also not when it goes to another set. If one can't
/// be made, the set is as before.
template <class Key, class Less = less<Key>, class Alloc = allocator<Key>>
class set : public detail::keyed_functions<detail::tree<
                set<Key, Less, Alloc>, Key, Key, Less, Alloc, false_type>> {
  using layers = detail::keyed_functions<
      detail::tree<set, Key, Key, Less, Alloc, false_type>>;

public:
  using layers::layers;
  using layers::operator=;
  set() = default;
  // GCC 10 to 12 want it here, or `set{a, b}` has no type.
  HEADSTART_CONSTEXPR20 set(std::initializer_list<Key> values)
      : layers(values) {}
  using layers::insert;
  using typename layers::const_iterator;
  using typename layers::iterator;
  using insert_return_type =
      detail::inserted_node<iterator, typename layers::node_type>;

  /// Makes an element of something that the comparison takes in place of one,
  /// unless there is an element that is equal to it.
  template <class K, detail::if_like_key<K, Less, set> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> insert(K &&key) {
    return this->emplace_at(this->find_spot(key), static_cast<K &&>(key));
  }
  template <class K, detail::if_like_key<K, Less, set> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, K &&key) {
    return this
        ->emplace_at(this->find_spot(where.place(), key),
                     static_cast<K &&>(key))
        .first;
  }
};

template <class It, class Less = less<detail::iter_value<It>>,
          class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0,
          detail::if_allocator<Alloc> = 0>
set(It, It, Less = Less(), Alloc = Alloc())
    -> set<detail::iter_value<It>, Less, Alloc>;
template <class It, class Alloc, detail::if_reads<It> = 0,
          detail::if_allocator<Alloc> = 0>
set(It, It, Alloc)
    -> set<detail::iter_value<It>, less<detail::iter_value<It>>, Alloc>;
template <class Range, class Less = less<detail::range_value<Range>>,
          class Alloc = allocator<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
set(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> set<detail::range_value<Range>, Less, Alloc>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
set(from_range_t, Range &&, Alloc)
    -> set<detail::range_value<Range>, less<detail::range_value<Range>>, Alloc>;
template <class Key, class Less = less<Key>, class Alloc = allocator<Key>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
set(std::initializer_list<Key>, Less = Less(), Alloc = Alloc())
    -> set<Key, Less, Alloc>;
template <class Key, class Alloc, detail::if_allocator<Alloc> = 0>
set(std::initializer_list<Key>, Alloc) -> set<Key, less<Key>, Alloc>;
template <class Key, class Less, class Alloc>
set(set<Key, Less, Alloc>, type_identity_t<Alloc>) -> set<Key, Less, Alloc>;

template <class Key, class Less, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(set<Key, Less, Alloc> &a,
     set<Key, Less, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Values that are sorted. Equal ones are in the order in which they came.
template <class Key, class Less = less<Key>, class Alloc = allocator<Key>>
class multiset
    : public detail::keyed_functions<detail::tree<
          multiset<Key, Less, Alloc>, Key, Key, Less, Alloc, true_type>> {
  using layers = detail::keyed_functions<
      detail::tree<multiset, Key, Key, Less, Alloc, true_type>>;

public:
  using layers::layers;
  using layers::operator=;
  multiset() = default;
  // GCC 10 to 12 want it here, or `multiset{a, b}` has no type.
  HEADSTART_CONSTEXPR20 multiset(std::initializer_list<Key> values)
      : layers(values) {}
};

template <class It, class Less = less<detail::iter_value<It>>,
          class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0,
          detail::if_allocator<Alloc> = 0>
multiset(It, It, Less = Less(), Alloc = Alloc())
    -> multiset<detail::iter_value<It>, Less, Alloc>;
template <class It, class Alloc, detail::if_reads<It> = 0,
          detail::if_allocator<Alloc> = 0>
multiset(It, It, Alloc)
    -> multiset<detail::iter_value<It>, less<detail::iter_value<It>>, Alloc>;
template <class Range, class Less = less<detail::range_value<Range>>,
          class Alloc = allocator<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
multiset(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> multiset<detail::range_value<Range>, Less, Alloc>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
multiset(from_range_t, Range &&, Alloc)
    -> multiset<detail::range_value<Range>, less<detail::range_value<Range>>,
                Alloc>;
template <class Key, class Less = less<Key>, class Alloc = allocator<Key>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
multiset(std::initializer_list<Key>, Less = Less(), Alloc = Alloc())
    -> multiset<Key, Less, Alloc>;
template <class Key, class Alloc, detail::if_allocator<Alloc> = 0>
multiset(std::initializer_list<Key>, Alloc) -> multiset<Key, less<Key>, Alloc>;
template <class Key, class Less, class Alloc>
multiset(multiset<Key, Less, Alloc>, type_identity_t<Alloc>)
    -> multiset<Key, Less, Alloc>;

template <class Key, class Less, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(multiset<Key, Less, Alloc> &a,
     multiset<Key, Less, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class Key, class Less = less<Key>>
using set = headstart::set<Key, Less, polymorphic_allocator<Key>>;
template <class Key, class Less = less<Key>>
using multiset = headstart::multiset<Key, Less, polymorphic_allocator<Key>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
