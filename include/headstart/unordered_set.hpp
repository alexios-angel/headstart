#ifndef HEADSTART_UNORDERED_SET_HPP
#define HEADSTART_UNORDERED_SET_HPP

#include "detail/node_functions.hpp"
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
    : public detail::node_functions<
          detail::table<Key, Key, Hash, Equal, Alloc, false_type>> {
  using layers = detail::node_functions<
      detail::table<Key, Key, Hash, Equal, Alloc, false_type>>;

public:
  using layers::layers;
  unordered_set() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `unordered_set{a, b}` has no type. GCC 10
  // wants the hash, too, or it makes a set of sets of `unordered_set{b}`.
  HEADSTART_CONSTEXPR20 unordered_set(std::initializer_list<Key> values,
                                      typename layers::size_type count = 0,
                                      const Hash &hash = Hash())
      : layers(values, count, hash) {}
  HEADSTART_CONSTEXPR20 unordered_set &
  operator=(std::initializer_list<Key> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
  using insert_return_type = detail::inserted_node<typename layers::iterator,
                                                   typename layers::node_type>;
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
    : public detail::node_functions<
          detail::table<Key, Key, Hash, Equal, Alloc, true_type>> {
  using layers = detail::node_functions<
      detail::table<Key, Key, Hash, Equal, Alloc, true_type>>;

public:
  using layers::layers;
  unordered_multiset() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `unordered_multiset{a, b}` has no type. GCC
  // 10 wants the hash, too, or it makes a set of sets of
  // `unordered_multiset{b}`.
  HEADSTART_CONSTEXPR20 unordered_multiset(std::initializer_list<Key> values,
                                           typename layers::size_type count = 0,
                                           const Hash &hash = Hash())
      : layers(values, count, hash) {}
  HEADSTART_CONSTEXPR20 unordered_multiset &
  operator=(std::initializer_list<Key> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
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
