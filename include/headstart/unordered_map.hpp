#ifndef HEADSTART_UNORDERED_MAP_HPP
#define HEADSTART_UNORDERED_MAP_HPP

#include "detail/map_functions.hpp"
#include "detail/node_functions.hpp"
#include "detail/pmr.hpp"
#include "detail/table.hpp"
#include "detail/tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <unordered_map>: values that are found by their keys, in a table.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Values in no order, each of which has a key. A key is there only once. To
/// find one takes as long among millions as among ten.
///
///     hs::unordered_map<int, const char *> names{{1, "one"}, {3, "three"}};
///     names[2] = "two";
///     names.at(3);       // "three"
///     names.contains(4); // false
///
/// An element never moves, also not when there are more buckets or when it goes
/// to another map. If one can't be made, the map is as before.
template <class Key, class T, class Hash = hash<Key>,
          class Equal = equal_to<Key>,
          class Alloc = allocator<pair<const Key, T>>>
class unordered_map
    : public detail::map_functions<
          detail::node_functions<detail::table<Key, pair<const Key, T>, Hash,
                                               Equal, Alloc, false_type>>,
          T> {
  using layers = detail::map_functions<
      detail::node_functions<detail::table<Key, pair<const Key, T>, Hash, Equal,
                                           Alloc, false_type>>,
      T>;

public:
  using layers::layers;
  unordered_map() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `unordered_map{a, b}` has no type.
  HEADSTART_CONSTEXPR20
  unordered_map(std::initializer_list<pair<const Key, T>> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 unordered_map &
  operator=(std::initializer_list<pair<const Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
  using insert_return_type = detail::inserted_node<typename layers::iterator,
                                                   typename layers::node_type>;
};

template <class It, class... Args, detail::if_reads<It> = 0,
          class Key = detail::pair_key<detail::iter_value<It>>,
          class T = detail::pair_mapped<detail::iter_value<It>>,
          class Of = detail::parts_among<Key, pair<const Key, T>, Args...>>
unordered_map(It, It, Args...)
    -> unordered_map<Key, T, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
template <class Range, class... Args,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          class Of = detail::parts_among<Key, pair<const Key, T>, Args...>>
unordered_map(from_range_t, Range &&, Args...)
    -> unordered_map<Key, T, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
// `unordered_map m{a, b}` finds no guide with a pack.
template <class Key, class T>
unordered_map(std::initializer_list<pair<Key, T>>)
    -> unordered_map<remove_cv_t<Key>, T>;
template <class Key, class T, class... Args,
          class Of = detail::parts_among<remove_cv_t<Key>, pair<const Key, T>,
                                         Args...>>
unordered_map(std::initializer_list<pair<Key, T>>, Args...)
    -> unordered_map<remove_cv_t<Key>, T, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
template <class Key, class T, class Hash, class Equal, class Alloc>
unordered_map(unordered_map<Key, T, Hash, Equal, Alloc>, type_identity_t<Alloc>)
    -> unordered_map<Key, T, Hash, Equal, Alloc>;

template <class Key, class T, class Hash, class Equal, class Alloc>
HEADSTART_CONSTEXPR20 void swap(unordered_map<Key, T, Hash, Equal, Alloc> &a,
                                unordered_map<Key, T, Hash, Equal, Alloc>
                                    &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Values in no order, each of which has a key. Those with the same key are
/// side by side.
template <class Key, class T, class Hash = hash<Key>,
          class Equal = equal_to<Key>,
          class Alloc = allocator<pair<const Key, T>>>
class unordered_multimap
    : public detail::node_functions<detail::table<Key, pair<const Key, T>, Hash,
                                                  Equal, Alloc, true_type>> {
  using layers = detail::node_functions<
      detail::table<Key, pair<const Key, T>, Hash, Equal, Alloc, true_type>>;

public:
  using layers::layers;
  unordered_multimap() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `unordered_multimap{a, b}` has no type.
  HEADSTART_CONSTEXPR20
  unordered_multimap(std::initializer_list<pair<const Key, T>> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 unordered_multimap &
  operator=(std::initializer_list<pair<const Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
  using mapped_type = T;
};

template <class It, class... Args, detail::if_reads<It> = 0,
          class Key = detail::pair_key<detail::iter_value<It>>,
          class T = detail::pair_mapped<detail::iter_value<It>>,
          class Of = detail::parts_among<Key, pair<const Key, T>, Args...>>
unordered_multimap(It, It, Args...)
    -> unordered_multimap<Key, T, typename Of::hash, typename Of::equal,
                          typename Of::alloc>;
template <class Range, class... Args,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          class Of = detail::parts_among<Key, pair<const Key, T>, Args...>>
unordered_multimap(from_range_t, Range &&, Args...)
    -> unordered_multimap<Key, T, typename Of::hash, typename Of::equal,
                          typename Of::alloc>;
// `unordered_multimap m{a, b}` finds no guide with a pack.
template <class Key, class T>
unordered_multimap(std::initializer_list<pair<Key, T>>)
    -> unordered_multimap<remove_cv_t<Key>, T>;
template <class Key, class T, class... Args,
          class Of = detail::parts_among<remove_cv_t<Key>, pair<const Key, T>,
                                         Args...>>
unordered_multimap(std::initializer_list<pair<Key, T>>, Args...)
    -> unordered_multimap<remove_cv_t<Key>, T, typename Of::hash,
                          typename Of::equal, typename Of::alloc>;
template <class Key, class T, class Hash, class Equal, class Alloc>
unordered_multimap(unordered_multimap<Key, T, Hash, Equal, Alloc>,
                   type_identity_t<Alloc>)
    -> unordered_multimap<Key, T, Hash, Equal, Alloc>;

template <class Key, class T, class Hash, class Equal, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(unordered_multimap<Key, T, Hash, Equal, Alloc> &a,
     unordered_multimap<Key, T, Hash, Equal, Alloc>
         &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class Key, class T, class Hash = hash<Key>,
          class Same = equal_to<Key>>
using unordered_map =
    headstart::unordered_map<Key, T, Hash, Same,
                             polymorphic_allocator<pair<const Key, T>>>;
template <class Key, class T, class Hash = hash<Key>,
          class Same = equal_to<Key>>
using unordered_multimap =
    headstart::unordered_multimap<Key, T, Hash, Same,
                                  polymorphic_allocator<pair<const Key, T>>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
