#ifndef HEADSTART_DETAIL_KEYS_HPP
#define HEADSTART_DETAIL_KEYS_HPP

#include "allocator_traits.hpp"
#include "pair.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What containers have in common that find an element by its key: trees, and
/// tables.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether a comparison or a hash also takes other types than that of the key.
template <class F, class = void> inline constexpr bool is_transparent = false;
template <class F>
inline constexpr bool is_transparent<F, void_t<typename F::is_transparent>> =
    true;

/// The type of a key that somebody asks for. It is the one of the argument if
/// it doesn't have to be the one of the keys, so that one template stands for
/// both. `f({1, 2})` always means a key, as K is the key's type then.
template <bool Transparent> struct key_argument {
  template <class K, class> using type = K;
};
template <> struct key_argument<false> {
  template <class, class Key> using type = Key;
};

/// Keeps a function that takes a key out if its argument is an iterator.
template <class K, class Container>
using if_no_place =
    enable_if_t<!is_convertible_v<K, typename Container::iterator> &&
                    !is_convertible_v<K, typename Container::const_iterator>,
                int>;

/// Keeps one out that takes something else than a key, unless a comparison or a
/// hash takes it, too.
template <class K, class F, class Container>
using if_like_key = enable_if_t<is_transparent<F>, if_no_place<K, Container>>;

/// Whether one of the arguments that an element T is made of is its key, and
/// which one. If so, one can look for it before there is an element.
template <class T, class Key, class... Args> struct key_among {
  static constexpr bool is_there = false;
};
struct first_is_key {
  static constexpr bool is_there = true;
  template <class Key, class... Rest>
  static constexpr const Key &of(const Key &key, const Rest &.../*rest*/) {
    // NOLINTNEXTLINE(bugprone-return-const-ref-from-parameter): it lives on.
    return key;
  }
};
struct first_of_pair_is_key {
  static constexpr bool is_there = true;
  template <class Pair> static constexpr const auto &of(const Pair &made_of) {
    return made_of.first;
  }
};
template <class Key> struct key_among<Key, Key, Key> : first_is_key {};
template <class Key, class M, class Other>
struct key_among<pair<const Key, M>, Key, Key, Other> : first_is_key {};
template <class Key, class M, class Other>
struct key_among<pair<const Key, M>, Key, pair<Key, Other>>
    : first_of_pair_is_key {};
template <class Key, class M, class Other>
struct key_among<pair<const Key, M>, Key, pair<const Key, Other>>
    : first_of_pair_is_key {};

/// Compares two elements of a map by their keys.
template <class T, class Less> class pair_compare {
public:
  constexpr bool operator()(const T &a, const T &b) const {
    return comp(a.first, b.first);
  }

protected:
  explicit constexpr pair_compare(const Less &less) : comp(less) {}
  Less comp;
  template <class, class, class, class, class, class> friend class tree;
};

/// What insert() of a node tells: where the element with this key is, whether
/// it is the new one, and the node if it isn't.
template <class It, class Node> struct inserted_node {
  It position;
  bool inserted;
  Node node;
};

// The parts of an element of a map, for deduction guides. It may also be a
// tuple or an array of two.
template <class Pair> using pair_key = remove_cv_t<tuple_element_t<0, Pair>>;
template <class Pair> using pair_mapped = tuple_element_t<1, Pair>;
/// Keeps a guide out if a comparison or a hash is an allocator.
template <class A, class = int> inline constexpr bool is_allocator = false;
template <class A>
inline constexpr bool is_allocator<A, if_allocator<A>> = true;
template <class F> using if_no_allocator = enable_if_t<!is_allocator<F>, int>;

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
