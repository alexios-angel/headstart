#ifndef HEADSTART_FLAT_MAP_HPP
#define HEADSTART_FLAT_MAP_HPP

#include "detail/flat.hpp"
#include "detail/map_functions.hpp"
#include "detail/pair_iterator.hpp"
#include "vector.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <flat_map>: values that are found by their keys. The keys are in
/// one container, sorted, and the values in another one, in the same order.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The rows of a flat map. flat.hpp says what each member is for.
template <class Keys, class Values> struct pair_rows {
  using key_type = typename Keys::value_type;
  using mapped_type = typename Values::value_type;
  using value_type = pair<key_type, mapped_type>;
  using reference = pair<const key_type &, mapped_type &>;
  using const_reference = pair<const key_type &, const mapped_type &>;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using iterator =
      pair_iterator<typename Keys::const_iterator, typename Values::iterator>;
  using const_iterator = pair_iterator<typename Keys::const_iterator,
                                       typename Values::const_iterator>;
  template <class Alloc>
  static constexpr bool takes =
      uses_allocator_v<Keys, Alloc> && uses_allocator_v<Values, Alloc>;
  static constexpr bool stays_whole() noexcept {
    return detail::stays_whole<Keys> && detail::stays_whole<Values> &&
           is_nothrow_constructible_v<key_type, key_type> &&
           detail::assigns_quietly<key_type &, key_type> &&
           is_nothrow_constructible_v<mapped_type, mapped_type> &&
           detail::assigns_quietly<mapped_type &, mapped_type>;
  }
  static constexpr bool begins_quietly() noexcept {
    return is_nothrow_constructible_v<Keys> &&
           is_nothrow_constructible_v<Values>;
  }
  static constexpr bool swaps_quietly() noexcept {
    return is_nothrow_swappable_v<Keys> && is_nothrow_swappable_v<Values>;
  }

  Keys keys;
  Values values;

  pair_rows() = default;
  HEADSTART_CONSTEXPR20 pair_rows(Keys &&some, Values &&more)
      : keys(static_cast<Keys &&>(some)), values(static_cast<Values &&>(more)) {
  }
  /// Both with this allocator, and with what is in the other rows if there are
  /// any. A list in braces can't do that: before GCC 12 its first part is never
  /// ended if the second one throws.
  template <class Alloc, class... Rows>
  explicit HEADSTART_CONSTEXPR20 pair_rows(const Alloc &alloc, Rows &&...other)
      : keys(static_cast<Rows &&>(other).keys..., alloc),
        values(static_cast<Rows &&>(other).values..., alloc) {}

  template <class Alloc>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 pair_rows
  none(const Alloc &alloc) {
    return pair_rows(alloc);
  }
  template <class Rows, class... Alloc>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 pair_rows
  made_of(Rows &&other, const Alloc &...alloc) {
    return pair_rows(alloc..., static_cast<Rows &&>(other));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type max_size() const noexcept {
    const size_type most = keys.max_size();
    const size_type most_values = values.max_size();
    return most < most_values ? most : most_values;
  }

  template <class Step, class... Others>
  HEADSTART_CONSTEXPR20 void each(Step step, Others &...others) {
    step(keys, others.keys...);
    step(values, others.values...);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator
  place(ptrdiff_t number) noexcept {
    return iterator(keys.begin() + number, values.begin() + number);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  place(ptrdiff_t number) const noexcept {
    return const_iterator(keys.begin() + number, values.begin() + number);
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append(From first, End last) {
    for (; first != last; ++first) {
      value_type made(*first);
      keys.insert(keys.end(), static_cast<key_type &&>(made.first));
      values.insert(values.end(), static_cast<mapped_type &&>(made.second));
    }
  }
  HEADSTART_CONSTEXPR20 void insert(ptrdiff_t number, value_type &&made) {
    insert(number, static_cast<key_type &&>(made.first),
           static_cast<mapped_type &&>(made.second));
  }
  HEADSTART_CONSTEXPR20 void insert(ptrdiff_t number, key_type &&key,
                                    mapped_type &&value) {
    values.insert(values.begin() + number, static_cast<mapped_type &&>(value));
    keys.insert(keys.begin() + number, static_cast<key_type &&>(key));
  }
  HEADSTART_CONSTEXPR20 void take_back(ptrdiff_t number) {
    if (values.size() != keys.size()) {
      values.erase(values.begin() + number, values.begin() + (number + 1));
    }
  }
  /// Sorts the new elements as pairs, in memory of their own.
  template <class Less>
  HEADSTART_CONSTEXPR20 bool sort_in(ptrdiff_t sorted, const Less &less) {
    if (detail::lacks_memory<value_type>()) {
      return false;
    }
    const auto all = static_cast<ptrdiff_t>(keys.size());
    const scratch<value_type> memory(static_cast<size_t>(all - sorted));
    value_type *const first = memory.room().first;
    if (first == nullptr) {
      return false;
    }
    value_type *last = first;
    const row_guard<value_type *> guard{first, last};
    for (ptrdiff_t i = sorted; i != all; ++i, ++last) {
      detail::make(last, static_cast<key_type &&>(keys.begin()[i]),
                   static_cast<mapped_type &&>(values.begin()[i]));
    }
    headstart::stable_sort(first, last,
                           [&](const value_type &a, const value_type &b) {
                             return detail::truth(less(a.first, b.first));
                           });
    merge_in(first, last, sorted, less);
    return true;
  }
  /// Puts these, which are sorted, among the first `sorted` elements. The
  /// greatest one of both goes to the end, again and again.
  template <class Less>
  HEADSTART_CONSTEXPR20 void merge_in(value_type *first, value_type *last,
                                      ptrdiff_t sorted, const Less &less) {
    for (ptrdiff_t to = sorted + (last - first); first != last;) {
      --to;
      value_type &greatest = last[-1];
      if (sorted != 0 &&
          detail::truth(less(greatest.first, keys.begin()[sorted - 1]))) {
        --sorted;
        detail::move_over(keys, sorted, to);
        detail::move_over(values, sorted, to);
      } else {
        --last;
        keys.begin()[to] = static_cast<key_type &&>(greatest.first);
        values.begin()[to] = static_cast<mapped_type &&>(greatest.second);
      }
    }
  }
};

/// The layer above flat_functions for maps: the containers themselves come and
/// go.
template <class Base> class flat_pairs : public flat_functions<Base> {
  using layers = flat_functions<Base>;
  using typename layers::in_order;
  using typename layers::rows;
  template <class Alloc>
  using if_fits = typename layers::template if_fits<Alloc>;

public:
  using layers::layers;
  using typename layers::iterator;
  using typename layers::key_compare;
  using typename layers::key_type;
  using mapped_type = typename rows::mapped_type;
  using key_container_type = decltype(rows::keys);
  using mapped_container_type = decltype(rows::values);
  /// What extract() gives.
  struct containers {
    key_container_type keys;
    mapped_container_type values;
  };

  flat_pairs() noexcept(layers::begins_quietly()) = default;
  /// Takes these keys, which may be in any order, and the value of each one.
  HEADSTART_CONSTEXPR20 flat_pairs(key_container_type keys,
                                   mapped_container_type values,
                                   const key_compare &less = key_compare())
      : layers(rows_of(static_cast<key_container_type &&>(keys),
                       static_cast<mapped_container_type &&>(values)),
               less, false) {}
  /// Takes these keys, which are sorted.
  HEADSTART_CONSTEXPR20 flat_pairs(in_order /*tag*/, key_container_type keys,
                                   mapped_container_type values,
                                   const key_compare &less = key_compare())
      : layers(rows_of(static_cast<key_container_type &&>(keys),
                       static_cast<mapped_container_type &&>(values)),
               less, true) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_pairs(const key_container_type &keys,
                                   const mapped_container_type &values,
                                   const key_compare &less, const Alloc &alloc)
      : layers(rows_of(key_container_type(keys, alloc),
                       mapped_container_type(values, alloc)),
               less, false) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_pairs(const key_container_type &keys,
                                   const mapped_container_type &values,
                                   const Alloc &alloc)
      : flat_pairs(keys, values, key_compare(), alloc) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_pairs(in_order /*tag*/,
                                   const key_container_type &keys,
                                   const mapped_container_type &values,
                                   const key_compare &less, const Alloc &alloc)
      : layers(rows_of(key_container_type(keys, alloc),
                       mapped_container_type(values, alloc)),
               less, true) {}
  template <class Alloc, if_fits<Alloc> = 0>
  HEADSTART_CONSTEXPR20 flat_pairs(in_order tag, const key_container_type &keys,
                                   const mapped_container_type &values,
                                   const Alloc &alloc)
      : flat_pairs(tag, keys, values, key_compare(), alloc) {}

  /// All keys, sorted, and the value of each one.
  [[nodiscard]] HEADSTART_CONSTEXPR20 const key_container_type &
  keys() const noexcept {
    return this->get_rows().keys;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const mapped_container_type &
  values() const noexcept {
    return this->get_rows().values;
  }
  /// Gives the containers away. The map is empty afterwards.
  [[nodiscard]] HEADSTART_CONSTEXPR20 containers extract() && {
    rows all = this->take_rows(*this);
    return {
        static_cast<key_container_type &&>(all.keys),
        static_cast<mapped_container_type &&>(all.values),
    };
  }
  /// Takes these in place of the old ones. The keys have to be sorted.
  HEADSTART_CONSTEXPR20 void replace(key_container_type &&keys,
                                     mapped_container_type &&values) {
    this->set_rows(rows_of(static_cast<key_container_type &&>(keys),
                           static_cast<mapped_container_type &&>(values)));
  }

protected:
  /// Makes an element with a value of these arguments, unless another one is in
  /// the way. Both parts are made before any other one moves.
  template <class Spot, class K, class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool>
  emplace_value(const Spot &at, K &&key, Args &&...args) {
    if (at.is_taken) {
      return {this->begin() + at.number, false};
    }
    key_type made(static_cast<K &&>(key));
    mapped_type value(static_cast<Args &&>(args)...);
    return this->put(at, static_cast<key_type &&>(made),
                     static_cast<mapped_type &&>(value));
  }

private:
  [[nodiscard]] static HEADSTART_CONSTEXPR20 rows
  rows_of(key_container_type &&keys, mapped_container_type &&values) {
    HEADSTART_EXPECT(keys.size() == values.size(),
                     "a flat map needs as many values as keys");
    return rows(static_cast<key_container_type &&>(keys),
                static_cast<mapped_container_type &&>(values));
  }
};

} // namespace detail

/// Values, each of which has a key. They are sorted by their keys, and a key is
/// there only once. The keys are side by side in one container and the values
/// in another one, so to find one or to walk through all is quick, and to add
/// one in the middle moves those behind it.
///
///     hs::flat_map<int, const char *> names{{3, "three"}, {1, "one"}};
///     names[2] = "two";
///     for (auto [number, name] : names) { ... } // 1, 2, 3
///     names.values();                           // a vector of all names
///
/// An element is a pair of references, so there is no `auto &` in that loop.
/// Any sequences with random access can be the containers, such as a deque or
/// an inplace_vector.
template <class Key, class T, class Less = less<Key>, class Keys = vector<Key>,
          class Values = vector<T>>
class flat_map
    : public detail::map_functions<
          detail::flat_pairs<
              detail::flat<flat_map<Key, T, Less, Keys, Values>,
                           detail::pair_rows<Keys, Values>, Less, false_type>>,
          T> {
  static_assert(is_same_v<Key, typename Keys::value_type> &&
                    is_same_v<T, typename Values::value_type>,
                "the containers are some for other types of elements");
  using layers = detail::map_functions<
      detail::flat_pairs<detail::flat<flat_map, detail::pair_rows<Keys, Values>,
                                      Less, false_type>>,
      T>;

public:
  using layers::layers;
  flat_map() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `flat_map{a, b}` has no type.
  HEADSTART_CONSTEXPR20 flat_map(std::initializer_list<pair<Key, T>> values)
      : layers(values) {}
  HEADSTART_CONSTEXPR20 flat_map &
  operator=(std::initializer_list<pair<Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
};

template <class Keys, class Values, class... Rest,
          class Less = detail::order_among<Keys, Rest...>,
          detail::if_no_allocator<Values> = 0>
flat_map(Keys, Values, Rest...)
    -> flat_map<typename Keys::value_type, typename Values::value_type, Less,
                Keys, Values>;
template <class Keys, class Values, class... Rest,
          class Less = detail::order_among<Keys, Rest...>,
          detail::if_no_allocator<Values> = 0>
flat_map(sorted_unique_t, Keys, Values, Rest...)
    -> flat_map<typename Keys::value_type, typename Values::value_type, Less,
                Keys, Values>;
template <class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_map(It, It, Less = Less())
    -> flat_map<detail::pair_key<detail::iter_value<It>>,
                detail::pair_mapped<detail::iter_value<It>>, Less>;
template <class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_map(sorted_unique_t, It, It, Less = Less())
    -> flat_map<detail::pair_key<detail::iter_value<It>>,
                detail::pair_mapped<detail::iter_value<It>>, Less>;
template <class Range,
          class Less = less<detail::pair_key<detail::range_value<Range>>>,
          class Alloc = allocator<detail::range_value<Range>>,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
flat_map(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> flat_map<Key, T, Less, vector<Key, detail::alloc_for<Alloc, Key>>,
                vector<T, detail::alloc_for<Alloc, T>>>;
template <class Range, class Alloc,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
flat_map(from_range_t, Range &&, Alloc)
    -> flat_map<Key, T, less<Key>, vector<Key, detail::alloc_for<Alloc, Key>>,
                vector<T, detail::alloc_for<Alloc, T>>>;
template <class Key, class T, class Less = less<Key>,
          detail::if_no_allocator<Less> = 0>
flat_map(std::initializer_list<pair<Key, T>>, Less = Less())
    -> flat_map<Key, T, Less>;
template <class Key, class T, class Less = less<Key>,
          detail::if_no_allocator<Less> = 0>
flat_map(sorted_unique_t, std::initializer_list<pair<Key, T>>, Less = Less())
    -> flat_map<Key, T, Less>;
template <class Key, class T, class Less, class Keys, class Values, class Alloc>
flat_map(flat_map<Key, T, Less, Keys, Values>, Alloc)
    -> flat_map<Key, T, Less, Keys, Values>;

template <class Key, class T, class Less, class Keys, class Values, class Alloc>
struct uses_allocator<flat_map<Key, T, Less, Keys, Values>, Alloc>
    : bool_constant<uses_allocator_v<Keys, Alloc> &&
                    uses_allocator_v<Values, Alloc>> {};

/// Values, each of which has a key. They are sorted by their keys, and those
/// with the same key are in the order in which they came.
template <class Key, class T, class Less = less<Key>, class Keys = vector<Key>,
          class Values = vector<T>>
class flat_multimap
    : public detail::flat_pairs<
          detail::flat<flat_multimap<Key, T, Less, Keys, Values>,
                       detail::pair_rows<Keys, Values>, Less, true_type>> {
  static_assert(is_same_v<Key, typename Keys::value_type> &&
                    is_same_v<T, typename Values::value_type>,
                "the containers are some for other types of elements");
  using layers = detail::flat_pairs<detail::flat<
      flat_multimap, detail::pair_rows<Keys, Values>, Less, true_type>>;

public:
  using layers::layers;
  flat_multimap() noexcept(layers::begins_quietly()) = default;
  // GCC 10 to 12 want it here, or `flat_multimap{a, b}` has no type.
  HEADSTART_CONSTEXPR20
  flat_multimap(std::initializer_list<pair<Key, T>> values) : layers(values) {}
  HEADSTART_CONSTEXPR20 flat_multimap &
  operator=(std::initializer_list<pair<Key, T>> values) {
    this->clear();
    this->insert(values);
    return *this;
  }
};

template <class Keys, class Values, class... Rest,
          class Less = detail::order_among<Keys, Rest...>,
          detail::if_no_allocator<Values> = 0>
flat_multimap(Keys, Values, Rest...)
    -> flat_multimap<typename Keys::value_type, typename Values::value_type,
                     Less, Keys, Values>;
template <class Keys, class Values, class... Rest,
          class Less = detail::order_among<Keys, Rest...>,
          detail::if_no_allocator<Values> = 0>
flat_multimap(sorted_equivalent_t, Keys, Values, Rest...)
    -> flat_multimap<typename Keys::value_type, typename Values::value_type,
                     Less, Keys, Values>;
template <class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_multimap(It, It, Less = Less())
    -> flat_multimap<detail::pair_key<detail::iter_value<It>>,
                     detail::pair_mapped<detail::iter_value<It>>, Less>;
template <class It, class Less = less<detail::pair_key<detail::iter_value<It>>>,
          detail::if_reads<It> = 0, detail::if_no_allocator<Less> = 0>
flat_multimap(sorted_equivalent_t, It, It, Less = Less())
    -> flat_multimap<detail::pair_key<detail::iter_value<It>>,
                     detail::pair_mapped<detail::iter_value<It>>, Less>;
template <class Range,
          class Less = less<detail::pair_key<detail::range_value<Range>>>,
          class Alloc = allocator<detail::range_value<Range>>,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          detail::if_no_allocator<Less> = 0, detail::if_allocator<Alloc> = 0>
flat_multimap(from_range_t, Range &&, Less = Less(), Alloc = Alloc())
    -> flat_multimap<Key, T, Less, vector<Key, detail::alloc_for<Alloc, Key>>,
                     vector<T, detail::alloc_for<Alloc, T>>>;
template <class Range, class Alloc,
          class Key = detail::pair_key<detail::range_value<Range>>,
          class T = detail::pair_mapped<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
flat_multimap(from_range_t, Range &&, Alloc)
    -> flat_multimap<Key, T, less<Key>,
                     vector<Key, detail::alloc_for<Alloc, Key>>,
                     vector<T, detail::alloc_for<Alloc, T>>>;
template <class Key, class T, class Less = less<Key>,
          detail::if_no_allocator<Less> = 0>
flat_multimap(std::initializer_list<pair<Key, T>>, Less = Less())
    -> flat_multimap<Key, T, Less>;
template <class Key, class T, class Less = less<Key>,
          detail::if_no_allocator<Less> = 0>
flat_multimap(sorted_equivalent_t, std::initializer_list<pair<Key, T>>,
              Less = Less()) -> flat_multimap<Key, T, Less>;
template <class Key, class T, class Less, class Keys, class Values, class Alloc>
flat_multimap(flat_multimap<Key, T, Less, Keys, Values>, Alloc)
    -> flat_multimap<Key, T, Less, Keys, Values>;

template <class Key, class T, class Less, class Keys, class Values, class Alloc>
struct uses_allocator<flat_multimap<Key, T, Less, Keys, Values>, Alloc>
    : bool_constant<uses_allocator_v<Keys, Alloc> &&
                    uses_allocator_v<Values, Alloc>> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
