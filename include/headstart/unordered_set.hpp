#ifndef HEADSTART_UNORDERED_SET_HPP
#define HEADSTART_UNORDERED_SET_HPP

#include "detail/keyed_functions.hpp"
#include "detail/pmr.hpp"
#include "detail/table.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <unordered_set>: values in a table that finds them by a hash.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Values in no order, each of them only once. To find one takes as long among
/// millions as among ten.
///
///     hs::unordered_set<int> seen{5, 2, 3, 2};
///     seen.size();           // 3
///     seen.contains(2);      // true
///     seen.insert(5).second; // false, it is there already
///
/// An element never moves, also not when there are more buckets or when it goes
/// to another set. If one can't be made, the set is as before.
template <class Key, class Hash = hash<Key>, class Equal = equal_to<Key>,
          class Alloc = allocator<Key>>
class unordered_set
    : public detail::keyed_functions<
          detail::table<unordered_set<Key, Hash, Equal, Alloc>, Key, Key, Hash,
                        Equal, Alloc, false_type>> {
  using layers = detail::keyed_functions<
      detail::table<unordered_set, Key, Key, Hash, Equal, Alloc, false_type>>;
  /// One of the two that takes only keys, if there is one.
  using stricter = conditional_t<detail::is_transparent<Hash>, Equal, Hash>;

public:
  using layers::layers;
  using layers::operator=;
  unordered_set() = default;
  // GCC 10 to 12 want it here, or `unordered_set{a, b}` has no type. GCC 10
  // wants the hash, too, or it makes a set of sets of `unordered_set{b}`.
  HEADSTART_CONSTEXPR20 unordered_set(std::initializer_list<Key> values,
                                      typename layers::size_type count = 0,
                                      const Hash &hash = Hash())
      : layers(values, count, hash) {}
  using layers::insert;
  using typename layers::const_iterator;
  using typename layers::iterator;
  using insert_return_type =
      detail::inserted_node<iterator, typename layers::node_type>;

  /// Makes an element of something that the hash and the comparison take in
  /// place of one, unless there is an element that is equal to it.
  template <class K, detail::if_like_key<K, stricter, unordered_set> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> insert(K &&key) {
    return this->emplace_at(this->find_spot(key), static_cast<K &&>(key));
  }
  template <class K, detail::if_like_key<K, stricter, unordered_set> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator /*where*/, K &&key) {
    return insert(static_cast<K &&>(key)).first;
  }
};

template <class It, class... Args, detail::if_reads<It> = 0,
          class Key = detail::iter_value<It>,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_set(It, It, Args...)
    -> unordered_set<Key, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
template <class Range, class... Args, class Key = detail::range_value<Range>,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_set(from_range_t, Range &&, Args...)
    -> unordered_set<Key, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
template <class Key, class... Args,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_set(std::initializer_list<Key>, Args...)
    -> unordered_set<Key, typename Of::hash, typename Of::equal,
                     typename Of::alloc>;
template <class Key, class Hash, class Equal, class Alloc>
unordered_set(unordered_set<Key, Hash, Equal, Alloc>, type_identity_t<Alloc>)
    -> unordered_set<Key, Hash, Equal, Alloc>;

template <class Key, class Hash, class Equal, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(unordered_set<Key, Hash, Equal, Alloc> &a,
     unordered_set<Key, Hash, Equal, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Values in no order, but equal ones are side by side.
template <class Key, class Hash = hash<Key>, class Equal = equal_to<Key>,
          class Alloc = allocator<Key>>
class unordered_multiset
    : public detail::keyed_functions<
          detail::table<unordered_multiset<Key, Hash, Equal, Alloc>, Key, Key,
                        Hash, Equal, Alloc, true_type>> {
  using layers =
      detail::keyed_functions<detail::table<unordered_multiset, Key, Key, Hash,
                                            Equal, Alloc, true_type>>;

public:
  using layers::layers;
  using layers::operator=;
  unordered_multiset() = default;
  // GCC 10 to 12 want it here, or `unordered_multiset{a, b}` has no type. GCC
  // 10 wants the hash, too, or it makes a set of sets of
  // `unordered_multiset{b}`.
  HEADSTART_CONSTEXPR20 unordered_multiset(std::initializer_list<Key> values,
                                           typename layers::size_type count = 0,
                                           const Hash &hash = Hash())
      : layers(values, count, hash) {}
};

template <class It, class... Args, detail::if_reads<It> = 0,
          class Key = detail::iter_value<It>,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_multiset(It, It, Args...)
    -> unordered_multiset<Key, typename Of::hash, typename Of::equal,
                          typename Of::alloc>;
template <class Range, class... Args, class Key = detail::range_value<Range>,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_multiset(from_range_t, Range &&, Args...)
    -> unordered_multiset<Key, typename Of::hash, typename Of::equal,
                          typename Of::alloc>;
template <class Key, class... Args,
          class Of = detail::parts_among<Key, Key, Args...>>
unordered_multiset(std::initializer_list<Key>, Args...)
    -> unordered_multiset<Key, typename Of::hash, typename Of::equal,
                          typename Of::alloc>;
template <class Key, class Hash, class Equal, class Alloc>
unordered_multiset(unordered_multiset<Key, Hash, Equal, Alloc>,
                   type_identity_t<Alloc>)
    -> unordered_multiset<Key, Hash, Equal, Alloc>;

template <class Key, class Hash, class Equal, class Alloc>
HEADSTART_CONSTEXPR20 void swap(unordered_multiset<Key, Hash, Equal, Alloc> &a,
                                unordered_multiset<Key, Hash, Equal, Alloc>
                                    &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class Key, class Hash = hash<Key>, class Same = equal_to<Key>>
using unordered_set =
    headstart::unordered_set<Key, Hash, Same, polymorphic_allocator<Key>>;
template <class Key, class Hash = hash<Key>, class Same = equal_to<Key>>
using unordered_multiset =
    headstart::unordered_multiset<Key, Hash, Same, polymorphic_allocator<Key>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
