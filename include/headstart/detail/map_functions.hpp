#ifndef HEADSTART_DETAIL_MAP_FUNCTIONS_HPP
#define HEADSTART_DETAIL_MAP_FUNCTIONS_HPP

#include "keys.hpp"
#include "relations.hpp"
#include "stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// One more layer for maps in which a key has exactly one value. `Base` is the
/// layer below, and has for this one:
///
///     find_spot(key)         where an element with this key is or belongs,
///     find_spot(near, key)   looked for near a place first
///     emplace_value(spot, key, args...)
///                            makes it there if there is none, with a value of
///                            these arguments
///     if_makes<T, args...>   keeps a function out if there can't be a T of
///                            these arguments
///
/// `T` is the type of the values, which may still be incomplete.
template <class Base, class T> class map_functions : public Base {
  template <class K> using key_arg = typename Base::template key_arg<K>;
  /// Keeps a function out if there can't be such a key, or no value of these
  /// arguments. Both are the same type if there can. `later`, because nobody
  /// may ask what T can do before a function is called.
  template <class K, class... Args>
  using if_makes_both = enable_if_t<
      is_same_v<typename Base::template if_makes<typename Base::key_type, K>,
                typename Base::template if_makes<typename later<T, K>::type,
                                                 Args...>>,
      int>;
  template <class K, class M>
  using if_sets = enable_if_t<__is_assignable(T &, M), if_makes_both<K, M>>;

public:
  using Base::Base;
  using Base::operator=;
  using typename Base::const_iterator;
  using typename Base::iterator;
  using typename Base::key_type;
  using mapped_type = T;

  /// The value of this key. One that is made of nothing if there was none, a
  /// number is 0 then.
  template <class K = key_type, if_makes_both<K> = 0, if_no_place<K, Base> = 0>
  HEADSTART_CONSTEXPR20 mapped_type &operator[](const key_arg<K> &key) {
    return this->emplace_value(this->find_spot(key), key).first->second;
  }
  template <class K = key_type, if_makes_both<K> = 0, if_no_place<K, Base> = 0>
  HEADSTART_CONSTEXPR20 mapped_type &operator[](key_arg<K> &&key) {
    return this
        ->emplace_value(this->find_spot(key), static_cast<key_arg<K> &&>(key))
        .first->second;
  }
  /// The value of this key, which throws if there is none.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 mapped_type &at(const key_arg<K> &key) {
    const iterator found = this->find(key);
    if (found == this->end()) {
      detail::raise<out_of_range>("map::at");
    }
    return found->second;
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const mapped_type &
  at(const key_arg<K> &key) const {
    const const_iterator found = this->find(key);
    if (found == this->end()) {
      detail::raise<out_of_range>("map::at");
    }
    return found->second;
  }

  /// Makes the value of these arguments, unless the key has one already. Then
  /// nothing happens to them.
  template <class K = key_type, class... Args, if_makes_both<K, Args...> = 0,
            if_no_place<K, Base> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> try_emplace(const key_arg<K> &key,
                                                         Args &&...args) {
    return this->emplace_value(this->find_spot(key), key,
                               static_cast<Args &&>(args)...);
  }
  template <class K = key_type, class... Args, if_makes_both<K, Args...> = 0,
            if_no_place<K, Base> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> try_emplace(key_arg<K> &&key,
                                                         Args &&...args) {
    return this->emplace_value(this->find_spot(key),
                               static_cast<key_arg<K> &&>(key),
                               static_cast<Args &&>(args)...);
  }
  template <class K = key_type, class... Args, if_makes_both<K, Args...> = 0>
  HEADSTART_CONSTEXPR20 iterator try_emplace(const_iterator where,
                                             const key_arg<K> &key,
                                             Args &&...args) {
    return this
        ->emplace_value(this->find_spot(this->place_of(where), key), key,
                        static_cast<Args &&>(args)...)
        .first;
  }
  template <class K = key_type, class... Args, if_makes_both<K, Args...> = 0>
  HEADSTART_CONSTEXPR20 iterator try_emplace(const_iterator where,
                                             key_arg<K> &&key, Args &&...args) {
    return this
        ->emplace_value(this->find_spot(this->place_of(where), key),
                        static_cast<key_arg<K> &&>(key),
                        static_cast<Args &&>(args)...)
        .first;
  }

  /// Gives a key this value, whether it has one already or not.
  template <class K = key_type, class M, if_sets<K, M> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool>
  insert_or_assign(const key_arg<K> &key, M &&value) {
    return set_value(this->find_spot(key), key, static_cast<M &&>(value));
  }
  template <class K = key_type, class M, if_sets<K, M> = 0>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> insert_or_assign(key_arg<K> &&key,
                                                              M &&value) {
    return set_value(this->find_spot(key), static_cast<key_arg<K> &&>(key),
                     static_cast<M &&>(value));
  }
  template <class K = key_type, class M, if_sets<K, M> = 0>
  HEADSTART_CONSTEXPR20 iterator insert_or_assign(const_iterator where,
                                                  const key_arg<K> &key,
                                                  M &&value) {
    return set_value(this->find_spot(this->place_of(where), key), key,
                     static_cast<M &&>(value))
        .first;
  }
  template <class K = key_type, class M, if_sets<K, M> = 0>
  HEADSTART_CONSTEXPR20 iterator insert_or_assign(const_iterator where,
                                                  key_arg<K> &&key, M &&value) {
    return set_value(this->find_spot(this->place_of(where), key),
                     static_cast<key_arg<K> &&>(key), static_cast<M &&>(value))
        .first;
  }

private:
  template <class Spot, class K, class M>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> set_value(const Spot &at, K &&key,
                                                       M &&value) {
    const auto done = this->emplace_value(at, static_cast<K &&>(key),
                                          static_cast<M &&>(value));
    if (!done.second) {
      done.first->second = static_cast<M &&>(value);
    }
    return done;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
