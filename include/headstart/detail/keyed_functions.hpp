#ifndef HEADSTART_DETAIL_KEYED_FUNCTIONS_HPP
#define HEADSTART_DETAIL_KEYED_FUNCTIONS_HPP

#include "container_arguments.hpp"
#include "initializer_list.hpp"
#include "keys.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// One more layer for all containers that find an element by its key, whether
/// they sort them or not. `Base` is what holds the elements: a tree, a table or
/// rows. It has for this one:
///
///     is_set, is_unique      whether an element is its own key, and the only
///                            one with it
///     key_arg<K>             the type of a key that somebody asks for
///     find_place(key)        the first element with this key, or the end. An
///                            iterator can be made of it
///     places_of(key)         that place, and the one behind the last
///     place_of(where)        the place of an iterator
///     add(near, args...)     makes an element unless another one is in the
///                            way, and gives its place and whether it is new.
///                            `near` is a place to look at first, or null
///     add_from(first, last)  adds many
///     find_spot(key), find_spot(near, key), emplace_at(spot, args...)
///                            what add() does in two steps
///     if_makes<T, args...>   keeps a function out if there can't be a T of
///                            these arguments
///
/// The layer above it takes elements away: erase(where), erase(first, last).
template <class Base> class keyed_functions : public Base {
protected:
  using Base::is_set;
  using Base::is_unique;
  template <class K> using key_arg = typename Base::template key_arg<K>;
  template <class U, class... Args>
  using if_makes = typename Base::template if_makes<U, Args...>;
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
  template <class... Args, if_makes<value_type, Args...> = 0>
  HEADSTART_CONSTEXPR20 added emplace(Args &&...args) {
    return tell(this->add(nullptr, static_cast<Args &&>(args)...));
  }
  /// The same, but looks near `where` first. In a sorted container nothing has
  /// to be searched if the new one belongs in front of that element, or right
  /// behind it.
  template <class... Args, if_makes<value_type, Args...> = 0>
  HEADSTART_CONSTEXPR20 iterator emplace_hint(const_iterator where,
                                              Args &&...args) {
    return this->add(this->place_of(where), static_cast<Args &&>(args)...)
        .first;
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
  template <class P, bool Yes = __is_constructible(value_type, P) && !is_set,
            enable_if_t<Yes, int> = 0>
  HEADSTART_CONSTEXPR20 added insert(P &&value) {
    return emplace(static_cast<P &&>(value));
  }
  template <class P, bool Yes = __is_constructible(value_type, P) && !is_set,
            enable_if_t<Yes, int> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, P &&value) {
    return emplace_hint(where, static_cast<P &&>(value));
  }
  /// For a set also from something that stands for a key.
  template <class K, enable_if_t<is_set && is_unique, if_like_key<K>> = 0,
            if_makes<value_type, K> = 0>
  HEADSTART_CONSTEXPR20 added insert(K &&key) {
    return this->emplace_at(this->find_spot(key), static_cast<K &&>(key));
  }
  template <class K, enable_if_t<is_set && is_unique, if_like_key<K>> = 0,
            if_makes<value_type, K> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, K &&key) {
    return this
        ->emplace_at(this->find_spot(this->place_of(where), key),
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

  /// For a map, where a key could be made of an iterator.
  template <class It, enable_if_t<is_same_v<It, iterator> && !is_set, int> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(It where) {
    return this->self().erase(const_iterator(where));
  }
  /// Takes the elements with this key away, and says how many there were.
  HEADSTART_CONSTEXPR20 size_type erase(const key_type &key) {
    return erase_equal(key);
  }
  template <class K, if_like_key<K> = 0>
  HEADSTART_CONSTEXPR20 size_type erase(K &&key) {
    return erase_equal(key);
  }

private:
  template <class K> HEADSTART_CONSTEXPR20 size_type erase_equal(const K &key) {
    const size_type old = this->size();
    if constexpr (is_unique && is_same_v<K, key_type>) {
      const const_iterator at = find(key);
      if (at != this->end()) {
        this->self().erase(at);
      }
    } else {
      const pair<const_iterator, const_iterator> all = equal_range(key);
      this->self().erase(all.first, all.second);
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
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
