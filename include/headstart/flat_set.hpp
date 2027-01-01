#ifndef HEADSTART_FLAT_SET_HPP
#define HEADSTART_FLAT_SET_HPP

#include "detail/flat.hpp"
#include "vector.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <flat_set>: values in a container such as a vector, sorted.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The row of a flat set, which has only keys. flat.hpp says what each member
/// is for.
template <class Keys> struct key_row {
  using key_type = typename Keys::value_type;
  using value_type = key_type;
  using reference = value_type &;
  using const_reference = const value_type &;
  using size_type = typename Keys::size_type;
  using difference_type = typename Keys::difference_type;
  using const_iterator = typename Keys::const_iterator;
  using iterator = const_iterator; // Nobody may change a key.
  template <class Alloc>
  static constexpr bool takes = uses_allocator_v<Keys, Alloc>;
  static constexpr bool stays_whole() noexcept {
    return detail::stays_whole<Keys> &&
           is_nothrow_constructible_v<key_type, key_type> &&
           detail::assigns_quietly<key_type &, key_type>;
  }
  static constexpr bool begins_quietly() noexcept {
    return is_nothrow_constructible_v<Keys>;
  }
  static constexpr bool swaps_quietly() noexcept {
    return is_nothrow_swappable_v<Keys>;
  }

  Keys keys;

  template <class Alloc>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 key_row none(const Alloc &alloc) {
    return {Keys(alloc)};
  }
  template <class Row, class... Alloc>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 key_row
  made_of(Row &&other, const Alloc &...alloc) {
    return {Keys(static_cast<Row &&>(other).keys, alloc...)};
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type max_size() const noexcept {
    return keys.max_size();
  }

  template <class Step, class... Others>
  HEADSTART_CONSTEXPR20 void each(Step step, Others &...others) {
    step(keys, others.keys...);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  place(ptrdiff_t number) const noexcept {
    return keys.begin() + number;
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append(From first, End last) {
    if constexpr (is_same_v<From, End>) {
      keys.insert(keys.end(), first, last);
    } else {
      for (; first != last; ++first) {
        keys.insert(keys.end(), *first);
      }
    }
  }
  HEADSTART_CONSTEXPR20 void insert(ptrdiff_t number, key_type &&key) {
    keys.insert(keys.begin() + number, static_cast<key_type &&>(key));
  }
  constexpr void take_back(ptrdiff_t /*number*/) noexcept {}
  template <class Less>
  HEADSTART_CONSTEXPR20 bool sort_in(ptrdiff_t sorted, const Less &less) {
    const auto middle = keys.begin() + sorted;
    headstart::stable_sort(middle, keys.end(), less);
    headstart::inplace_merge(keys.begin(), middle, keys.end(), less);
    return true;
  }
};

/// The layer above flat_functions for sets: the container itself comes and
/// goes.
template <class Base> class flat_keys : public flat_functions<Base> {
  using layers = flat_functions<Base>;
  using typename layers::in_order;
  using typename layers::rows;
  template <class Alloc>
  using if_fits = typename layers::template if_fits<Alloc>;

public:
  using layers::layers;
  using typename layers::key_compare;
  using container_type = decltype(rows::keys);

  flat_keys() noexcept(layers::begins_quietly()) = default;
  /// Takes these keys, which may be in any order.
  explicit HEADSTART_CONSTEXPR20
  flat_keys(container_type keys, const key_compare &less = key_compare())
      : layers(rows{static_cast<container_type &&>(keys)}, less, false) {}
  /// Takes these keys, which are sorted.
  HEADSTART_CONSTEXPR20 flat_keys(in_order /*tag*/, container_type keys,
                                  const key_compare &less = key_compare())
      : layers(rows{static_cast<container_type &&>(keys)}, less, true) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_keys(const container_type &keys,
                                  const key_compare &less, const Alloc &alloc)
      : layers(rows{container_type(keys, alloc)}, less, false) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_keys(const container_type &keys,
                                  const Alloc &alloc)
      : flat_keys(keys, key_compare(), alloc) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_keys(in_order /*tag*/, const container_type &keys,
                                  const key_compare &less, const Alloc &alloc)
      : layers(rows{container_type(keys, alloc)}, less, true) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_keys(in_order tag, const container_type &keys,
                                  const Alloc &alloc)
      : flat_keys(tag, keys, key_compare(), alloc) {}

  /// Gives the container away. The set is empty afterwards.
  [[nodiscard]] HEADSTART_CONSTEXPR20 container_type extract() && {
    return this->take_rows(*this).keys;
  }
  /// Takes these keys in place of the old ones. They have to be sorted.
  HEADSTART_CONSTEXPR20 void replace(container_type &&keys) {
    this->set_rows(rows{static_cast<container_type &&>(keys)});
  }
};

} // namespace detail

/// Values that are sorted, each of them only once. They are side by side in a
/// container, so to find one or to walk through all is quick, and to add one in
/// the middle moves those behind it.
///
///     hs::flat_set<int> primes{5, 2, 3, 2};
///     primes.size();      // 3
///     *primes.begin();    // 2
///     primes.contains(4); // false
///
/// Any sequence with random access can be the container, such as a deque or an
/// inplace_vector.
template <class Key, class Less = less<Key>, class Keys = vector<Key>>
class flat_set
    : public detail::flat_keys<detail::flat<
          flat_set<Key, Less, Keys>, detail::key_row<Keys>, Less, false_type>> {
  static_assert(is_same_v<Key, typename Keys::value_type>,
                "the container is one for another type of key");
  using layers = detail::flat_keys<
      detail::flat<flat_set, detail::key_row<Keys>, Less, false_type>>;

public:
  using layers::layers;
  flat_set() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `flat_set{a, b}` has no type.
  HEADSTART_CONSTEXPR20 flat_set(std::initializer_list<Key> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 flat_set &operator=(std::initializer_list<Key> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
};

template <class Keys, class... Rest,
          class Less = detail::order_among<Keys, Rest...>>
flat_set(Keys, Rest...) -> flat_set<typename Keys::value_type, Less, Keys>;
template <class Keys, class... Rest,
          class Less = detail::order_among<Keys, Rest...>>
flat_set(sorted_unique_t, Keys, Rest...)
    -> flat_set<typename Keys::value_type, Less, Keys>;
template <class It, class Less = less<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_set(It, It, Less = Less()) -> flat_set<detail::iter_value<It>, Less>;
template <class It, class Less = less<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_set(sorted_unique_t, It, It, Less = Less())
    -> flat_set<detail::iter_value<It>, Less>;
template <class Range, class Less = less<detail::range_value<Range>>,
          class Alloc = allocator<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
flat_set(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> flat_set<detail::range_value<Range>, Less,
                vector<detail::range_value<Range>,
                       detail::alloc_for<Alloc, detail::range_value<Range>>>>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
flat_set(from_range_t, Range &&, Alloc)
    -> flat_set<detail::range_value<Range>, less<detail::range_value<Range>>,
                vector<detail::range_value<Range>,
                       detail::alloc_for<Alloc, detail::range_value<Range>>>>;
template <class Key, class Less = less<Key>, detail::if_no_allocator<Less> = 0>
flat_set(std::initializer_list<Key>, Less = Less()) -> flat_set<Key, Less>;
template <class Key, class Less = less<Key>, detail::if_no_allocator<Less> = 0>
flat_set(sorted_unique_t, std::initializer_list<Key>, Less = Less())
    -> flat_set<Key, Less>;
template <class Key, class Less, class Keys, class Alloc>
flat_set(flat_set<Key, Less, Keys>, Alloc) -> flat_set<Key, Less, Keys>;

template <class Key, class Less, class Keys, class Alloc>
struct uses_allocator<flat_set<Key, Less, Keys>, Alloc>
    : bool_constant<uses_allocator_v<Keys, Alloc>> {};

/// Values that are sorted, side by side in a container. Equal ones are in the
/// order in which they came.
template <class Key, class Less = less<Key>, class Keys = vector<Key>>
class flat_multiset
    : public detail::flat_keys<
          detail::flat<flat_multiset<Key, Less, Keys>, detail::key_row<Keys>,
                       Less, true_type>> {
  static_assert(is_same_v<Key, typename Keys::value_type>,
                "the container is one for another type of key");
  using layers = detail::flat_keys<
      detail::flat<flat_multiset, detail::key_row<Keys>, Less, true_type>>;

public:
  using layers::layers;
  flat_multiset() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `flat_multiset{a, b}` has no type.
  HEADSTART_CONSTEXPR20 flat_multiset(std::initializer_list<Key> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 flat_multiset &
  operator=(std::initializer_list<Key> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
};

template <class Keys, class... Rest,
          class Less = detail::order_among<Keys, Rest...>>
flat_multiset(Keys, Rest...)
    -> flat_multiset<typename Keys::value_type, Less, Keys>;
template <class Keys, class... Rest,
          class Less = detail::order_among<Keys, Rest...>>
flat_multiset(sorted_equivalent_t, Keys, Rest...)
    -> flat_multiset<typename Keys::value_type, Less, Keys>;
template <class It, class Less = less<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_multiset(It, It, Less = Less())
    -> flat_multiset<detail::iter_value<It>, Less>;
template <class It, class Less = less<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_multiset(sorted_equivalent_t, It, It, Less = Less())
    -> flat_multiset<detail::iter_value<It>, Less>;
template <class Range, class Less = less<detail::range_value<Range>>,
          class Alloc = allocator<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
flat_multiset(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> flat_multiset<
        detail::range_value<Range>, Less,
        vector<detail::range_value<Range>,
               detail::alloc_for<Alloc, detail::range_value<Range>>>>;
template <class Range, class Alloc, detail::if_allocator<Alloc> = 0>
flat_multiset(from_range_t, Range &&, Alloc) -> flat_multiset<
    detail::range_value<Range>, less<detail::range_value<Range>>,
    vector<detail::range_value<Range>,
           detail::alloc_for<Alloc, detail::range_value<Range>>>>;
template <class Key, class Less = less<Key>, detail::if_no_allocator<Less> = 0>
flat_multiset(std::initializer_list<Key>, Less = Less())
    -> flat_multiset<Key, Less>;
template <class Key, class Less = less<Key>, detail::if_no_allocator<Less> = 0>
flat_multiset(sorted_equivalent_t, std::initializer_list<Key>, Less = Less())
    -> flat_multiset<Key, Less>;
template <class Key, class Less, class Keys, class Alloc>
flat_multiset(flat_multiset<Key, Less, Keys>, Alloc)
    -> flat_multiset<Key, Less, Keys>;

template <class Key, class Less, class Keys, class Alloc>
struct uses_allocator<flat_multiset<Key, Less, Keys>, Alloc>
    : bool_constant<uses_allocator_v<Keys, Alloc>> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
