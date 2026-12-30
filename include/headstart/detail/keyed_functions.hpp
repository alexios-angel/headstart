#ifndef HEADSTART_DETAIL_KEYED_FUNCTIONS_HPP
#define HEADSTART_DETAIL_KEYED_FUNCTIONS_HPP

#include "container.hpp"
#include "keys.hpp"
#include "node_handle.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// One more layer for all containers that find an element by its key, whether
/// they sort them or not. `Base` is the tree or the table below, and has for
/// this one:
///
///     is_set, is_unique      whether an element is its own key, and the only
///                            one with it
///     key_arg<K>             the type of a key that somebody asks for
///     find_place(key)        the first node with this key, or end_place()
///     places_of(key)         that node, and the one behind the last
///     find_spot(near, key)   where an element with this key belongs. `near`
///                            is a node to look at first, or null
///     emplace_at(spot, args...)
///                            makes an element there, unless one is in the way
///     add(near, args...)     makes an element unless another one is in the
///                            way, and gives its place and whether it is new
///     add_from(first, last)  adds many
///     link(spot, node)       puts a node there, unless one is in the way
///     take_out(place)        takes one out
template <class Base> class keyed_functions : public Base {
  using Base::is_set;
  using Base::is_unique;

protected:
  template <class K> using key_arg = typename Base::template key_arg<K>;
  /// Keeps a function out if its argument is no key and can't stand for one.
  template <class K>
  using if_like_key =
      enable_if_t<is_same_v<K, key_arg<K>>, if_no_place<K, Base>>;

public:
  using Base::Base;
  using Base::operator=;
  using typename Base::const_iterator;
  using typename Base::iterator;
  using typename Base::key_type;
  using typename Base::node_type;
  using typename Base::size_type;
  using typename Base::value_type;

  /// The first element with this key, or the end.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator find(const key_arg<K> &key) {
    return iterator(this->find_place(key));
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  find(const key_arg<K> &key) const {
    return const_iterator(this->find_place(key));
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  contains(const key_arg<K> &key) const {
    return find(key) != this->end();
  }
  /// All elements with this key: the first one, and the one behind the last.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<iterator, iterator>
  equal_range(const key_arg<K> &key) {
    const auto places = this->places_of(key);
    return {iterator(places.first), iterator(places.second)};
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<const_iterator, const_iterator>
  equal_range(const key_arg<K> &key) const {
    const auto places = this->places_of(key);
    return {const_iterator(places.first), const_iterator(places.second)};
  }

private:
  /// What emplace() and insert() give: the place of the element with this key,
  /// and whether it is a new one, which it always is if there may be many.
  using added = conditional_t<is_unique, pair<iterator, bool>, iterator>;

public:
  /// Makes an element of these arguments, unless its key is there already.
  template <class... Args> HEADSTART_CONSTEXPR20 added emplace(Args &&...args) {
    return tell(this->add(nullptr, static_cast<Args &&>(args)...));
  }
  /// The same, but looks near `where` first. In a sorted container nothing has
  /// to be searched if the new one belongs in front of that element, or right
  /// behind it.
  template <class... Args>
  HEADSTART_CONSTEXPR20 iterator emplace_hint(const_iterator where,
                                              Args &&...args) {
    return this->add(where.place(), static_cast<Args &&>(args)...).first;
  }
  HEADSTART_CONSTEXPR20 added insert(const value_type &value) {
    return emplace(value);
  }
  HEADSTART_CONSTEXPR20 added insert(value_type &&value) {
    return emplace(static_cast<value_type &&>(value));
  }
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where,
                                        const value_type &value) {
    return emplace_hint(where, value);
  }
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where,
                                        value_type &&value) {
    return emplace_hint(where, static_cast<value_type &&>(value));
  }
  /// For a map also from everything that an element can be made of.
  template <class P,
            enable_if_t<!is_set && __is_constructible(value_type, P), int> = 0>
  HEADSTART_CONSTEXPR20 added insert(P &&value) {
    return emplace(static_cast<P &&>(value));
  }
  template <class P,
            enable_if_t<!is_set && __is_constructible(value_type, P), int> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, P &&value) {
    return emplace_hint(where, static_cast<P &&>(value));
  }
  /// For a set also from something that stands for a key.
  template <class K, enable_if_t<is_set && is_unique, if_like_key<K>> = 0>
  HEADSTART_CONSTEXPR20 added insert(K &&key) {
    return this->emplace_at(this->find_spot(key), static_cast<K &&>(key));
  }
  template <class K, enable_if_t<is_set && is_unique, if_like_key<K>> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, K &&key) {
    return this
        ->emplace_at(this->find_spot(where.place(), key),
                     static_cast<K &&>(key))
        .first;
  }
  /// Adds many elements.
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 void insert(From first, From last) {
    this->add_from(first, last);
  }
  HEADSTART_CONSTEXPR20 void insert(std::initializer_list<value_type> values) {
    this->add_from(values.begin(), values.end());
  }
  template <class Range, if_range_of<Range, value_type> = 0>
  HEADSTART_CONSTEXPR20 void insert_range(Range &&range) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }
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

  /// Takes one element away, and gives the place of the next one.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator where) {
    HEADSTART_EXPECT(where != this->end(), "there is no element to erase here");
    auto *const next = where.place()->step_forward();
    detail::free_node(this->alloc_, this->take_out(where.place()));
    return iterator(next);
  }
  /// The same for a map, where a key could be made of an iterator.
  template <class It, enable_if_t<!is_set && is_same_v<It, iterator>, int> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(It where) {
    return erase(const_iterator(where));
  }
  /// Takes the elements with this key away, and says how many there were.
  HEADSTART_CONSTEXPR20 size_type erase(const key_type &key) {
    return erase_equal(key);
  }
  template <class K, if_like_key<K> = 0>
  HEADSTART_CONSTEXPR20 size_type erase(K &&key) {
    return erase_equal(key);
  }
  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    if (first == this->begin() && last == this->end()) {
      this->clear();
      return this->end();
    }
    while (first != last) {
      first = erase(first);
    }
    return iterator(last.place());
  }

private:
  template <class K>
  HEADSTART_CONSTEXPR20 node_type extract_equal(const K &key) {
    // Not as one expression: GCC 11 and 12 end the node twice in a constant.
    const const_iterator at = find(key);
    if (at == this->end()) {
      return node_type();
    }
    return extract(at);
  }
  template <class K> HEADSTART_CONSTEXPR20 size_type erase_equal(const K &key) {
    const size_type old = this->size();
    if constexpr (is_unique && is_same_v<K, key_type>) {
      const const_iterator at = find(key);
      if (at != this->end()) {
        erase(at);
      }
    } else {
      const pair<const_iterator, const_iterator> all = equal_range(key);
      erase(all.first, all.second);
    }
    return old - this->size();
  }
  [[nodiscard]] static constexpr added
  tell(const pair<iterator, bool> &done) noexcept {
    if constexpr (is_unique) {
      return done;
    } else {
      return done.first;
    }
  }
};

} // namespace detail

/// Takes away all elements that pass a test, and says how many there were. No
/// other element moves.
template <class Base, class Predicate>
HEADSTART_CONSTEXPR20 typename Base::size_type
erase_if(detail::keyed_functions<Base> &from, Predicate passes) {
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
