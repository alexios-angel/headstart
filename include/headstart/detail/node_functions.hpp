#ifndef HEADSTART_DETAIL_NODE_FUNCTIONS_HPP
#define HEADSTART_DETAIL_NODE_FUNCTIONS_HPP

#include "keyed_functions.hpp"
#include "node_handle.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The layer above keyed_functions for trees and tables. Their elements are in
/// nodes, so one can go to another container, and no other one ever moves.
/// `Base` has for this one, too:
///
///     link(spot, node)          puts a node there, unless one is in the way
///     take_out(place)           takes one out
template <class Base> class node_functions : public keyed_functions<Base> {
  using layers = keyed_functions<Base>;

protected:
  using layers::is_set;
  using layers::is_unique;
  template <class K>
  using if_like_key = typename layers::template if_like_key<K>;

public:
  using layers::layers;
  using layers::operator=;
  using layers::erase;
  using layers::insert;
  using typename Base::node_type;
  using typename layers::const_iterator;
  using typename layers::iterator;
  using typename layers::key_type;

  /// Adds an element in its node, which stays where it is in memory.
  HEADSTART_CONSTEXPR20
  conditional_t<is_unique, inserted_node<iterator, node_type>, iterator>
  insert(node_type &&made) {
    pair<iterator, bool> done{this->end(), false};
    if (!made.empty()) {
      done = this->link(this->find_spot(nullptr, Base::key_of(made.element())),
                        made);
    }
    if constexpr (is_unique) {
      return {done.first, done.second, static_cast<node_type &&>(made)};
    } else {
      return done.first;
    }
  }
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where,
                                        node_type &&made) {
    if (made.empty()) {
      return this->end();
    }
    return this
        ->link(this->find_spot(where.place(), Base::key_of(made.element())),
               made)
        .first;
  }

  /// Takes an element out, with its node.
  HEADSTART_CONSTEXPR20 node_type extract(const_iterator where) {
    HEADSTART_EXPECT(where != this->end(),
                     "there is no element to extract here");
    return node_type(this->take_out(where.place()), this->alloc_);
  }
  HEADSTART_CONSTEXPR20 node_type extract(const key_type &key) {
    return extract_equal(key);
  }
  template <class K, if_like_key<K> = 0>
  HEADSTART_CONSTEXPR20 node_type extract(K &&key) {
    return extract_equal(key);
  }

  /// For a map, where a key could be made of an iterator.
  template <class It, enable_if_t<is_same_v<It, iterator> && !is_set, int> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(It where) {
    return erase(const_iterator(where));
  }
  /// Takes one element away, and gives the place of the next one.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator where) {
    HEADSTART_EXPECT(where != this->end(), "there is no element to erase here");
    return this->drop(where);
  }
  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    if (first == this->begin() && last == this->end()) {
      this->clear();
      return this->end();
    }
    this->drop(first, last);
    return iterator(last.place());
  }

protected:
  /// Makes an element of a map, with a value of these arguments. Sets don't
  /// need it, so it is the header of a map that includes tuple.hpp.
  template <class Spot, class K, class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool>
  emplace_value(const Spot &at, K &&key, Args &&...args) {
    return this->emplace_at(at, piecewise_construct,
                            tuple<K &&>(static_cast<K &&>(key)),
                            tuple<Args &&...>(static_cast<Args &&>(args)...));
  }

private:
  template <class K>
  HEADSTART_CONSTEXPR20 node_type extract_equal(const K &key) {
    // Not as one expression: GCC 11 and 12 end the node twice in a constant.
    const const_iterator at = this->find(key);
    if (at == this->end()) {
      return node_type();
    }
    return extract(at);
  }
};

} // namespace detail

/// Takes away all elements that pass a test, and says how many there were. No
/// other element moves.
template <class Base, class Predicate>
HEADSTART_CONSTEXPR20 typename Base::size_type
erase_if(detail::node_functions<Base> &from, Predicate passes) {
  const auto old = from.size();
  for (auto at = from.begin(); at != from.end();) {
    if (detail::truth(passes(*at))) {
      at = from.erase(at);
    } else {
      ++at;
    }
  }
  return old - from.size();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
