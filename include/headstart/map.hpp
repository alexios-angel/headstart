#ifndef HEADSTART_MAP_HPP
#define HEADSTART_MAP_HPP

#include "detail/map_functions.hpp"
#include "detail/node_functions.hpp"
#include "detail/pmr.hpp"
#include "detail/tree.hpp"
#include "detail/tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <map>: values that are found by their keys, in a tree that is
/// sorted by them.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Values, each of which has a key. They are sorted by their keys, and a key is
/// there only once.
///
///     hs::map<int, const char *> names{{1, "one"}, {3, "three"}};
///     names[2] = "two";
///     for (const auto &[number, name] : names) { ... } // 1, 2, 3
///
/// An element never moves, also not when it goes to another map. If one can't
/// be made, the map is as before.
template <class Key, class T, class Less = less<Key>,
          class Alloc = allocator<pair<const Key, T>>>
class map
    : public detail::map_functions<
          detail::node_functions<
              detail::tree<Key, pair<const Key, T>, Less, Alloc, false_type>>,
          T> {
  using layers = detail::map_functions<
      detail::node_functions<
          detail::tree<Key, pair<const Key, T>, Less, Alloc, false_type>>,
      T>;

public:
  using layers::layers;
  map() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `map{a, b}` has no type.
  HEADSTART_CONSTEXPR20 map(std::initializer_list<pair<const Key, T>> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 map &
  operator=(std::initializer_list<pair<const Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
  using insert_return_type = detail::inserted_node<typename layers::iterator,
                                                   typename layers::node_type>;
};

template <
    class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
    class Alloc = allocator<pair<const detail::pair_key<detail::iter_value<It>>,
                                 detail::pair_mapped<detail::iter_value<It>>>>,
    detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0,
    detail::if_allocator<Alloc> = 0>
map(It, It, Less = Less(), Alloc = Alloc())
    -> map<detail::pair_key<detail::iter_value<It>>,
           detail::pair_mapped<detail::iter_value<It>>, Less, Alloc>;
template <class It, class Alloc, detail::if_reads<It> = 0,
          detail::if_allocator<Alloc> = 0>
map(It, It, Alloc)
    -> map<detail::pair_key<detail::iter_value<It>>,
           detail::pair_mapped<detail::iter_value<It>>,
           less<detail::pair_key<detail::iter_value<It>>>, Alloc>;
template <class Range,
          class Less = less<detail::pair_key<detail::range_value<Range>>>,
          class Alloc =
              allocator<pair<const detail::pair_key<detail::range_value<Range>>,
                             detail::pair_mapped<detail::range_value<Range>>>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
map(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> map<detail::pair_key<detail::range_value<Range>>,
           detail::pair_mapped<detail::range_value<Range>>, Less, Alloc>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
map(from_range_t, Range &&, Alloc)
    -> map<detail::pair_key<detail::range_value<Range>>,
           detail::pair_mapped<detail::range_value<Range>>,
           less<detail::pair_key<detail::range_value<Range>>>, Alloc>;
template <class Key, class T, class Less = less<remove_cv_t<Key>>,
          class Alloc = allocator<pair<const Key, T>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
map(std::initializer_list<pair<Key, T>>, Less = Less(), Alloc = Alloc())
    -> map<remove_cv_t<Key>, T, Less, Alloc>;
template <class Key, class T, class Alloc, detail::if_allocator<Alloc> = 0>
map(std::initializer_list<pair<Key, T>>, Alloc)
    -> map<remove_cv_t<Key>, T, less<remove_cv_t<Key>>, Alloc>;
template <class Key, class T, class Less, class Alloc>
map(map<Key, T, Less, Alloc>, type_identity_t<Alloc>)
    -> map<Key, T, Less, Alloc>;

template <class Key, class T, class Less, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(map<Key, T, Less, Alloc> &a,
     map<Key, T, Less, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Values, each of which has a key. They are sorted by their keys. Those with
/// the same key are in the order in which they came.
template <class Key, class T, class Less = less<Key>,
          class Alloc = allocator<pair<const Key, T>>>
class multimap
    : public detail::node_functions<
          detail::tree<Key, pair<const Key, T>, Less, Alloc, true_type>> {
  using layers = detail::node_functions<
      detail::tree<Key, pair<const Key, T>, Less, Alloc, true_type>>;

public:
  using layers::layers;
  multimap() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `multimap{a, b}` has no type.
  HEADSTART_CONSTEXPR20
  multimap(std::initializer_list<pair<const Key, T>> values) : layers(values) {}
  HEADSTART_CONSTEXPR20 multimap &
  operator=(std::initializer_list<pair<const Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
  using mapped_type = T;
};

template <
    class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
    class Alloc = allocator<pair<const detail::pair_key<detail::iter_value<It>>,
                                 detail::pair_mapped<detail::iter_value<It>>>>,
    detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0,
    detail::if_allocator<Alloc> = 0>
multimap(It, It, Less = Less(), Alloc = Alloc())
    -> multimap<detail::pair_key<detail::iter_value<It>>,
                detail::pair_mapped<detail::iter_value<It>>, Less, Alloc>;
template <class It, class Alloc, detail::if_reads<It> = 0,
          detail::if_allocator<Alloc> = 0>
multimap(It, It, Alloc)
    -> multimap<detail::pair_key<detail::iter_value<It>>,
                detail::pair_mapped<detail::iter_value<It>>,
                less<detail::pair_key<detail::iter_value<It>>>, Alloc>;
template <class Range,
          class Less = less<detail::pair_key<detail::range_value<Range>>>,
          class Alloc =
              allocator<pair<const detail::pair_key<detail::range_value<Range>>,
                             detail::pair_mapped<detail::range_value<Range>>>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
multimap(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> multimap<detail::pair_key<detail::range_value<Range>>,
                detail::pair_mapped<detail::range_value<Range>>, Less, Alloc>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
multimap(from_range_t, Range &&, Alloc)
    -> multimap<detail::pair_key<detail::range_value<Range>>,
                detail::pair_mapped<detail::range_value<Range>>,
                less<detail::pair_key<detail::range_value<Range>>>, Alloc>;
template <class Key, class T, class Less = less<remove_cv_t<Key>>,
          class Alloc = allocator<pair<const Key, T>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
multimap(std::initializer_list<pair<Key, T>>, Less = Less(), Alloc = Alloc())
    -> multimap<remove_cv_t<Key>, T, Less, Alloc>;
template <class Key, class T, class Alloc, detail::if_allocator<Alloc> = 0>
multimap(std::initializer_list<pair<Key, T>>, Alloc)
    -> multimap<remove_cv_t<Key>, T, less<remove_cv_t<Key>>, Alloc>;
template <class Key, class T, class Less, class Alloc>
multimap(multimap<Key, T, Less, Alloc>, type_identity_t<Alloc>)
    -> multimap<Key, T, Less, Alloc>;

template <class Key, class T, class Less, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(multimap<Key, T, Less, Alloc> &a,
     multimap<Key, T, Less, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class Key, class T, class Less = less<Key>>
using map =
    headstart::map<Key, T, Less, polymorphic_allocator<pair<const Key, T>>>;
template <class Key, class T, class Less = less<Key>>
using multimap = headstart::multimap<Key, T, Less,
                                     polymorphic_allocator<pair<const Key, T>>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
